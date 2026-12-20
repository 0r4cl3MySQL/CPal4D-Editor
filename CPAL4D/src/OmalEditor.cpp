#include "OmalEditor.h"
#include "OmalEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full OmalEditor state snapshots.
class OmalEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    OmalEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

wxString OmalEditor::GetColorName(int id) {
    static const wchar_t* names[14] = {
        L"Bílá", L"Žlutá", L"Růžová", L"Oranžová", L"Tmavě Oranžová",
        L"Světle Červená", L"Červená", L"Fialová", L"Tmavě Modrá", L"Modrá",
        L"Světle Modrá", L"Zelená", L"Hnědá", L"Šedá"
    };
    if (id < 0 || id > 13) return L"Neznámá";
    return names[id];
}

wxColour OmalEditor::GetOmalColor(int id) {
    static const wxColour palette[14] = {
        wxColour(255, 255, 255), // 0: White
        wxColour(255, 255, 0),   // 1: Yellow
        wxColour(255, 180, 197), // 2: Pink
        wxColour(255, 189, 8),   // 3: Yellow-orange
        wxColour(246, 106, 24),  // 4: Orange
        wxColour(255, 98, 98),   // 5: Light red
        wxColour(238, 0, 0),     // 6: Red
        wxColour(246, 49, 213),  // 7: Purple
        wxColour(0, 74, 197),    // 8: Dark blue
        wxColour(0, 189, 255),   // 9: Light blue
        wxColour(164, 255, 255), // 10: Turquoise
        wxColour(106, 205, 65),  // 11: Green
        wxColour(197, 156, 82),  // 12: Brown
        wxColour(139, 139, 139)  // 13: Gray
    };
    if (id < 0 || id > 13) return wxColour(0, 0, 0);
    return palette[id];
}

OmalEditor::OmalEditor(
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
        m_panel = new P_MiniGameOmalPanel(m_toolsContainer);
        if (m_panel->ChC_ColorPallet) {
            if (m_panel->ChC_ColorPallet->GetCount() > 14) {
                m_panel->ChC_ColorPallet->Delete(14);
            }
            if (wxSizer* parentSizer = m_panel->ChC_ColorPallet->GetContainingSizer()) {
                m_colorPreview = new wxPanel(
                    m_panel->ChC_ColorPallet->GetParent(),
                    wxID_ANY,
                    wxDefaultPosition,
                    wxSize(24, 24),
                    wxBORDER_SIMPLE
                );
                parentSizer->Add(m_colorPreview, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);
                UpdateColorPreview();
            }
        }
        m_panel->Hide();
        BindPanelEvents();
    }
}

OmalEditor::~OmalEditor() {}

void OmalEditor::UpdateColorPreview() {
    if (!m_colorPreview) return;
    m_colorPreview->SetBackgroundColour(GetOmalColor(m_activeColorId));
    m_colorPreview->Refresh();
}

OmalEditor::OmalSnapshot OmalEditor::CaptureSnapshot() const {
    OmalSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetOmalConfig();
        snap.selectedLevel = m_canvas->GetOmalSelectedLevel();
        snap.selectedSegment = m_canvas->GetOmalSelectedSegment();
    }
    return snap;
}

void OmalEditor::ApplySnapshot(const OmalSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetOmalConfigMutable() = snap.cfg;
    m_canvas->SetOmalSelectedLevel(snap.selectedLevel);
    m_canvas->SetOmalSelectedSegment(snap.selectedSegment);
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void OmalEditor::PushHistory(const std::string& desc, const OmalSnapshot& before, const OmalSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<OmalEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void OmalEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void OmalEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void OmalEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetOmalConfig().isOmal) return;

    m_isActive = true;
    m_canvas->SetOmalEditMode(true);
    SetToolMode(0);

    m_canvas->cb_OnOmalCanvasAction = [this](float wx, float wy, bool isRight, bool isDrag) {
        OnCanvasAction(wx, wy, isRight, isDrag);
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
        m_statusBar->SetStatusText(L"Režim úprav minihry Omalovánky AKTIVOVÁN (V: Výběr | B: Barva | I: Kapátko).");
    }
}

void OmalEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnOmalCanvasAction = nullptr;
        m_canvas->SetOmalSelectedSegment(-1);
        m_canvas->SetOmalEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void OmalEditor::SetToolMode(int mode) {
    if (m_canvas) m_canvas->SetOmalToolMode(mode);
    if (m_panel && m_panel->ChC_ColorPallet) {
        m_panel->ChC_ColorPallet->Enable(mode == 1);
    }
}

// Resets all segments of the current coloring picture to white (color ID 0).
void OmalEditor::FillAllWhite() {
    if (!m_canvas) return;
    auto& cfg = m_canvas->GetOmalConfigMutable();
    int curLvl = m_canvas->GetOmalSelectedLevel();
    if (curLvl < 0 || curLvl >= static_cast<int>(cfg.levels.size())) return;

    OmalSnapshot before = CaptureSnapshot();
    auto& lvl = cfg.levels[curLvl];
    size_t segCount = std::max(lvl.colors.size(), m_canvas->GetOmalSegmentCount());
    lvl.colors.assign(segCount, 0);
    for (int i = 1; i < static_cast<int>(segCount); ++i) {
        m_canvas->RecolorOmalSegment(i, 0);
    }
    OmalSnapshot after = CaptureSnapshot();
    PushHistory("Vyčištění barev Omalovánek (Bílá)", before, after);
    RefreshSegmentsList();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void OmalEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas) return;
    if (isRightClick) {
        m_canvas->SetOmalSelectedSegment(-1);
        RefreshSegmentsList();
        return;
    }

    int segIdx = m_canvas->HitTestOmalSegment(worldX, worldY);
    if (segIdx < 1) return;

    auto& cfg = m_canvas->GetOmalConfigMutable();
    int curLvl = m_canvas->GetOmalSelectedLevel();
    if (curLvl < 0 || curLvl >= static_cast<int>(cfg.levels.size())) return;
    auto& lvl = cfg.levels[curLvl];

    int tool = m_canvas->GetOmalToolMode();

    // 0 = Select (highlights segment and syncs color picker without recoloring)
    if (tool == 0) {
        if (isDrag) return;
        m_canvas->SetOmalSelectedSegment(segIdx);
        int segCol = (segIdx < static_cast<int>(lvl.colors.size())) ? std::clamp(lvl.colors[segIdx], 0, 13) : 0;
        m_activeColorId = segCol;
        m_isUpdatingUI = true;
        if (m_panel && m_panel->ChC_ColorPallet) m_panel->ChC_ColorPallet->SetSelection(segCol);
        m_isUpdatingUI = false;
        UpdateColorPreview();
        RefreshSegmentsList();
        if (m_statusBar) {
            m_statusBar->SetStatusText(wxString::Format(L"Vybrán segment #%d — Barva %d (%s)", segIdx, segCol, GetColorName(segCol)));
        }
        return;
    }

    // 2 = Eyedropper (samples color into active palette slot)
    if (tool == 2) {
        int picked = (segIdx < static_cast<int>(lvl.colors.size())) ? std::clamp(lvl.colors[segIdx], 0, 13) : 0;
        m_activeColorId = picked;
        m_canvas->SetOmalSelectedSegment(segIdx);
        m_isUpdatingUI = true;
        if (m_panel && m_panel->ChC_ColorPallet) m_panel->ChC_ColorPallet->SetSelection(picked);
        m_isUpdatingUI = false;
        UpdateColorPreview();
        RefreshSegmentsList();
        if (m_statusBar) {
            m_statusBar->SetStatusText(wxString::Format(L"Kapátko: vybrána barva %d (%s) ze segmentu #%d", picked, GetColorName(picked), segIdx));
        }
        return;
    }

    // 1 = Paint (recolors clicked segment with active color)
    int curCol = (segIdx < static_cast<int>(lvl.colors.size())) ? lvl.colors[segIdx] : 0;
    if (curCol == m_activeColorId && isDrag) return;

    OmalSnapshot before = CaptureSnapshot();
    if (static_cast<size_t>(segIdx) >= lvl.colors.size()) lvl.colors.resize(segIdx + 1, 0);
    lvl.colors[segIdx] = m_activeColorId;
    m_canvas->RecolorOmalSegment(segIdx, m_activeColorId);
    m_canvas->SetOmalSelectedSegment(segIdx);

    OmalSnapshot after = CaptureSnapshot();
    PushHistory("Přebarvení segmentu #" + std::to_string(segIdx) + " Omalovánky", before, after);
    RefreshSegmentsList();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void OmalEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_canvas->SetOmalSelectedLevel(sel);
            m_canvas->SetOmalSelectedSegment(-1);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetOmalConfigMutable();
        if (cfg.levels.size() >= 3) {
            wxMessageBox(L"Omalovánky podporují maximálně 3 obrázky!", L"Limit dosažen", wxOK | wxICON_WARNING);
            return;
        }
        OmalSnapshot before = CaptureSnapshot();
        int idx = static_cast<int>(cfg.levels.size()) + 1;
        std::string newName = "omal" + std::to_string(idx);
        auto nameExists = [&](const std::string& n) {
            return std::any_of(cfg.levels.begin(), cfg.levels.end(), [&](const OmalLevel& l) { return l.name == n; });
            };
        while (nameExists(newName)) newName = "omal" + std::to_string(++idx);

        OmalLevel nl;
        nl.name = newName;
        if (!cfg.levels.empty()) nl.picgfx = cfg.levels.back().picgfx;
        nl.picframe = 0;
        nl.colors = { 0 };
        cfg.levels.push_back(nl);
        m_canvas->SetOmalSelectedLevel(static_cast<int>(cfg.levels.size()) - 1);
        m_canvas->SetOmalSelectedSegment(-1);

        OmalSnapshot after = CaptureSnapshot();
        PushHistory("Přidání obrázku Omalovánky: " + newName, before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetOmalConfigMutable();
        if (cfg.levels.size() >= 3) {
            wxMessageBox(L"Omalovánky podporují maximálně 3 obrázky!", L"Limit dosažen", wxOK | wxICON_WARNING);
            return;
        }
        int curLvl = m_canvas->GetOmalSelectedLevel();
        if (curLvl < 0 || curLvl >= static_cast<int>(cfg.levels.size())) return;

        OmalSnapshot before = CaptureSnapshot();
        int idx = static_cast<int>(cfg.levels.size()) + 1;
        std::string newName = "omal" + std::to_string(idx);
        auto nameExists = [&](const std::string& n) {
            return std::any_of(cfg.levels.begin(), cfg.levels.end(), [&](const OmalLevel& l) { return l.name == n; });
            };
        while (nameExists(newName)) newName = "omal" + std::to_string(++idx);

        OmalLevel copy = cfg.levels[curLvl];
        copy.name = newName;
        cfg.levels.push_back(copy);
        m_canvas->SetOmalSelectedLevel(static_cast<int>(cfg.levels.size()) - 1);
        m_canvas->SetOmalSelectedSegment(-1);

        OmalSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování obrázku Omalovánky: " + newName, before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetOmalConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední obrázek!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        int curLvl = m_canvas->GetOmalSelectedLevel();
        if (curLvl < 0 || curLvl >= static_cast<int>(cfg.levels.size())) return;

        OmalSnapshot before = CaptureSnapshot();
        cfg.levels.erase(cfg.levels.begin() + curLvl);
        m_canvas->SetOmalSelectedLevel(std::min(curLvl, static_cast<int>(cfg.levels.size()) - 1));
        m_canvas->SetOmalSelectedSegment(-1);

        OmalSnapshot after = CaptureSnapshot();
        PushHistory("Smazání obrázku Omalovánky", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { FillAllWhite(); });
    m_panel->Btn_FillWhite->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { FillAllWhite(); });

    auto onSoundCommit = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetOmalConfigMutable();
        int curLvl = m_canvas->GetOmalSelectedLevel();
        if (curLvl < 0 || curLvl >= static_cast<int>(cfg.levels.size())) return;
        std::string newSnd = m_panel->TxtCtrl_Sounds->GetValue().ToStdString();
        if (cfg.levels[curLvl].sound == newSnd) return;

        OmalSnapshot before = CaptureSnapshot();
        cfg.levels[curLvl].sound = newSnd;
        OmalSnapshot after = CaptureSnapshot();
        PushHistory("Změna zvuku Omalovánky", before, after);
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_Sounds->Bind(wxEVT_TEXT_ENTER, [onSoundCommit](wxCommandEvent&) { onSoundCommit(); });
    m_panel->TxtCtrl_Sounds->Bind(wxEVT_KILL_FOCUS, [onSoundCommit](wxFocusEvent& e) { onSoundCommit(); e.Skip(); });

    m_panel->ChC_ColorPallet->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_ColorPallet->GetSelection();
        if (sel == wxNOT_FOUND) return;
        m_activeColorId = std::clamp(sel, 0, 13);
        UpdateColorPreview();

        int segIdx = m_canvas->GetOmalSelectedSegment();
        auto& cfg = m_canvas->GetOmalConfigMutable();
        int curLvl = m_canvas->GetOmalSelectedLevel();
        if (segIdx >= 1 && curLvl >= 0 && curLvl < static_cast<int>(cfg.levels.size())) {
            auto& lvl = cfg.levels[curLvl];
            int oldCol = (segIdx < static_cast<int>(lvl.colors.size())) ? lvl.colors[segIdx] : 0;
            if (oldCol != m_activeColorId) {
                OmalSnapshot before = CaptureSnapshot();
                if (static_cast<size_t>(segIdx) >= lvl.colors.size()) lvl.colors.resize(segIdx + 1, 0);
                lvl.colors[segIdx] = m_activeColorId;
                m_canvas->RecolorOmalSegment(segIdx, m_activeColorId);
                OmalSnapshot after = CaptureSnapshot();
                PushHistory("Změna barvy segmentu #" + std::to_string(segIdx), before, after);
                RefreshSegmentsList();
                if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
                m_canvas->Refresh(false);
            }
        }
        });

    m_panel->LstB_Segments->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int row = m_panel->LstB_Segments->GetSelection();
        if (row == wxNOT_FOUND) return;
        int segIdx = row + 1;
        m_canvas->SetOmalSelectedSegment(segIdx);

        const auto& cfg = m_canvas->GetOmalConfig();
        int curLvl = m_canvas->GetOmalSelectedLevel();
        if (curLvl >= 0 && curLvl < static_cast<int>(cfg.levels.size())) {
            const auto& cols = cfg.levels[curLvl].colors;
            int cId = (segIdx < static_cast<int>(cols.size())) ? std::clamp(cols[segIdx], 0, 13) : 0;
            m_activeColorId = cId;
            m_isUpdatingUI = true;
            m_panel->ChC_ColorPallet->SetSelection(cId);
            m_isUpdatingUI = false;
            UpdateColorPreview();
        }
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        auto& cfg = m_canvas->GetOmalConfigMutable();
        int curLvl = m_canvas->GetOmalSelectedLevel();
        if (curLvl < 0 || curLvl >= static_cast<int>(cfg.levels.size())) return;

        OmalSnapshot before = CaptureSnapshot();
        if (key == "picgfx") {
            cfg.levels[curLvl].picgfx = prop->GetValueAsString().ToStdString();
            m_canvas->SetOmalSelectedLevel(curLvl);
        }
        else if (key == "picframe") {
            cfg.levels[curLvl].picframe = prop->GetValue().GetInteger();
        }
        else if (key == "sound") {
            cfg.levels[curLvl].sound = prop->GetValueAsString().ToStdString();
            m_isUpdatingUI = true;
            m_panel->TxtCtrl_Sounds->SetValue(cfg.levels[curLvl].sound);
            m_isUpdatingUI = false;
        }
        else {
            cfg.extraParams[key] = prop->GetValueAsString().ToStdString();
        }
        OmalSnapshot after = CaptureSnapshot();
        PushHistory("Změna vlastnosti Omalovánky: " + key, before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });
}

void OmalEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetOmalConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s [%s]", fname, cfg.sectionName));

    int curLvl = m_canvas->GetOmalSelectedLevel();
    if (curLvl >= 0 && curLvl < static_cast<int>(cfg.levels.size())) {
        m_panel->TxtCtrl_Sounds->SetValue(cfg.levels[curLvl].sound);
    }

    m_panel->ChC_ColorPallet->SetSelection(std::clamp(m_activeColorId, 0, 13));
    UpdateColorPreview();

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshSegmentsList();
    RefreshPropertiesGrid();
}

void OmalEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetOmalConfig();
    for (const auto& lvl : cfg.levels) m_panel->ChC_LevelSelect->Append(lvl.name);
    int sel = m_canvas->GetOmalSelectedLevel();
    if (!cfg.levels.empty()) {
        m_panel->ChC_LevelSelect->SetSelection(std::clamp(sel, 0, static_cast<int>(cfg.levels.size()) - 1));
    }

    bool canAdd = (cfg.levels.size() < 3);
    m_panel->Btn_AddLevel->Enable(canAdd);
    m_panel->Btn_DuplicateLevel->Enable(canAdd);
    m_isUpdatingUI = false;
}

void OmalEditor::RefreshSegmentsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->LstB_Segments->Freeze();
    m_panel->LstB_Segments->Clear();

    const auto& cfg = m_canvas->GetOmalConfig();
    int curLvl = m_canvas->GetOmalSelectedLevel();
    int selSeg = m_canvas->GetOmalSelectedSegment();

    if (curLvl >= 0 && curLvl < static_cast<int>(cfg.levels.size())) {
        const auto& lvl = cfg.levels[curLvl];
        size_t total = std::max(lvl.colors.size(), m_canvas->GetOmalSegmentCount());
        wxArrayString items;
        if (total > 1) items.Alloc(total - 1);

        for (size_t i = 1; i < total; ++i) {
            int cId = (i < lvl.colors.size()) ? lvl.colors[i] : 0;
            items.Add(wxString::Format(L"Segment #%zu — %d: %s", i, cId, GetColorName(cId)));
        }
        if (!items.IsEmpty()) m_panel->LstB_Segments->Append(items);
        if (selSeg >= 1 && selSeg < static_cast<int>(total)) m_panel->LstB_Segments->SetSelection(selSeg - 1);
    }

    m_panel->LstB_Segments->Thaw();
    m_isUpdatingUI = false;
}

void OmalEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetOmalConfig();
    int curLvl = m_canvas->GetOmalSelectedLevel();
    if (curLvl >= 0 && curLvl < static_cast<int>(cfg.levels.size())) {
        const auto& lvl = cfg.levels[curLvl];
        wxPGProperty* catLvl = pg->Append(new wxPropertyCategory(L"Vlastnosti obrázku", "omal_cat_lvl"));
        pg->AppendIn(catLvl, new wxStringProperty("picgfx", "picgfx", lvl.picgfx));
        pg->AppendIn(catLvl, new wxIntProperty("picframe", "picframe", lvl.picframe));
        pg->AppendIn(catLvl, new wxStringProperty("sound", "sound", lvl.sound));
    }
    if (!cfg.extraParams.empty()) {
        wxPGProperty* catExt = pg->Append(new wxPropertyCategory(L"Ostatní INI parametry", "omal_cat_ext"));
        for (const auto& [k, v] : cfg.extraParams) pg->AppendIn(catExt, new wxStringProperty(k, k, v));
    }
    m_isUpdatingUI = false;
}

bool OmalEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;

    const auto& cfg = m_canvas->GetOmalConfig();
    std::string relPath = "Exported-cdromek.res/cdromek.ini";
    if (!cfg.masterIniPath.empty()) relPath = "Exported-cdromek.res/" + cfg.masterIniPath.filename().string();

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (OmalEncoder::SaveMasterIni(cfg, origPath, editedPath)) {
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

bool OmalEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Omalovánky byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Omalovánky byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void OmalEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Omalovánky a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetOmalConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_canvas->SetOmalSelectedSegment(-1);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}