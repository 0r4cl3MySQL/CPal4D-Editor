#include "PthEditor.h"
#include "PthEncoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>
#include <algorithm>

// Generic lambda-backed undo/redo command for PTH path, node, and header modifications.
class PthModifyCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
    std::string m_desc;
public:
    PthModifyCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "PTH Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Initializes the PTH sidebar tools panel, binds scale/link/tool controls, and wires canvas history/selection callbacks.
PthEditor::PthEditor(PthCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxScrolledWindow* toolsContainer)
    : m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar), m_toolsContainer(toolsContainer) {

    if (m_toolsContainer) {
        m_toolsPanel = new P_PthToolsPanel(m_toolsContainer);
        m_toolsPanel->Hide();

        // Nav-link target ID spin controls (pathHeader indices 7..26)
        wxSpinCtrl* pathSpins[] = {
            m_toolsPanel->SpnCtrl_ID00Con, m_toolsPanel->SpnCtrl_ID01Con, m_toolsPanel->SpnCtrl_ID02Con, m_toolsPanel->SpnCtrl_ID03Con,
            m_toolsPanel->SpnCtrl_ID04Con, m_toolsPanel->SpnCtrl_ID05Con, m_toolsPanel->SpnCtrl_ID06Con, m_toolsPanel->SpnCtrl_ID07Con,
            m_toolsPanel->SpnCtrl_ID08Con, m_toolsPanel->SpnCtrl_ID09Con, m_toolsPanel->SpnCtrl_ID10Con, m_toolsPanel->SpnCtrl_ID11Con,
            m_toolsPanel->SpnCtrl_ID12Con, m_toolsPanel->SpnCtrl_ID13Con, m_toolsPanel->SpnCtrl_ID14Con, m_toolsPanel->SpnCtrl_ID15Con,
            m_toolsPanel->SpnCtrl_ID16Con, m_toolsPanel->SpnCtrl_ID17Con, m_toolsPanel->SpnCtrl_ID18Con, m_toolsPanel->SpnCtrl_ID19Con
        };

        // Packed nav-link flag spin controls (pathHeader indices 27..31, 4 bytes per int32)
        wxSpinCtrl* typeSpins[] = {
            m_toolsPanel->SpnCtrl_Con1, m_toolsPanel->SpnCtrl_Con2, m_toolsPanel->SpnCtrl_Con3, m_toolsPanel->SpnCtrl_Con4,
            m_toolsPanel->SpnCtrl_Con5, m_toolsPanel->SpnCtrl_Con6, m_toolsPanel->SpnCtrl_Con7, m_toolsPanel->SpnCtrl_Con8,
            m_toolsPanel->SpnCtrl_Con9, m_toolsPanel->SpnCtrl_Con10, m_toolsPanel->SpnCtrl_Con11, m_toolsPanel->SpnCtrl_Con12,
            m_toolsPanel->SpnCtrl_Con13, m_toolsPanel->SpnCtrl_Con14, m_toolsPanel->SpnCtrl_Con15, m_toolsPanel->SpnCtrl_Con16,
            m_toolsPanel->SpnCtrl_Con17, m_toolsPanel->SpnCtrl_Con18, m_toolsPanel->SpnCtrl_Con19, m_toolsPanel->SpnCtrl_Con20
        };

        // Assign fresh control IDs to prevent toolbar wxEVT_UPDATE_UI ID collisions
        for (int i = 0; i < 20; i++) {
            pathSpins[i]->SetId(wxWindow::NewControlId());
            pathSpins[i]->SetRange(-1, 20);
            pathSpins[i]->Enable(false);

            typeSpins[i]->SetId(wxWindow::NewControlId());
            typeSpins[i]->SetRange(0, 3);
            typeSpins[i]->Enable(false);
        }

        m_toolsPanel->SpnCtrl_TopScale->SetRange(0, 9999);
        m_toolsPanel->SpnCtrl_BottomScale->SetRange(0, 9999);
        m_toolsPanel->SpnCtrl_RadiusScale->SetRange(0, 9999);

        m_toolsPanel->SpnCtrl_TopScale->Enable(false);
        m_toolsPanel->SpnCtrl_BottomScale->Enable(false);
        m_toolsPanel->SpnCtrl_RadiusScale->Enable(false);
        m_toolsPanel->ChC_PathType->Enable(false);
        m_toolsPanel->Btn_DeletePath->Enable(false);
        m_toolsPanel->Btn_RemoveNoGoZone->Enable(false);

        m_toolsPanel->RdBtn_SelectHitbox->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (m_isUpdatingUI) return; SetToolMode(0); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->RdBtn_CreatePolygonPath->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (m_isUpdatingUI) return; SetToolMode(1); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->RdBtn_CreateLinePath->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (m_isUpdatingUI) return; SetToolMode(2); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->RdBtn_CreateNoGoPath->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (m_isUpdatingUI) return; SetToolMode(3); if (m_canvas) m_canvas->SetFocus(); });

        m_toolsPanel->Btn_DeletePath->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteNode(); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->Btn_RemoveNoGoZone->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteNode(); if (m_canvas) m_canvas->SetFocus(); });

        // Grid & snap controls (independent of polygon selection via wxEVT_UPDATE_UI)
        m_toolsPanel->ChcB_ShowGridPth->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (!m_canvas) return;
            m_canvas->SetGridShown(e.IsChecked());
            if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsGridShown() ? L"Mřížka zobrazena." : L"Mřížka skryta.");
            m_canvas->SetFocus();
            });

        m_toolsPanel->ChcB_ShowGridPth->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
            if (m_canvas) {
                e.Enable(m_canvas->IsEditMode());
                e.Check(m_canvas->IsGridShown());
            }
            });

        m_toolsPanel->ChcB_SnapGridPth->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (!m_canvas) return;
            m_canvas->SetSnapEnabled(e.IsChecked());
            if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsSnapEnabled() ? L"Přichytávání ZAPNUTO." : L"Přichytávání VYPNUTO.");
            m_canvas->SetFocus();
            });

        m_toolsPanel->ChcB_SnapGridPth->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
            if (m_canvas) {
                e.Enable(m_canvas->IsEditMode());
                e.Check(m_canvas->IsSnapEnabled());
            }
            });

        m_toolsPanel->Sld_GridSizePth->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (!m_canvas) return;
            m_canvas->SetGridSize(e.GetInt());
            m_canvas->SetFocus();
            });

        m_toolsPanel->Sld_GridSizePth->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
            if (m_canvas) e.Enable(m_canvas->IsEditMode());
            });

        m_toolsPanel->LsB_Layers->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            int sel = e.GetSelection();
            if (sel != wxNOT_FOUND && m_canvas) {
                intptr_t pathId = (intptr_t)m_toolsPanel->LsB_Layers->GetClientData(sel);
                m_canvas->SelectPathContour((int)pathId, 0);
                m_canvas->SetFocus();
            }
            });

        m_toolsPanel->LsB_NoGoZones->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            int sel = e.GetSelection();
            if (sel != wxNOT_FOUND && m_canvas) {
                intptr_t data = (intptr_t)m_toolsPanel->LsB_NoGoZones->GetClientData(sel);
                int pathId = data >> 16;
                int contourIdx = data & 0xFFFF;
                m_canvas->SelectPathContour(pathId, contourIdx);
                m_canvas->SetFocus();
            }
            });

        // Forward arrow/delete keys from layer listboxes back to the canvas
        auto hijackFocus = [this](wxKeyEvent& e) {
            int key = e.GetKeyCode();
            if (key == WXK_UP || key == WXK_DOWN || key == WXK_LEFT || key == WXK_RIGHT || key == WXK_DELETE || key == WXK_NUMPAD_DELETE) {
                if (m_canvas) {
                    m_canvas->SetFocus();
                    m_canvas->GetEventHandler()->ProcessEvent(e);
                }
                return;
            }
            e.Skip();
            };
        m_toolsPanel->LsB_Layers->Bind(wxEVT_KEY_DOWN, hijackFocus);
        m_toolsPanel->LsB_NoGoZones->Bind(wxEVT_KEY_DOWN, hijackFocus);

        m_toolsPanel->ChC_PathType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedPathId();
            if (activeId == -1) return;
            PthPath* path = m_canvas->GetPathById(activeId);
            if (!path || path->pathHeader.size() < 35) return;

            wxString selStr = m_toolsPanel->ChC_PathType->GetStringSelection();
            long newType;
            if (selStr.ToLong(&newType)) {
                path->pathHeader[1] = newType;
                path->pathHeader[34] = newType;
                m_canvas->SetSceneDirect(m_canvas->GetScene());
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            }
            m_canvas->SetFocus();
            });

        // Synchronizes scale, radius, and 20 nav-link spin controls back into pathHeader
        auto onPropChange = [this](wxEvent& e) {
            if (m_isUpdatingUI || !m_canvas) { e.Skip(); return; }

            int activeId = m_canvas->GetSelectedPathId();
            if (activeId == -1) { e.Skip(); return; }

            PthScene oldScene = m_canvas->GetScene();
            PthPath* path = m_canvas->GetPathById(activeId);
            if (!path || path->pathHeader.size() < 35) { e.Skip(); return; }

            wxSpinCtrl* pathSpinsLocal[] = {
                m_toolsPanel->SpnCtrl_ID00Con, m_toolsPanel->SpnCtrl_ID01Con, m_toolsPanel->SpnCtrl_ID02Con, m_toolsPanel->SpnCtrl_ID03Con,
                m_toolsPanel->SpnCtrl_ID04Con, m_toolsPanel->SpnCtrl_ID05Con, m_toolsPanel->SpnCtrl_ID06Con, m_toolsPanel->SpnCtrl_ID07Con,
                m_toolsPanel->SpnCtrl_ID08Con, m_toolsPanel->SpnCtrl_ID09Con, m_toolsPanel->SpnCtrl_ID10Con, m_toolsPanel->SpnCtrl_ID11Con,
                m_toolsPanel->SpnCtrl_ID12Con, m_toolsPanel->SpnCtrl_ID13Con, m_toolsPanel->SpnCtrl_ID14Con, m_toolsPanel->SpnCtrl_ID15Con,
                m_toolsPanel->SpnCtrl_ID16Con, m_toolsPanel->SpnCtrl_ID17Con, m_toolsPanel->SpnCtrl_ID18Con, m_toolsPanel->SpnCtrl_ID19Con
            };

            wxSpinCtrl* typeSpinsLocal[] = {
                m_toolsPanel->SpnCtrl_Con1, m_toolsPanel->SpnCtrl_Con2, m_toolsPanel->SpnCtrl_Con3, m_toolsPanel->SpnCtrl_Con4,
                m_toolsPanel->SpnCtrl_Con5, m_toolsPanel->SpnCtrl_Con6, m_toolsPanel->SpnCtrl_Con7, m_toolsPanel->SpnCtrl_Con8,
                m_toolsPanel->SpnCtrl_Con9, m_toolsPanel->SpnCtrl_Con10, m_toolsPanel->SpnCtrl_Con11, m_toolsPanel->SpnCtrl_Con12,
                m_toolsPanel->SpnCtrl_Con13, m_toolsPanel->SpnCtrl_Con14, m_toolsPanel->SpnCtrl_Con15, m_toolsPanel->SpnCtrl_Con16,
                m_toolsPanel->SpnCtrl_Con17, m_toolsPanel->SpnCtrl_Con18, m_toolsPanel->SpnCtrl_Con19, m_toolsPanel->SpnCtrl_Con20
            };

            if (path->pathHeader[1] == 1) {
                path->pathHeader[3] = m_toolsPanel->SpnCtrl_TopScale->GetValue();
                path->pathHeader[2] = m_toolsPanel->SpnCtrl_BottomScale->GetValue();
            }
            else {
                path->pathHeader[2] = m_toolsPanel->SpnCtrl_TopScale->GetValue();
                path->pathHeader[3] = m_toolsPanel->SpnCtrl_BottomScale->GetValue();
            }
            path->pathHeader[4] = m_toolsPanel->SpnCtrl_RadiusScale->GetValue();

            for (int i = 0; i < 20; i++) {
                int val = pathSpinsLocal[i]->GetValue();
                if (val < -1) { val = -1; m_isUpdatingUI = true; pathSpinsLocal[i]->SetValue(-1); m_isUpdatingUI = false; }
                path->pathHeader[7 + i] = val;
            }

            for (int i = 27; i <= 31; i++) {
                if (path->pathHeader.size() > i) path->pathHeader[i] = 0;
            }

            for (int i = 0; i < 20; i++) {
                int val = typeSpinsLocal[i]->GetValue();
                if (val < 0) { val = 0; m_isUpdatingUI = true; typeSpinsLocal[i]->SetValue(0); m_isUpdatingUI = false; }
                if (val > 3) { val = 3; m_isUpdatingUI = true; typeSpinsLocal[i]->SetValue(3); m_isUpdatingUI = false; }

                int intIdx = 27 + (i / 4);
                int byteOffset = (i % 4) * 8;

                if (path->pathHeader.size() > intIdx) {
                    path->pathHeader[intIdx] &= ~(0xFFU << byteOffset);
                    path->pathHeader[intIdx] |= ((static_cast<uint32_t>(val) & 0xFFU) << byteOffset);
                }
            }

            m_canvas->SetSceneDirect(m_canvas->GetScene());

            // During active typing (wxEVT_TEXT), update PropertyGrid cells in-place to avoid stealing focus;
            // on spin button clicks (wxEVT_SPINCTRL), commit to undo history and rebuild the grid.
            if (e.GetEventType() == wxEVT_TEXT) {
                if (m_pg) {
                    wxString topName = wxString::Format("pth_obj_%d_h_%d", activeId, path->pathHeader[1] == 1 ? 3 : 2);
                    wxString botName = wxString::Format("pth_obj_%d_h_%d", activeId, path->pathHeader[1] == 1 ? 2 : 3);

                    if (m_pg->GetProperty(topName)) m_pg->SetPropertyValue(topName, (long)path->pathHeader[path->pathHeader[1] == 1 ? 3 : 2]);
                    if (m_pg->GetProperty(botName)) m_pg->SetPropertyValue(botName, (long)path->pathHeader[path->pathHeader[1] == 1 ? 2 : 3]);
                    if (m_pg->GetProperty(wxString::Format("pth_obj_%d_h_4", activeId))) m_pg->SetPropertyValue(wxString::Format("pth_obj_%d_h_4", activeId), (long)path->pathHeader[4]);

                    for (int i = 7; i <= 26; i++) {
                        wxString pName = wxString::Format("pth_obj_%d_h_%d", activeId, i);
                        if (m_pg->GetProperty(pName)) m_pg->SetPropertyValue(pName, (long)path->pathHeader[i]);
                    }
                    for (int i = 27; i <= 31; i++) {
                        wxString flagsStr = "";
                        int rawVal = path->pathHeader[i];
                        for (int b = 0; b < 4; b++) {
                            int byteVal = static_cast<int8_t>((rawVal >> (b * 8)) & 0xFF);
                            if (byteVal == 255) byteVal = 0;
                            if (b > 0) flagsStr += ", ";
                            flagsStr += wxString::Format("%d", byteVal);
                        }
                        wxString pName = wxString::Format("pth_obj_%d_h_%d_str", activeId, i);
                        if (m_pg->GetProperty(pName)) m_pg->SetPropertyValue(pName, flagsStr);
                    }
                }
            }
            else {
                PthScene newScene = m_canvas->GetScene();
                if (m_canvas->cb_PushHistory) {
                    m_isUpdatingUI = true;
                    m_canvas->cb_PushHistory(oldScene, newScene, "Změna vlastností cesty (Nástroje)");
                    m_isUpdatingUI = false;
                }
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            }

            e.Skip();
            };

        m_toolsPanel->SpnCtrl_TopScale->Bind(wxEVT_SPINCTRL, onPropChange);
        m_toolsPanel->SpnCtrl_TopScale->Bind(wxEVT_TEXT, onPropChange);
        m_toolsPanel->SpnCtrl_BottomScale->Bind(wxEVT_SPINCTRL, onPropChange);
        m_toolsPanel->SpnCtrl_BottomScale->Bind(wxEVT_TEXT, onPropChange);
        m_toolsPanel->SpnCtrl_RadiusScale->Bind(wxEVT_SPINCTRL, onPropChange);
        m_toolsPanel->SpnCtrl_RadiusScale->Bind(wxEVT_TEXT, onPropChange);

        for (int i = 0; i < 20; i++) {
            pathSpins[i]->Bind(wxEVT_SPINCTRL, onPropChange);
            pathSpins[i]->Bind(wxEVT_TEXT, onPropChange);

            typeSpins[i]->Bind(wxEVT_SPINCTRL, onPropChange);
            typeSpins[i]->Bind(wxEVT_TEXT, onPropChange);
        }
    }

    if (m_canvas) {
        m_canvas->cb_PushHistory = [this](const PthScene& oldScene, const PthScene& newScene, const std::string& actionDesc) {
            auto execute = [this, newScene]() {
                m_canvas->SetSceneDirect(newScene);
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                UpdateToolsUI();
                };
            auto undo = [this, oldScene]() {
                m_canvas->SetSceneDirect(oldScene);
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                UpdateToolsUI();
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<PthModifyCommand>(actionDesc, undo, execute));
            };

        m_canvas->cb_PathsChanged = [this]() {
            if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            UpdateToolsUI();
            };

        m_canvas->cb_SelectionChanged = [this]() { UpdateToolsUI(); };
    }
}

void PthEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas || !m_projectManager) return;
    m_relativePath = relativePath;

    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(relativePath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
    std::filesystem::path dataPath = std::filesystem::exists(editedPath) ? editedPath : originalPath;

    m_fileName = dataPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání PTH cest...");

    m_canvas->LoadPthFile(dataPath, originalPath, editRoot);

    int count = m_canvas->GetPathCount();
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("PTH cesty načteny: Nalezeno %d cest.", count));

    ShowTools();
}

void PthEditor::Clear() {
    if (m_canvas) {
        m_canvas->SetEditMode(false);
        m_canvas->ClearCanvas();
    }
    if (m_toolsPanel) {
        m_toolsPanel->LsB_Layers->Clear();
        UpdateToolsUI();
    }
    m_pg = nullptr;
}

// Populates the PropertyGrid with file metadata, display options, contour vertices, and the raw 35-int32 header per path.
void PthEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas) return;
    m_pg = pg;

    int count = m_canvas->GetPathCount();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti PTH", "Cat_PTH"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "pth_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Počet cest", "pth_count", count))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catDisp = pg->Append(new wxPropertyCategory("Nastavení zobrazení", "Cat_PTH_Disp"));
    wxPGProperty* pBgW = pg->AppendIn(catDisp, new wxBoolProperty("Bílé testovací pozadí", "pth_bg_white", false));
    pg->SetPropertyAttribute(pBgW, wxPG_BOOL_USE_CHECKBOX, true);

    for (int i = 0; i < count; ++i) {
        PthPath* path = m_canvas->GetPathById(m_canvas->GetScene().paths[i].id);
        if (!path) continue;

        wxString catName = wxString::Format("Cesta [%d]", path->id);
        wxPGProperty* catItem = pg->Append(new wxPropertyCategory(catName, catName));

        if (!path->contours.empty()) {
            for (size_t c = 0; c < path->contours.size(); c++) {
                wxString zoneName = (c == 0) ? wxString("Hlavní Walk Zóna") : wxString::Format("NO-GO Zóna %d", (int)c);
                wxPGProperty* zoneCat = pg->AppendIn(catItem, new wxPropertyCategory(zoneName, wxString::Format("pth_obj_%d_c_%d_cat", path->id, (int)c)));

                pg->AppendIn(zoneCat, new wxIntProperty("Počet uzlů", wxString::Format("pth_obj_%d_c_%d_count", path->id, (int)c), path->contours[c].size()))->ChangeFlag(wxPG_PROP_READONLY, true);

                for (size_t p = 0; p < path->contours[c].size(); p++) {
                    wxString ptStr = wxString::Format("[%.1f, %.1f]", path->contours[c][p].m_x, path->contours[c][p].m_y);
                    pg->AppendIn(zoneCat, new wxStringProperty(wxString::Format("Uzel %d", (int)p), wxString::Format("pth_obj_%d_c_%d_p_%d", path->id, (int)c, (int)p), ptStr))->ChangeFlag(wxPG_PROP_READONLY, true);
                }
            }
        }

        if (path->pathHeader.size() >= 35) {
            wxPGProperty* hdrCat = pg->AppendIn(catItem, new wxPropertyCategory("Raw Memory (35 Intů)", wxString::Format("pth_obj_%d_hdrcat", path->id)));

            for (int h = 0; h < 35; h++) {
                wxString label = wxString::Format("Index %d", h);
                if (h == 0) label += " (Path ID)";
                else if (h == 1) label += " (Type: 0=STOP, 1=Path, 5=Polygon)";
                else if (h == 2) label += (path->pathHeader[1] == 1) ? " (Scale u Bodu 0 ‰)" : " (Scale Far/Top ‰)";
                else if (h == 3) label += (path->pathHeader[1] == 1) ? " (Scale u Bodu 1 ‰)" : " (Scale Near/Bottom ‰)";
                else if (h == 4) label += " (Walk Speed / Col. Radius)";
                else if (h == 5) label += " (Contour Count)";
                else if (h == 6) label += " (Geom Byte Offset)";
                else if (h >= 7 && h <= 26) label += wxString::Format(" (Nav Link %d)", h - 7);
                else if (h >= 27 && h <= 31) {
                    label += wxString::Format(" (Walkable Flags %d)", h - 27);
                    wxString flagsStr = "";
                    int rawVal = path->pathHeader[h];
                    for (int b = 0; b < 4; b++) {
                        int byteVal = static_cast<int8_t>((rawVal >> (b * 8)) & 0xFF);
                        if (byteVal == 255) byteVal = 0;
                        if (b > 0) flagsStr += ", ";
                        flagsStr += wxString::Format("%d", byteVal);
                    }
                    pg->AppendIn(hdrCat, new wxStringProperty(label, wxString::Format("pth_obj_%d_h_%d_str", path->id, h), flagsStr));
                    continue;
                }
                else if (h == 32) label += " (Extra Item Count)";
                else if (h == 33) label += " (Extra Data Offset)";
                else if (h == 34) label += " (Type Copy)";

                wxPGProperty* prop = pg->AppendIn(hdrCat, new wxIntProperty(label, wxString::Format("pth_obj_%d_h_%d", path->id, h), path->pathHeader[h]));
                prop->ChangeFlag(wxPG_PROP_READONLY, false);
            }
        }

        wxPGProperty* pVis = pg->AppendIn(catItem, new wxBoolProperty("Viditelnost", wxString::Format("pth_obj_%d_vis", path->id), path->isVisible));
        pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);

        pg->Collapse(catItem);
    }
}

