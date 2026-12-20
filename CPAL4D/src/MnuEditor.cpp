#include "MnuEditor.h"
#include "GfxDecoder.h"
#include "MnuEncoder.h"
#include "GlobalHistory.h"
#include <algorithm>
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>

// Generic lambda-backed undo/redo command for MNU hitbox edits, moves, and logic reassignments.
class MnuEditCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    MnuEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "MNU Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Initializes the MNU sidebar tools panel, populates the game-logic binding dropdown, and wires canvas callbacks.
MnuEditor::MnuEditor(MnuCanvas* canvas, wxListCtrl* browser, ProjectManager* projectManager, wxStatusBar* statusBar, wxScrolledWindow* toolsPanel)
    : m_canvas(canvas), m_contentBrowser(browser), m_projectManager(projectManager), m_statusBar(statusBar), m_toolsPanel(toolsPanel)
{
    if (m_toolsPanel) {
        m_toolsUI = new P_MnuToolsPanel(m_toolsPanel);
        m_toolsUI->Hide();

        // Populate known Options-menu logic bindings (0x268..0x308) plus Custom
        wxArrayString bindChoices;
        bindChoices.Add(L"Vlastní hitbox / Žádná (Custom)");
        bindChoices.Add(L"Hudba [-]"); bindChoices.Add(L"Hudba [+]"); bindChoices.Add(L"Hudba (Posuvník)");
        bindChoices.Add(L"Zvuk [-]");  bindChoices.Add(L"Zvuk [+]");  bindChoices.Add(L"Zvuk (Posuvník)");
        bindChoices.Add(L"Dabing [-]"); bindChoices.Add(L"Dabing [+]"); bindChoices.Add(L"Dabing (Posuvník)");
        bindChoices.Add(L"Potvrdit (Y)"); bindChoices.Add(L"Zavřít (X)");
        m_toolsUI->ChC_GameLogicBind->Append(bindChoices);
        m_toolsUI->ChC_GameLogicBind->SetSelection(0);

        m_toolsUI->RdBtn_SelectHitbox->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) {
            m_canvas->SetToolMode(0);
            UpdateToolsUI();
            m_canvas->SetFocus();
            });

        m_toolsUI->RdBtn_CreateNewHitbox->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) {
            m_canvas->SetToolMode(1);
            UpdateToolsUI();
            m_canvas->SetFocus();
            });

        m_toolsUI->ChcB_ShowGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            m_canvas->SetGridShown(e.IsChecked());
            if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsGridShown() ? L"Mřížka zobrazena." : L"Mřížka skryta.");
            m_canvas->SetFocus();
            });

        m_toolsUI->ChcB_SnapGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            m_canvas->SetSnapEnabled(e.IsChecked());
            if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsSnapEnabled() ? L"Přichytávání ZAPNUTO." : L"Přichytávání VYPNUTO.");
            m_canvas->SetFocus();
            });

        m_toolsUI->Sld_GridSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            m_canvas->SetGridSize(e.GetInt());
            m_canvas->SetFocus();
            });

        m_toolsUI->Btn_RemoveSelectedHitbox->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            MnuScene oldScene = m_canvas->GetScene();
            m_canvas->DeleteSelectedButton();
            if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(oldScene, m_canvas->GetScene(), "Smazání hitboxu z panelu");

            if (m_pg) { m_pg->Freeze(); BuildPropertyGrid(m_pg); m_pg->Thaw(); }
            UpdateToolsUI();
            m_canvas->SetFocus();
            });

        m_toolsUI->ChC_GameLogicBind->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            int selId = m_canvas->GetSelectedButtonId();
            if (selId == -1) return;

            int arrIDs[] = { 9000, 0x268, 0x278, 0x288, 0x298, 0x2A8, 0x2B8, 0x2C8, 0x2D8, 0x2E8, 0x2F8, 0x308 };
            int targetId = arrIDs[e.GetSelection()];

            MnuScene oldScene = m_canvas->GetScene();
            MnuScene newScene = oldScene;
            for (auto& btn : newScene.buttons) {
                if (btn.id == selId) {
                    if (targetId == 9000) {
                        for (auto& b : newScene.buttons) if (b.id >= targetId) targetId = b.id + 1;
                        btn.group = 3;
                    }
                    else {
                        btn.group = 1;
                        btn.name = e.GetString().ToStdString();
                    }
                    btn.id = targetId;
                    break;
                }
            }

            if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(oldScene, newScene, "Změna herní logiky");
            m_canvas->SetSceneDirect(newScene);

            if (m_pg) { m_pg->Freeze(); BuildPropertyGrid(m_pg); m_pg->Thaw(); }
            UpdateToolsUI();
            m_canvas->SetFocus();
            });
    }

    // Wire canvas shortcut, history, and selection-change callbacks
    if (m_canvas) {
        m_canvas->cb_AddString = [this]() { OnAction(EditorAction::AddString); };
        m_canvas->cb_Save = [this]() { OnAction(EditorAction::SaveMemory); };

        m_canvas->cb_PushHistory = [this](const MnuScene& oldScene, const MnuScene& newScene, const std::string& actionDesc) {
            auto execute = [this, newScene]() {
                m_canvas->SetSceneDirect(newScene);
                if (m_pg) { m_pg->Freeze(); BuildPropertyGrid(m_pg); m_pg->Thaw(); }
                };
            auto undo = [this, oldScene]() {
                m_canvas->SetSceneDirect(oldScene);
                if (m_pg) { m_pg->Freeze(); BuildPropertyGrid(m_pg); m_pg->Thaw(); }
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<MnuEditCommand>(actionDesc, undo, execute));
            };

        m_canvas->cb_SelectionChanged = [this]() {
            if (m_pg) {
                m_pg->Freeze();
                BuildPropertyGrid(m_pg);
                m_pg->Thaw();
            }
            if (m_toolsPanel) {
                m_toolsPanel->CallAfter([this]() { UpdateToolsUI(); });
            }
            };
    }
}

