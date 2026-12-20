#include "LayEditor.h"
#include "LayEncoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>
#include <wx/scrolwin.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <memory>

#ifdef __WXMSW__
#include <windows.h>
#endif

// Undo/redo command that restores full LayCanvasState snapshots.
class LayHistoryCommand : public ICommand {
private:
    LayCanvas* m_canvas;
    LayCanvasState m_oldState;
    LayCanvasState m_newState;
    std::string m_desc;

public:
    LayHistoryCommand(LayCanvas* canvas, const LayCanvasState& oldSt, const LayCanvasState& newSt, const std::string& desc)
        : m_canvas(canvas), m_oldState(oldSt), m_newState(newSt), m_desc(desc) {}

    void Execute() override {
        if (m_canvas) m_canvas->RestoreState(m_newState);
    }

    void Undo() override {
        if (m_canvas) m_canvas->RestoreState(m_oldState);
    }

    std::string GetModuleName() const override {
        return "LAY Editor";
    }

    std::string GetDescription() const override {
        return m_desc;
    }
};

// Initializes the LAY sidebar tools panel and wires bidirectional callbacks with LayCanvas.
LayEditor::LayEditor(
    LayCanvas* canvas,
    ProjectManager* pm,
    wxStatusBar* statusBar,
    wxWindow* toolsContainer,
    wxStaticText* titleLabel,
    wxListCtrl* contentBrowser
)
    : m_canvas(canvas)
    , m_projectManager(pm)
    , m_statusBar(statusBar)
    , m_toolsContainer(toolsContainer)
    , m_titleLabel(titleLabel)
    , m_contentBrowser(contentBrowser)
{
    if (m_toolsContainer) {
        m_toolsPanel = new P_LayToolsPanel(m_toolsContainer);
        m_toolsPanel->Hide();

        // 1. Tool mode radio buttons
        m_toolsPanel->RdBtn_SelectLayer->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) {
            if (!m_isUpdatingUI) SetToolMode(0);
            });
        m_toolsPanel->RdBtn_CreateLayer->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) {
            if (!m_isUpdatingUI) SetToolMode(1);
            });

        // 2. Layers checklistbox & delete button
        m_toolsPanel->ChCLst_Layers->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SelectLayerByIndex(e.GetSelection());
            });
        m_toolsPanel->ChCLst_Layers->Bind(wxEVT_CHECKLISTBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int idx = e.GetInt();
            bool checked = m_toolsPanel->ChCLst_Layers->IsChecked(idx);
            m_canvas->SetLayerVisibilityByIndex(idx, checked);
            });
        m_toolsPanel->Btn_RemoveLayer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            DeleteLayer();
            });

        // 3. Layer Z-threshold and ScaleX/ScaleY spin controls
        m_toolsPanel->SpnCtrl_ZOrderTreshold->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = m_canvas->GetSelectedLayerIndex();
            if (sel >= 0) m_canvas->SetLayerThresholdByIndex(sel, e.GetPosition());
            });
        m_toolsPanel->SpnCtrl_XScroll->Bind(wxEVT_SPINCTRLDOUBLE, [this](wxSpinDoubleEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = m_canvas->GetSelectedLayerIndex();
            if (sel >= 0) m_canvas->SetLayerScaleXByIndex(sel, static_cast<float>(e.GetValue()));
            });
        m_toolsPanel->SpnCtrl_YScroll->Bind(wxEVT_SPINCTRLDOUBLE, [this](wxSpinDoubleEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = m_canvas->GetSelectedLayerIndex();
            if (sel >= 0) m_canvas->SetLayerScaleYByIndex(sel, static_cast<float>(e.GetValue()));
            });

        // 4. Room sprites Z-order listbox (single-click selects/creates, double-click reassigns threshold)
        m_toolsPanel->LstB_SpriteList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = e.GetSelection();
            if (sel == wxNOT_FOUND) return;

            int sprIdx = static_cast<int>(reinterpret_cast<intptr_t>(m_toolsPanel->LstB_SpriteList->GetClientData(sel)));
            m_canvas->SetHighlightedSpriteIndex(sprIdx);

            const auto& sprites = m_canvas->GetRoomSprites();
            if (sprIdx >= 0 && sprIdx < static_cast<int>(sprites.size())) {
                if (m_canvas->IsEditMode() && m_canvas->GetToolMode() == 1) {
                    m_canvas->AddNewLayer(sprites[sprIdx].def.z);
                    return;
                }

                int layIdx = m_canvas->FindExactLayerIndex(sprites[sprIdx].def.z);
                if (layIdx >= 0) {
                    m_canvas->SelectLayerByIndex(layIdx);
                }
                else {
                    m_canvas->SelectLayerByIndex(-1);
                    SyncToolsUI();
                }
            }
            });

        m_toolsPanel->LstB_SpriteList->Bind(wxEVT_LISTBOX_DCLICK, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas || !m_canvas->IsEditMode()) return;
            int sel = e.GetSelection();
            if (sel == wxNOT_FOUND) return;

            int sprIdx = static_cast<int>(reinterpret_cast<intptr_t>(m_toolsPanel->LstB_SpriteList->GetClientData(sel)));
            const auto& sprites = m_canvas->GetRoomSprites();
            if (sprIdx < 0 || sprIdx >= static_cast<int>(sprites.size())) return;

            int targetZ = sprites[sprIdx].def.z;
            int selLay = m_canvas->GetSelectedLayerIndex();

            if (m_canvas->GetToolMode() == 0 && selLay >= 0) {
                m_canvas->SetLayerThresholdByIndex(selLay, targetZ);
            }
            else {
                m_canvas->AddNewLayer(targetZ);
            }
            });

        m_toolsPanel->ChB_ShowAll->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SetShowHiddenSprites(e.IsChecked());
            });

        // 5. Parallax camera test controls
        m_toolsPanel->SpnCtrl_XCameraMovement->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SetTestCamOffset(e.GetPosition(), m_canvas->GetTestCamY());
            });
        m_toolsPanel->SpnCtrl_YCameraMovement->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SetTestCamOffset(m_canvas->GetTestCamX(), e.GetPosition());
            });
        m_toolsPanel->Btn_ResetCamera->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (!m_canvas) return;
            m_canvas->SetTestCamOffset(0, 0);
            });

        // 6. Grid & snap controls
        m_toolsPanel->ChcB_ShowGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SetGridShown(e.IsChecked());
            SyncToolsUI();
            });
        m_toolsPanel->ChcB_SnapGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SetSnapEnabled(e.IsChecked());
            SyncToolsUI();
            });
        m_toolsPanel->Sld_GridSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            m_canvas->SetGridSize(e.GetInt());
            });
    }

    // Wire canvas selection, modification, camera-offset, and history callbacks
    if (m_canvas) {
        m_canvas->cb_SelectionChanged = [this]() {
            if (!m_isUpdatingUI) {
                SyncToolsUI();
                if (m_pg) BuildPropertyGrid(m_pg);
            }
            };

        m_canvas->cb_LayersChanged = [this]() {
            UpdateTitleDirtyState();
            if (!m_isUpdatingUI) {
                SyncToolsUI();
                if (m_pg) BuildPropertyGrid(m_pg);
            }
            };

        m_canvas->cb_CamOffsetChanged = [this]() {
            if (!m_isUpdatingUI) {
                SyncCamOffsetUI();
            }
            };

        m_canvas->cb_PushHistory = [this](const LayCanvasState& oldSt, const LayCanvasState& newSt, const std::string& desc) {
            GlobalHistory::GetInstance().AddCommand(
                std::make_shared< LayHistoryCommand >(m_canvas, oldSt, newSt, desc)
            );
            };
    }
}

