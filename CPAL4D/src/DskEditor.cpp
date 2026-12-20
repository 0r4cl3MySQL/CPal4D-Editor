#include "DskEditor.h"
#include "DskEncoder.h"
#include "GlobalHistory.h"
#include <wx/propgrid/advprops.h>
#include <wx/msgdlg.h>
#include <wx/tokenzr.h>
#include <filesystem>
#include "DskToolsPage.h"
#include <wx/bookctrl.h>

// Generic lambda-backed undo/redo command for DSK zone moves and resizes.
class DskModifyCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    DskModifyCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "DSK Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Serializes a DskScene into a pipe-delimited string for compact SQLite storage.
static std::string SerializeDskScene(const DskScene& scene) {
    wxString data = wxString::Format(
        "%.0f,%.0f,%.0f,%.0f|"
        "%.0f,%.0f,%.0f,%.0f|"
        "%.0f,%.0f,%.0f,%.0f|"
        "%.0f,%.0f,%.0f,%.0f|"
        "%.0f,%.0f,%.0f,%.0f|"
        "%d,%d,%d|"
        "%d,%d,%d|"
        "%s",
        scene.topBar.m_x, scene.topBar.m_y, scene.topBar.m_width, scene.topBar.m_height,
        scene.extendedBar.m_x, scene.extendedBar.m_y, scene.extendedBar.m_width, scene.extendedBar.m_height,
        scene.leftZone.m_x, scene.leftZone.m_y, scene.leftZone.m_width, scene.leftZone.m_height,
        scene.rightZone.m_x, scene.rightZone.m_y, scene.rightZone.m_width, scene.rightZone.m_height,
        scene.bottomZone.m_x, scene.bottomZone.m_y, scene.bottomZone.m_width, scene.bottomZone.m_height,
        scene.bgColor.Red(), scene.bgColor.Green(), scene.bgColor.Blue(),
        scene.textColor.Red(), scene.textColor.Green(), scene.textColor.Blue(),
        scene.header.c_str()
    );
    return data.ToStdString();
}

// Reconstructs a DskScene from its pipe-delimited SQLite string representation.
static DskScene DeserializeDskScene(const std::string& serializedData) {
    DskScene scene;
    wxString data = wxString::FromUTF8(serializedData.c_str());
    wxArrayString parts = wxStringTokenize(data, "|", wxTOKEN_RET_EMPTY_ALL);

    if (parts.GetCount() >= 8) {
        auto parseRect = [](const wxString& str) -> wxRect2DDouble {
            wxArrayString vals = wxStringTokenize(str, ",");
            if (vals.GetCount() == 4) {
                return wxRect2DDouble(wxAtof(vals[0]), wxAtof(vals[1]), wxAtof(vals[2]), wxAtof(vals[3]));
            }
            return wxRect2DDouble();
            };

        auto parseColor = [](const wxString& str) -> wxColour {
            wxArrayString vals = wxStringTokenize(str, ",");
            if (vals.GetCount() == 3) {
                return wxColour(wxAtoi(vals[0]), wxAtoi(vals[1]), wxAtoi(vals[2]));
            }
            return wxColour(0, 0, 0);
            };

        scene.topBar = parseRect(parts[0]);
        scene.extendedBar = parseRect(parts[1]);
        scene.leftZone = parseRect(parts[2]);
        scene.rightZone = parseRect(parts[3]);
        scene.bottomZone = parseRect(parts[4]);
        scene.bgColor = parseColor(parts[5]);
        scene.textColor = parseColor(parts[6]);
        scene.header = parts[7].ToStdString();
    }
    return scene;
}