// Mounts the MNU tools panel inside the shared sidebar container, hiding any other editor's panel.
void MnuEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsUI) return;

    for (wxWindowList::compatibility_iterator node = m_toolsPanel->GetChildren().GetFirst(); node; node = node->GetNext()) {
        wxWindow* child = node->GetData();
        if (child != m_toolsUI) child->Hide();
    }

    wxSizer* sizer = m_toolsPanel->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsPanel->SetSizer(sizer);
    }

    sizer->Clear(false);
    sizer->Add(m_toolsUI, 1, wxEXPAND | wxALL, 0);

    m_toolsUI->Show();
    UpdateToolsUI();

    m_toolsPanel->Layout();
    sizer->FitInside(m_toolsPanel);
}

void MnuEditor::HideTools() {
    if (m_toolsUI) {
        m_toolsUI->Hide();
    }
}

// Synchronizes tool radio buttons, grid controls, delete button, and game-logic dropdown with canvas state.
void MnuEditor::UpdateToolsUI() {
    if (!m_toolsUI || !m_canvas) return;

    m_toolsUI->Enable(m_editMode);

    if (m_canvas->GetToolMode() == 0) m_toolsUI->RdBtn_SelectHitbox->SetValue(true);
    else m_toolsUI->RdBtn_CreateNewHitbox->SetValue(true);

    m_toolsUI->ChcB_ShowGrid->SetValue(m_canvas->IsGridShown());
    m_toolsUI->ChcB_SnapGrid->SetValue(m_canvas->IsSnapEnabled());
    m_toolsUI->Sld_GridSize->SetValue(std::max(4, m_canvas->GetGridSize()));

    int selId = m_canvas->GetSelectedButtonId();
    m_toolsUI->Btn_RemoveSelectedHitbox->Enable(m_canvas->GetToolMode() == 0 && selId != -1);

    if (selId == -1) {
        m_toolsUI->ChC_GameLogicBind->Enable(false);
        m_toolsUI->ChC_GameLogicBind->SetSelection(0);
    }
    else {
        m_toolsUI->ChC_GameLogicBind->Enable(true);
        int idx = 0;
        if (selId == 0x268) idx = 1; else if (selId == 0x278) idx = 2; else if (selId == 0x288) idx = 3;
        else if (selId == 0x298) idx = 4; else if (selId == 0x2A8) idx = 5; else if (selId == 0x2B8) idx = 6;
        else if (selId == 0x2C8) idx = 7; else if (selId == 0x2D8) idx = 8; else if (selId == 0x2E8) idx = 9;
        else if (selId == 0x2F8) idx = 10; else if (selId == 0x308) idx = 11;
        m_toolsUI->ChC_GameLogicBind->SetSelection(idx);
    }
}

void MnuEditor::ToggleGrid() {
    if (!m_canvas) return;
    if (!m_editMode) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro zobrazení mřížky.");
        return;
    }

    m_canvas->SetGridShown(!m_canvas->IsGridShown());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsGridShown() ? L"Mřížka zobrazena." : L"Mřížka skryta.");
    UpdateToolsUI();
}

