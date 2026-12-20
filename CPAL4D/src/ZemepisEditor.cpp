#include "ZemepisEditor.h"
#include "ZemepisEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <set>
#include <cmath>
#include <algorithm>

// Undo/redo command wrapping full ZemepisEditor state snapshots (config, active geo part, selected point, TXF entries).
class ZemepisEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    ZemepisEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// Construction & Active Geo-Part Accessors
// ============================================================================

ZemepisEditor::ZemepisEditor(
    RomCanvas* canvas,
    ProjectManager* pm,
    wxStatusBar* statusBar,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas),
    m_projectManager(pm),
    m_statusBar(statusBar),
    m_editorTitle(editorTitle),
    m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGameZemepisPanel(m_toolsContainer);
        // Map coordinates are clamped to the 800x600 screen canvas
        if (m_panel->SpnCtrl_Xpos) m_panel->SpnCtrl_Xpos->SetRange(0, 800);
        if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetRange(0, 600);
        m_panel->Hide();
        BindPanelEvents();
    }
}

ZemepisEditor::~ZemepisEditor() {}

ZemepisGeoPart* ZemepisEditor::GetActiveGeoPart() {
    if (!m_canvas) return nullptr;
    auto& cfg = m_canvas->GetZemepisConfigMutable();
    std::string geo = m_canvas->GetZemepisSelectedGeoPart();
    auto it = cfg.geoPartsData.find(geo);
    return (it != cfg.geoPartsData.end()) ? &it->second : nullptr;
}

const ZemepisGeoPart* ZemepisEditor::GetActiveGeoPart() const {
    if (!m_canvas) return nullptr;
    const auto& cfg = m_canvas->GetZemepisConfig();
    std::string geo = m_canvas->GetZemepisSelectedGeoPart();
    auto it = cfg.geoPartsData.find(geo);
    return (it != cfg.geoPartsData.end()) ? &it->second : nullptr;
}

// ============================================================================
// Snapshot, History & TXF Lookup Helpers
// ============================================================================

ZemepisEditor::ZemepisSnapshot ZemepisEditor::CaptureSnapshot() const {
    ZemepisSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetZemepisConfig();
        snap.selectedGeoPart = m_canvas->GetZemepisSelectedGeoPart();
        snap.selectedPointKey = m_canvas->GetZemepisSelectedPoint();
        snap.mapTexts = m_canvas->GetZemepisMapTexts();
        snap.txfEntries = m_canvas->GetTxfScene().entries;
    }
    snap.pendingTxf = m_pendingTxfEntries;
    return snap;
}