// Initializes the DSK sidebar tools panel, populates the 5 interface zones, and wires canvas callbacks.
DskEditor::DskEditor(DskCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar, wxScrolledWindow* toolsPanel)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar), m_toolsPanel(toolsPanel)
{
    if (m_toolsPanel) {
        m_toolsUI = new P_DskToolsPanel(m_toolsPanel);

        // 1. Configure layer list with checkboxes and auto-fitting single column
        m_toolsUI->LstCtrl_LayerList->AppendColumn("Název vrstvy", wxLIST_FORMAT_LEFT, 260);
        m_toolsUI->LstCtrl_LayerList->EnableCheckBoxes(true);

        m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
            if (m_toolsUI->LstCtrl_LayerList->GetColumnCount() > 0) {
                m_toolsUI->LstCtrl_LayerList->SetColumnWidth(0, e.GetSize().GetWidth() - 5);
            }
            e.Skip();
            });

        // 2. Populate the 5 fixed DSK UI zones
        m_toolsUI->LstCtrl_LayerList->InsertItem(0, "0. Lišta detekce inventáře");
        m_toolsUI->LstCtrl_LayerList->InsertItem(1, "1. Lišta inventáře");
        m_toolsUI->LstCtrl_LayerList->InsertItem(2, "2. Levý hitbox pro posun inventáře");
        m_toolsUI->LstCtrl_LayerList->InsertItem(3, "3. Pravý hitbox pro posun inventáře");
        m_toolsUI->LstCtrl_LayerList->InsertItem(4, "4. Lišta inventáře při sebrání předmětu (musí být nahoře)");

        // Forward arrow keys from the layer list directly to the canvas so they nudge the active zone
        m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& e) {
            int key = e.GetKeyCode();
            if (key == WXK_UP || key == WXK_DOWN || key == WXK_LEFT || key == WXK_RIGHT) {
                if (m_canvas) {
                    m_canvas->SetFocus();
                    m_canvas->GetEventHandler()->ProcessEvent(e);
                }
                return;
            }
            e.Skip();
            });

        // 3. Bind layer visibility checkboxes and selection sync
        m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_LIST_ITEM_CHECKED, [this](wxListEvent& e) {
            if (m_canvas) m_canvas->SetZoneVisibility(e.GetIndex(), true);
            if (m_pg) { wxPGProperty* p = m_pg->GetProperty(wxString::Format("dsk_zone_%ld_vis", e.GetIndex())); if (p) p->SetValue(true); }
            if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
            });

        m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_LIST_ITEM_UNCHECKED, [this](wxListEvent& e) {
            if (m_canvas) m_canvas->SetZoneVisibility(e.GetIndex(), false);
            if (m_pg) { wxPGProperty* p = m_pg->GetProperty(wxString::Format("dsk_zone_%ld_vis", e.GetIndex())); if (p) p->SetValue(false); }
            if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
            });

        m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& e) {
            if (m_canvas && m_canvas->GetSelectedZone() != e.GetIndex()) {
                m_canvas->SetSelectedZone(e.GetIndex());
            }
            if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
            });

        m_canvas->cb_ZoneSelected = [this](int zoneIndex) {
            if (m_toolsUI && m_toolsUI->LstCtrl_LayerList && zoneIndex >= 0) {
                if (m_toolsUI->LstCtrl_LayerList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED) != zoneIndex) {
                    m_toolsUI->LstCtrl_LayerList->SetItemState(zoneIndex, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
                }
            }
            };

        // 4. Right-click context menu for bulk Show All / Hide All
        m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_LIST_ITEM_RIGHT_CLICK, [this](wxListEvent& e) {
            if (!m_editMode) return;
            wxMenu menu;
            menu.Append(1, L"Zobrazit vše");
            menu.Append(2, L"Skrýt vše");

            menu.Bind(wxEVT_MENU, [this](wxCommandEvent& evt) {
                bool show = (evt.GetId() == 1);
                for (int i = 0; i < 5; ++i) {
                    m_toolsUI->LstCtrl_LayerList->CheckItem(i, show);
                    if (m_canvas) m_canvas->SetZoneVisibility(i, show);
                    if (m_pg) { wxPGProperty* p = m_pg->GetProperty(wxString::Format("dsk_zone_%d_vis", i)); if (p) p->SetValue(show); }
                }
                if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
                });
            m_toolsUI->LstCtrl_LayerList->PopupMenu(&menu);
            });

        // 5. Grid overlay & snap controls
        m_toolsUI->ChcB_ShowGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetGridShown(e.IsChecked());
            if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
            });
        m_toolsUI->ChcB_SnapGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetSnapEnabled(e.IsChecked());
            if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
            });
        m_toolsUI->Sld_GridSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetGridSize(m_toolsUI->Sld_GridSize->GetValue());
            if (m_canvas) m_canvas->CallAfter([this]() { m_canvas->SetFocus(); });
            });

        m_toolsUI->Hide();
    }

    // Wire canvas history callback to GlobalHistory (restoring canvas focus after PropertyGrid refresh)
    m_canvas->cb_PushHistory = [this](const DskScene& oldScene, const DskScene& newScene, const std::string& actionDesc) {
        auto execute = [this, newScene]() {
            m_canvas->SetSceneDirect(newScene);
            if (m_pg) { m_pg->Freeze(); BuildPropertyGrid(m_pg); m_pg->Thaw(); }
            if (m_canvas) m_canvas->SetFocus();
            };
        auto undo = [this, oldScene]() {
            m_canvas->SetSceneDirect(oldScene);
            if (m_pg) { m_pg->Freeze(); BuildPropertyGrid(m_pg); m_pg->Thaw(); }
            if (m_canvas) m_canvas->SetFocus();
            };
        GlobalHistory::GetInstance().AddCommand(std::make_shared<DskModifyCommand>(actionDesc, undo, execute));
        };

    // Guard against selection feedback loops between the layer list and canvas
    m_toolsUI->LstCtrl_LayerList->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& e) {
        if (m_canvas && m_canvas->GetSelectedZone() != e.GetIndex()) {
            m_canvas->SetSelectedZone(e.GetIndex());
            m_canvas->SetFocus();
        }
        });

    m_canvas->cb_ZoneSelected = [this](int zoneIndex) {
        if (m_toolsUI && m_toolsUI->LstCtrl_LayerList && zoneIndex >= 0) {
            if (m_toolsUI->LstCtrl_LayerList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED) != zoneIndex) {
                m_toolsUI->LstCtrl_LayerList->SetItemState(zoneIndex, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
            }
        }
        };
}