void MnuEditor::ToggleSnap() {
    if (!m_canvas) return;
    if (!m_editMode) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro přichytávání k mřížce.");
        return;
    }

    m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsSnapEnabled() ? L"Přichytávání k mřížce ZAPNUTO." : L"Přichytávání k mřížce VYPNUTO.");
    UpdateToolsUI();
}

void MnuEditor::ToggleFreeTransform() {
    if (!m_canvas) return;
    if (!m_editMode) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro volnou transformaci.");
        return;
    }

    m_canvas->SetFreeTransform(!m_canvas->IsFreeTransform());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsFreeTransform() ? L"Režim Free Transform (CTRL+T) AKTIVOVÁN." : L"Režim Free Transform VYPNUT.");
    UpdateToolsUI();
}

std::filesystem::path MnuEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
    if (m_projectManager) {
        auto resolved = m_projectManager->ResolveGameFile(internalPath);
        if (!resolved.empty() && std::filesystem::exists(resolved)) return resolved;
    }
    std::string normalized = internalPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    std::filesystem::path tryDirect = editRoot / normalized;
    return std::filesystem::exists(tryDirect) ? tryDirect : std::filesystem::path();
}

// Decodes the .mnu file (preferring Edited/), overlays DB modifications, loads its .gfx backdrop, and mounts tools.
void MnuEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;
    m_editRoot = editRoot;

    std::filesystem::path mnuLoadPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(mnuLoadPath)) {
        mnuLoadPath = editRoot / relativePath;
    }
    m_fileName = mnuLoadPath.filename().string();

    if (m_statusBar) m_statusBar->SetStatusText("Načítání MNU (UI Menu) souboru...");
    m_scene = MnuDecoder::Decode(mnuLoadPath.string());

    // Overlay saved DB modifications onto decoded buttons
    if (m_projectManager) {
        auto dbMods = m_projectManager->GetAllMnuModifications(relativePath);
        for (const auto& mod : dbMods) {
            bool found = false;
            for (auto& btn : m_scene.buttons) {
                if (btn.id == mod.id) {
                    btn.name = mod.name;
                    btn.rectX1 = mod.x1; btn.rectY1 = mod.y1;
                    btn.rectX2 = mod.x2; btn.rectY2 = mod.y2;
                    btn.isVisible = mod.isVisible;
                    found = true;
                    break;
                }
            }
            if (!found) {
                MnuButton newBtn;
                newBtn.id = mod.id;
                newBtn.name = mod.name;
                newBtn.rectX1 = mod.x1; newBtn.rectY1 = mod.y1;
                newBtn.rectX2 = mod.x2; newBtn.rectY2 = mod.y2;
                newBtn.isVisible = mod.isVisible;
                newBtn.group = 3;
                m_scene.buttons.push_back(newBtn);
            }
        }
    }

    m_canvas->LoadMnuScene(m_scene, m_fileName);

    m_frames.clear();
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();

    // Decode linked menu .gfx sheet and populate the content browser thumbnails
    if (!m_scene.gfxFilename.empty()) {
        std::filesystem::path realGfxPath = ResolveInternalPath(editRoot, m_scene.gfxFilename);
        if (std::filesystem::exists(realGfxPath)) {
            m_frames = GfxDecoder::DecodeInRAM(realGfxPath.string());
            if (!m_frames.empty()) {
                m_canvas->SetBackgroundImage(m_frames[0]);

                if (m_contentBrowser) {
                    wxImageList* browserImages = new wxImageList(128, 128, true);
                    for (size_t i = 0; i < m_frames.size(); ++i) {
                        wxImage thumb = m_frames[i].Scale(128, 128, wxIMAGE_QUALITY_HIGH);
                        browserImages->Add(wxBitmap(thumb));
                    }
                    m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);

                    std::string shortName = std::filesystem::path(m_scene.gfxFilename).filename().string();
                    for (size_t i = 0; i < m_frames.size(); ++i) {
                        wxListItem item;
                        item.SetId((long)i);
                        item.SetImage((int)i);
                        item.SetText(wxString::Format("%s [%d]", shortName.c_str(), (int)i));
                        m_contentBrowser->InsertItem(item);
                    }
                }
            }
        }
    }

    ShowTools();
}

void MnuEditor::Clear() {
    m_editMode = false;
    if (m_canvas) {
        m_canvas->SetEditMode(false);
        m_canvas->ClearCanvas();
    }
    m_scene = MnuScene();
    m_frames.clear();
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();
    m_pg = nullptr;
}