LayEditor::~LayEditor() {
    HideTools();
    if (m_toolsPanel) {
        m_toolsPanel->Destroy();
        m_toolsPanel = nullptr;
    }
}

// Mounts the LAY tools panel inside the shared sidebar container, hiding any other editor's panel.
void LayEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        if (node->GetData() != m_toolsPanel) node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }
    sizer->Clear(false);
    sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);
    m_toolsPanel->Show();
    SyncToolsUI();
    m_toolsContainer->Layout();
    sizer->FitInside(m_toolsContainer);
}

void LayEditor::HideTools() {
    if (!m_toolsContainer || !m_toolsPanel) return;
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (sizer) {
        sizer->Detach(m_toolsPanel);
    }
    m_toolsPanel->Hide();
    m_toolsContainer->Layout();
}

// Builds centered 128x128 thumbnails for all room sprites in the content browser.
void LayEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;

    m_contentBrowser->DeleteAllItems();

    const auto& sprites = m_canvas->GetRoomSprites();
    if (sprites.empty()) {
        m_contentBrowser->AssignImageList(nullptr, wxIMAGE_LIST_NORMAL);
        return;
    }

    wxImageList* browserImages = new wxImageList(128, 128, true);
    int itemIndex = 0;

    for (size_t j = 0; j < sprites.size(); ++j) {
        const auto& sp = sprites[j];
        if (!sp.bitmap.IsOk()) continue;

        wxImage img = sp.bitmap.ConvertToImage();
        if (!img.IsOk()) continue;

        int origW = img.GetWidth();
        int origH = img.GetHeight();
        float scale = std::min(128.0f / static_cast<float>(origW), 128.0f / static_cast<float>(origH));
        if (scale > 1.0f) scale = 1.0f;

        int newW = std::max(1, static_cast<int>(origW * scale));
        int newH = std::max(1, static_cast<int>(origH * scale));
        wxImage scaledImg = (scale < 1.0f) ? img.Scale(newW, newH, wxIMAGE_QUALITY_HIGH) : img;

        wxImage paddedImg(128, 128, true);
        paddedImg.InitAlpha();
        for (int y = 0; y < 128; ++y) {
            for (int x = 0; x < 128; ++x) paddedImg.SetAlpha(x, y, 0);
        }

        int pasteX = (128 - newW) / 2;
        int pasteY = (128 - newH) / 2;
        paddedImg.Paste(scaledImg, pasteX, pasteY);
        browserImages->Add(wxBitmap(paddedImg));

        std::string shortName = std::filesystem::path(sp.def.gfxPath).filename().string();

        wxListItem item;
        item.SetId(itemIndex);
        item.SetImage(itemIndex);
        item.SetData(j);
        item.SetText(wxString::Format("[%s] #%d (Z:%d %s)",
            shortName,
            sp.def.id,
            sp.def.z,
            sp.def.vis == 0 ? L"SKR" : L"VID"));
        m_contentBrowser->InsertItem(item);

        itemIndex++;
    }

    m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);
}