void ZemepisEditor::ApplySnapshot(const ZemepisSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetZemepisConfigMutable() = snap.cfg;
    m_canvas->SetZemepisSelectedGeoPart(snap.selectedGeoPart);
    m_canvas->SetZemepisSelectedPoint(snap.selectedPointKey);
    m_canvas->GetZemepisMapTextsMutable() = snap.mapTexts;
    m_canvas->GetTxfSceneMutable().entries = snap.txfEntries;
    m_pendingTxfEntries = snap.pendingTxf;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void ZemepisEditor::PushHistory(const std::string& desc, const ZemepisSnapshot& before, const ZemepisSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<ZemepisEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void ZemepisEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void ZemepisEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// Resolves a TXF string ID from the loaded Zeměpis map texts, stripping [ESC_*] tags and control bytes.
wxString ZemepisEditor::LookupTxfText(int id) const {
    if (!m_canvas || id <= 0) return wxEmptyString;
    const auto& mapTexts = m_canvas->GetZemepisMapTexts();
    auto it = mapTexts.find(id);
    if (it != mapTexts.end()) {
        std::string raw = it->second;
        size_t escPos;
        while ((escPos = raw.find("[ESC_")) != std::string::npos) {
            size_t endPos = raw.find("]", escPos);
            if (endPos != std::string::npos) raw.erase(escPos, endPos - escPos + 1);
            else break;
        }
        std::string clean;
        for (unsigned char c : raw) {
            if (c >= 32) clean += static_cast<char>(c);
        }
        if (m_canvas->IsZemepisTxfV42()) {
            return wxString::FromUTF8(clean.c_str());
        }
        else {
            wxCSConv conv1250(wxFONTENCODING_CP1250);
            wxString s(clean.c_str(), conv1250);
            if (s.IsEmpty()) s = wxString::From8BitData(clean.c_str());
            return s;
        }
    }
    return wxString::Format(L"[ID: %d NENALEZENO]", id);
}

// Finds the lowest unused TXF ID across loaded map texts, TxfScene, and pending injections.
int ZemepisEditor::FindFirstFreeTxfId() const {
    std::set<int> used;
    if (m_canvas) {
        for (const auto& kv : m_canvas->GetZemepisMapTexts()) used.insert(kv.first);
        for (const auto& e : m_canvas->GetTxfScene().entries) used.insert(e.id);
    }
    for (const auto& p : m_pendingTxfEntries) used.insert(p.originalId);
    int candidate = 1;
    while (used.count(candidate)) candidate++;
    return candidate;
}

// ============================================================================
// Edit Mode & Tool Controls
// ============================================================================

void ZemepisEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetZemepisConfig().isZemepis) return;

    m_isActive = true;
    m_canvas->SetZemepisEditMode(true);
    m_canvas->SetZemepisToolMode(0);

    m_canvas->cb_OnZemepisCanvasAction = [this](float wx, float wy, bool isRight, bool isDrag) {
        OnCanvasAction(wx, wy, isRight, isDrag);
        };
    m_canvas->cb_OnZemepisCanvasMouseUp = [this](float wx, float wy) {
        OnCanvasMouseUp(wx, wy);
        };

    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }
    sizer->Clear(false);
    sizer->Add(m_panel, 1, wxEXPAND | wxALL, 0);
    m_panel->Show();

    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();

    if (m_statusBar) {
        m_statusBar->SetStatusText(L"Režim úprav minihry Zeměpis AKTIVOVÁN.");
    }
}

void ZemepisEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_isDraggingPoint = false;
    m_dragPointKey = -1;
    if (m_canvas) {
        m_canvas->cb_OnZemepisCanvasAction = nullptr;
        m_canvas->cb_OnZemepisCanvasMouseUp = nullptr;
        m_canvas->SetZemepisEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void ZemepisEditor::SetToolMode(int mode) {
    if (m_canvas) m_canvas->SetZemepisToolMode(mode);
}

void ZemepisEditor::ToggleGrid() {
    if (m_canvas) m_canvas->SetZemepisShowGrid(!m_canvas->GetZemepisShowGrid());
}

void ZemepisEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetZemepisSnapToGrid(!m_canvas->IsZemepisSnapEnabled());
}