// Applies PropertyGrid edits (white background, visibility, raw header/link values) and records undo history.
void PthEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas || !event.GetProperty()) return;

    wxString name = event.GetProperty()->GetName();

    if (name == "pth_bg_white") {
        m_canvas->SetWhiteBackground(event.GetProperty()->GetValue().GetBool());
    }
    else if (name.StartsWith("pth_obj_")) {
        long objId;
        wxString idStr = name.Mid(8).BeforeFirst('_');
        if (idStr.ToLong(&objId)) {
            PthScene oldScene = m_canvas->GetScene();

            PthPath* path = m_canvas->GetPathById((int)objId);
            if (!path) return;

            std::string historyActionDesc = "Úprava vlastností v tabulce";

            if (name.EndsWith("_vis")) {
                m_canvas->SetPathVisibility((int)objId, event.GetProperty()->GetValue().GetBool());
                historyActionDesc = "Změna viditelnosti cesty";
            }
            else if (name.Contains("_h_")) {
                long hdrIdx;
                wxString idxStr = name.AfterLast('_');

                bool isStringProp = name.EndsWith("_str");
                if (isStringProp) {
                    idxStr = name.BeforeLast('_').AfterLast('_');
                }

                if (idxStr.ToLong(&hdrIdx) && hdrIdx >= 0 && hdrIdx < 35 && path->pathHeader.size() >= 35) {
                    if (isStringProp) {
                        wxString valStr = event.GetProperty()->GetValue().GetString();
                        wxArrayString tokens = wxStringTokenize(valStr, ",");
                        int packedInt = 0;

                        for (size_t b = 0; b < tokens.size() && b < 4; b++) {
                            long byteVal = 0;
                            tokens[b].Trim(true).Trim(false).ToLong(&byteVal);
                            if (byteVal == 255) byteVal = 0;
                            packedInt |= ((byteVal & 0xFF) << (b * 8));
                        }
                        path->pathHeader[hdrIdx] = packedInt;
                    }
                    else {
                        path->pathHeader[hdrIdx] = event.GetProperty()->GetValue().GetInteger();

                        if (hdrIdx >= 7 && hdrIdx <= 26) {
                            for (int i = 27; i <= 31; i++) {
                                if (path->pathHeader.size() > i) path->pathHeader[i] = 0;
                            }

                            int linkCount = 0;
                            for (int i = 7; i <= 26; i++) {
                                if (path->pathHeader[i] != -1) {
                                    int intIdx = 27 + (linkCount / 4);
                                    int byteOffset = (linkCount % 4) * 8;
                                    if (path->pathHeader.size() > intIdx) {
                                        path->pathHeader[intIdx] |= (0x02 << byteOffset);
                                    }
                                    linkCount++;
                                }
                            }
                        }
                    }
                }
            }

            PthScene newScene = m_canvas->GetScene();
            if (m_canvas->cb_PushHistory) {
                m_canvas->cb_PushHistory(oldScene, newScene, historyActionDesc);
            }

            m_canvas->SetSceneDirect(newScene);
            UpdateToolsUI();
        }
    }
}