// Loads a .dsk file (preferring any saved DB modification), populates the canvas, and shows the tools panel.
void DskEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;
    std::filesystem::path fullPath = editRoot / relativePath;
    m_fileName = fullPath.filename().string();

    if (m_statusBar) m_statusBar->SetStatusText("Načítání DSK (Desktop UI)...");

    bool loadedFromDb = false;
    if (m_projectManager) {
        ProjectManager::DbDskRow dbRow = m_projectManager->GetDskModification(relativePath);
        if (dbRow.exists) {
            m_scene = DeserializeDskScene(dbRow.serializedData);
            loadedFromDb = true;
        }
    }

    if (!loadedFromDb) {
        m_scene = DskDecoder::Decode(fullPath.string());
    }

    m_canvas->LoadDskScene(m_scene);
    if (m_statusBar) m_statusBar->SetStatusText("DSK Desktop načten do Property Gridu.");

    ShowTools();
}

// Disables Edit Mode and resets the canvas, loaded scene, and PropertyGrid reference.
void DskEditor::Clear() {
    m_editMode = false;
    if (m_canvas) {
        m_canvas->SetEditMode(false);
        m_canvas->ClearCanvas();
    }
    m_scene = DskScene();
    m_relativePath.clear();
    m_pg = nullptr;
}