void ZemepisEditor::DeleteSelectedPoint() {
    auto* part = GetActiveGeoPart();
    if (!part || !m_canvas) return;
    int key = m_canvas->GetZemepisSelectedPoint();
    if (!part->dataPoints.count(key)) return;

    ZemepisSnapshot before = CaptureSnapshot();
    part->dataPoints.erase(key);
    part->numPoints = static_cast<int>(part->dataPoints.size());
    m_canvas->SetZemepisSelectedPoint(-1);
    PushHistory("Smazání bodu na mapě Zeměpis", before, CaptureSnapshot());
    RefreshPointsList();
    RefreshSelectedPointFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// ============================================================================
// Canvas Interaction (Select/Drag, Add Point, Delete Point)
// ============================================================================

void ZemepisEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag) {
    auto* part = GetActiveGeoPart();
    if (!part || !m_canvas) return;

    if (isRightClick) {
        m_canvas->SetZemepisSelectedPoint(-1);
        RefreshPointsList();
        RefreshSelectedPointFields();
        return;
    }

    int px = static_cast<int>(std::round(worldX));
    int py = static_cast<int>(std::round(worldY));
    if (m_canvas->IsZemepisSnapEnabled()) {
        px = static_cast<int>(std::round(px / 10.0f) * 10);
        py = static_cast<int>(std::round(py / 10.0f) * 10);
    }
    px = std::clamp(px, 0, 800);
    py = std::clamp(py, 0, 600);

    int tool = m_canvas->GetZemepisToolMode();

    if (tool == 0) {
        // Select & drag an existing map pin (within 18px hit radius)
        if (!isDrag) {
            int hitKey = -1;
            double bestDist = 18.0;
            for (const auto& [k, arr] : part->dataPoints) {
                if (arr.size() < 3) continue;
                double d = std::hypot(worldX - arr[1], worldY - arr[2]);
                if (d < bestDist) { bestDist = d; hitKey = k; }
            }
            m_canvas->SetZemepisSelectedPoint(hitKey);
            if (hitKey >= 0) {
                m_isDraggingPoint = true;
                m_dragPointKey = hitKey;
                m_dragStartSnap = CaptureSnapshot();
            }
            RefreshPointsList();
            RefreshSelectedPointFields();
        }
        else if (m_isDraggingPoint && part->dataPoints.count(m_dragPointKey)) {
            auto& arr = part->dataPoints[m_dragPointKey];
            if (arr.size() >= 3) {
                arr[1] = px;
                arr[2] = py;
                RefreshSelectedPointFields();
            }
        }
    }
    else if (tool == 1 && !isDrag) {
        // Add a new map pin using the currently selected TXF text from ChC_MapTextChange
        ZemepisSnapshot before = CaptureSnapshot();
        int newKey = part->dataPoints.empty() ? 0 : (part->dataPoints.rbegin()->first + 1);
        int txfId = 0;
        if (m_panel && m_panel->ChC_MapTextChange) {
            int sel = m_panel->ChC_MapTextChange->GetSelection();
            if (sel != wxNOT_FOUND && sel < static_cast<int>(m_txfChoiceIds.size())) {
                txfId = m_txfChoiceIds[sel];
            }
        }
        if (txfId == 0 && !part->dataPoints.empty() && !part->dataPoints.begin()->second.empty()) {
            txfId = part->dataPoints.begin()->second[0];
        }

        // Format: { txfId, x, y, 0, 0 }
        part->dataPoints[newKey] = { txfId, px, py, 0, 0 };
        part->numPoints = static_cast<int>(part->dataPoints.size());
        m_canvas->SetZemepisSelectedPoint(newKey);

        PushHistory("Přidání bodu na mapu Zeměpis", before, CaptureSnapshot());
        RefreshPointsList();
        RefreshSelectedPointFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    }
    else if (tool == 2 && !isDrag) {
        // Delete Point mode — click a pin on the map to remove it
        int hitKey = -1;
        double bestDist = 18.0;
        for (const auto& [k, arr] : part->dataPoints) {
            if (arr.size() < 3) continue;
            double d = std::hypot(worldX - arr[1], worldY - arr[2]);
            if (d < bestDist) { bestDist = d; hitKey = k; }
        }
        if (hitKey >= 0) {
            m_canvas->SetZemepisSelectedPoint(hitKey);
            DeleteSelectedPoint();
        }
    }
}