bool PthEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool PthEditor::SilentSave() { return InternalSave(true); }

bool PthEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(m_relativePath);
    PthScene currentScene = m_canvas->GetScene();

    if (PthEncoder::Encode(originalPath.string(), savePath.string(), currentScene)) {
        m_projectManager->SavePthModification(m_relativePath, "1");
        m_canvas->MarkSaved();

        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
        UpdateToolsUI();

        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: PTH uložen." : "PTH cesty úspěšně uloženy.");
        if (!silent) wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()), "Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }

    wxMessageBox("Nepodařilo se zapsat fyzický PTH soubor!", "Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

void PthEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;

    int answer = wxMessageBox(L"Opravdu chcete obnovit původní PTH soubor a smazat záznam z databáze?", L"Obnova", wxYES_NO | wxICON_WARNING);
    if (answer == wxYES) {
        m_projectManager->ClearPthModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

        if (m_pg) {
            m_pg->Clear();
            BuildPropertyGrid(m_pg);
        }

        wxMessageBox(L"Soubor byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

bool PthEditor::IsDirty() const { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }

void PthEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    auto syncTabs = [this]() {
        if (m_toolsContainer) {
            wxWindow* current = m_toolsContainer->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    for (size_t i = 0; i < book->GetPageCount(); i++) {
                        wxWindow* page = book->GetPage(i);
                        if (page == m_toolsContainer || m_toolsContainer->GetParent() == page || (m_toolsContainer->GetParent() && m_toolsContainer->GetParent()->GetParent() == page)) {
                            book->SetSelection(m_canvas->IsEditMode() ? i : 0);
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
        bool isEditing = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(isEditing);

        if (isEditing) {
            SetToolMode(0);
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim úprav PTH AKTIVOVÁN.");
        }
        else {
            SetToolMode(-1);
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim úprav PTH VYPNUT.");
        }

        UpdateToolsUI();
        syncTabs();
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }

    if (m_canvas->IsEditMode()) {
        if (action == EditorAction::ToolSelect) SetToolMode(0);
        else if (action == EditorAction::ToolDrawPoly) SetToolMode(1);
        else if (action == EditorAction::ToolDrawLine) SetToolMode(2);
        else if (action == EditorAction::ToolDrawHole) SetToolMode(3);
        else if (action == EditorAction::DeleteSelected) DeleteNode();
    }
}

void PthEditor::SetToolMode(int mode) {
    if (m_canvas) {
        m_canvas->SetToolMode(mode);
        UpdateToolsUI();
    }
}

void PthEditor::DeleteNode() { if (m_canvas) m_canvas->DeleteSelectedNode(); }

void PthEditor::ToggleDummyTest() {
    if (m_canvas) {
        m_canvas->ToggleDummyTest();
        if (m_canvas->IsDummyTestEnabled() && m_canvas->GetToolMode() > 0) {
            SetToolMode(0);
        }
        else {
            SetToolMode(m_canvas->GetToolMode());
        }
    }
}

void PthEditor::ToggleGrid() {
    if (!m_canvas) return;
    if (!m_canvas->IsEditMode()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro zobrazení mřížky.");
        return;
    }
    m_canvas->SetGridShown(!m_canvas->IsGridShown());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsGridShown() ? L"Mřížka zobrazena." : L"Mřížka skryta.");
}

void PthEditor::ToggleSnap() {
    if (!m_canvas) return;
    if (!m_canvas->IsEditMode()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nejprve aktivujte Režim úprav (CTRL+E) pro přichytávání k mřížce.");
        return;
    }
    m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled());
    if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsSnapEnabled() ? L"Přichytávání ZAPNUTO." : L"Přichytávání VYPNUTO.");
}

void PthEditor::ToggleAutoBind() {
    if (!m_canvas) return;
    m_canvas->SetAutoBindEnabled(!m_canvas->IsAutoBindEnabled());
    if (m_statusBar) {
        m_statusBar->SetStatusText(m_canvas->IsAutoBindEnabled()
            ? L"Automatické propojování cest ZAPNUTO."
            : L"Automatické propojování cest VYPNUTO.");
    }
}

void PthEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;

    for (wxWindowList::compatibility_iterator node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        wxWindow* child = node->GetData();
        if (child != m_toolsPanel) child->Hide();
    }

    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }

    sizer->Clear(false);
    sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);

    m_toolsPanel->Show();
    UpdateToolsUI();

    m_toolsContainer->Layout();
    sizer->FitInside(m_toolsContainer);
}