// Highlights the clicked sprite (or adds a new layer for its Z-depth in Create Layer mode).
void LayEditor::OnListItemSelected(long index) {
    if (!m_contentBrowser || !m_canvas) return;
    if (index < 0 || index >= m_contentBrowser->GetItemCount()) return;

    int sprIdx = static_cast<int>(m_contentBrowser->GetItemData(index));
    m_canvas->SetHighlightedSpriteIndex(sprIdx);

    const auto& sprites = m_canvas->GetRoomSprites();
    if (sprIdx >= 0 && sprIdx < static_cast<int>(sprites.size())) {
        if (m_canvas->IsEditMode() && m_canvas->GetToolMode() == 1) {
            m_canvas->AddNewLayer(sprites[sprIdx].def.z);
            m_canvas->SetFocus();
            return;
        }

        int layIdx = m_canvas->FindExactLayerIndex(sprites[sprIdx].def.z);
        if (layIdx >= 0) {
            m_canvas->SelectLayerByIndex(layIdx);
        }
        else {
            m_canvas->SelectLayerByIndex(-1);
            SyncToolsUI();
        }
    }
    m_canvas->SetFocus();
}

// Synchronizes all sidebar controls (tool modes, layer checklist, spinboxes, sprite Z-list, camera test, grid).
void LayEditor::SyncToolsUI() {
    if (!m_toolsPanel || !m_canvas) return;
    m_isUpdatingUI = true;

    bool isEdit = m_canvas->IsEditMode();
    bool noCamTest = !m_canvas->IsCameraTestEnabled();
    int selIdx = m_canvas->GetSelectedLayerIndex();
    const auto& scene = m_canvas->GetScene();
    const auto& sprites = m_canvas->GetRoomSprites();
    bool hasSel = (selIdx >= 0 && selIdx < static_cast<int>(scene.layers.size()));

    // 1. Tool mode radio buttons
    m_toolsPanel->RdBtn_SelectLayer->Enable(isEdit && noCamTest);
    m_toolsPanel->RdBtn_CreateLayer->Enable(isEdit && noCamTest);
    m_toolsPanel->RdBtn_SelectLayer->SetValue(m_canvas->GetToolMode() == 0);
    m_toolsPanel->RdBtn_CreateLayer->SetValue(m_canvas->GetToolMode() == 1);

    // 2. Layers checklistbox
    m_toolsPanel->ChCLst_Layers->Freeze();
    m_toolsPanel->ChCLst_Layers->Clear();
    for (size_t i = 0; i < scene.layers.size(); ++i) {
        const auto& lay = scene.layers[i];
        int matchCount = 0;
        for (const auto& sp : sprites) {
            if (m_canvas->FindExactLayerIndex(sp.def.z) == static_cast<int>(i)) {
                matchCount++;
            }
        }
        wxString itemText = wxString::Format(
            L"[%zu] Z <= %d | Scale [%.2f, %.2f] (%d spr.)",
            i, lay.thresholdId, lay.scaleX, lay.scaleY, matchCount
        );
        unsigned int pos = m_toolsPanel->ChCLst_Layers->Append(itemText);
        m_toolsPanel->ChCLst_Layers->Check(pos, lay.isVisible);
    }
    if (hasSel) {
        m_toolsPanel->ChCLst_Layers->SetSelection(selIdx);
    }
    else {
        m_toolsPanel->ChCLst_Layers->SetSelection(wxNOT_FOUND);
    }
    m_toolsPanel->ChCLst_Layers->Thaw();
    m_toolsPanel->Btn_RemoveLayer->Enable(isEdit && noCamTest && hasSel);

    // 3. Layer properties spin controls
    m_toolsPanel->SpnCtrl_ZOrderTreshold->Enable(isEdit && noCamTest && hasSel);
    m_toolsPanel->SpnCtrl_XScroll->Enable(isEdit && hasSel);
    m_toolsPanel->SpnCtrl_YScroll->Enable(isEdit && hasSel);
    if (hasSel) {
        const auto& lay = scene.layers[selIdx];
        m_toolsPanel->SpnCtrl_ZOrderTreshold->SetValue(lay.thresholdId);
        m_toolsPanel->SpnCtrl_XScroll->SetValue(lay.scaleX);
        m_toolsPanel->SpnCtrl_YScroll->SetValue(lay.scaleY);
    }
    else {
        m_toolsPanel->SpnCtrl_ZOrderTreshold->SetValue(0);
        m_toolsPanel->SpnCtrl_XScroll->SetValue(0.0);
        m_toolsPanel->SpnCtrl_YScroll->SetValue(0.0);
    }

    // 4. Room sprites Z-order list (front-to-back)
    if (m_toolsPanel->LstB_SpriteList) {
        unsigned int expectedRows = static_cast<unsigned int>(sprites.size());
        bool rebuildRows = (m_toolsPanel->LstB_SpriteList->GetCount() != expectedRows);

        m_toolsPanel->LstB_SpriteList->Freeze();
        if (rebuildRows) {
            m_toolsPanel->LstB_SpriteList->Clear();
        }

        unsigned int row = 0;
        int highlightedSpr = m_canvas->GetHighlightedSpriteIndex();
        int rowToSelect = wxNOT_FOUND;

        for (int j = static_cast<int>(sprites.size()) - 1; j >= 0; --j) {
            const auto& sp = sprites[j];
            int matchIdx = m_canvas->FindExactLayerIndex(sp.def.z);

            wxString layText = (matchIdx >= 0)
                ? wxString::Format(L"Vrstva [%d] (%.2f, %.2f)", matchIdx, scene.layers[matchIdx].scaleX, scene.layers[matchIdx].scaleY)
                : wxString(L"Pevné 1:1");

            wxString prefix = (matchIdx >= 0 && matchIdx == selIdx) ? L"▶ " : L"   ";
            wxString itemStr = wxString::Format(
                L"%sSPR #%d | Z: %d | %s | %s",
                prefix,
                sp.def.id,
                sp.def.z,
                (sp.def.vis == 0 ? L"Skrytý" : L"Viditelný"),
                layText
            );

            if (rebuildRows) {
                m_toolsPanel->LstB_SpriteList->Append(itemStr, reinterpret_cast<void*>(static_cast<intptr_t>(j)));
            }
            else if (m_toolsPanel->LstB_SpriteList->GetString(row) != itemStr) {
                m_toolsPanel->LstB_SpriteList->SetString(row, itemStr);
                m_toolsPanel->LstB_SpriteList->SetClientData(row, reinterpret_cast<void*>(static_cast<intptr_t>(j)));
            }

            if (j == highlightedSpr) {
                rowToSelect = static_cast<int>(row);
            }
            row++;
        }

        m_toolsPanel->LstB_SpriteList->SetSelection(rowToSelect);
        m_toolsPanel->LstB_SpriteList->Thaw();
    }
    m_toolsPanel->ChB_ShowAll->SetValue(m_canvas->IsShowingHiddenSprites());

    // 5. Camera test controls
    bool camControlsEnabled = isEdit && m_canvas->IsCameraTestEnabled();
    m_toolsPanel->SpnCtrl_XCameraMovement->Enable(camControlsEnabled);
    m_toolsPanel->SpnCtrl_YCameraMovement->Enable(camControlsEnabled);
    m_toolsPanel->Btn_ResetCamera->Enable(camControlsEnabled);
    m_toolsPanel->SpnCtrl_XCameraMovement->SetValue(m_canvas->GetTestCamX());
    m_toolsPanel->SpnCtrl_YCameraMovement->SetValue(m_canvas->GetTestCamY());

    // 6. Grid & snap controls
    m_toolsPanel->ChcB_ShowGrid->Enable(isEdit);
    m_toolsPanel->ChcB_SnapGrid->Enable(isEdit);
    m_toolsPanel->Sld_GridSize->Enable(isEdit);
    m_toolsPanel->ChcB_ShowGrid->SetValue(m_canvas->IsGridShown());
    m_toolsPanel->ChcB_SnapGrid->SetValue(m_canvas->IsSnapEnabled());
    m_toolsPanel->Sld_GridSize->SetValue(m_canvas->GetGridSize());

    m_isUpdatingUI = false;
}