void ZemepisEditor::OnCanvasMouseUp(float /*worldX*/, float /*worldY*/) {
    if (m_isDraggingPoint) {
        m_isDraggingPoint = false;
        ZemepisSnapshot after = CaptureSnapshot();
        auto* part = GetActiveGeoPart();
        if (part && part->dataPoints.count(m_dragPointKey)) {
            const auto& beforeMap = m_dragStartSnap.cfg.geoPartsData[m_dragStartSnap.selectedGeoPart].dataPoints;
            auto itB = beforeMap.find(m_dragPointKey);
            const auto& arrA = part->dataPoints[m_dragPointKey];
            if (itB != beforeMap.end() && itB->second.size() >= 3 && arrA.size() >= 3 &&
                (itB->second[1] != arrA[1] || itB->second[2] != arrA[2])) {
                PushHistory("Posun bodu na mapě Zeměpis", m_dragStartSnap, after);
                RefreshPointsList();
                if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            }
        }
        m_dragPointKey = -1;
    }
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void ZemepisEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Geo-part (map) selection & CRUD ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        const auto& names = m_canvas->GetZemepisConfig().geoPartNames;
        if (sel != wxNOT_FOUND && sel < static_cast<int>(names.size())) {
            m_canvas->SetZemepisSelectedGeoPart(names[sel]);
            m_canvas->SetZemepisSelectedPoint(-1);
            if (const auto* part = GetActiveGeoPart()) {
                m_isUpdatingUI = true;
                m_panel->SpnCtrl_GFXFrame->SetValue(part->gfxFrame);
                m_isUpdatingUI = false;
            }
            RefreshPointsList();
            RefreshSelectedPointFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->SpnCtrl_GFXFrame->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto* part = GetActiveGeoPart();
        if (!part) return;
        int newFr = m_panel->SpnCtrl_GFXFrame->GetValue();
        if (newFr == part->gfxFrame) return;

        ZemepisSnapshot before = CaptureSnapshot();
        part->gfxFrame = newFr;
        PushHistory("Změna GFX framu mapy Zeměpis", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        ZemepisSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetZemepisConfigMutable();
        int idx = static_cast<int>(cfg.geoPartNames.size()) + 1;
        std::string newName = "geo_" + std::to_string(idx);
        while (cfg.geoPartsData.count(newName)) newName = "geo_" + std::to_string(++idx);

        ZemepisGeoPart np;
        np.name = newName;
        np.gfxFrame = 0;
        np.numPoints = 0;
        cfg.geoPartNames.push_back(newName);
        cfg.geoPartsData[newName] = np;
        m_canvas->SetZemepisSelectedGeoPart(newName);
        m_canvas->SetZemepisSelectedPoint(-1);

        PushHistory("Přidání mapy Zeměpis: " + newName, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        auto* cur = GetActiveGeoPart();
        if (!cur || !m_canvas) return;
        ZemepisSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetZemepisConfigMutable();
        int idx = static_cast<int>(cfg.geoPartNames.size()) + 1;
        std::string newName = "geo_" + std::to_string(idx);
        while (cfg.geoPartsData.count(newName)) newName = "geo_" + std::to_string(++idx);

        ZemepisGeoPart copy = *cur;
        copy.name = newName;
        cfg.geoPartNames.push_back(newName);
        cfg.geoPartsData[newName] = copy;
        m_canvas->SetZemepisSelectedGeoPart(newName);
        m_canvas->SetZemepisSelectedPoint(-1);

        PushHistory("Duplikování mapy Zeměpis: " + newName, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetZemepisConfigMutable();
        if (cfg.geoPartNames.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední mapu!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        std::string cur = m_canvas->GetZemepisSelectedGeoPart();
        ZemepisSnapshot before = CaptureSnapshot();
        cfg.geoPartNames.erase(std::remove(cfg.geoPartNames.begin(), cfg.geoPartNames.end(), cur), cfg.geoPartNames.end());
        cfg.geoPartsData.erase(cur);
        m_canvas->SetZemepisSelectedGeoPart(cfg.geoPartNames.front());
        m_canvas->SetZemepisSelectedPoint(-1);

        PushHistory("Smazání mapy Zeměpis: " + cur, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // --- Medals ---
    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        ZemepisSnapshot before = CaptureSnapshot();
        auto& m = m_canvas->GetZemepisConfigMutable().medals;
        m.resize(3, 0);
        m[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
        m[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
        PushHistory("Změna medailí Zeměpis", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    // --- Point list & coordinate/text editing ---
    m_panel->LstB_PointsList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_PointsList->GetSelection();
        if (sel != wxNOT_FOUND && sel < static_cast<int>(m_pointKeys.size())) {
            m_canvas->SetZemepisSelectedPoint(m_pointKeys[sel]);
            RefreshSelectedPointFields();
        }
        });

    m_panel->Btn_MapTextChange->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        auto* part = GetActiveGeoPart();
        if (!part || !m_canvas) return;
        int key = m_canvas->GetZemepisSelectedPoint();
        if (!part->dataPoints.count(key)) return;

        int sel = m_panel->ChC_MapTextChange->GetSelection();
        if (sel == wxNOT_FOUND || sel >= static_cast<int>(m_txfChoiceIds.size())) return;

        int newId = m_txfChoiceIds[sel];
        if (part->dataPoints[key].size() < 3) part->dataPoints[key].resize(5, 0);
        if (part->dataPoints[key][0] == newId) return;

        ZemepisSnapshot before = CaptureSnapshot();
        part->dataPoints[key][0] = newId;
        PushHistory("Změna textu bodu Zeměpis", before, CaptureSnapshot());
        RefreshPointsList();
        RefreshSelectedPointFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    auto onPosSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto* part = GetActiveGeoPart();
        if (!part) return;
        int key = m_canvas->GetZemepisSelectedPoint();
        if (!part->dataPoints.count(key) || part->dataPoints[key].size() < 3) return;

        int nx = m_panel->SpnCtrl_Xpos->GetValue();
        int ny = m_panel->SpnCtrl_YPos->GetValue();
        if (part->dataPoints[key][1] == nx && part->dataPoints[key][2] == ny) return;

        ZemepisSnapshot before = CaptureSnapshot();
        part->dataPoints[key][1] = nx;
        part->dataPoints[key][2] = ny;
        PushHistory("Změna souřadnic bodu Zeměpis", before, CaptureSnapshot());
        RefreshPointsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_Xpos->Bind(wxEVT_SPINCTRL, onPosSpin);
    m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onPosSpin);

    // --- Inject new TXF string for map labels ---
    auto onAddText = [this]() {
        if (!m_canvas) return;
        wxString newText = m_panel->TxtCtrl_AddText->GetValue();
        newText.Trim(true).Trim(false);
        if (newText.IsEmpty()) return;

        ZemepisSnapshot before = CaptureSnapshot();
        int newId = FindFirstFreeTxfId();

        UiEntry ui;
        ui.originalId = newId;
        ui.partIndex = 0;
        ui.decodedText = newText;
        ui.translatedText = newText;
        ui.audioPath = "";
        ui.animTrigger = 0;
        ui.isNewInjection = true;
        m_pendingTxfEntries.push_back(ui);

        std::string encodedRaw;
        if (m_canvas->IsZemepisTxfV42()) {
            encodedRaw = newText.ToUTF8().data();
        }
        else {
            wxCSConv conv1250(wxFONTENCODING_CP1250);
            wxCharBuffer cb = newText.mb_str(conv1250);
            encodedRaw = cb.data() ? std::string(cb.data()) : newText.ToStdString();
        }

        // Update both the live Zeměpis text lookup map and the shared TxfScene
        m_canvas->GetZemepisMapTextsMutable()[newId] = encodedRaw;
        TxfEntry liveEntry;
        liveEntry.id = newId;
        liveEntry.partIndex = 0;
        liveEntry.rawText = encodedRaw;
        m_canvas->GetTxfSceneMutable().entries.push_back(liveEntry);

        PushHistory("Přidání TXF textu pro Zeměpis (ID: " + std::to_string(newId) + ")", before, CaptureSnapshot());

        m_panel->TxtCtrl_AddText->Clear();
        RefreshTxfDropdown();

        // Pre-select the newly injected text so it is immediately ready to assign
        auto it = std::find(m_txfChoiceIds.begin(), m_txfChoiceIds.end(), newId);
        if (it != m_txfChoiceIds.end()) {
            m_panel->ChC_MapTextChange->SetSelection(static_cast<int>(it - m_txfChoiceIds.begin()));
        }
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Přidán text do TXF s ID: %d", newId));
        };

    m_panel->Btn_AddText->Bind(wxEVT_BUTTON, [onAddText](wxCommandEvent&) { onAddText(); });
    m_panel->TxtCtrl_AddText->Bind(wxEVT_TEXT_ENTER, [onAddText](wxCommandEvent&) { onAddText(); });

    // --- Embedded PropertyGrid ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        ZemepisSnapshot before = CaptureSnapshot();
        if (key == "gfxfile") m_canvas->GetZemepisConfigMutable().gfxFile = val;
        else m_canvas->GetZemepisConfigMutable().extraParams[key] = val;
        PushHistory("Změna INI parametru Zeměpis: " + key, before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

// ============================================================================
// UI Refresh Helpers
// ============================================================================

void ZemepisEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetZemepisConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s [%s]", fname, cfg.name));

    int b = cfg.medals.size() > 0 ? cfg.medals[0] : 0;
    int s = cfg.medals.size() > 1 ? cfg.medals[1] : 0;
    int g = cfg.medals.size() > 2 ? cfg.medals[2] : 0;
    m_panel->SpnCtrl_BronzeMedal->SetValue(b);
    m_panel->SpnCtrl_SilverMedal->SetValue(s);
    m_panel->SpnCtrl_GoldMedal->SetValue(g);

    if (const auto* part = GetActiveGeoPart()) {
        m_panel->SpnCtrl_GFXFrame->SetValue(part->gfxFrame);
    }

    m_isUpdatingUI = false;
    RefreshGeoDropdown();
    RefreshTxfDropdown();
    RefreshPointsList();
    RefreshSelectedPointFields();
    RefreshPropertiesGrid();
}

void ZemepisEditor::RefreshGeoDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& names = m_canvas->GetZemepisConfig().geoPartNames;
    std::string cur = m_canvas->GetZemepisSelectedGeoPart();
    int selIdx = 0;
    for (size_t i = 0; i < names.size(); ++i) {
        m_panel->ChC_LevelSelect->Append(names[i]);
        if (names[i] == cur) selIdx = static_cast<int>(i);
    }
    if (!names.empty()) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void ZemepisEditor::RefreshTxfDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_MapTextChange->Freeze();
    m_panel->ChC_MapTextChange->Clear();
    m_txfChoiceIds.clear();

    wxArrayString items;
    const auto& mapTexts = m_canvas->GetZemepisMapTexts();
    items.Alloc(mapTexts.size());
    m_txfChoiceIds.reserve(mapTexts.size());

    for (const auto& [id, raw] : mapTexts) {
        wxString txt = LookupTxfText(id);
        txt.Trim(true).Trim(false);
        if (txt.IsEmpty()) continue;
        if (txt.Length() > 35) txt = txt.Left(35) + "...";
        items.Add(wxString::Format("[%d] %s", id, txt));
        m_txfChoiceIds.push_back(id);
    }

    if (!items.IsEmpty()) m_panel->ChC_MapTextChange->Append(items);
    m_panel->ChC_MapTextChange->Thaw();
    m_isUpdatingUI = false;
}

void ZemepisEditor::RefreshPointsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->LstB_PointsList->Clear();
    m_pointKeys.clear();

    const auto* part = GetActiveGeoPart();
    int selKey = m_canvas->GetZemepisSelectedPoint();
    int selRow = wxNOT_FOUND;

    if (part) {
        int row = 0;
        for (const auto& [k, arr] : part->dataPoints) {
            int strId = arr.size() > 0 ? arr[0] : 0;
            int px = arr.size() > 1 ? arr[1] : 0;
            int py = arr.size() > 2 ? arr[2] : 0;
            wxString txt = LookupTxfText(strId);
            m_panel->LstB_PointsList->Append(wxString::Format("#%d | ID %d: %s [%d, %d]", row, strId, txt, px, py));
            m_pointKeys.push_back(k);
            if (k == selKey) selRow = row;
            row++;
        }
    }
    if (selRow != wxNOT_FOUND) m_panel->LstB_PointsList->SetSelection(selRow);
    m_isUpdatingUI = false;
}

void ZemepisEditor::RefreshSelectedPointFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto* part = GetActiveGeoPart();
    int key = m_canvas->GetZemepisSelectedPoint();
    if (part && part->dataPoints.count(key) && part->dataPoints.at(key).size() >= 3) {
        const auto& arr = part->dataPoints.at(key);
        m_panel->TxtCtrl_MapText->SetValue(LookupTxfText(arr[0]));
        m_panel->SpnCtrl_Xpos->SetValue(arr[1]);
        m_panel->SpnCtrl_YPos->SetValue(arr[2]);
        m_panel->SpnCtrl_Xpos->Enable(true);
        m_panel->SpnCtrl_YPos->Enable(true);
        m_panel->Btn_MapTextChange->Enable(true);

        auto it = std::find(m_txfChoiceIds.begin(), m_txfChoiceIds.end(), arr[0]);
        if (it != m_txfChoiceIds.end()) {
            m_panel->ChC_MapTextChange->SetSelection(static_cast<int>(it - m_txfChoiceIds.begin()));
        }
    }
    else {
        m_panel->TxtCtrl_MapText->SetValue("");
        m_panel->SpnCtrl_Xpos->SetValue(0);
        m_panel->SpnCtrl_YPos->SetValue(0);
        m_panel->SpnCtrl_Xpos->Enable(false);
        m_panel->SpnCtrl_YPos->Enable(false);
        m_panel->Btn_MapTextChange->Enable(false);
    }
    m_isUpdatingUI = false;
}

void ZemepisEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetZemepisConfig();
    wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"INI parametry", "zem_cat_extra"));
    pg->AppendIn(cat, new wxStringProperty("gfxfile", "gfxfile", cfg.gfxFile));
    for (const auto& [k, v] : cfg.extraParams) {
        pg->AppendIn(cat, new wxStringProperty(k, k, v));
    }
    m_isUpdatingUI = false;
}

// ============================================================================
// Save & Revert (Master INI + Pending TXF Injections)
// ============================================================================

bool ZemepisEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;

    const auto& cfg = m_canvas->GetZemepisConfig();
    std::string relPath = "Exported-cdromek.res/cdromek.ini";
    if (!cfg.masterIniPath.empty()) relPath = "Exported-cdromek.res/" + cfg.masterIniPath.filename().string();

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    bool ok = ZemepisEncoder::SaveMasterIni(cfg, origPath, editedPath);
    if (ok) {
        std::ifstream in(editedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());
    }

    // Flush any newly injected TXF strings to texts.txf and the project database
    if (ok && !m_pendingTxfEntries.empty()) {
        std::string txfRel = "Exported-cdromek.res/texts.txf";
        std::filesystem::path origTxf = m_projectManager->GetOriginalFilePath(txfRel);
        std::filesystem::path editedTxf = m_projectManager->GetEditedFilePath(txfRel);

        std::filesystem::create_directories(editedTxf.parent_path());
        if (!std::filesystem::exists(editedTxf) && std::filesystem::exists(origTxf)) {
            std::error_code ec;
            std::filesystem::copy_file(origTxf, editedTxf, std::filesystem::copy_options::overwrite_existing, ec);
        }

        if (TxfEncoder::Save(editedTxf, m_pendingTxfEntries)) {
            for (const auto& entry : m_pendingTxfEntries) {
                m_projectManager->SaveTxfTranslation(
                    "texts.txf", entry.originalId, entry.partIndex,
                    std::string(entry.translatedText.ToUTF8().data()),
                    entry.animTrigger, std::string(entry.audioPath.ToUTF8().data()),
                    entry.isNewInjection
                );
            }
            m_pendingTxfEntries.clear();
        }
        else ok = false;
    }

    if (ok) {
        m_isDirty = false;
        UpdateTitleDirtyState();
    }
    return ok;
}

bool ZemepisEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Zeměpis byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Zeměpis byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void ZemepisEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Zeměpis a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetZemepisConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    m_pendingTxfEntries.clear();
    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_canvas->SetZemepisSelectedPoint(-1);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}