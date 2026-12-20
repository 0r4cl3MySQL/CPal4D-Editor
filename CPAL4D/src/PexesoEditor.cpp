#include "PexesoEditor.h"
#include "PexesoEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/dcbuffer.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full PexesoEditor state snapshots.
class PexesoEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    PexesoEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

PexesoEditor::PexesoEditor(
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
        m_panel = new P_MiniGamePexesoPanel(m_toolsContainer);
        if (m_panel->WP_PreviewPanel) {
            m_panel->WP_PreviewPanel->SetBackgroundStyle(wxBG_STYLE_PAINT);
            m_panel->WP_PreviewPanel->Bind(wxEVT_PAINT, &PexesoEditor::OnPreviewPaint, this);
        }
        m_panel->Hide();
        BindPanelEvents();
    }
}

PexesoEditor::~PexesoEditor() {}

PexesoVariant* PexesoEditor::GetActiveVariant() {
    if (!m_canvas) return nullptr;
    auto& cfg = m_canvas->GetPexesoConfigMutable();
    std::string key = m_canvas->GetPexesoSelectedVariant();
    auto it = cfg.variants.find(key);
    return (it != cfg.variants.end()) ? &it->second : nullptr;
}

const PexesoVariant* PexesoEditor::GetActiveVariant() const {
    if (!m_canvas) return nullptr;
    const auto& cfg = m_canvas->GetPexesoConfig();
    std::string key = m_canvas->GetPexesoSelectedVariant();
    auto it = cfg.variants.find(key);
    return (it != cfg.variants.end()) ? &it->second : nullptr;
}

PexesoEditor::PexesoSnapshot PexesoEditor::CaptureSnapshot() const {
    PexesoSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetPexesoConfig();
        snap.selectedVariant = m_canvas->GetPexesoSelectedVariant();
    }
    snap.selectedPair = m_selectedPair;
    return snap;
}

void PexesoEditor::ApplySnapshot(const PexesoSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetPexesoConfigMutable() = snap.cfg;
    m_canvas->SetPexesoSelectedVariant(snap.selectedVariant);
    m_selectedPair = snap.selectedPair;
    m_canvas->SetPexesoSelectedPair(m_selectedPair);
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void PexesoEditor::PushHistory(const std::string& desc, const PexesoSnapshot& before, const PexesoSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<PexesoEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void PexesoEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void PexesoEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void PexesoEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetPexesoConfig().isPexeso) return;

    m_isActive = true;
    m_canvas->SetPexesoEditMode(true);
    m_canvas->SetPexesoToolMode(0);
    m_canvas->SetPexesoShowBacks(false);
    m_selectedPair = 0;
    m_canvas->SetPexesoSelectedPair(0);
    m_canvas->cb_OnPexesoCanvasAction = [this](float wx, float wy, bool isRight) {
        OnCanvasAction(wx, wy, isRight);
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
        m_statusBar->SetStatusText(L"Režim úprav minihry Pexeso AKTIVOVÁN (V: Výběr | S: Zobrazit | H: Skrýt).");
    }
}

void PexesoEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnPexesoCanvasAction = nullptr;
        m_canvas->SetPexesoSelectedPair(-1);
        m_canvas->SetPexesoShowBacks(false);
        m_canvas->SetPexesoEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void PexesoEditor::SetShowBacks(bool showBacks) {
    if (m_canvas) m_canvas->SetPexesoShowBacks(showBacks);
}

void PexesoEditor::SetToolMode(int mode) {
    if (m_canvas) m_canvas->SetPexesoToolMode(mode);
}

void PexesoEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick) {
    if (!m_canvas || m_canvas->GetPexesoToolMode() != 0) return;

    int pairIdx = isRightClick ? -1 : m_canvas->HitTestPexesoPair(worldX, worldY);
    m_selectedPair = pairIdx;
    m_canvas->SetPexesoSelectedPair(pairIdx);

    m_isUpdatingUI = true;
    if (m_panel && m_panel->LstB_Pairs) {
        if (pairIdx >= 0 && pairIdx < static_cast<int>(m_panel->LstB_Pairs->GetCount())) {
            m_panel->LstB_Pairs->SetSelection(pairIdx);
        }
        else {
            m_panel->LstB_Pairs->SetSelection(wxNOT_FOUND);
        }
    }
    m_isUpdatingUI = false;

    RefreshSelectedPairFields();
    if (m_panel && m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
}

// Draws side-by-side odd/even (or sound) card thumbnails for the selected pair.
void PexesoEditor::OnPreviewPaint(wxPaintEvent& /*evt*/) {
    if (!m_panel || !m_panel->WP_PreviewPanel) return;
    wxAutoBufferedPaintDC dc(m_panel->WP_PreviewPanel);
    wxSize sz = m_panel->WP_PreviewPanel->GetClientSize();

    dc.SetBrush(wxBrush(wxColour(35, 35, 35)));
    dc.SetPen(wxPen(wxColour(70, 70, 70)));
    dc.DrawRectangle(0, 0, sz.GetWidth(), sz.GetHeight());

    const PexesoVariant* var = GetActiveVariant();
    if (!m_canvas || !var || m_selectedPair < 0) return;

    int oddFr = (m_selectedPair < static_cast<int>(var->gfxOdd.size())) ? var->gfxOdd[m_selectedPair] : -1;
    int evenFr = (m_selectedPair < static_cast<int>(var->gfxEven.size())) ? var->gfxEven[m_selectedPair] : -1;
    if (var->pexsound == 1 && var->gfxSound >= 0) evenFr = var->gfxSound;

    const auto& bmps = m_canvas->GetPexesoCardBmps();
    int halfW = sz.GetWidth() / 2;

    auto drawHalf = [&](int frameIdx, int xOff, const wxString& label) {
        dc.SetTextForeground(wxColour(200, 200, 200));
        dc.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
        dc.DrawText(label, xOff + 6, 4);

        if (frameIdx >= 0 && frameIdx < static_cast<int>(bmps.size()) && bmps[frameIdx].IsOk()) {
            const wxBitmap& bmp = bmps[frameIdx];
            int availW = std::max(1, halfW - 12);
            int availH = std::max(1, sz.GetHeight() - 24);
            float scale = std::min(static_cast<float>(availW) / bmp.GetWidth(), static_cast<float>(availH) / bmp.GetHeight());
            if (scale > 1.0f) scale = 1.0f;
            int dw = std::max(1, static_cast<int>(bmp.GetWidth() * scale));
            int dh = std::max(1, static_cast<int>(bmp.GetHeight() * scale));
            wxImage img = bmp.ConvertToImage();
            if (scale < 1.0f) img = img.Scale(dw, dh, wxIMAGE_QUALITY_HIGH);
            dc.DrawBitmap(wxBitmap(img), xOff + (halfW - dw) / 2, 18 + (availH - dh) / 2, true);
        }
        else {
            dc.SetTextForeground(wxColour(130, 130, 130));
            dc.DrawText(L"(N/A)", xOff + halfW / 2 - 14, sz.GetHeight() / 2);
        }
        };

    drawHalf(oddFr, 0, wxString::Format(L"Lichá (Fr %d)", oddFr));
    dc.SetPen(wxPen(wxColour(70, 70, 70)));
    dc.DrawLine(halfW, 4, halfW, sz.GetHeight() - 4);
    drawHalf(evenFr, halfW, var->pexsound == 1 ? wxString::Format(L"Zvuk (Fr %d)", evenFr) : wxString::Format(L"Sudá (Fr %d)", evenFr));
}

void PexesoEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxString selName = m_panel->ChC_LevelSelect->GetStringSelection();
        if (!selName.IsEmpty()) {
            m_canvas->SetPexesoSelectedVariant(selName.ToStdString());
            m_selectedPair = 0;
            m_canvas->SetPexesoSelectedPair(0);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        PexesoSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetPexesoConfigMutable();

        int idx = static_cast<int>(cfg.variants.size()) + 1;
        std::string newName = "pexeso_custom" + std::to_string(idx);
        while (cfg.variants.count(newName)) newName = "pexeso_custom" + std::to_string(++idx);

        PexesoVariant nv;
        if (const PexesoVariant* cur = GetActiveVariant()) nv = *cur;
        nv.name = newName;
        cfg.variants[newName] = nv;
        cfg.variantOrder.push_back(newName);
        m_canvas->SetPexesoSelectedVariant(newName);
        m_selectedPair = 0;
        m_canvas->SetPexesoSelectedPair(0);

        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Přidání varianty Pexesa: " + newName, before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        const PexesoVariant* cur = GetActiveVariant();
        if (!cur) return;

        PexesoSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetPexesoConfigMutable();

        int idx = 1;
        std::string newName = cur->name + "_copy";
        while (cfg.variants.count(newName)) newName = cur->name + "_copy" + std::to_string(++idx);

        PexesoVariant copy = *cur;
        copy.name = newName;
        cfg.variants[newName] = copy;
        cfg.variantOrder.push_back(newName);
        m_canvas->SetPexesoSelectedVariant(newName);
        m_selectedPair = 0;
        m_canvas->SetPexesoSelectedPair(0);

        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování varianty Pexesa: " + newName, before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPexesoConfigMutable();
        if (cfg.variants.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední variantu Pexesa!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        std::string curKey = m_canvas->GetPexesoSelectedVariant();
        if (!cfg.variants.count(curKey)) return;

        PexesoSnapshot before = CaptureSnapshot();
        cfg.variants.erase(curKey);
        cfg.variantOrder.erase(std::remove(cfg.variantOrder.begin(), cfg.variantOrder.end(), curKey), cfg.variantOrder.end());

        std::string nextKey = !cfg.variantOrder.empty() ? cfg.variantOrder[0] : cfg.variants.begin()->first;
        m_canvas->SetPexesoSelectedVariant(nextKey);
        m_selectedPair = 0;
        m_canvas->SetPexesoSelectedPair(0);

        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Smazání varianty Pexesa: " + curKey, before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        if (!var) return;
        PexesoSnapshot before = CaptureSnapshot();
        var->medalsAfter.resize(3, 0);
        var->medalsAfter[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
        var->medalsAfter[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
        var->medalsAfter[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí Pexesa", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        PexesoVariant* var = GetActiveVariant();
        if (!var) return;
        PexesoSnapshot before = CaptureSnapshot();
        size_t targetPairs = (var->pexsize == 0) ? 18 : 8;
        int defaultFace = (var->cardBackFrame == 0) ? 1 : 0;
        var->gfxOdd.assign(targetPairs, defaultFace);
        var->gfxEven.assign(targetPairs, defaultFace);
        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Reset párů Pexesa", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->ChC_PexesoType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        if (!var) return;
        int newSize = m_panel->ChC_PexesoType->GetSelection();
        if (newSize == wxNOT_FOUND || newSize == var->pexsize) return;

        // 1. Switch to matching _small / _normal / base variant if present
        const auto& cfg = m_canvas->GetPexesoConfig();
        std::string base = var->name;
        if (base.size() > 7 && base.substr(base.size() - 7) == "_normal") base = base.substr(0, base.size() - 7);
        else if (base.size() > 6 && base.substr(base.size() - 6) == "_small") base = base.substr(0, base.size() - 6);

        std::string targetVar;
        if (newSize == 1) {
            if (cfg.variants.count(base + "_small")) targetVar = base + "_small";
        }
        else {
            if (cfg.variants.count(base + "_normal")) targetVar = base + "_normal";
            else if (cfg.variants.count(base)) targetVar = base;
        }

        if (!targetVar.empty() && targetVar != var->name) {
            m_canvas->SetPexesoSelectedVariant(targetVar);
            m_selectedPair = 0;
            m_canvas->SetPexesoSelectedPair(0);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            return;
        }

        // 2. Otherwise resize the current custom variant directly
        PexesoSnapshot before = CaptureSnapshot();
        var->pexsize = newSize;
        var->hasPexSize = true;
        size_t targetPairs = (newSize == 0) ? 18 : 8;
        int defaultFace = (var->cardBackFrame == 0) ? 1 : 0;

        while (var->gfxOdd.size() < targetPairs) var->gfxOdd.push_back(defaultFace);
        while (var->gfxEven.size() < targetPairs) var->gfxEven.push_back(defaultFace);
        if (var->gfxOdd.size() > targetPairs) var->gfxOdd.resize(targetPairs);
        if (var->gfxEven.size() > targetPairs) var->gfxEven.resize(targetPairs);

        if (m_selectedPair >= static_cast<int>(targetPairs)) m_selectedPair = static_cast<int>(targetPairs) - 1;
        m_canvas->SetPexesoSelectedPair(m_selectedPair);

        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Změna velikosti mřížky Pexesa", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->LstB_Pairs->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_Pairs->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedPair = sel;
            m_canvas->SetPexesoSelectedPair(sel);
            RefreshSelectedPairFields();
            if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        }
        });

    m_panel->SpnCtrl_OddPex->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        if (!var || m_selectedPair < 0) return;
        int val = m_panel->SpnCtrl_OddPex->GetValue();
        if (m_selectedPair < static_cast<int>(var->gfxOdd.size()) && var->gfxOdd[m_selectedPair] == val) return;

        PexesoSnapshot before = CaptureSnapshot();
        if (static_cast<size_t>(m_selectedPair) >= var->gfxOdd.size()) var->gfxOdd.resize(m_selectedPair + 1, 0);
        var->gfxOdd[m_selectedPair] = val;
        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Změna liché karty Pexesa", before, after);

        RefreshPairsList();
        if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_EvenPex->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        if (!var || m_selectedPair < 0) return;
        int val = m_panel->SpnCtrl_EvenPex->GetValue();
        if (m_selectedPair < static_cast<int>(var->gfxEven.size()) && var->gfxEven[m_selectedPair] == val) return;

        PexesoSnapshot before = CaptureSnapshot();
        if (static_cast<size_t>(m_selectedPair) >= var->gfxEven.size()) var->gfxEven.resize(m_selectedPair + 1, 0);
        var->gfxEven[m_selectedPair] = val;
        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Změna sudé karty Pexesa", before, after);

        RefreshPairsList();
        if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->ChB_SoundPex->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        if (!var) return;
        int newVal = m_panel->ChB_SoundPex->IsChecked() ? 1 : 0;
        if (var->pexsound == newVal) return;

        PexesoSnapshot before = CaptureSnapshot();
        var->pexsound = newVal;
        if (newVal == 1 && var->soundPath.empty()) var->soundPath = "sounds\\pex_snd1\\%u.wav";
        if (newVal == 1 && var->gfxSound < 0) var->gfxSound = 19;
        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Přepnutí Zvukového pexesa", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    auto onSoundPathCommit = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        if (!var) return;
        std::string newPath = m_panel->TxtCtrl_SoundsPath->GetValue().ToStdString();
        if (var->soundPath == newPath) return;

        PexesoSnapshot before = CaptureSnapshot();
        var->soundPath = newPath;
        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Změna cesty ke zvukům Pexesa", before, after);
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_SoundsPath->Bind(wxEVT_TEXT_ENTER, [onSoundPathCommit](wxCommandEvent&) { onSoundPathCommit(); });
    m_panel->TxtCtrl_SoundsPath->Bind(wxEVT_KILL_FOCUS, [onSoundPathCommit](wxFocusEvent& e) { onSoundPathCommit(); e.Skip(); });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        PexesoVariant* var = GetActiveVariant();
        wxPGProperty* prop = e.GetProperty();
        if (!var || !prop) return;

        std::string key = prop->GetName().ToStdString();
        PexesoSnapshot before = CaptureSnapshot();
        bool needReloadGfx = false;

        if (key == "back") { var->backGfx = prop->GetValueAsString().ToStdString(); needReloadGfx = true; }
        else if (key == "back_frame") { var->backFrame = prop->GetValue().GetInteger(); needReloadGfx = true; }
        else if (key == "gfx") { var->cardGfx = prop->GetValueAsString().ToStdString(); needReloadGfx = true; }
        else if (key == "gfx_back") { var->cardBackFrame = prop->GetValue().GetInteger(); }
        else if (key == "gfx_sound") { var->gfxSound = prop->GetValue().GetInteger(); }
        else if (key == "soundpath") {
            var->soundPath = prop->GetValueAsString().ToStdString();
            m_isUpdatingUI = true;
            m_panel->TxtCtrl_SoundsPath->SetValue(var->soundPath);
            m_isUpdatingUI = false;
        }
        else {
            var->extraParams[key] = prop->GetValueAsString().ToStdString();
        }

        if (needReloadGfx) m_canvas->SetPexesoSelectedVariant(var->name);

        PexesoSnapshot after = CaptureSnapshot();
        PushHistory("Změna vlastnosti Pexesa: " + key, before, after);
        if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });
}

void PexesoEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPexesoConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", fname));

    if (const PexesoVariant* var = GetActiveVariant()) {
        int b = var->medalsAfter.size() > 0 ? var->medalsAfter[0] : 0;
        int s = var->medalsAfter.size() > 1 ? var->medalsAfter[1] : 0;
        int g = var->medalsAfter.size() > 2 ? var->medalsAfter[2] : 0;
        m_panel->SpnCtrl_BronzeMedal->SetValue(b);
        m_panel->SpnCtrl_SilverMedal->SetValue(s);
        m_panel->SpnCtrl_GoldMedal->SetValue(g);

        m_panel->ChC_PexesoType->SetSelection(var->pexsize == 1 ? 1 : 0);
        m_panel->ChB_SoundPex->SetValue(var->pexsound != 0);
        m_panel->TxtCtrl_SoundsPath->SetValue(var->soundPath);
        m_panel->TxtCtrl_SoundsPath->SetEditable(var->pexsound != 0);
    }

    m_isUpdatingUI = false;
    RefreshVariantDropdown();
    RefreshPairsList();
    RefreshSelectedPairFields();
    RefreshPropertiesGrid();
    if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
}

void PexesoEditor::RefreshVariantDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetPexesoConfig();
    std::string active = m_canvas->GetPexesoSelectedVariant();
    int selIdx = 0, i = 0;

    for (const auto& [name, var] : cfg.variants) {
        m_panel->ChC_LevelSelect->Append(name);
        if (name == active) selIdx = i;
        ++i;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void PexesoEditor::RefreshPairsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int topItem = m_panel->LstB_Pairs->GetTopItem();
    m_panel->LstB_Pairs->Freeze();
    m_panel->LstB_Pairs->Clear();

    if (const PexesoVariant* var = GetActiveVariant()) {
        size_t count = std::max(var->gfxOdd.size(), var->gfxEven.size());
        wxArrayString items;
        items.Alloc(count);
        for (size_t i = 0; i < count; ++i) {
            int o = (i < var->gfxOdd.size()) ? var->gfxOdd[i] : 0;
            int e = (i < var->gfxEven.size()) ? var->gfxEven[i] : 0;
            items.Add(wxString::Format(L"Pár #%zu — Lichá: %d | Sudá: %d", i + 1, o, e));
        }
        if (!items.IsEmpty()) m_panel->LstB_Pairs->Append(items);
        if (m_selectedPair >= 0 && m_selectedPair < static_cast<int>(count)) m_panel->LstB_Pairs->SetSelection(m_selectedPair);
        if (topItem >= 0 && topItem < static_cast<int>(count)) m_panel->LstB_Pairs->SetFirstItem(topItem);
    }

    m_panel->LstB_Pairs->Thaw();
    m_isUpdatingUI = false;
}