// Updates camera test X/Y values in both the sidebar and PropertyGrid without rebuilding them.
void LayEditor::SyncCamOffsetUI() {
    if (!m_canvas) return;
    m_isUpdatingUI = true;

    int camX = m_canvas->GetTestCamX();
    int camY = m_canvas->GetTestCamY();

    if (m_toolsPanel) {
        if (m_toolsPanel->SpnCtrl_XCameraMovement->GetValue() != camX) {
            m_toolsPanel->SpnCtrl_XCameraMovement->SetValue(camX);
        }
        if (m_toolsPanel->SpnCtrl_YCameraMovement->GetValue() != camY) {
            m_toolsPanel->SpnCtrl_YCameraMovement->SetValue(camY);
        }
    }

    if (m_pg) {
        if (wxPGProperty* pX = m_pg->GetProperty("lay_test_cam_x")) {
            pX->SetValueFromInt(camX);
        }
        if (wxPGProperty* pY = m_pg->GetProperty("lay_test_cam_y")) {
            pY->SetValueFromInt(camY);
        }
    }

    m_isUpdatingUI = false;
}

void LayEditor::UpdateTitleDirtyState() {
    if (!m_titleLabel || !m_canvas) return;

    wxString label = m_titleLabel->GetLabel();
    bool isDirty = m_canvas->HasUnsavedChanges();

    if (isDirty && !label.EndsWith(" *")) {
        m_titleLabel->SetLabel(label + " *");
    }
    else if (!isDirty && label.EndsWith(" *")) {
        m_titleLabel->SetLabel(label.Left(label.Length() - 2));
    }
}

void LayEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;
    m_editRoot = editRoot;

    std::filesystem::path dataPath = editRoot / relativePath;
    if (m_projectManager) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
        if (std::filesystem::exists(editedPath)) {
            dataPath = editedPath;
        }
    }

    m_fileName = dataPath.filename().string();

    if (m_statusBar) m_statusBar->SetStatusText(L"Načítání paralaxních vrstev (.lay)...");
    m_canvas->LoadLayFile(dataPath, editRoot);
    UpdateTitleDirtyState();
    SyncToolsUI();
    PopulateContentBrowser();

    int count = m_canvas->GetScene().layerCount;
    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"LAY soubor načten: %s (Nalezeno %d vrstev).", m_fileName, count));
    }
}

void LayEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
}

// Routes shared main-toolbar actions (Edit Mode + notebook tab switch, Select/Create tools, Delete, Save).
void LayEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    switch (action) {
    case EditorAction::ToggleEditMode: {
        bool newEditState = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(newEditState);
        SyncToolsUI();
        if (m_pg) BuildPropertyGrid(m_pg);

        if (m_toolsContainer) {
            wxWindow* toolPage = m_toolsContainer->GetParent();
            wxWindow* current = toolPage;
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    if (newEditState) {
                        for (size_t i = 0; i < book->GetPageCount(); ++i) {
                            if (book->GetPage(i) == toolPage || book->GetPageText(i) == L"Nástroje") {
                                book->SetSelection(i);
                                break;
                            }
                        }
                    }
                    else {
                        book->SetSelection(0);
                    }
                    break;
                }
                current = current->GetParent();
            }
        }
        break;
    }

    case EditorAction::ToolSelect:
        if (m_canvas->IsEditMode() && !m_canvas->IsCameraTestEnabled()) {
            SetToolMode(0);
        }
        break;

    case EditorAction::ToolDrawPoly:
        if (m_canvas->IsEditMode() && !m_canvas->IsCameraTestEnabled()) {
            SetToolMode(1);
        }
        break;

    case EditorAction::AddString:
        if (m_canvas->IsEditMode() && !m_canvas->IsCameraTestEnabled()) {
            SetToolMode(1);
        }
        break;

    case EditorAction::DeleteSelected:
        DeleteLayer();
        break;

    case EditorAction::SaveMemory:
        Save();
        break;

    default:
        break;
    }
}