void PthEditor::HideTools() {
    if (m_toolsPanel) {
        m_toolsPanel->Hide();
    }
}

// Synchronizes tool radio buttons, path/NO-GO listboxes, scale controls, and nav-link spinboxes with canvas selection.
void PthEditor::UpdateToolsUI() {
    if (!m_toolsPanel || !m_canvas || m_isUpdatingUI) return;
    m_isUpdatingUI = true;

    bool shouldBeEditing = m_canvas->IsEditMode();
    if (m_toolsPanel->IsEnabled() != shouldBeEditing) {
        m_toolsPanel->Enable(shouldBeEditing);
    }

    bool canUseTools = shouldBeEditing && !m_canvas->IsDummyTestEnabled();
    int toolMode = m_canvas->GetToolMode();

    auto SyncRadio = [](wxRadioButton* rb, bool enable, bool checked) {
        if (rb->IsEnabled() != enable) rb->Enable(enable);
        if (rb->GetValue() != checked) rb->SetValue(checked);
        };

    SyncRadio(m_toolsPanel->RdBtn_SelectHitbox, canUseTools, canUseTools && toolMode == 0);
    SyncRadio(m_toolsPanel->RdBtn_CreatePolygonPath, canUseTools, canUseTools && toolMode == 1);
    SyncRadio(m_toolsPanel->RdBtn_CreateLinePath, canUseTools, canUseTools && toolMode == 2);
    SyncRadio(m_toolsPanel->RdBtn_CreateNoGoPath, canUseTools, canUseTools && toolMode == 3);

    const auto& paths = m_canvas->GetScene().paths;

    bool needsRebuildLayers = false;
    if (m_toolsPanel->LsB_Layers->GetCount() != paths.size()) {
        needsRebuildLayers = true;
    }
    else {
        for (size_t i = 0; i < paths.size(); i++) {
            if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) != paths[i].id) {
                needsRebuildLayers = true; break;
            }
        }
    }

    if (needsRebuildLayers) {
        m_toolsPanel->LsB_Layers->Clear();
        for (const auto& path : paths) {
            bool isLineList = (path.contours.size() > 0 && path.contours[0].size() <= 2);
            int displayId = (path.pathHeader.size() > 0) ? path.pathHeader[0] : path.id;
            wxString name = wxString::Format("ID: %d - %s", displayId, isLineList ? L"Linka" : L"Polygon");
            m_toolsPanel->LsB_Layers->Append(name, (void*)(intptr_t)path.id);
        }
    }

    int totalHoles = 0;
    for (const auto& p : paths) if (p.contours.size() > 1) totalHoles += (p.contours.size() - 1);

    bool needsRebuildHoles = false;
    if (m_toolsPanel->LsB_NoGoZones->GetCount() != totalHoles) {
        needsRebuildHoles = true;
    }
    else {
        int hIdx = 0;
        for (const auto& p : paths) {
            if (p.contours.size() > 1) {
                for (size_t c = 1; c < p.contours.size(); c++) {
                    intptr_t expectedData = (p.id << 16) | c;
                    if ((intptr_t)m_toolsPanel->LsB_NoGoZones->GetClientData(hIdx) != expectedData) {
                        needsRebuildHoles = true; break;
                    }
                    hIdx++;
                }
            }
            if (needsRebuildHoles) break;
        }
    }

    if (needsRebuildHoles) {
        m_toolsPanel->LsB_NoGoZones->Clear();
        for (const auto& p : paths) {
            if (p.contours.size() > 1) {
                for (size_t c = 1; c < p.contours.size(); c++) {
                    intptr_t dataHole = (p.id << 16) | c;
                    m_toolsPanel->LsB_NoGoZones->Append(wxString::Format("NO-GO Zóna %d > Cesta [%d]", (int)c, p.id), (void*)dataHole);
                }
            }
        }
    }

    m_toolsPanel->SpnCtrl_TopScale->Enable(false);
    m_toolsPanel->SpnCtrl_BottomScale->Enable(false);
    m_toolsPanel->SpnCtrl_RadiusScale->Enable(false);
    m_toolsPanel->ChC_PathType->Enable(false);
    m_toolsPanel->Btn_DeletePath->Enable(false);
    m_toolsPanel->Btn_RemoveNoGoZone->Enable(false);

    wxSpinCtrl* pathSpinsLocal[] = {
        m_toolsPanel->SpnCtrl_ID00Con, m_toolsPanel->SpnCtrl_ID01Con, m_toolsPanel->SpnCtrl_ID02Con, m_toolsPanel->SpnCtrl_ID03Con,
        m_toolsPanel->SpnCtrl_ID04Con, m_toolsPanel->SpnCtrl_ID05Con, m_toolsPanel->SpnCtrl_ID06Con, m_toolsPanel->SpnCtrl_ID07Con,
        m_toolsPanel->SpnCtrl_ID08Con, m_toolsPanel->SpnCtrl_ID09Con, m_toolsPanel->SpnCtrl_ID10Con, m_toolsPanel->SpnCtrl_ID11Con,
        m_toolsPanel->SpnCtrl_ID12Con, m_toolsPanel->SpnCtrl_ID13Con, m_toolsPanel->SpnCtrl_ID14Con, m_toolsPanel->SpnCtrl_ID15Con,
        m_toolsPanel->SpnCtrl_ID16Con, m_toolsPanel->SpnCtrl_ID17Con, m_toolsPanel->SpnCtrl_ID18Con, m_toolsPanel->SpnCtrl_ID19Con
    };

    wxSpinCtrl* typeSpinsLocal[] = {
        m_toolsPanel->SpnCtrl_Con1, m_toolsPanel->SpnCtrl_Con2, m_toolsPanel->SpnCtrl_Con3, m_toolsPanel->SpnCtrl_Con4,
        m_toolsPanel->SpnCtrl_Con5, m_toolsPanel->SpnCtrl_Con6, m_toolsPanel->SpnCtrl_Con7, m_toolsPanel->SpnCtrl_Con8,
        m_toolsPanel->SpnCtrl_Con9, m_toolsPanel->SpnCtrl_Con10, m_toolsPanel->SpnCtrl_Con11, m_toolsPanel->SpnCtrl_Con12,
        m_toolsPanel->SpnCtrl_Con13, m_toolsPanel->SpnCtrl_Con14, m_toolsPanel->SpnCtrl_Con15, m_toolsPanel->SpnCtrl_Con16,
        m_toolsPanel->SpnCtrl_Con17, m_toolsPanel->SpnCtrl_Con18, m_toolsPanel->SpnCtrl_Con19, m_toolsPanel->SpnCtrl_Con20
    };

    int activeId = m_canvas->GetSelectedPathId();
    int activeContour = m_canvas->GetSelectedContourIdx();

    bool hasSelection = (activeId != -1);
    bool isMainContour = (hasSelection && activeContour == 0);

    auto SafeEnable = [](wxWindow* win, bool enable) {
        if (win->IsEnabled() != enable) win->Enable(enable);
        };
    auto SafeSetValue = [](wxSpinCtrl* spin, int val) {
        if (spin->GetValue() != val) spin->SetValue(val);
        };

    SafeEnable(m_toolsPanel->SpnCtrl_TopScale, isMainContour);
    SafeEnable(m_toolsPanel->SpnCtrl_BottomScale, isMainContour);
    SafeEnable(m_toolsPanel->SpnCtrl_RadiusScale, isMainContour);
    SafeEnable(m_toolsPanel->ChC_PathType, isMainContour);
    SafeEnable(m_toolsPanel->Btn_DeletePath, hasSelection);
    SafeEnable(m_toolsPanel->Btn_RemoveNoGoZone, activeContour > 0);

    for (int i = 0; i < 20; i++) {
        SafeEnable(pathSpinsLocal[i], isMainContour);
        SafeEnable(typeSpinsLocal[i], isMainContour);
    }

    if (!hasSelection) {
        m_toolsPanel->LsB_Layers->SetSelection(wxNOT_FOUND);
        m_toolsPanel->LsB_NoGoZones->SetSelection(wxNOT_FOUND);
    }
    else {
        for (unsigned int i = 0; i < m_toolsPanel->LsB_Layers->GetCount(); i++) {
            if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) == activeId) {
                if (m_toolsPanel->LsB_Layers->GetSelection() != i) m_toolsPanel->LsB_Layers->SetSelection(i);
                break;
            }
        }

        if (activeContour > 0) {
            for (unsigned int i = 0; i < m_toolsPanel->LsB_NoGoZones->GetCount(); i++) {
                intptr_t data = (intptr_t)m_toolsPanel->LsB_NoGoZones->GetClientData(i);
                if ((data >> 16) == activeId && (data & 0xFFFF) == activeContour) {
                    if (m_toolsPanel->LsB_NoGoZones->GetSelection() != i) m_toolsPanel->LsB_NoGoZones->SetSelection(i);
                    break;
                }
            }
        }
        else {
            m_toolsPanel->LsB_NoGoZones->SetSelection(wxNOT_FOUND);
        }

        PthPath* path = m_canvas->GetPathById(activeId);
        if (path) {
            if (path->pathHeader.size() < 35) {
                size_t oldSize = path->pathHeader.size();
                path->pathHeader.resize(35, 0);
                for (int i = std::max((int)oldSize, 7); i <= 26; i++) {
                    path->pathHeader[i] = -1;
                }
            }

            if (path->pathHeader[1] == 1) {
                m_toolsPanel->Txt_TopScaleTitle->SetLabel("Scale u Bodu 1 (Konec)");
                m_toolsPanel->Txt_BottomScaleTitle->SetLabel("Scale u Bodu 0 (Začátek)");
                SafeSetValue(m_toolsPanel->SpnCtrl_TopScale, path->pathHeader[3]);
                SafeSetValue(m_toolsPanel->SpnCtrl_BottomScale, path->pathHeader[2]);
            }
            else {
                m_toolsPanel->Txt_TopScaleTitle->SetLabel(L"Velikost v dálce (Horní okraj)");
                m_toolsPanel->Txt_BottomScaleTitle->SetLabel(L"Velikost na blízko (Dolní okraj)");
                SafeSetValue(m_toolsPanel->SpnCtrl_TopScale, path->pathHeader[2]);
                SafeSetValue(m_toolsPanel->SpnCtrl_BottomScale, path->pathHeader[3]);
            }

            SafeSetValue(m_toolsPanel->SpnCtrl_RadiusScale, path->pathHeader[4]);

            for (int i = 0; i < 20; i++) {
                int val = path->pathHeader[7 + i];
                if (val < -1) val = -1;
                SafeSetValue(pathSpinsLocal[i], val);
            }

            for (int i = 0; i < 20; i++) {
                int intIdx = 27 + (i / 4);
                int byteOffset = (i % 4) * 8;
                int val = 0;

                if (path->pathHeader.size() > intIdx) {
                    val = static_cast<int8_t>((path->pathHeader[intIdx] >> byteOffset) & 0xFF);
                }

                if (val == 255) val = 0;
                if (val < 0) val = 0;
                if (val > 3) val = 3;

                SafeSetValue(typeSpinsLocal[i], val);
            }

            bool isLine = (path->contours.size() > 0 && path->contours[0].size() <= 2);
            wxString expectedStr = isLine ? "1" : "5";

            if (m_toolsPanel->ChC_PathType->GetCount() != 2 || m_toolsPanel->ChC_PathType->GetString(1) != expectedStr) {
                m_toolsPanel->ChC_PathType->Clear();
                m_toolsPanel->ChC_PathType->Append("0");
                m_toolsPanel->ChC_PathType->Append(expectedStr);
            }

            wxString typeStr = wxString::Format("%d", path->pathHeader[1]);
            if (m_toolsPanel->ChC_PathType->GetStringSelection() != typeStr) {
                m_toolsPanel->ChC_PathType->SetStringSelection(typeStr);
            }
        }
    }
    m_isUpdatingUI = false;
}