// Populates the PropertyGrid with file metadata, test background toggle, zone visibility flags, and colors.
void DskEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Základní Vlastnosti DSK", "Cat_DSK_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "dsk_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Hlavička", "dsk_hdr", m_scene.header))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catTest = pg->Append(new wxPropertyCategory("Testovací zobrazení", "Cat_DSK_Test"));
    pg->SetPropertyAttribute(pg->AppendIn(catTest, new wxBoolProperty("Bílé testovací pozadí", "dsk_bg_white", false)), wxPG_BOOL_USE_CHECKBOX, true);

    bool z0 = m_canvas ? m_canvas->IsZoneVisible(0) : true;
    bool z1 = m_canvas ? m_canvas->IsZoneVisible(1) : true;
    bool z2 = m_canvas ? m_canvas->IsZoneVisible(2) : true;
    bool z3 = m_canvas ? m_canvas->IsZoneVisible(3) : true;
    bool z4 = m_canvas ? m_canvas->IsZoneVisible(4) : true;

    wxPGProperty* catZones = pg->Append(new wxPropertyCategory("UI Zóny (Překryvy)", "Cat_DSK_Zones"));
    pg->SetPropertyAttribute(pg->AppendIn(catZones, new wxBoolProperty("0. Lišta detekce inventáře", "dsk_zone_0_vis", true)), wxPG_BOOL_USE_CHECKBOX, true);
    pg->SetPropertyAttribute(pg->AppendIn(catZones, new wxBoolProperty("1. Lišta inventáře", "dsk_zone_1_vis", true)), wxPG_BOOL_USE_CHECKBOX, true);
    pg->SetPropertyAttribute(pg->AppendIn(catZones, new wxBoolProperty("2. Levý hitbox pro posun inventáře", "dsk_zone_2_vis", true)), wxPG_BOOL_USE_CHECKBOX, true);
    pg->SetPropertyAttribute(pg->AppendIn(catZones, new wxBoolProperty("3. Pravý hitbox pro posun inventáře", "dsk_zone_3_vis", true)), wxPG_BOOL_USE_CHECKBOX, true);
    pg->SetPropertyAttribute(pg->AppendIn(catZones, new wxBoolProperty("4. Lišta inventáře při sebrání předmětu (musí být nahoře)", "dsk_zone_4_vis", true)), wxPG_BOOL_USE_CHECKBOX, true);

    wxPGProperty* catColors = pg->Append(new wxPropertyCategory("Barvy Desktopu", "Cat_DSK_Colors"));
    pg->AppendIn(catColors, new wxColourProperty("Barva Pozadí", "dsk_color_bg", m_scene.bgColor))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catColors, new wxColourProperty("Barva Textu", "dsk_color_txt", m_scene.textColor))->ChangeFlag(wxPG_PROP_READONLY, true);
}

// Applies PropertyGrid toggles (white background, per-zone visibility) and syncs the tools panel.
void DskEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas || !event.GetProperty()) return;
    wxString name = event.GetProperty()->GetName();

    if (name == "dsk_bg_white") {
        m_canvas->SetWhiteBackground(event.GetProperty()->GetValue().GetBool());
    }
    else if (name.StartsWith("dsk_zone_")) {
        long zoneId;
        if (name.Mid(9).BeforeFirst('_').ToLong(&zoneId) && name.EndsWith("_vis")) {
            m_canvas->SetZoneVisibility((int)zoneId, event.GetProperty()->GetValue().GetBool());
        }
    }

    UpdateToolsUI();
}

void DskEditor::SetSceneData(const DskScene& newScene) {
    m_scene = newScene;
}

// Patches the binary .dsk file into Edited/, saves the serialized scene to SQLite, and clears the dirty flag.
bool DskEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }

    if (!m_canvas || !m_projectManager) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    DskScene currentScene = m_canvas->GetScene();
    std::string originalPath = m_projectManager->GetOriginalFilePath(m_relativePath).string();

    if (DskEncoder::Encode(originalPath, savePath.string(), currentScene)) {
        m_projectManager->SaveDskModification(m_relativePath, SerializeDskScene(currentScene));
        m_canvas->SetSceneDirect(currentScene);
        m_canvas->MarkSaved();

        if (m_statusBar) m_statusBar->SetStatusText("DSK změny uloženy a vyexportovány.");
        wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()),
            "Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    else {
        wxMessageBox("Nepodařilo se zapsat fyzický DSK soubor!", "Chyba uložení", wxOK | wxICON_ERROR);
        return false;
    }
}

// Performs an unattended save without confirmation dialogs (used for auto-save and pack-and-play).
bool DskEditor::SilentSave() {
    if (!IsDirty()) return true;

    if (!m_canvas || !m_projectManager) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    DskScene currentScene = m_canvas->GetScene();
    std::string originalPath = m_projectManager->GetOriginalFilePath(m_relativePath).string();

    if (DskEncoder::Encode(originalPath, savePath.string(), currentScene)) {
        m_projectManager->SaveDskModification(m_relativePath, SerializeDskScene(currentScene));
        m_canvas->SetSceneDirect(currentScene);
        m_canvas->MarkSaved();
        return true;
    }
    return false;
}

bool DskEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