// Populates the PropertyGrid with file metadata and categorized hitbox coordinate/visibility entries.
void MnuEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti MNU", "Cat_MNU_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "mnu_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);

    int totalSlots = m_canvas ? static_cast<int>(m_canvas->GetScene().buttons.size()) : 0;
    pg->AppendIn(catBase, new wxIntProperty("Počet slotů v souboru", "mnu_count", totalSlots))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catGrp1 = pg->Append(new wxPropertyCategory("Známé Prvky (Options)", "Cat_MNU_Grp1"));
    wxPGProperty* catCustom = pg->Append(new wxPropertyCategory("Vlastní Prvky", "Cat_MNU_Custom"));
    wxPGProperty* catRaw = pg->Append(new wxPropertyCategory("Neznámé Prvky (Raw Scan)", "Cat_MNU_Raw"));

    int btnIdx = 0;
    for (const auto& btn : m_canvas->GetScene().buttons) {
        if (!btn.isActive) {
            btnIdx++;
            continue;
        }

        wxPGProperty* parentCat = catRaw;
        if (btn.group == 1) parentCat = catGrp1;
        if (btn.group == 3) parentCat = catCustom;

        wxPGProperty* catBtn = pg->AppendIn(parentCat, new wxPropertyCategory(btn.name, wxString::Format("mnu_btnidx_%d_cat", btnIdx)));

        pg->AppendIn(catBtn, new wxStringProperty("Název / Typ", wxString::Format("mnu_btnidx_%d_name", btnIdx), btn.name));
        pg->AppendIn(catBtn, new wxIntProperty("X1", wxString::Format("mnu_btnidx_%d_x1", btnIdx), btn.rectX1));
        pg->AppendIn(catBtn, new wxIntProperty("Y1", wxString::Format("mnu_btnidx_%d_y1", btnIdx), btn.rectY1));
        pg->AppendIn(catBtn, new wxIntProperty("X2", wxString::Format("mnu_btnidx_%d_x2", btnIdx), btn.rectX2));
        pg->AppendIn(catBtn, new wxIntProperty("Y2", wxString::Format("mnu_btnidx_%d_y2", btnIdx), btn.rectY2));

        wxPGProperty* pVis = pg->AppendIn(catBtn, new wxBoolProperty("Zobrazit hitbox", wxString::Format("mnu_btnidx_%d_vis", btnIdx), btn.isVisible));
        pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);

        btnIdx++;
    }
}

// Applies PropertyGrid edits (name, X1/Y1/X2/Y2, visibility) and pushes an undoable command.
void MnuEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas || !event.GetProperty()) return;
    wxString name = event.GetProperty()->GetName();

    if (name.StartsWith("mnu_btnidx_")) {
        long btnIdx;
        wxString idxStr = name.Mid(11).BeforeFirst('_');

        if (idxStr.ToLong(&btnIdx)) {
            MnuScene oldScene = m_canvas->GetScene();
            MnuScene newScene = oldScene;
            std::string historyDesc = "Úprava vlastností hitboxu";

            if (btnIdx >= 0 && btnIdx < newScene.buttons.size()) {
                auto& btn = newScene.buttons[btnIdx];

                if (name.EndsWith("_vis")) {
                    btn.isVisible = event.GetProperty()->GetValue().GetBool();
                    historyDesc = "Změna viditelnosti '" + btn.name + "'";
                }
                else if (name.EndsWith("_name")) {
                    btn.name = event.GetProperty()->GetValueAsString().ToStdString();
                    historyDesc = "Přejmenování hitboxu na '" + btn.name + "'";
                }
                else if (name.EndsWith("_x1")) btn.rectX1 = event.GetProperty()->GetValue().GetInteger();
                else if (name.EndsWith("_y1")) btn.rectY1 = event.GetProperty()->GetValue().GetInteger();
                else if (name.EndsWith("_x2")) btn.rectX2 = event.GetProperty()->GetValue().GetInteger();
                else if (name.EndsWith("_y2")) btn.rectY2 = event.GetProperty()->GetValue().GetInteger();

                auto execute = [this, newScene]() { m_canvas->SetSceneDirect(newScene); };
                auto undo = [this, oldScene]() { m_canvas->SetSceneDirect(oldScene); };

                GlobalHistory::GetInstance().AddCommand(std::make_shared<MnuEditCommand>(historyDesc, undo, execute));
                execute();
            }
        }
    }
}