bool LayEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

void LayEditor::SetToolMode(int mode) {
    if (!m_canvas || !m_canvas->IsEditMode()) return;
    m_canvas->SetToolMode(mode);
    SyncToolsUI();
}

void LayEditor::ToggleCameraTest() {
    if (!m_canvas || !m_canvas->IsEditMode()) return;
    m_canvas->SetCameraTestEnabled(!m_canvas->IsCameraTestEnabled());
    SyncToolsUI();
    if (m_pg) BuildPropertyGrid(m_pg);
}

void LayEditor::AddRecord() {
    if (!m_canvas) return;
    if (!m_canvas->IsEditMode()) {
        wxMessageBox(L"Pro přidání vrstvy nejprve zapněte Režim úprav.", L"Info", wxOK | wxICON_INFORMATION);
        return;
    }
    m_canvas->AddNewLayer(-1);
}

void LayEditor::DeleteLayer() {
    if (!m_canvas || !m_canvas->IsEditMode()) return;
    m_canvas->DeleteSelectedLayer();
}

void LayEditor::ToggleGrid() {
    if (!m_canvas) return;
    m_canvas->SetGridShown(!m_canvas->IsGridShown());
    SyncToolsUI();
}

void LayEditor::ToggleSnap() {
    if (!m_canvas) return;
    m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled());
    SyncToolsUI();
}