void PexesoEditor::RefreshSelectedPairFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const PexesoVariant* var = GetActiveVariant();
    bool hasSel = (var && m_selectedPair >= 0);
    m_panel->SpnCtrl_OddPex->Enable(hasSel);
    m_panel->SpnCtrl_EvenPex->Enable(hasSel);

    if (hasSel) {
        int o = (m_selectedPair < static_cast<int>(var->gfxOdd.size())) ? var->gfxOdd[m_selectedPair] : 0;
        int e = (m_selectedPair < static_cast<int>(var->gfxEven.size())) ? var->gfxEven[m_selectedPair] : 0;
        m_panel->SpnCtrl_OddPex->SetValue(o);
        m_panel->SpnCtrl_EvenPex->SetValue(e);
    }

    m_isUpdatingUI = false;
}

void PexesoEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    if (const PexesoVariant* var = GetActiveVariant()) {
        wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Soubory a parametry varianty", "pex_cat_var"));
        pg->AppendIn(cat, new wxStringProperty("back", "back", var->backGfx));
        pg->AppendIn(cat, new wxIntProperty("back_frame", "back_frame", var->backFrame));
        pg->AppendIn(cat, new wxStringProperty("gfx", "gfx", var->cardGfx));
        pg->AppendIn(cat, new wxIntProperty("gfx_back", "gfx_back", var->cardBackFrame));
        if (var->pexsound != 0 || var->gfxSound >= 0) {
            pg->AppendIn(cat, new wxIntProperty("gfx_sound", "gfx_sound", var->gfxSound));
            pg->AppendIn(cat, new wxStringProperty("soundpath", "soundpath", var->soundPath));
        }
        for (const auto& [k, v] : var->extraParams) {
            pg->AppendIn(cat, new wxStringProperty(k, k, v));
        }
    }
    m_isUpdatingUI = false;
}

bool PexesoEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    const auto& cfg = m_canvas->GetPexesoConfig();

    std::string fname = cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string();
    std::string relPath = "Exported-" + m_projectManager->GetCurrentProject().primaryGameRes + "/" + fname;
    std::filesystem::path origPath = m_projectManager->ResolveGameFile(fname);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (PexesoEncoder::SaveMasterIni(cfg, origPath, editedPath)) {
        std::ifstream in(editedPath, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool PexesoEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Pexeso byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Pexeso byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void PexesoEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Pexeso a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetPexesoConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_selectedPair = 0;
    m_canvas->SetPexesoSelectedPair(0);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}