// Deletes the Edited .dsk file and DB record, clears undo history, and reloads the original file.
void DskEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní DSK soubor ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearDskModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::filesystem::remove(editedPath);
        }

        GlobalHistory::GetInstance().ClearHistory();

        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_canvas) m_canvas->Refresh();

        wxMessageBox(L"Soubor byl úspěšně obnoven do původního stavu.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Handles shared toolbar actions (Edit Mode with safety warning + notebook tab switch, Save).
void DskEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    // Switches the sidebar notebook between Properties (0) and the DSK Tools tab
    auto syncTabs = [this]() {
        if (m_toolsPanel) {
            wxWindow* current = m_toolsPanel->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    for (size_t i = 0; i < book->GetPageCount(); i++) {
                        wxWindow* page = book->GetPage(i);
                        if (page == m_toolsPanel ||
                            m_toolsPanel->GetParent() == page ||
                            (m_toolsPanel->GetParent() && m_toolsPanel->GetParent()->GetParent() == page)) {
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
        // Prompt with a safety warning before unlocking core UI layout coordinates
        if (!m_editMode) {
            int answer = wxMessageBox(
                L"UPOZORNĚNÍ: Úprava DSK (Desktop) rozvržení je extrémně citlivá!\n\n"
                L"Zasahujete přímo do pevných souřadnic herního rozhraní. Nesprávné posunutí nebo změna velikosti zón může způsobit, že inventář či herní menu zcela zmizí, případně se hra stane neovladatelnou.\n\n"
                L"Doporučujeme dělat pouze drobné korekce. Opravdu chcete odemknout nástroje?",
                L"Varování - Zásah do jádra UI",
                wxYES_NO | wxNO_DEFAULT | wxICON_WARNING
            );

            if (answer != wxYES) {
                return;
            }
        }

        m_editMode = !m_editMode;

        if (!m_editMode) {
            m_canvas->SetGridShown(false);
            m_canvas->SetSnapEnabled(false);
            m_canvas->SetFreeTransform(false);
        }

        m_canvas->SetEditMode(m_editMode);

        if (m_statusBar) {
            m_statusBar->SetStatusText(m_editMode ? L"Režim úprav DSK AKTIVOVÁN." : L"Režim úprav DSK VYPNUT.");
        }

        UpdateToolsUI();
        syncTabs();
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

// Mounts the DSK tools panel inside the shared sidebar container, hiding any other editor's panel.
void DskEditor::ShowTools() {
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
    m_toolsPanel->SendSizeEvent();
}

void DskEditor::HideTools() {
    if (m_toolsUI) {
        m_toolsUI->Hide();
    }
}

void DskEditor::ToggleGrid() {
    if (!m_canvas) return;
    if (!m_canvas->IsEditMode()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro zobrazení mřížky.");
        return;
    }
    m_canvas->SetGridShown(!m_canvas->IsGridShown());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsGridShown() ? L"Mřížka zobrazena." : L"Mřížka skryta.");
    UpdateToolsUI();
}

void DskEditor::ToggleSnap() {
    if (!m_canvas) return;
    if (!m_canvas->IsEditMode()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro přichytávání k mřížce.");
        return;
    }
    m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsSnapEnabled() ? L"Přichytávání ZAPNUTO." : L"Přichytávání VYPNUTO.");
    UpdateToolsUI();
}

void DskEditor::ToggleFreeTransform() {
    if (!m_canvas) return;
    if (!m_canvas->IsEditMode()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro volnou transformaci.");
        return;
    }
    m_canvas->SetFreeTransform(!m_canvas->IsFreeTransform());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsFreeTransform() ? L"Volná transformace: ZAPNUTO" : L"Volná transformace: VYPNUTO");
    UpdateToolsUI();
}

// Synchronizes grid controls and layer checkboxes with canvas state.
// Keeps LstCtrl_LayerList enabled even outside Edit Mode so Windows preserves its dark background.
void DskEditor::UpdateToolsUI() {
    if (!m_toolsUI || !m_canvas) return;

    m_toolsUI->ChcB_ShowGrid->Enable(m_editMode);
    m_toolsUI->ChcB_SnapGrid->Enable(m_editMode);
    m_toolsUI->Sld_GridSize->Enable(m_editMode);

    m_toolsUI->ChcB_ShowGrid->SetValue(m_canvas->IsGridShown());
    m_toolsUI->ChcB_SnapGrid->SetValue(m_canvas->IsSnapEnabled());

    for (int i = 0; i < 5; ++i) {
        m_toolsUI->LstCtrl_LayerList->CheckItem(i, m_canvas->IsZoneVisible(i));
    }
}