// Encodes the LAY scene to Edited/, records the DB flag, exits Edit Mode, and returns to the Properties tab.
bool LayEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager || m_relativePath.empty()) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (LayEncoder::EncodeToFile(m_canvas->GetScene(), savePath)) {
        m_projectManager->SaveLayModification(m_relativePath, "1");
        m_canvas->MarkSaved();

        m_canvas->SetEditMode(false);
        UpdateTitleDirtyState();
        SyncToolsUI();

        if (m_pg) BuildPropertyGrid(m_pg);

        if (m_toolsContainer) {
            wxWindow* current = m_toolsContainer->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    book->SetSelection(0);
                    break;
                }
                current = current->GetParent();
            }
        }

        if (m_statusBar) {
            m_statusBar->SetStatusText(silent ? L"Auto-Save: LAY uložen." : L"LAY změny úspěšně uloženy (Režim úprav vypnut).");
        }
        if (!silent) {
            wxMessageBox(wxString::Format(L"Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()), L"Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }

    wxMessageBox(L"Nepodařilo se zapsat fyzický LAY soubor!", L"Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

// Deletes the Edited .lay file and DB record, clears undo history, reloads the original file, and returns to Properties.
void LayEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;

    int answer = wxMessageBox(L"Opravdu chcete obnovit původní LAY soubor a smazat záznam z databáze?", L"Obnova", wxYES_NO | wxICON_WARNING);
    if (answer == wxYES) {
        m_projectManager->ClearLayModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::error_code ec;
            std::filesystem::remove(editedPath, ec);
        }

        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

        if (m_canvas) m_canvas->SetEditMode(false);
        UpdateTitleDirtyState();
        SyncToolsUI();

        if (m_pg) BuildPropertyGrid(m_pg);

        if (m_toolsContainer) {
            wxWindow* current = m_toolsContainer->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    book->SetSelection(0);
                    break;
                }
                current = current->GetParent();
            }
        }

        wxMessageBox(L"Soubor .lay byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Populates the PropertyGrid with file metadata, camera test offsets, per-layer parallax parameters, and sprite Z-order overview.
void LayEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas || !pg) return;
    m_pg = pg;
    m_isUpdatingUI = true;

    pg->Clear();

    const auto& scene = m_canvas->GetScene();
    const auto& sprites = m_canvas->GetRoomSprites();
    bool isEdit = m_canvas->IsEditMode();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory(L"Vlastnosti LAY (Paralaxa místnosti)", "Cat_LAY"));
    pg->AppendIn(catBase, new wxStringProperty(L"Zdrojový soubor", "lay_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty(L"Hlavička", "lay_hdr", scene.header))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty(L"Počet vrstev", "lay_count", scene.layerCount))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty(L"Test Kamery X (Posun)", "lay_test_cam_x", m_canvas->GetTestCamX()));
    pg->AppendIn(catBase, new wxIntProperty(L"Test Kamery Y (Posun)", "lay_test_cam_y", m_canvas->GetTestCamY()));

    for (size_t i = 0; i < scene.layers.size(); ++i) {
        const auto& lay = scene.layers[i];
        bool isSel = (static_cast<int>(i) == m_canvas->GetSelectedLayerIndex());

        wxString matchedSpritesStr;
        int matchCount = 0;
        for (const auto& sp : sprites) {
            if (m_canvas->FindExactLayerIndex(sp.def.z) == static_cast<int>(i)) {
                if (!matchedSpritesStr.empty()) matchedSpritesStr += L", ";
                matchedSpritesStr += wxString::Format(L"#%d (Z=%d)", sp.def.id, sp.def.z);
                matchCount++;
            }
        }
        if (matchedSpritesStr.empty()) matchedSpritesStr = L"Žádné sprity v této Z hladině";

        wxString catTitle = wxString::Format(
            L"%sVrstva [%d] — Hranice Z <= %d (%d spritů)",
            isSel ? L"▶ " : L"",
            static_cast<int>(i),
            lay.thresholdId,
            matchCount
        );
        wxPGProperty* catLayer = pg->Append(new wxPropertyCategory(catTitle, wxString::Format("Cat_Lay_%d", static_cast<int>(i))));

        pg->AppendIn(catLayer, new wxBoolProperty(
            L"Zobrazit vrstvu (Editor)",
            wxString::Format("lay_vis_%d", static_cast<int>(i)),
            lay.isVisible
        ))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);

        pg->AppendIn(catLayer, new wxIntProperty(
            L"ID Vrstvy (+0x00)",
            wxString::Format("lay_id_%d", static_cast<int>(i)),
            lay.layerId
        ))->ChangeFlag(wxPG_PROP_READONLY, true);

        wxPGProperty* pThresh = pg->AppendIn(catLayer, new wxIntProperty(
            L"Hranice Z-Depth (+0x0C)",
            wxString::Format("lay_thresh_%d", static_cast<int>(i)),
            lay.thresholdId
        ));
        if (!isEdit) pThresh->ChangeFlag(wxPG_PROP_READONLY, true);

        wxPGProperty* pScaleX = pg->AppendIn(catLayer, new wxFloatProperty(
            L"Paralaxa X - ScaleX (+0x04)",
            wxString::Format("lay_scalex_%d", static_cast<int>(i)),
            lay.scaleX
        ));
        if (!isEdit) pScaleX->ChangeFlag(wxPG_PROP_READONLY, true);

        wxPGProperty* pScaleY = pg->AppendIn(catLayer, new wxFloatProperty(
            L"Paralaxa Y - ScaleY (+0x08)",
            wxString::Format("lay_scaley_%d", static_cast<int>(i)),
            lay.scaleY
        ));
        if (!isEdit) pScaleY->ChangeFlag(wxPG_PROP_READONLY, true);

        pg->AppendIn(catLayer, new wxStringProperty(
            L"Ovládané .spr objekty",
            wxString::Format("lay_sprs_%d", static_cast<int>(i)),
            matchedSpritesStr
        ))->ChangeFlag(wxPG_PROP_READONLY, true);
    }

    wxPGProperty* catSprs = pg->Append(new wxPropertyCategory(
        wxString::Format(L"Přehled Z-Orderu spritů v místnosti (%zu .spr objektů)", sprites.size()),
        "Cat_Lay_Sprs"
    ));

    for (int j = static_cast<int>(sprites.size()) - 1; j >= 0; --j) {
        const auto& sp = sprites[j];
        int matchIdx = m_canvas->FindExactLayerIndex(sp.def.z);

        wxString layInfo = (matchIdx >= 0)
            ? wxString::Format(L"Vrstva [%d] (Z <= %d | Scale: %.2f, %.2f)",
                matchIdx,
                scene.layers[matchIdx].thresholdId,
                scene.layers[matchIdx].scaleX,
                scene.layers[matchIdx].scaleY)
            : wxString(L"Žádná vrstva (Pevné 1:1)");

        wxString propLabel = wxString::Format(
            L"SPR #%d — Z-Order: %d %s",
            sp.def.id,
            sp.def.z,
            (sp.def.vis == 0 ? L"(Skrytý)" : L"(Viditelný)")
        );

        pg->AppendIn(catSprs, new wxStringProperty(
            propLabel,
            wxString::Format("lay_spr_info_%d", j),
            layInfo
        ))->ChangeFlag(wxPG_PROP_READONLY, true);
    }

    m_isUpdatingUI = false;
}