// Routes shared toolbar actions (Edit/Select mode, Draw Hitbox mode, Save) and syncs the sidebar notebook tab.
void MnuEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    auto syncTabs = [this]() {
        if (m_toolsPanel) {
            wxWindow* current = m_toolsPanel->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    for (size_t i = 0; i < book->GetPageCount(); i++) {
                        wxWindow* page = book->GetPage(i);
                        if (page == m_toolsPanel || m_toolsPanel->GetParent() == page || (m_toolsPanel->GetParent() && m_toolsPanel->GetParent()->GetParent() == page)) {
                            book->SetSelection(m_editMode ? i : 0);
                            break;
                        }
                    }
                    break;
                }
                current = current->GetParent();
            }
        }
        };

    if (action == EditorAction::ToggleEditMode) {
        if (m_editMode && m_canvas->GetToolMode() == 0) {
            m_editMode = false;
            m_canvas->SetToolMode(0);
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim úprav MNU VYPNUT (Nástroje uzamčeny).");
        }
        else {
            if (!m_editMode) {
                m_canvas->SetGridShown(false);
                m_canvas->SetSnapEnabled(false);
                m_canvas->SetFreeTransform(false);
            }

            m_editMode = true;
            m_canvas->SetToolMode(0);
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim úprav MNU AKTIVOVÁN (Nástroje odemčeny).");
        }

        m_canvas->SetEditMode(m_editMode);
        UpdateToolsUI();
        syncTabs();
    }
    else if (action == EditorAction::AddString) {
        if (m_editMode && m_canvas->GetToolMode() == 1) {
            m_editMode = false;
            m_canvas->SetToolMode(0);
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim úprav MNU VYPNUT (Nástroje uzamčeny).");
        }
        else {
            if (!m_editMode) {
                m_canvas->SetGridShown(false);
                m_canvas->SetSnapEnabled(false);
                m_canvas->SetFreeTransform(false);
            }

            m_editMode = true;
            m_canvas->SetToolMode(1);
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim kreslení: Tažením myši v plátně nakreslete nový hitbox.");
        }

        m_canvas->SetEditMode(m_editMode);
        UpdateToolsUI();
        syncTabs();
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

// Encodes modified hitboxes into Edited/, persists all button states to SQLite, and clears the dirty flag.
bool MnuEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }

    if (!m_canvas || !m_projectManager) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    MnuScene currentScene = m_canvas->GetScene();
    std::filesystem::path sourcePath = std::filesystem::exists(savePath) ? savePath : (m_editRoot / m_relativePath);

    if (MnuEncoder::Encode(currentScene, sourcePath, savePath)) {
        for (const auto& btn : currentScene.buttons) {
            m_projectManager->SaveMnuModification(m_relativePath, btn.id, btn.name, btn.rectX1, btn.rectY1, btn.rectX2, btn.rectY2, btn.isVisible);
        }

        m_canvas->SetSceneDirect(currentScene);
        m_canvas->MarkSaved();

        if (m_statusBar) m_statusBar->SetStatusText("MNU změny uloženy a vyexportovány.");
        wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()),
            "Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    else {
        wxMessageBox("Nepodařilo se zapsat fyzický MNU soubor!", "Chyba uložení", wxOK | wxICON_ERROR);
        return false;
    }
}

bool MnuEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

// Deletes the Edited .mnu file and DB records, clears undo history, and reloads the original file while preserving camera view.
void MnuEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní MNU menu ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        float oldX = m_canvas ? m_canvas->GetCamX() : 0.0f;
        float oldY = m_canvas ? m_canvas->GetCamY() : 0.0f;
        float oldZ = m_canvas ? m_canvas->GetZoom() : 1.0f;

        m_projectManager->ClearMnuModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::filesystem::remove(editedPath);
        }
        GlobalHistory::GetInstance().ClearHistory();

        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

        if (m_canvas) m_canvas->SetCamera(oldX, oldY, oldZ);

        if (m_pg) {
            m_pg->Freeze();
            BuildPropertyGrid(m_pg);
            m_pg->Thaw();
        }

        ShowTools();
        wxMessageBox(L"Soubor byl úspěšně obnoven do původního stavu.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

bool MnuEditor::SilentSave() {
    if (!IsDirty()) return true;
    if (!m_canvas || !m_projectManager) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    MnuScene currentScene = m_canvas->GetScene();
    std::filesystem::path sourcePath = std::filesystem::exists(savePath) ? savePath : (m_editRoot / m_relativePath);

    if (MnuEncoder::Encode(currentScene, sourcePath, savePath)) {
        for (const auto& btn : currentScene.buttons) {
            m_projectManager->SaveMnuModification(m_relativePath, btn.id, btn.name, btn.rectX1, btn.rectY1, btn.rectX2, btn.rectY2, btn.isVisible);
        }
        m_canvas->SetSceneDirect(currentScene);
        m_canvas->MarkSaved();
        return true;
    }
    return false;
}