// Applies PropertyGrid edits (camera test offsets, layer visibility, threshold, ScaleX/ScaleY) to the canvas.
void LayEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas || m_isUpdatingUI) return;

    wxPGProperty* prop = event.GetProperty();
    if (!prop) return;

    wxString name = prop->GetName();

    if (name == "lay_test_cam_x") {
        m_canvas->SetTestCamOffset(prop->GetValue().GetLong(), m_canvas->GetTestCamY());
        return;
    }
    if (name == "lay_test_cam_y") {
        m_canvas->SetTestCamOffset(m_canvas->GetTestCamX(), prop->GetValue().GetLong());
        return;
    }

    wxString rest;
    if (name.StartsWith("lay_vis_", &rest)) {
        m_canvas->SetLayerVisibilityByIndex(wxAtoi(rest), prop->GetValue().GetBool());
    }
    else if (name.StartsWith("lay_thresh_", &rest)) {
        m_canvas->SetLayerThresholdByIndex(wxAtoi(rest), prop->GetValue().GetLong());
    }
    else if (name.StartsWith("lay_scalex_", &rest)) {
        m_canvas->SetLayerScaleXByIndex(wxAtoi(rest), static_cast<float>(prop->GetValue().GetDouble()));
    }
    else if (name.StartsWith("lay_scaley_", &rest)) {
        m_canvas->SetLayerScaleYByIndex(wxAtoi(rest), static_cast<float>(prop->GetValue().GetDouble()));
    }
}