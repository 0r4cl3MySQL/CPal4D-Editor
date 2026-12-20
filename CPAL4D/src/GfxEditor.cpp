#include "GfxEditor.h"
#include "GfxDecoder.h"
#include "GfxEncoder.h"
#include "GlobalHistory.h"
#include "GfxToolSelect.h"
#include <wx/filedlg.h>
#include <wx/dirdlg.h>
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <algorithm>
#include <wx/numdlg.h>
#include <wx/dialog.h>
#include <wx/clrpicker.h>
#include <wx/colordlg.h>
#include <cstring>

// Compact dark-mode RGB slider + HEX color picker panel with a clickable swatch that opens wxColourDialog.
class GfxCustomColorPicker : public wxPanel {
public:
    wxColour m_color;
    std::function<void(wxColour)> cb_OnColorChanged;

    wxPanel* m_preview;
    wxSlider* m_rSlider;
    wxSlider* m_gSlider;
    wxSlider* m_bSlider;
    wxTextCtrl* m_hexInput;
    bool m_isUpdating = false;

    GfxCustomColorPicker(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
        bool isDark = wxSystemSettings::GetAppearance().IsDark();
        SetBackgroundColour(isDark ? wxColour(45, 45, 48) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));
        m_color = *wxWHITE;

        wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

        // 1. Clickable color preview swatch
        m_preview = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxSize(-1, 50), wxBORDER_SIMPLE);
        m_preview->SetBackgroundColour(m_color);
        m_preview->Bind(wxEVT_LEFT_DOWN, &GfxCustomColorPicker::OnPreviewClicked, this);
        m_preview->SetToolTip(L"Klikněte pro otevření pokročilého výběru barev");
        mainSizer->Add(m_preview, 0, wxEXPAND | wxALL, 8);

        // 2. RGB channel sliders
        auto addSlider = [&](wxString name, wxSlider*& sl, wxColour col) {
            wxBoxSizer* row = new wxBoxSizer(wxHORIZONTAL);
            wxStaticText* label = new wxStaticText(this, wxID_ANY, name, wxDefaultPosition, wxSize(20, -1));
            label->SetForegroundColour(col);
            wxFont font = label->GetFont(); font.MakeBold(); label->SetFont(font);
            row->Add(label, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 5);

            sl = new wxSlider(this, wxID_ANY, 255, 0, 255, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
            row->Add(sl, 1, wxEXPAND);
            mainSizer->Add(row, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

            sl->Bind(wxEVT_SLIDER, &GfxCustomColorPicker::OnSliderChanged, this);
            };

        addSlider(L"R", m_rSlider, wxColour(255, 80, 80));
        addSlider(L"G", m_gSlider, wxColour(80, 255, 80));
        addSlider(L"B", m_bSlider, wxColour(80, 150, 255));

        // 3. 6-digit HEX input
        wxBoxSizer* hexRow = new wxBoxSizer(wxHORIZONTAL);
        wxStaticText* hexLabel = new wxStaticText(this, wxID_ANY, L"HEX: #");
        hexLabel->SetForegroundColour(isDark ? *wxWHITE : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
        hexRow->Add(hexLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 5);

        m_hexInput = new wxTextCtrl(this, wxID_ANY, "FFFFFF", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
        m_hexInput->SetBackgroundColour(isDark ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));
        m_hexInput->SetForegroundColour(isDark ? *wxWHITE : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
        hexRow->Add(m_hexInput, 1, wxEXPAND);
        mainSizer->Add(hexRow, 0, wxEXPAND | wxALL, 8);

        m_hexInput->Bind(wxEVT_TEXT, &GfxCustomColorPicker::OnHexChanged, this);

        SetSizer(mainSizer);
    }

    void OnPreviewClicked(wxMouseEvent& e) {
        wxColourData data;
        data.SetChooseFull(true);
        data.SetColour(m_color);
        wxColourDialog dialog(this, &data);
        if (dialog.ShowModal() == wxID_OK) {
            SetColor(dialog.GetColourData().GetColour(), true);
        }
    }

    void OnSliderChanged(wxCommandEvent& e) {
        if (m_isUpdating) return;
        SetColor(wxColour(m_rSlider->GetValue(), m_gSlider->GetValue(), m_bSlider->GetValue()), false);
    }

    void OnHexChanged(wxCommandEvent& e) {
        if (m_isUpdating) return;
        wxString hex = m_hexInput->GetValue();
        if (hex.Length() == 6) {
            long r, g, b;
            if (hex.Mid(0, 2).ToLong(&r, 16) && hex.Mid(2, 2).ToLong(&g, 16) && hex.Mid(4, 2).ToLong(&b, 16)) {
                SetColor(wxColour(r, g, b), false);
            }
        }
    }

    void SetColor(wxColour c, bool updateInputs = true) {
        m_color = c;
        m_preview->SetBackgroundColour(m_color);
        m_preview->Refresh();
        if (updateInputs) {
            m_isUpdating = true;
            m_rSlider->SetValue(c.Red());
            m_gSlider->SetValue(c.Green());
            m_bSlider->SetValue(c.Blue());
            m_hexInput->ChangeValue(c.GetAsString(wxC2S_HTML_SYNTAX).Mid(1));
            m_isUpdating = false;
        }
        if (cb_OnColorChanged) cb_OnColorChanged(m_color);
    }
};

// Generic lambda-backed undo/redo command for GFX layer, frame, offset, and selection edits.
class GfxEditCommand : public ICommand {
private:
    std::function< void() > m_undo;
    std::function< void() > m_execute;
    std::string m_desc;
public:
    GfxEditCommand(std::string desc, std::function< void() > undo, std::function< void() > execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "GFX Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Initializes the GFX tools panel, layer list (with drag-and-drop reordering and lock toggles),
// raster tool controls, custom color picker, and bidirectional canvas callbacks.
GfxEditor::GfxEditor(
    GfxCanvas* canvas,
    wxListCtrl* browser,
    wxStatusBar* statusBar,
    ProjectManager* pm,
    wxStaticText* titleLabel,
    wxScrolledWindow* toolsContainer
)
    : m_canvas(canvas)
    , m_contentBrowser(browser)
    , m_statusBar(statusBar)
    , m_projectManager(pm)
    , m_titleLabel(titleLabel)
    , m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_toolsPanel = new P_GfxToolsPanel(m_toolsContainer);
        m_toolsPanel->Hide();

        m_toolsPanel->LstCtrl_Layers->SetDoubleBuffered(true);
        m_toolsPanel->LstCtrl_Layers->InsertColumn(0, L"Název vrstvy", wxLIST_FORMAT_LEFT, 180);

        // Auto-fit single layer column to the full client width
        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_SIZE, [](wxSizeEvent& e) {
            wxListCtrl* list = static_cast<wxListCtrl*>(e.GetEventObject());
            if (list && list->GetColumnCount() > 0) {
                list->SetColumnWidth(0, list->GetClientSize().GetWidth());
            }
            e.Skip();
            });

        m_toolsPanel->Bind(wxEVT_UPDATE_UI, [](wxUpdateUIEvent& e) {});

        // Grid overlay & snap controls
        m_toolsPanel->ChcB_ShowGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetShowGrid(e.IsChecked());
            });

        m_toolsPanel->ChcB_SnapGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetSnapToGrid(e.IsChecked());
            });
        m_toolsPanel->Sld_GridSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetGridSize(e.GetInt());
            });

        // Layer visibility checkboxes (displayed in reverse stack order: top layer first)
        m_toolsPanel->LstCtrl_Layers->SetDoubleBuffered(true);
        m_toolsPanel->LstCtrl_Layers->EnableCheckBoxes(true);

        auto toggleVisibility = [this](wxListEvent& e, bool visible) {
            int item = e.GetIndex();
            int realIdx = (m_layers.size() - 1) - item;
            if (realIdx >= 0 && realIdx < m_layers.size()) {
                m_layers[realIdx].isVisible = visible;
                if (m_canvas && !m_frames.empty()) {
                    m_canvas->SetLayers(m_layers, m_activeLayerIdx, m_frames[m_selectedFrameIdx].GetWidth(), m_frames[m_selectedFrameIdx].GetHeight());
                    FlattenLayersToCurrentFrame();
                    UpdateContentBrowserFrame(m_selectedFrameIdx);
                }
            }
            };
        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_LIST_ITEM_CHECKED, [toggleVisibility](wxListEvent& e) { toggleVisibility(e, true); });
        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_LIST_ITEM_UNCHECKED, [toggleVisibility](wxListEvent& e) { toggleVisibility(e, false); });

        // Layer stack buttons (Add, Remove, Merge, Move Up/Down)
        m_toolsPanel->Btn_AddLayer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AddLayer(); });
        m_toolsPanel->Btn_RemoveLayer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteLayer(); });
        m_toolsPanel->Btn_MergeLayer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { MergeSelectedLayers(); });

        m_toolsPanel->Btn_MoveUpLayer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (m_layers.empty() || m_activeLayerIdx == 0 || m_activeLayerIdx >= static_cast<int>(m_layers.size()) - 1) return;
            if (m_layers[m_activeLayerIdx].isLocked || m_layers[m_activeLayerIdx + 1].isLocked) {
                wxMessageBox(L"Přesun zrušen: Vybraná nebo cílová vrstva je uzamčena!", L"Uzamčená vrstva", wxICON_WARNING);
                return;
            }

            auto oldLayers = m_layers;
            auto oldIdx = m_activeLayerIdx;
            auto newLayers = m_layers;
            std::swap(newLayers[oldIdx], newLayers[oldIdx + 1]);
            int newIdx = oldIdx + 1;

            auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Přesun vrstvy nahoru", undo, execute));
            });

        m_toolsPanel->Btn_MoveDownLayer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (m_layers.empty() || m_activeLayerIdx <= 0) return;
            if (m_layers[m_activeLayerIdx].isLocked || m_layers[m_activeLayerIdx - 1].isLocked) {
                wxMessageBox(L"Přesun zrušen: Vybraná nebo cílová vrstva je uzamčena!", L"Uzamčená vrstva", wxICON_WARNING);
                return;
            }

            auto oldLayers = m_layers;
            auto oldIdx = m_activeLayerIdx;
            auto newLayers = m_layers;
            std::swap(newLayers[oldIdx], newLayers[oldIdx - 1]);
            int newIdx = oldIdx - 1;

            auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Přesun vrstvy dolů", undo, execute));
            });

        // Double-clicking a layer row toggles its locked state
        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent& e) {
            int item = e.GetIndex();
            m_toolsPanel->CallAfter([this, item]() {
                if (item >= 0 && item < m_toolsPanel->LstCtrl_Layers->GetItemCount()) {
                    int realIdx = static_cast<int>(m_layers.size() - 1) - item;
                    if (realIdx >= 0 && realIdx < static_cast<int>(m_layers.size())) {
                        m_layers[realIdx].isLocked = !m_layers[realIdx].isLocked;
                        wxString prefix = L"    ";
                        if (m_layers[realIdx].isLocked) {
                            prefix = wxString::FromUTF8("\xF0\x9F\x94\x92 ");
                        }
                        m_toolsPanel->LstCtrl_Layers->SetItemText(item, prefix + m_layers[realIdx].name);

                        if (m_canvas && !m_frames.empty()) {
                            m_canvas->SetLayers(m_layers, m_activeLayerIdx, m_frames[m_selectedFrameIdx].GetWidth(), m_frames[m_selectedFrameIdx].GetHeight());
                        }
                    }
                }
                });
            });

        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& e) {
            if (m_isSyncingLayers) return;
            int item = e.GetIndex();
            if (item != -1) {
                m_activeLayerIdx = static_cast<int>(m_layers.size() - 1) - item;
                if (m_canvas) m_canvas->SetActiveLayer(m_activeLayerIdx);
            }
            });

        // Drag-and-drop layer reordering with wxOverlay insertion indicator
        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& e) {
            int flags;
            long item = m_toolsPanel->LstCtrl_Layers->HitTest(e.GetPosition(), flags);
            if (flags & wxLIST_HITTEST_ONITEMSTATEICON) { e.Skip(); return; }

            if (item != wxNOT_FOUND) {
                int realIdx = static_cast<int>(m_layers.size() - 1) - item;
                if (!m_layers[realIdx].isLocked) {
                    m_draggedLayerIdx = item;
                }
                else {
                    m_draggedLayerIdx = -1;
                }
            }
            else {
                m_draggedLayerIdx = -1;
            }
            e.Skip();
            });

        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_MOTION, [this](wxMouseEvent& e) {
            if (e.Dragging() && e.LeftIsDown() && m_draggedLayerIdx != -1) {
                if (!m_toolsPanel->LstCtrl_Layers->HasCapture()) {
                    m_toolsPanel->LstCtrl_Layers->CaptureMouse();
                }

                int flags;
                long targetItem = m_toolsPanel->LstCtrl_Layers->HitTest(e.GetPosition(), flags);
                m_toolsPanel->LstCtrl_Layers->SetCursor(wxCursor(wxCURSOR_HAND));

                wxClientDC dc(m_toolsPanel->LstCtrl_Layers);
                wxDCOverlay overlaydc(m_overlay, &dc);
                overlaydc.Clear();

                if (targetItem != wxNOT_FOUND && targetItem != m_draggedLayerIdx) {
                    wxRect rect;
                    m_toolsPanel->LstCtrl_Layers->GetItemRect(targetItem, rect);

                    dc.SetPen(wxPen(wxColour(0, 120, 215), 3));
                    int lineY = (targetItem > m_draggedLayerIdx) ? rect.GetBottom() : rect.GetTop();

                    dc.DrawLine(rect.GetLeft(), lineY, rect.GetRight(), lineY);
                    dc.DrawLine(rect.GetLeft(), lineY - 4, rect.GetLeft(), lineY + 5);
                    dc.DrawLine(rect.GetRight(), lineY - 4, rect.GetRight(), lineY + 5);
                }

                wxString dragText = m_toolsPanel->LstCtrl_Layers->GetItemText(m_draggedLayerIdx);
                wxSize textSize = dc.GetTextExtent(dragText);
                int boxX = e.GetPosition().x + 15;
                int boxY = e.GetPosition().y + 15;

                dc.SetBrush(wxBrush(wxColour(50, 50, 55)));
                dc.SetPen(wxPen(wxColour(100, 100, 105), 1));
                dc.DrawRectangle(boxX, boxY, textSize.GetWidth() + 20, textSize.GetHeight() + 10);
                dc.SetTextForeground(*wxWHITE);
                dc.DrawText(dragText, boxX + 10, boxY + 5);

                return;
            }
            e.Skip();
            });

        m_toolsPanel->LstCtrl_Layers->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& e) {
            if (m_toolsPanel->LstCtrl_Layers->HasCapture()) {
                m_toolsPanel->LstCtrl_Layers->ReleaseMouse();
                m_toolsPanel->LstCtrl_Layers->SetCursor(wxNullCursor);

                {
                    wxClientDC dc(m_toolsPanel->LstCtrl_Layers);
                    wxDCOverlay overlaydc(m_overlay, &dc);
                    overlaydc.Clear();
                }
                m_overlay.Reset();

                if (m_draggedLayerIdx != -1) {
                    int flags;
                    long targetItem = m_toolsPanel->LstCtrl_Layers->HitTest(e.GetPosition(), flags);

                    if (targetItem != wxNOT_FOUND && targetItem != m_draggedLayerIdx) {
                        int realDragged = static_cast<int>(m_layers.size() - 1) - m_draggedLayerIdx;
                        int realTarget = static_cast<int>(m_layers.size() - 1) - targetItem;

                        if (m_layers[realTarget].isLocked) {
                            wxMessageBox(L"Cílová vrstva je uzamčena! Nelze sem přesouvat.", L"Uzamčená vrstva", wxICON_WARNING);
                        }
                        else if (m_layers[realTarget].isLocked) {
                            wxMessageBox(L"Cílová vrstva je uzamčena! Nelze sem přesouvat.", L"Uzamčená vrstva", wxICON_WARNING);
                        }
                        else {
                            auto oldLayers = m_layers;
                            auto oldIdx = m_activeLayerIdx;

                            auto newLayers = m_layers;
                            GfxLayer layerToMove = newLayers[realDragged];
                            newLayers.erase(newLayers.begin() + realDragged);
                            if (realTarget > realDragged) realTarget--;
                            newLayers.insert(newLayers.begin() + realTarget, layerToMove);
                            int newIdx = realTarget;

                            auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
                            auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
                            execute();
                            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Přesun vrstvy (Drag & Drop)", undo, execute));
                        }
                    }
                    m_draggedLayerIdx = -1;
                }
                return;
            }
            m_draggedLayerIdx = -1;
            e.Skip();
            });

        // Layer alignment buttons
        m_toolsPanel->BtnP_AllignHLeft->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(1); });
        m_toolsPanel->BtnP_AllignHCenter->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(2); });
        m_toolsPanel->BtnP_AllignHRight->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(3); });
        m_toolsPanel->BtnP_AllignVTop->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(4); });
        m_toolsPanel->BtnP_AllignVCenter->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(5); });
        m_toolsPanel->BtnP_AllignVBottom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(6); });
        m_toolsPanel->BtnP_AllignCenterAll->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AlignActiveLayer(7); });

        // Brush, Eraser, Clone Stamp, Healing Brush, Eyedropper, and Flood Fill controls
        m_toolsPanel->ChC_BrushType->Clear();
        m_toolsPanel->ChC_BrushType->Append(L"Kruh");
        m_toolsPanel->ChC_BrushType->Append(L"Čtverec");
        m_toolsPanel->ChC_BrushType->Append(L"Obdélník");
        m_toolsPanel->ChC_BrushType->Append(L"Trojúhelník");
        m_toolsPanel->ChC_BrushType->SetSelection(0);

        m_toolsPanel->ChC_EraseBrushType->Clear();
        m_toolsPanel->ChC_EraseBrushType->Append(L"Kruh");
        m_toolsPanel->ChC_EraseBrushType->Append(L"Čtverec");
        m_toolsPanel->ChC_EraseBrushType->Append(L"Obdélník");
        m_toolsPanel->ChC_EraseBrushType->Append(L"Trojúhelník");
        m_toolsPanel->ChC_EraseBrushType->SetSelection(0);

        m_toolsPanel->ChC_EraseBrushType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushType(e.GetSelection());
            });
        m_toolsPanel->Sld_EraseBrushSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushSize(e.GetInt());
            });
        m_toolsPanel->Sld_EraseBrushHardness->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushHardness(e.GetInt());
            });
        m_toolsPanel->Sld_EraseBrushOpacity->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushOpacity(e.GetInt());
            });

        m_toolsPanel->ChC_CloneBrushType->Clear();
        m_toolsPanel->ChC_CloneBrushType->Append(L"Kruh");
        m_toolsPanel->ChC_CloneBrushType->Append(L"Čtverec");
        m_toolsPanel->ChC_CloneBrushType->Append(L"Obdélník");
        m_toolsPanel->ChC_CloneBrushType->Append(L"Trojúhelník");
        m_toolsPanel->ChC_CloneBrushType->SetSelection(0);

        m_toolsPanel->ChC_CloneBrushType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushType(e.GetSelection());
            });
        m_toolsPanel->Sld_CloneBrushSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushSize(e.GetInt());
            });
        m_toolsPanel->Sld_CloneBrushHardness->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushHardness(e.GetInt());
            });
        m_toolsPanel->Sld_CloneBrushOpacity->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushOpacity(e.GetInt());
            });

        m_toolsPanel->ChC_HealType->Clear();
        m_toolsPanel->ChC_HealType->Append(L"Bodový štětec");
        m_toolsPanel->ChC_HealType->Append(L"Retuše (Alt+Click)");
        m_toolsPanel->ChC_HealType->SetSelection(0);

        m_toolsPanel->ChC_HealBrushType->Clear();
        m_toolsPanel->ChC_HealBrushType->Append(L"Kruh");
        m_toolsPanel->ChC_HealBrushType->Append(L"Čtverec");
        m_toolsPanel->ChC_HealBrushType->Append(L"Obdélník");
        m_toolsPanel->ChC_HealBrushType->Append(L"Trojúhelník");
        m_toolsPanel->ChC_HealBrushType->SetSelection(0);

        m_toolsPanel->ChC_HealType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetHealType(e.GetSelection());
            });
        m_toolsPanel->ChC_HealBrushType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushType(e.GetSelection());
            });
        m_toolsPanel->Sld_HealBrushSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushSize(e.GetInt());
            });
        m_toolsPanel->Sld_HealBrushHardness->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushHardness(e.GetInt());
            });
        m_toolsPanel->Sld_HealOpacity->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushOpacity(e.GetInt());
            });

        m_toolsPanel->ChC_Matrix->SetSelection(0);
        m_toolsPanel->ChC_Matrix->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetEyedropperMatrix(e.GetSelection());
            });

        m_toolsPanel->Sld_FloodTolerance->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetFloodTolerance(e.GetInt());
            });
        m_toolsPanel->ChB_Similar->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetFloodContiguous(e.IsChecked());
            });

        if (m_canvas) {
            m_canvas->SetFloodTolerance(m_toolsPanel->Sld_FloodTolerance->GetValue());
            m_canvas->SetFloodContiguous(m_toolsPanel->ChB_Similar->GetValue());
        }

        // Mount custom RGB/HEX color picker into WP_Color
        GfxCustomColorPicker* customPicker = new GfxCustomColorPicker(m_toolsPanel->WP_Color);
        wxBoxSizer* colorSizer = new wxBoxSizer(wxVERTICAL);
        colorSizer->Add(customPicker, 1, wxEXPAND | wxALL, 0);
        m_toolsPanel->WP_Color->SetSizer(colorSizer);
        m_toolsPanel->WP_Color->Layout();

        m_toolsPanel->ChC_BrushType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushType(e.GetSelection());
            });
        m_toolsPanel->Sld_BrushSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushSize(e.GetInt());
            });
        m_toolsPanel->Sld_BrushHardness->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushHardness(e.GetInt());
            });
        m_toolsPanel->Sld_BrushOpacity->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetBrushOpacity(e.GetInt());
            });

        customPicker->cb_OnColorChanged = [this](wxColour c) {
            if (m_canvas) m_canvas->SetPrimaryColor(c);
            };

        m_canvas->cb_PrimaryColorChanged = [customPicker](wxColour c) {
            if (customPicker) customPicker->SetColor(c, true);
            };

        if (m_canvas) {
            m_canvas->SetBrushType(m_toolsPanel->ChC_BrushType->GetSelection());
            m_canvas->SetBrushSize(m_toolsPanel->Sld_BrushSize->GetValue());
            m_canvas->SetBrushHardness(m_toolsPanel->Sld_BrushHardness->GetValue());
            m_canvas->SetBrushOpacity(m_toolsPanel->Sld_BrushOpacity->GetValue());
            customPicker->SetColor(*wxWHITE, true);
        }

        // Sync brush sliders across all brush-based tool pages when adjusted via Alt+Right-Drag on canvas
        m_canvas->cb_BrushSettingsChanged = [this](int size, int hardness, int opacity) {
            if (m_toolsPanel) {
                m_toolsPanel->Sld_BrushSize->SetValue(size);
                m_toolsPanel->Sld_BrushHardness->SetValue(hardness);
                m_toolsPanel->Sld_BrushOpacity->SetValue(opacity);

                m_toolsPanel->Sld_EraseBrushSize->SetValue(size);
                m_toolsPanel->Sld_EraseBrushHardness->SetValue(hardness);
                m_toolsPanel->Sld_EraseBrushOpacity->SetValue(opacity);

                m_toolsPanel->Sld_CloneBrushSize->SetValue(size);
                m_toolsPanel->Sld_CloneBrushHardness->SetValue(hardness);
                m_toolsPanel->Sld_CloneBrushOpacity->SetValue(opacity);

                m_toolsPanel->Sld_HealBrushSize->SetValue(size);
                m_toolsPanel->Sld_HealBrushHardness->SetValue(hardness);
                m_toolsPanel->Sld_HealOpacity->SetValue(opacity);
            }
            if (m_canvas) {
                m_canvas->SetBrushSize(size);
                m_canvas->SetBrushHardness(hardness);
                m_canvas->SetBrushOpacity(opacity);
            }
            };

        // Marquee & Magic Wand selection controls and undo history callbacks
        m_toolsPanel->ChC_SelectionMode->Clear();
        m_toolsPanel->ChC_SelectionMode->Append(L"Obdélník (Shift = Čtverec)");
        m_toolsPanel->ChC_SelectionMode->Append(L"Elipsa (Shift = Kruh)");
        m_toolsPanel->ChC_SelectionMode->SetSelection(0);

        m_toolsPanel->ChC_SelectionMode->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->UpdateMarqueeMode(e.GetSelection());
            });

        m_canvas->cb_SelectionChanged = [this](bool oldHas, wxRect oldRect, bool newHas, wxRect newRect, int mode) {
            auto execute = [this, newHas, newRect, mode]() {
                if (m_canvas) { if (newHas) m_canvas->ForceSelection(newRect, mode); else m_canvas->ClearSelection(); }
                };
            auto undo = [this, oldHas, oldRect, mode]() {
                if (m_canvas) { if (oldHas) m_canvas->ForceSelection(oldRect, mode); else m_canvas->ClearSelection(); }
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Změna výběru (Marquee)", undo, execute));
            };

        m_toolsPanel->SpnCtrl_WandTolerance->Bind(wxEVT_SPINCTRL, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetWandTolerance(e.GetInt());
            });
        m_toolsPanel->ChB_OnlySimilar->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetWandContiguous(e.IsChecked());
            });

        if (m_canvas) {
            m_canvas->SetWandTolerance(m_toolsPanel->SpnCtrl_WandTolerance->GetValue());
            m_canvas->SetWandContiguous(m_toolsPanel->ChB_OnlySimilar->GetValue());
        }

        m_canvas->cb_WandSelectionChanged = [this](bool oldHas, wxImage oldMask, wxRect oldBounds, wxBitmap oldOverlay, bool newHas, wxImage newMask, wxRect newBounds, wxBitmap newOverlay) {
            auto execute = [this, newHas, newMask, newBounds, newOverlay]() {
                if (m_canvas) { if (newHas) m_canvas->ForceWandSelection(newMask, newBounds, newOverlay); else m_canvas->ClearSelection(); }
                };
            auto undo = [this, oldHas, oldMask, oldBounds, oldOverlay]() {
                if (m_canvas) { if (oldHas) m_canvas->ForceWandSelection(oldMask, oldBounds, oldOverlay); else m_canvas->ClearSelection(); }
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Změna výběru (Kouzelná hůlka)", undo, execute));
            };

        m_toolsPanel->SpnCtrl_WandTolerance->Bind(wxEVT_SPINCTRL, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetWandTolerance(e.GetInt());
            });
        m_toolsPanel->ChB_OnlySimilar->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas) m_canvas->SetWandContiguous(e.IsChecked());
            });

        if (m_canvas) {
            m_canvas->SetWandTolerance(m_toolsPanel->SpnCtrl_WandTolerance->GetValue());
            m_canvas->SetWandContiguous(m_toolsPanel->ChB_OnlySimilar->GetValue());
        }

        // Sync layer list selection when the user clicks a layer directly on the canvas
        m_canvas->cb_ActiveLayerSelectedFromCanvas = [this](int newIdx) {
            if (!m_toolsPanel) return;
            m_activeLayerIdx = newIdx;

            m_isSyncingLayers = true;
            for (int i = 0; i < m_toolsPanel->LstCtrl_Layers->GetItemCount(); i++) {
                m_toolsPanel->LstCtrl_Layers->SetItemState(i, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            }
            int listIndex = (m_layers.size() - 1) - m_activeLayerIdx;
            if (listIndex >= 0 && listIndex < m_toolsPanel->LstCtrl_Layers->GetItemCount()) {
                m_toolsPanel->LstCtrl_Layers->SetItemState(listIndex, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                m_toolsPanel->LstCtrl_Layers->EnsureVisible(listIndex);
            }
            m_isSyncingLayers = false;
            };

        // Commit layer move or raster tool pixel edits to undo history
        m_canvas->cb_LayerMoveCommit = [this](int dx, int dy) {
            if (m_layers.empty() || m_activeLayerIdx < 0 || m_activeLayerIdx >= m_layers.size()) return;

            auto oldLayers = m_layers;
            auto oldIdx = m_activeLayerIdx;

            auto newLayers = m_layers;
            newLayers[m_activeLayerIdx].x += dx;
            newLayers[m_activeLayerIdx].y += dy;

            auto execute = [this, newLayers]() { m_layers = newLayers; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Posun vrstvy (Nástroj Přesun)", undo, execute));
            };

        m_canvas->cb_LayerReplace = [this](wxImage newImg, wxBitmap newBmp, int newX, int newY, wxString desc) {
            if (m_layers.empty() || m_activeLayerIdx < 0 || m_activeLayerIdx >= m_layers.size()) return;

            auto oldLayers = m_layers;
            auto oldIdx = m_activeLayerIdx;

            auto newLayers = m_layers;
            newLayers[m_activeLayerIdx].image = newImg;
            newLayers[m_activeLayerIdx].bitmap = newBmp;
            newLayers[m_activeLayerIdx].x = newX;
            newLayers[m_activeLayerIdx].y = newY;

            auto execute = [this, newLayers]() {
                m_layers = newLayers;
                m_isDirty = true;
                UpdateTitleDirtyState();
                SyncLayersUI();
                FlattenLayersToCurrentFrame();
                UpdateContentBrowserFrame(m_selectedFrameIdx);
                };
            auto undo = [this, oldLayers, oldIdx]() {
                m_layers = oldLayers;
                m_activeLayerIdx = oldIdx;
                m_isDirty = true;
                UpdateTitleDirtyState();
                SyncLayersUI();
                FlattenLayersToCurrentFrame();
                UpdateContentBrowserFrame(m_selectedFrameIdx);
                };

            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>(desc.ToStdString(), undo, execute));
            };

        // Free Transform & Offset controls
        m_toolsPanel->Btn_ConfirmTransform->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->CommitActiveTool(); });
        m_toolsPanel->Btn_CancelTransform->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->CancelActiveTool(); });

        m_canvas->cb_ToolModeChanged = [this](int mode) {
            UpdateToolsUI();
            };

        m_canvas->cb_OffsetChanged = [this](int ox, int oy) {
            if (m_toolsPanel && !m_isUpdatingPG) {
                m_toolsPanel->SpnCtrl_XOffset->SetValue(ox);
                m_toolsPanel->SpnCtrl_YOffset->SetValue(oy);
            }
            };

        m_canvas->cb_OffsetCommit = [this](int oldOx, int oldOy, int newOx, int newOy) {
            int idx = m_selectedFrameIdx;

            auto apply = [this, idx, newOx, newOy]() {
                m_frames[idx].SetOption("OffsetX", newOx);
                m_frames[idx].SetOption("OffsetY", newOy);
                m_isDirty = true;
                UpdateTitleDirtyState();
                UpdateContentBrowserFrame(idx);
                if (m_canvas && m_selectedFrameIdx == idx) m_canvas->SetFrameOffsets(newOx, newOy);
                if (m_pg) BuildPropertyGrid(m_pg);
                UpdateToolsUI();
                };

            auto undo = [this, idx, oldOx, oldOy]() {
                m_frames[idx].SetOption("OffsetX", oldOx);
                m_frames[idx].SetOption("OffsetY", oldOy);
                m_isDirty = true;
                UpdateTitleDirtyState();
                UpdateContentBrowserFrame(idx);
                if (m_canvas && m_selectedFrameIdx == idx) m_canvas->SetFrameOffsets(oldOx, oldOy);
                if (m_pg) BuildPropertyGrid(m_pg);
                UpdateToolsUI();
                };

            apply();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Změna Offsetu (Tažením)", undo, apply));
            };

        auto onOffsetUIChange = [this](wxCommandEvent&) {
            if (m_frames.empty() || m_isUpdatingPG) return;
            int idx = m_selectedFrameIdx;
            int oldOx = m_frames[idx].HasOption("OffsetX") ? m_frames[idx].GetOptionInt("OffsetX") : 0;
            int oldOy = m_frames[idx].HasOption("OffsetY") ? m_frames[idx].GetOptionInt("OffsetY") : 0;
            int newOx = m_toolsPanel->SpnCtrl_XOffset->GetValue();
            int newOy = m_toolsPanel->SpnCtrl_YOffset->GetValue();

            if (oldOx == newOx && oldOy == newOy) return;

            auto apply = [this, idx, newOx, newOy]() {
                m_frames[idx].SetOption("OffsetX", newOx);
                m_frames[idx].SetOption("OffsetY", newOy);
                m_isDirty = true; UpdateTitleDirtyState(); UpdateContentBrowserFrame(idx);
                if (m_canvas && m_selectedFrameIdx == idx) m_canvas->SetFrameOffsets(newOx, newOy);
                if (m_pg) BuildPropertyGrid(m_pg);
                };

            auto undo = [this, idx, oldOx, oldOy]() {
                m_frames[idx].SetOption("OffsetX", oldOx);
                m_frames[idx].SetOption("OffsetY", oldOy);
                m_isDirty = true; UpdateTitleDirtyState(); UpdateContentBrowserFrame(idx);
                if (m_canvas && m_selectedFrameIdx == idx) m_canvas->SetFrameOffsets(oldOx, oldOy);
                if (m_pg) BuildPropertyGrid(m_pg);
                if (m_toolsPanel && m_selectedFrameIdx == idx) {
                    m_toolsPanel->SpnCtrl_XOffset->SetValue(oldOx);
                    m_toolsPanel->SpnCtrl_YOffset->SetValue(oldOy);
                }
                };

            apply();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Změna Offsetu (Číselně)", undo, apply));
            };

        m_toolsPanel->SpnCtrl_XOffset->Bind(wxEVT_SPINCTRL, onOffsetUIChange);
        m_toolsPanel->SpnCtrl_YOffset->Bind(wxEVT_SPINCTRL, onOffsetUIChange);

        m_canvas->cb_TransformPreviewChanged = [this](double sx, double sy, double rot, double skewX, double skewY, int ox, int oy) {
            if (m_toolsPanel && !m_isUpdatingPG) {
                m_isUpdatingPG = true;
                m_toolsPanel->SpnCtrlD_Width->SetValue(sx);
                m_toolsPanel->SpnCtrlD_Height->SetValue(sy);
                m_toolsPanel->SpnCtrl_Rotation->SetValue(rot);
                m_toolsPanel->SpnCtrl_SkewXScale->SetValue(skewX);
                m_toolsPanel->SpnCtrl_SkewYScale->SetValue(skewY);
                m_toolsPanel->SpnCtrl_XCenter->SetValue(ox);
                m_toolsPanel->SpnCtrl_YCenter->SetValue(oy);
                m_isUpdatingPG = false;
            }
            };

        auto onTransformUIChange = [this](wxCommandEvent&) {
            if (m_isUpdatingPG || !m_canvas) return;
            double sx = m_toolsPanel->SpnCtrlD_Width->GetValue() / 100.0;
            double sy = m_toolsPanel->SpnCtrlD_Height->GetValue() / 100.0;
            double rot = m_toolsPanel->SpnCtrl_Rotation->GetValue();
            double skewX = m_toolsPanel->SpnCtrl_SkewXScale->GetValue();
            double skewY = m_toolsPanel->SpnCtrl_SkewYScale->GetValue();
            int ox = m_toolsPanel->SpnCtrl_XCenter->GetValue();
            int oy = m_toolsPanel->SpnCtrl_YCenter->GetValue();

            if (m_toolsPanel->ChB_KeepAspectRatio->GetValue()) {
                sy = sx;
                m_isUpdatingPG = true;
                m_toolsPanel->SpnCtrlD_Height->SetValue(sy * 100.0);
                m_isUpdatingPG = false;
            }
            m_canvas->UpdateTransformPreview(sx, sy, rot, skewX, skewY, ox, oy);
            };

        m_toolsPanel->SpnCtrlD_Width->Bind(wxEVT_SPINCTRLDOUBLE, onTransformUIChange);
        m_toolsPanel->SpnCtrlD_Height->Bind(wxEVT_SPINCTRLDOUBLE, onTransformUIChange);
        m_toolsPanel->SpnCtrl_Rotation->Bind(wxEVT_SPINCTRL, onTransformUIChange);
        m_toolsPanel->SpnCtrl_SkewXScale->Bind(wxEVT_SPINCTRL, onTransformUIChange);
        m_toolsPanel->SpnCtrl_SkewYScale->Bind(wxEVT_SPINCTRL, onTransformUIChange);
        m_toolsPanel->SpnCtrl_XCenter->Bind(wxEVT_SPINCTRL, onTransformUIChange);
        m_toolsPanel->SpnCtrl_YCenter->Bind(wxEVT_SPINCTRL, onTransformUIChange);

        m_toolsPanel->Btn_ResetCenter->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (m_canvas) m_canvas->UpdateTransformPreview(1.0, 1.0, 0.0, 0.0, 0.0, 0, 0);
            });

        m_toolsPanel->Btn_ResetOffset->Bind(wxEVT_BUTTON, [this, onOffsetUIChange](wxCommandEvent& e) {
            if (m_frames.empty()) return;
            m_toolsPanel->SpnCtrl_XOffset->SetValue(0);
            m_toolsPanel->SpnCtrl_YOffset->SetValue(0);
            onOffsetUIChange(e);
            });
    }
}

void GfxEditor::UpdateTitleDirtyState() {
    if (!m_titleLabel) return;
    wxString label = m_titleLabel->GetLabel();
    if (m_isDirty && !label.EndsWith(" *")) {
        m_titleLabel->SetLabel(label + " *");
    }
    else if (!m_isDirty && label.EndsWith(" *")) {
        m_titleLabel->SetLabel(label.Left(label.Length() - 2));
    }
}

// Scales img with preserved aspect ratio and centers it on a transparent 128x128 thumbnail bitmap.
wxBitmap GfxEditor::BuildThumbnailBitmap(const wxImage& img) const {
    int origW = std::max(1, img.GetWidth());
    int origH = std::max(1, img.GetHeight());
    float scale = std::min(128.0f / static_cast<float>(origW), 128.0f / static_cast<float>(origH));
    if (scale > 1.0f) scale = 1.0f;

    int newW = std::max(1, static_cast<int>(origW * scale));
    int newH = std::max(1, static_cast<int>(origH * scale));
    wxImage scaledImg = (scale < 1.0f) ? img.Scale(newW, newH, wxIMAGE_QUALITY_HIGH) : img;

    wxImage paddedImg(128, 128, true);
    paddedImg.InitAlpha();
    std::memset(paddedImg.GetAlpha(), 0, 128 * 128);
    paddedImg.Paste(scaledImg, (128 - newW) / 2, (128 - newH) / 2);
    return wxBitmap(paddedImg);
}

// Rebuilds the entire content browser thumbnail list from m_frames.
void GfxEditor::RefreshContentBrowser() {
    if (!m_contentBrowser) return;

    m_contentBrowser->Freeze();
    m_contentBrowser->DeleteAllItems();
    if (m_frames.empty()) {
        m_contentBrowser->AssignImageList(nullptr, wxIMAGE_LIST_NORMAL);
        m_contentBrowser->Thaw();
        return;
    }

    wxImageList* browserImages = new wxImageList(128, 128, true);
    for (size_t i = 0; i < m_frames.size(); ++i) {
        browserImages->Add(BuildThumbnailBitmap(m_frames[i]));
    }
    m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);

    for (size_t i = 0; i < m_frames.size(); ++i) {
        const wxImage& img = m_frames[i];
        int ox = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
        int oy = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;

        wxListItem item;
        item.SetId(static_cast<long>(i));
        item.SetImage(static_cast<int>(i));
        item.SetText(wxString::Format("Snímek %zu (%dx%d | %+d,%+d)", i, img.GetWidth(), img.GetHeight(), ox, oy));
        m_contentBrowser->InsertItem(item);
    }
    m_contentBrowser->Thaw();
}

// Updates a single thumbnail and caption in the content browser without rebuilding the entire list.
void GfxEditor::UpdateContentBrowserFrame(int index) {
    if (!m_contentBrowser || index < 0 || index >= static_cast<int>(m_frames.size())) return;

    wxImageList* il = m_contentBrowser->GetImageList(wxIMAGE_LIST_NORMAL);
    if (!il || il->GetImageCount() != static_cast<int>(m_frames.size()) ||
        m_contentBrowser->GetItemCount() != static_cast<int>(m_frames.size())) {
        RefreshContentBrowser();
        return;
    }

    const wxImage& img = m_frames[index];
    il->Replace(index, BuildThumbnailBitmap(img));

    int ox = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
    int oy = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;
    m_contentBrowser->SetItemText(index, wxString::Format("Snímek %d (%dx%d | %+d,%+d)", index, img.GetWidth(), img.GetHeight(), ox, oy));
    m_contentBrowser->RefreshItem(index);
}

// Decodes the .gfx archive (preferring any Edited copy), initializes frame 0 layers, and populates the browser.
void GfxEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    m_relativePath = relativePath;
    m_editRoot = editRoot;
    m_fullPath = editRoot / relativePath;

    if (m_projectManager) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
        if (std::filesystem::exists(editedPath)) {
            m_fullPath = editedPath;
        }
    }

    m_fileName = m_fullPath.filename().string();
    m_isDirty = false;
    m_selectedFrameIdx = 0;

    if (!std::filesystem::exists(m_fullPath)) return;

    std::error_code ec;
    m_fileSizeBytes = std::filesystem::file_size(m_fullPath, ec);

    if (m_statusBar) m_statusBar->SetStatusText(L"Načítání GFX archivu...");
    m_frames = GfxDecoder::DecodeInRAM(m_fullPath);

    if (m_frames.empty()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Soubor .gfx neobsahuje žádné platné snímky.");
        return;
    }

    InitLayersFromCurrentFrame();
    RefreshContentBrowser();
    UpdateTitleDirtyState();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"GFX načten: %s (%zu snímků)", m_fileName, m_frames.size()));
    }
}

// Exits Edit Mode if active and clears all decoded frames, layers, overlay, and canvas state.
void GfxEditor::Clear() {
    if (m_canvas && m_canvas->IsEditMode()) {
        OnAction(EditorAction::ToggleEditMode);
    }
    m_overlay.Reset();
    m_frames.clear();
    m_layers.clear();
    m_selectedFrameIdx = 0;
    m_isDirty = false;
    m_pg = nullptr;
    if (m_canvas) m_canvas->ClearCanvas();
}

void GfxEditor::OnListItemSelected(long itemIndex) {
    SetSelectedFrame(static_cast<int>(itemIndex));
}

// Populates the PropertyGrid with archive metadata, selected frame binary record fields, and viewport toggles.
void GfxEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!pg) return;
    m_pg = pg;
    m_isUpdatingPG = true;

    pg->Clear();

    wxString hdrSig = (!m_frames.empty() && m_frames[0].HasOption("GfxHeaderSig"))
        ? m_frames[0].GetOption("GfxHeaderSig")
        : wxString("CP gfxdata 2.3");
    int arcFlags = (!m_frames.empty() && m_frames[0].HasOption("ArchiveFlags"))
        ? m_frames[0].GetOptionInt("ArchiveFlags")
        : 1;

    wxPGProperty* catArc = pg->Append(new wxPropertyCategory(L"Vlastnosti GFX Archivu", "Cat_GFX_Arc"));
    pg->AppendIn(catArc, new wxStringProperty(L"Název souboru", "gfx_name", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catArc, new wxStringProperty(L"Relativní cesta", "gfx_path", m_relativePath))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catArc, new wxStringProperty(L"Hlavička souboru (+0x00)", "gfx_hdr", hdrSig))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catArc, new wxIntProperty(L"Počet snímků (+0x14)", "gfx_frames", static_cast<int>(m_frames.size())))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catArc, new wxIntProperty(L"Příznaky archivu (+0x18)", "gfx_arc_flags", arcFlags))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catArc, new wxStringProperty(L"Velikost souboru", "gfx_fsize", wxString::Format("%.2f KB (%llu B)", static_cast<double>(m_fileSizeBytes) / 1024.0, static_cast<unsigned long long>(m_fileSizeBytes))))->ChangeFlag(wxPG_PROP_READONLY, true);

    if (m_selectedFrameIdx >= 0 && m_selectedFrameIdx < static_cast<int>(m_frames.size())) {
        const wxImage& img = m_frames[m_selectedFrameIdx];
        int w = img.GetWidth();
        int h = img.GetHeight();
        int bpp = img.HasOption("BPP") ? img.GetOptionInt("BPP") : 24;
        int ox = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
        int oy = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;
        int compMethod = img.HasOption("CompMethod") ? img.GetOptionInt("CompMethod") : 0x6B;
        int pxComp = img.HasOption("PxCompSize") ? img.GetOptionInt("PxCompSize") : 0;
        int maskComp = img.HasOption("MaskCompSize") ? img.GetOptionInt("MaskCompSize") : 0;
        int dataPtr = img.HasOption("DataPtr") ? img.GetOptionInt("DataPtr") : 0;
        int uncompSize = img.HasOption("UncompSize") ? img.GetOptionInt("UncompSize") : (w * h * (bpp / 8));
        int colorKey = img.HasOption("ColorKey") ? img.GetOptionInt("ColorKey") : -1;
        int hasMask = img.HasOption("HasMaskFlag") ? img.GetOptionInt("HasMaskFlag") : (img.HasAlpha() ? 1 : 0);

        double ratio = (uncompSize > 0 && pxComp > 0)
            ? (100.0 * static_cast<double>(pxComp + maskComp) / static_cast<double>(uncompSize + (hasMask ? w * h : 0)))
            : 100.0;

        wxPGProperty* catFr = pg->Append(new wxPropertyCategory(
            wxString::Format(L"Snímek [%d] — Binární záznam (80 B)", m_selectedFrameIdx),
            "Cat_GFX_Frame"
        ));

        pg->AppendIn(catFr, new wxIntProperty(L"Index snímku", "gfx_fr_idx", m_selectedFrameIdx))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxIntProperty(L"Šířka (+0x14 biWidth)", "gfx_fr_w", w))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxIntProperty(L"Výška (+0x18 biHeight)", "gfx_fr_h", h))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxStringProperty(L"Barevná hloubka (+0x1E BPP)", "gfx_fr_bpp", wxString::Format("%d-bit (%s)", bpp, bpp == 16 ? "RGB555" : (bpp == 24 ? "RGB888" : "RGBA8888"))))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxIntProperty(L"Offset X (+0x44)", "gfx_fr_ox", ox));
        pg->AppendIn(catFr, new wxIntProperty(L"Offset Y (+0x48)", "gfx_fr_oy", oy));
        pg->AppendIn(catFr, new wxBoolProperty(L"Alfa maska přítomna (+0x4C)", "gfx_fr_mask", hasMask != 0))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxStringProperty(L"Metoda komprese (+0x00)", "gfx_fr_comp", wxString::Format("0x%04X (Zlib/Deflate)", compMethod)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxStringProperty(L"Offset dat v souboru (+0x0A)", "gfx_fr_ptr", wxString::Format("0x%08X (%d B)", dataPtr, dataPtr)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxStringProperty(L"Komprimované pixely (+0x02)", "gfx_fr_pxsz", wxString::Format("%d B (Nekomprimováno: %d B)", pxComp, uncompSize)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxStringProperty(L"Komprimovaná maska (+0x06)", "gfx_fr_msksz", wxString::Format("%d B", maskComp)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxStringProperty(L"Kompresní poměr", "gfx_fr_ratio", wxString::Format("%.1f %%", ratio)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catFr, new wxIntProperty(L"ColorKey / Cache ID (+0x40)", "gfx_fr_ckey", colorKey))->ChangeFlag(wxPG_PROP_READONLY, true);
    }

    if (m_canvas) {
        wxPGProperty* catView = pg->Append(new wxPropertyCategory(L"Zobrazení plátna", "Cat_GFX_View"));
        pg->AppendIn(catView, new wxBoolProperty(L"Zobrazit pravítka (px)", "gfx_view_rulers", m_canvas->IsRulersShown()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
        pg->AppendIn(catView, new wxBoolProperty(L"Zobrazit šachovnici průhlednosti", "gfx_view_checker", m_canvas->IsCheckerShown()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
        pg->AppendIn(catView, new wxBoolProperty(L"Zobrazit kotevní bod Offsetu", "gfx_view_pivot", m_canvas->IsPivotShown()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
        pg->AppendIn(catView, new wxBoolProperty(L"Zobrazit pixelovou mřížku", "gfx_view_pixelgrid", m_canvas->IsPixelGridShown()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
        pg->AppendIn(catView, new wxBoolProperty(L"Zobrazit běžnou mřížku", "gfx_view_normgrid", m_canvas->IsGridShown()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
        pg->AppendIn(catView, new wxBoolProperty(L"Vyhlazování při přiblížení (HQ)", "gfx_view_hq", m_canvas->IsHighQualityZoom()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
    }

    m_isUpdatingPG = false;
}

// Applies PropertyGrid edits (viewport toggles and frame OffsetX/OffsetY with undo support).
void GfxEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (m_isUpdatingPG || !m_canvas) return;
    wxPGProperty* prop = event.GetProperty();
    if (!prop) return;

    wxString name = prop->GetName();
    if (name == "gfx_view_rulers") { m_canvas->SetShowRulers(prop->GetValue().GetBool()); return; }
    if (name == "gfx_view_checker") { m_canvas->SetShowChecker(prop->GetValue().GetBool()); return; }
    if (name == "gfx_view_pivot") { m_canvas->SetShowPivot(prop->GetValue().GetBool()); return; }
    if (name == "gfx_view_pixelgrid") { m_canvas->SetShowPixelGrid(prop->GetValue().GetBool()); return; }
    if (name == "gfx_view_normgrid") { m_canvas->SetShowGrid(prop->GetValue().GetBool()); return; }
    if (name == "gfx_view_hq") { m_canvas->SetHighQualityZoom(prop->GetValue().GetBool()); return; }

    if ((name == "gfx_fr_ox" || name == "gfx_fr_oy") &&
        m_selectedFrameIdx >= 0 && m_selectedFrameIdx < static_cast<int>(m_frames.size()))
    {
        int idx = m_selectedFrameIdx;
        int oldOx = m_frames[idx].HasOption("OffsetX") ? m_frames[idx].GetOptionInt("OffsetX") : 0;
        int oldOy = m_frames[idx].HasOption("OffsetY") ? m_frames[idx].GetOptionInt("OffsetY") : 0;
        int newOx = (name == "gfx_fr_ox") ? prop->GetValue().GetInteger() : oldOx;
        int newOy = (name == "gfx_fr_oy") ? prop->GetValue().GetInteger() : oldOy;

        auto applyOffsets = [this, idx, newOx, newOy]() {
            m_frames[idx].SetOption("OffsetX", newOx);
            m_frames[idx].SetOption("OffsetY", newOy);
            m_isDirty = true;
            UpdateTitleDirtyState();
            UpdateContentBrowserFrame(idx);
            if (m_canvas && m_selectedFrameIdx == idx) {
                m_canvas->SetFrameOffsets(newOx, newOy);
            }
            if (m_pg) BuildPropertyGrid(m_pg);
            };

        auto undoOffsets = [this, idx, oldOx, oldOy]() {
            m_frames[idx].SetOption("OffsetX", oldOx);
            m_frames[idx].SetOption("OffsetY", oldOy);
            m_isDirty = true;
            UpdateTitleDirtyState();
            UpdateContentBrowserFrame(idx);
            if (m_canvas && m_selectedFrameIdx == idx) {
                m_canvas->SetFrameOffsets(oldOx, oldOy);
            }
            if (m_pg) BuildPropertyGrid(m_pg);
            };

        applyOffsets();
        GlobalHistory::GetInstance().AddCommand(
            std::make_shared< GfxEditCommand >("Úprava Offsetu GFX snímku", undoOffsets, applyOffsets)
        );
    }
}

// Imports a PNG file as a new appended frame in the archive and pushes an undoable command.
void GfxEditor::ImportPngToSelectedFrame() {
    static bool s_isImporting = false;
    if (s_isImporting) return;
    s_isImporting = true;

    wxFileDialog openDlg(m_canvas, L"Importovat nový PNG obrázek jako další snímek", "", "", "PNG obrázky (*.png)|*.png", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (openDlg.ShowModal() != wxID_OK) { s_isImporting = false; return; }

    wxImage importedImg;
    if (!importedImg.LoadFile(openDlg.GetPath(), wxBITMAP_TYPE_PNG) || !importedImg.IsOk()) {
        wxMessageBox(L"Nepodařilo se načíst vybraný PNG obrázek!", L"Chyba importu", wxOK | wxICON_ERROR);
        s_isImporting = false; return;
    }
    if (!importedImg.HasAlpha()) importedImg.InitAlpha();

    importedImg.SetOption("GfxPixelsModified", 1);
    importedImg.SetOption("OffsetX", 0);
    importedImg.SetOption("OffsetY", 0);

    if (!m_frames.empty()) {
        wxImage refImg = m_frames[0];
        const char* optsToCopy[] = { "BPP", "CompMethod", "ArchiveFlags", "ColorKey", "GfxHeaderSig" };
        for (const char* opt : optsToCopy) {
            if (refImg.HasOption(opt)) importedImg.SetOption(opt, refImg.GetOptionInt(opt));
        }
    }

    if (!m_layers.empty() && m_canvas && m_canvas->IsEditMode()) FlattenLayersToCurrentFrame();

    int newIdx = static_cast<int>(m_frames.size());
    auto oldFrames = m_frames;
    auto oldIdx = m_selectedFrameIdx;
    auto newFrames = m_frames;
    newFrames.push_back(importedImg.Copy());

    auto execute = [this, newFrames, newIdx]() {
        m_layers.clear();
        m_frames = newFrames;
        m_selectedFrameIdx = -1;
        SetSelectedFrame(newIdx);
        m_isDirty = true; UpdateTitleDirtyState(); RefreshContentBrowser();
        };

    auto undo = [this, oldFrames, oldIdx]() {
        m_layers.clear();
        m_frames = oldFrames;
        m_selectedFrameIdx = -1;
        SetSelectedFrame(oldIdx);
        m_isDirty = true; UpdateTitleDirtyState(); RefreshContentBrowser();
        };

    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>(wxString::Format("Přidán nový snímek [%d] z PNG", newIdx).ToStdString(), undo, execute));
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Nový snímek [%d] úspěšně naimportován.", newIdx));
    s_isImporting = false;
}

void GfxEditor::ExportSelectedFrameToPng() {
    if (m_frames.empty()) return;
    int idx = std::clamp(m_selectedFrameIdx, 0, static_cast<int>(m_frames.size()) - 1);

    std::string stem = std::filesystem::path(m_fileName).stem().string();
    wxString defaultName = wxString::Format("%s_frame_%d.png", stem, idx);

    wxFileDialog saveDlg(
        m_canvas,
        L"Exportovat vybraný snímek jako PNG",
        "",
        defaultName,
        "PNG obrázky (*.png)|*.png",
        wxFD_SAVE | wxFD_OVERWRITE_PROMPT
    );

    if (saveDlg.ShowModal() != wxID_OK) return;

    if (m_frames[idx].SaveFile(saveDlg.GetPath(), wxBITMAP_TYPE_PNG)) {
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Snímek [%d] vyexportován do: %s", idx, saveDlg.GetPath()));
        wxMessageBox(wxString::Format(L"Snímek [%d] byl úspěšně vyexportován:\n%s", idx, saveDlg.GetPath()), L"Export dokončen", wxOK | wxICON_INFORMATION);
    }
    else {
        wxMessageBox(L"Nepodařilo se uložit PNG soubor!", L"Chyba exportu", wxOK | wxICON_ERROR);
    }
}

void GfxEditor::ExportAllFramesToPng() {
    if (m_frames.empty()) return;

    wxDirDialog dirDlg(
        m_canvas,
        L"Vyberte složku pro export všech snímků z .gfx souboru (PNG):",
        "",
        wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST
    );

    if (dirDlg.ShowModal() != wxID_OK) return;

    std::filesystem::path outDir(dirDlg.GetPath().ToStdWstring());
    std::string stem = std::filesystem::path(m_fileName).stem().string();
    int exportedCount = 0;

    for (size_t i = 0; i < m_frames.size(); ++i) {
        if (!m_frames[i].IsOk()) continue;
        std::filesystem::path outFile = outDir / wxString::Format("%s_%02zu.png", stem, i).ToStdWstring();
        if (m_frames[i].SaveFile(outFile.wstring(), wxBITMAP_TYPE_PNG)) {
            exportedCount++;
        }
    }

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Vyexportováno %d/%zu PNG snímků.", exportedCount, m_frames.size()));
    wxMessageBox(
        wxString::Format(L"Úspěšně vyexportováno %d snímků do složky:\n%s", exportedCount, dirDlg.GetPath()),
        L"Hromadný export dokončen",
        wxOK | wxICON_INFORMATION
    );
}

// Deletes the currently selected frame from the archive (with confirmation) and registers an undo command.
void GfxEditor::DeleteSelectedFrame() {
    if (m_frames.empty()) return;
    int idx = std::clamp(m_selectedFrameIdx, 0, static_cast<int>(m_frames.size()) - 1);

    int answer = wxMessageBox(
        L"Opravdu chcete vybraný snímek trvale smazat?\nSmazáním se posunou indexy následujících snímků!",
        L"Varování před smazáním", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer != wxYES) return;

    if (!m_layers.empty() && m_canvas && m_canvas->IsEditMode()) FlattenLayersToCurrentFrame();

    auto oldFrames = m_frames;
    auto oldIdx = m_selectedFrameIdx;
    auto newFrames = m_frames;
    newFrames.erase(newFrames.begin() + idx);

    int newIdx = std::clamp(idx, 0, std::max(0, static_cast<int>(newFrames.size()) - 1));

    auto applyDelete = [this, newFrames, newIdx]() {
        m_layers.clear();
        m_frames = newFrames;
        m_selectedFrameIdx = -1;
        SetSelectedFrame(newIdx);
        m_isDirty = true; UpdateTitleDirtyState(); RefreshContentBrowser();
        };

    auto undoDelete = [this, oldFrames, oldIdx]() {
        m_layers.clear();
        m_frames = oldFrames;
        m_selectedFrameIdx = -1;
        SetSelectedFrame(oldIdx);
        m_isDirty = true; UpdateTitleDirtyState(); RefreshContentBrowser();
        };

    applyDelete();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>(wxString::Format("Smazán GFX snímek [%d]", idx).ToStdString(), undoDelete, applyDelete));
}

// Flattens active layers, rebuilds the binary .gfx archive into Edited/, and records the DB flag.
bool GfxEditor::SilentSave() {
    if (!m_isDirty) return true;
    if (!m_projectManager || m_relativePath.empty() || m_frames.empty()) return false;

    if (!m_layers.empty() && m_canvas && m_canvas->IsEditMode()) {
        FlattenLayersToCurrentFrame();
    }

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(m_relativePath);
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    std::filesystem::path templatePath = std::filesystem::exists(m_fullPath) ? m_fullPath : origPath;

    if (GfxEncoder::RebuildWithAppendedFrames(templatePath, m_frames, savePath)) {
        m_projectManager->SaveGfxModification(m_relativePath, "1");
        m_fullPath = savePath;
        std::error_code ec;
        m_fileSizeBytes = std::filesystem::file_size(m_fullPath, ec);
        m_isDirty = false;
        UpdateTitleDirtyState();
        if (m_pg) BuildPropertyGrid(m_pg);
        return true;
    }
    return false;
}

bool GfxEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"GFX archiv byl úspěšně překompilován do složky Edited.");
        wxMessageBox(L"Upravený .gfx soubor byl úspěšně uložen do složky Edited!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Chyba při kompilaci .gfx souboru!", L"Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

// Routes shared toolbar and shortcut actions (Save, Delete selection/layer, Add Layer, Copy/Paste, Edit Mode).
void GfxEditor::OnAction(EditorAction action) {
    if (action == EditorAction::SaveMemory) {
        Save();
    }
    else if (action == EditorAction::DeleteSelected) {
        if (m_canvas && (m_canvas->GetToolMode() == 1 || m_canvas->GetToolMode() == 2)) {
            if (m_canvas->DeleteSelectionPixels(m_canvas->cb_LayerReplace)) {
                return;
            }
        }
        DeleteLayer();
    }
    else if (action == EditorAction::AddString) {
        AddLayer();
    }
    else if (action == EditorAction::Copy) {
        if (m_canvas && (m_canvas->GetToolMode() == 1 || m_canvas->GetToolMode() == 2)) {
            if (m_canvas->ExtractSelection(m_gfxClipboardImage, m_gfxClipboardX, m_gfxClipboardY)) {
                if (m_statusBar) m_statusBar->SetStatusText(L"Výběr úspěšně zkopírován do interní schránky.");
            }
        }
    }
    else if (action == EditorAction::Paste) {
        if (m_gfxClipboardImage.IsOk()) {
            auto oldLayers = m_layers;
            auto oldIdx = m_activeLayerIdx;

            GfxLayer newLayer;
            newLayer.name = L"Vložená vrstva";
            newLayer.image = m_gfxClipboardImage.Copy();
            newLayer.bitmap = wxBitmap(newLayer.image);
            newLayer.x = m_gfxClipboardX;
            newLayer.y = m_gfxClipboardY;
            newLayer.isVisible = true;
            newLayer.isLocked = false;

            auto newLayers = m_layers;
            int insertPos = m_activeLayerIdx + 1;
            if (insertPos > newLayers.size()) insertPos = newLayers.size();
            newLayers.insert(newLayers.begin() + insertPos, newLayer);

            int newIdx = insertPos;

            auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Vložení zkopírované vrstvy (Paste)", undo, execute));

            // Switch to Select/Move so the pasted layer can be positioned immediately
            OnAction(EditorAction::ToolSelect);
        }
    }
    else if (action == EditorAction::ToggleEditMode) {
        if (!m_canvas) return;
        bool isEditing = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(isEditing);
        SetToolMode(isEditing ? 0 : -1);
        if (isEditing) m_canvas->SetFocus();

        if (m_statusBar) m_statusBar->SetStatusText(isEditing ? L"Režim úprav GFX AKTIVOVÁN." : L"Režim úprav GFX VYPNUT.");

        UpdateToolsUI();
        SyncTabs();
    }
    else if (action == EditorAction::ToolSelect) {
        if (m_canvas && m_canvas->IsEditMode()) SetToolMode(0);
    }
}

// Switches the active raster tool, blocking Free Transform if the active layer is locked.
void GfxEditor::SetToolMode(int mode) {
    if (!m_canvas) return;

    if (!m_canvas->IsEditMode() && mode != -1) {
        return;
    }

    if (mode == 9 && !m_layers.empty() && m_activeLayerIdx >= 0 && m_activeLayerIdx < m_layers.size()) {
        if (m_layers[m_activeLayerIdx].isLocked) {
            wxMessageBox(L"Vybraná vrstva je uzamčena a nelze ji transformovat!", L"Uzamčená vrstva", wxICON_WARNING);
            if (m_toolsPanel && m_toolsPanel->SB_ToolsNotebook) {
                SetToolMode(0);
            }
            return;
        }
    }

    m_canvas->SetToolMode(mode);
    UpdateToolsUI();
}

// Flattens the outgoing frame's layers, loads the newly selected frame, and syncs the PropertyGrid and browser.
void GfxEditor::SetSelectedFrame(int index) {
    static bool s_isUpdatingSelection = false;
    if (s_isUpdatingSelection) return;

    if (index >= 0 && index < static_cast<int>(m_frames.size())) {
        if (m_selectedFrameIdx == index && !m_layers.empty()) return;

        s_isUpdatingSelection = true;

        if (!m_layers.empty() && m_canvas && m_canvas->IsEditMode()) {
            FlattenLayersToCurrentFrame();
        }

        m_selectedFrameIdx = index;
        InitLayersFromCurrentFrame();

        if (m_pg) BuildPropertyGrid(m_pg);

        if (m_contentBrowser) {
            for (int i = 0; i < m_contentBrowser->GetItemCount(); i++) {
                if (i != m_selectedFrameIdx) {
                    m_contentBrowser->SetItemState(i, 0, wxLIST_STATE_SELECTED);
                }
            }
            m_contentBrowser->SetItemState(m_selectedFrameIdx, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
            m_contentBrowser->EnsureVisible(m_selectedFrameIdx);
        }

        s_isUpdatingSelection = false;
    }
}

// Exits Edit Mode, deletes the Edited .gfx file and DB flag, clears undo history, and reloads the original file.
void GfxEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;
    int answer = wxMessageBox(
        L"Opravdu chcete obnovit původní GFX soubor a zahodit všechny úpravy?",
        L"Obnova", wxYES_NO | wxICON_WARNING
    );
    if (answer == wxYES) {
        if (m_canvas && m_canvas->IsEditMode()) {
            OnAction(EditorAction::ToggleEditMode);
        }

        m_projectManager->ClearGfxModifications(m_relativePath);
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }

        if (m_statusBar) m_statusBar->SetStatusText(L"GFX soubor byl úspěšně obnoven do původního stavu.");
        wxMessageBox(L"Soubor byl úspěšně obnoven.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Mounts the GFX tools panel inside the shared sidebar container, hiding any other editor's panel.
void GfxEditor::ShowTools() {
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
    UpdateToolsUI();
    m_toolsContainer->Layout();
    sizer->FitInside(m_toolsContainer);
}

void GfxEditor::HideTools() {
    if (m_toolsPanel) m_toolsPanel->Hide();
}

// Selects the active tool page in SB_ToolsNotebook, resizes it to fit, and syncs grid/offset controls.
void GfxEditor::UpdateToolsUI() {
    if (!m_toolsPanel || !m_canvas) return;

    bool isEdit = m_canvas->IsEditMode();
    m_toolsPanel->Enable(isEdit);

    if (isEdit) {
        int mode = m_canvas->GetToolMode();

        if (mode == 0) m_toolsPanel->SB_ToolsNotebook->SetSelection(0);
        else if (mode == 9) m_toolsPanel->SB_ToolsNotebook->SetSelection(1);
        else if (mode == 1) m_toolsPanel->SB_ToolsNotebook->SetSelection(2);
        else if (mode == 2) m_toolsPanel->SB_ToolsNotebook->SetSelection(3);
        else if (mode == 3) m_toolsPanel->SB_ToolsNotebook->SetSelection(4);
        else if (mode == 4) m_toolsPanel->SB_ToolsNotebook->SetSelection(5);
        else if (mode == 5) m_toolsPanel->SB_ToolsNotebook->SetSelection(6);
        else if (mode == 6) m_toolsPanel->SB_ToolsNotebook->SetSelection(7);
        else if (mode == 7) m_toolsPanel->SB_ToolsNotebook->SetSelection(8);
        else if (mode == 8) m_toolsPanel->SB_ToolsNotebook->SetSelection(9);
        else m_toolsPanel->SB_ToolsNotebook->SetSelection(10);

        if (m_toolsPanel->ChcB_ShowGrid->GetValue() != m_canvas->IsGridShown()) {
            m_toolsPanel->ChcB_ShowGrid->SetValue(m_canvas->IsGridShown());
        }
        if (m_toolsPanel->ChcB_SnapGrid->GetValue() != m_canvas->IsSnapEnabled()) {
            m_toolsPanel->ChcB_SnapGrid->SetValue(m_canvas->IsSnapEnabled());
        }
        if (m_toolsPanel->Sld_GridSize->GetValue() != m_canvas->GetGridSize()) {
            m_toolsPanel->Sld_GridSize->SetValue(m_canvas->GetGridSize());
        }

        if (!m_frames.empty()) {
            int ox = m_frames[m_selectedFrameIdx].HasOption("OffsetX") ? m_frames[m_selectedFrameIdx].GetOptionInt("OffsetX") : 0;
            int oy = m_frames[m_selectedFrameIdx].HasOption("OffsetY") ? m_frames[m_selectedFrameIdx].GetOptionInt("OffsetY") : 0;

            m_isUpdatingPG = true;
            if (m_toolsPanel->SpnCtrl_XOffset->GetValue() != ox) m_toolsPanel->SpnCtrl_XOffset->SetValue(ox);
            if (m_toolsPanel->SpnCtrl_YOffset->GetValue() != oy) m_toolsPanel->SpnCtrl_YOffset->SetValue(oy);
            m_isUpdatingPG = false;
        }
    }
    else {
        m_toolsPanel->SB_ToolsNotebook->SetSelection(10);
    }

    // Resize wxSimplebook to match the active tool page's best height so no empty gap appears
    wxWindow* activePage = m_toolsPanel->SB_ToolsNotebook->GetCurrentPage();
    if (activePage) {
        activePage->Layout();
        m_toolsPanel->SB_ToolsNotebook->SetMinSize(wxSize(-1, activePage->GetBestSize().GetHeight()));
    }

    m_toolsPanel->Layout();
    if (m_toolsContainer && m_toolsContainer->GetSizer()) {
        m_toolsContainer->Layout();
        m_toolsContainer->GetSizer()->FitInside(m_toolsContainer);
    }
}

// Switches the parent sidebar notebook between Properties (0) and the GFX Tools tab.
void GfxEditor::SyncTabs() {
    if (!m_toolsContainer) return;
    wxWindow* pagePanel = m_toolsContainer->GetParent();
    if (pagePanel) {
        wxBookCtrlBase* notebook = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent());
        if (notebook) {
            for (size_t i = 0; i < notebook->GetPageCount(); i++) {
                if (notebook->GetPage(i) == pagePanel) {
                    notebook->SetSelection(m_canvas->IsEditMode() ? i : 0);
                    break;
                }
            }
        }
    }
}

// Initializes the layer stack with a single locked Background layer copied from the active frame.
void GfxEditor::InitLayersFromCurrentFrame() {
    m_layers.clear();
    if (m_frames.empty()) return;

    GfxLayer bgLayer;
    bgLayer.name = L"Pozadí";
    bgLayer.image = m_frames[m_selectedFrameIdx].Copy();
    if (!bgLayer.image.HasAlpha()) bgLayer.image.InitAlpha();
    bgLayer.bitmap = wxBitmap(bgLayer.image);
    bgLayer.isLocked = true;
    m_layers.push_back(bgLayer);

    m_activeLayerIdx = 0;
    SyncLayersUI();
}

// Composites all visible layers into m_frames[m_selectedFrameIdx] while preserving binary header options.
void GfxEditor::FlattenLayersToCurrentFrame() {
    if (m_layers.empty() || m_frames.empty()) return;

    int w = m_frames[m_selectedFrameIdx].GetWidth();
    int h = m_frames[m_selectedFrameIdx].GetHeight();

    wxBitmap flattened(w, h, 32);
    flattened.UseAlpha();

    {
        wxMemoryDC memDC(flattened);
        wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
        if (gc) {
            gc->SetAntialiasMode(wxANTIALIAS_NONE);
            gc->SetCompositionMode(wxCOMPOSITION_SOURCE);
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(0, 0, w, h);

            gc->SetCompositionMode(wxCOMPOSITION_OVER);
            for (const auto& layer : m_layers) {
                if (layer.isVisible && layer.bitmap.IsOk()) {
                    gc->DrawBitmap(layer.bitmap, layer.x, layer.y, layer.bitmap.GetWidth(), layer.bitmap.GetHeight());
                }
            }
            delete gc;
        }
    }

    wxImage newImg = flattened.ConvertToImage();
    wxImage oldImg = m_frames[m_selectedFrameIdx];

    const char* intOptsToCopy[] = { "BPP", "CompMethod", "ArchiveFlags", "ColorKey", "OffsetX", "OffsetY" };
    for (const char* opt : intOptsToCopy) {
        if (oldImg.HasOption(opt)) newImg.SetOption(opt, oldImg.GetOptionInt(opt));
    }
    if (oldImg.HasOption("GfxHeaderSig")) {
        newImg.SetOption("GfxHeaderSig", oldImg.GetOption("GfxHeaderSig"));
    }
    newImg.SetOption("GfxPixelsModified", 1);
    m_frames[m_selectedFrameIdx] = newImg;
}

// Rebuilds LstCtrl_Layers in top-to-bottom visual order and pushes the updated layer stack to GfxCanvas.
void GfxEditor::SyncLayersUI() {
    if (!m_toolsPanel || !m_canvas) return;

    if (m_isSyncingLayers) return;
    m_isSyncingLayers = true;

    m_toolsPanel->LstCtrl_Layers->Freeze();
    m_toolsPanel->LstCtrl_Layers->DeleteAllItems();

    for (int i = static_cast<int>(m_layers.size()) - 1; i >= 0; --i) {
        wxString prefix = L"    ";
        if (m_layers[i].isLocked) {
            prefix = wxString::FromUTF8("\xF0\x9F\x94\x92 ");
        }
        long index = m_toolsPanel->LstCtrl_Layers->GetItemCount();
        m_toolsPanel->LstCtrl_Layers->InsertItem(index, prefix + m_layers[i].name);
        m_toolsPanel->LstCtrl_Layers->CheckItem(index, m_layers[i].isVisible);
    }

    int listIndex = (m_layers.size() - 1) - m_activeLayerIdx;
    if (listIndex >= 0 && listIndex < m_toolsPanel->LstCtrl_Layers->GetItemCount()) {
        m_toolsPanel->LstCtrl_Layers->SetItemState(listIndex, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
    }
    m_toolsPanel->LstCtrl_Layers->Thaw();

    if (!m_frames.empty()) {
        m_canvas->SetLayers(m_layers, m_activeLayerIdx, m_frames[m_selectedFrameIdx].GetWidth(), m_frames[m_selectedFrameIdx].GetHeight());
    }

    m_isSyncingLayers = false;
}

// Appends a new transparent layer on top of the stack and pushes an undoable command.
void GfxEditor::AddLayer() {
    if (m_frames.empty()) return;

    auto oldLayers = m_layers;
    auto oldIdx = m_activeLayerIdx;

    GfxLayer newLayer;
    newLayer.name = wxString::Format("Vrstva %zu", m_layers.size());
    newLayer.image = wxImage(m_frames[m_selectedFrameIdx].GetWidth(), m_frames[m_selectedFrameIdx].GetHeight(), true);
    newLayer.image.InitAlpha();
    for (int y = 0; y < newLayer.image.GetHeight(); y++) {
        for (int x = 0; x < newLayer.image.GetWidth(); x++) newLayer.image.SetAlpha(x, y, 0);
    }
    newLayer.bitmap = wxBitmap(newLayer.image);

    auto newLayers = m_layers;
    newLayers.push_back(newLayer);
    int newIdx = newLayers.size() - 1;

    auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Přidána nová vrstva", undo, execute));
}

// Removes all selected unlocked layers (keeping at least one layer) and pushes an undoable command.
void GfxEditor::DeleteLayer() {
    if (!m_toolsPanel || m_layers.empty()) return;

    std::vector<int> selections;
    long item = -1;
    for (;;) {
        item = m_toolsPanel->LstCtrl_Layers->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (item == -1) break;
        selections.push_back(static_cast<int>(item));
    }

    if (selections.empty()) {
        selections.push_back((m_layers.size() - 1) - m_activeLayerIdx);
    }

    std::vector<int> realIndices;
    for (size_t i = 0; i < selections.size(); i++) {
        int rIdx = (m_layers.size() - 1) - selections[i];

        if (m_layers[rIdx].isLocked) {
            wxMessageBox(L"Některá z vybraných vrstev je uzamčena a nelze ji smazat!", L"Uzamčená vrstva", wxICON_WARNING);
            return;
        }
        realIndices.push_back(rIdx);
    }

    if (m_layers.size() - realIndices.size() == 0) {
        wxMessageBox(L"Nelze smazat všechny vrstvy! Plátno musí obsahovat alespoň jednu.", L"Nelze smazat", wxICON_WARNING);
        return;
    }

    auto oldLayers = m_layers;
    auto oldIdx = m_activeLayerIdx;

    auto newLayers = m_layers;
    std::sort(realIndices.rbegin(), realIndices.rend());
    for (int rIdx : realIndices) {
        newLayers.erase(newLayers.begin() + rIdx);
    }

    int newIdx = std::min(m_activeLayerIdx, static_cast<int>(newLayers.size()) - 1);
    if (newIdx < 0) newIdx = 0;

    auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Smazána vrstva", undo, execute));
}

// Duplicates all selected layers directly above their originals and pushes an undoable command.
void GfxEditor::DuplicateLayer() {
    if (!m_toolsPanel || m_layers.empty()) return;

    std::vector<int> selections;
    long item = -1;
    for (;;) {
        item = m_toolsPanel->LstCtrl_Layers->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (item == -1) break;
        selections.push_back(static_cast<int>(item));
    }

    if (selections.empty()) {
        selections.push_back((m_layers.size() - 1) - m_activeLayerIdx);
    }

    std::vector<int> realIndices;
    for (size_t i = 0; i < selections.size(); i++) {
        realIndices.push_back((m_layers.size() - 1) - selections[i]);
    }

    auto oldLayers = m_layers;
    auto oldIdx = m_activeLayerIdx;
    auto newLayers = m_layers;

    std::sort(realIndices.rbegin(), realIndices.rend());

    for (int rIdx : realIndices) {
        GfxLayer dupLayer;
        dupLayer.name = newLayers[rIdx].name + L" kopie";
        dupLayer.image = newLayers[rIdx].image.Copy();
        dupLayer.bitmap = newLayers[rIdx].bitmap;
        dupLayer.isVisible = newLayers[rIdx].isVisible;
        dupLayer.isLocked = false;
        dupLayer.x = newLayers[rIdx].x;
        dupLayer.y = newLayers[rIdx].y;

        newLayers.insert(newLayers.begin() + rIdx + 1, dupLayer);
    }

    int newIdx = realIndices.front() + 1;

    auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Duplikována vrstva", undo, execute));
}

// Composites >= 2 selected unlocked layers into the lowest selected slot and pushes an undoable command.
void GfxEditor::MergeSelectedLayers() {
    if (!m_toolsPanel) return;

    std::vector<int> selections;
    long item = -1;
    for (;;) {
        item = m_toolsPanel->LstCtrl_Layers->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (item == -1) break;
        selections.push_back(static_cast<int>(item));
    }

    if (selections.size() < 2) {
        wxMessageBox(L"Pro sloučení vyberte alespoň 2 vrstvy (pomocí Ctrl nebo Shift + Klik).", L"Sloučit vrstvy", wxICON_INFORMATION);
        return;
    }

    std::vector<int> realIndices;
    for (size_t i = 0; i < selections.size(); i++) {
        int rIdx = (m_layers.size() - 1) - selections[i];
        if (m_layers[rIdx].isLocked) {
            wxMessageBox(L"Sloučení bylo zrušeno: Některá z vybraných vrstev je uzamčena!", L"Uzamčená vrstva", wxICON_WARNING);
            return;
        }
        realIndices.push_back(rIdx);
    }
    std::sort(realIndices.begin(), realIndices.end());

    auto oldLayers = m_layers;
    auto oldIdx = m_activeLayerIdx;

    int w = m_frames[m_selectedFrameIdx].GetWidth();
    int h = m_frames[m_selectedFrameIdx].GetHeight();
    wxBitmap mergedBmp(w, h, 32);
    mergedBmp.UseAlpha();

    {
        wxMemoryDC memDC(mergedBmp);
        wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
        if (gc) {
            gc->SetAntialiasMode(wxANTIALIAS_NONE);
            gc->SetCompositionMode(wxCOMPOSITION_SOURCE);
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(0, 0, w, h);

            gc->SetCompositionMode(wxCOMPOSITION_OVER);
            for (int idx : realIndices) {
                if (m_layers[idx].isVisible && m_layers[idx].bitmap.IsOk()) {
                    gc->DrawBitmap(m_layers[idx].bitmap, m_layers[idx].x, m_layers[idx].y, m_layers[idx].bitmap.GetWidth(), m_layers[idx].bitmap.GetHeight());
                }
            }
            delete gc;
        }
    }

    auto newLayers = m_layers;
    int targetIdx = realIndices[0];
    newLayers[targetIdx].image = mergedBmp.ConvertToImage();
    newLayers[targetIdx].bitmap = mergedBmp;
    newLayers[targetIdx].name = L"Sloučená vrstva";
    newLayers[targetIdx].x = 0;
    newLayers[targetIdx].y = 0;

    for (int i = static_cast<int>(realIndices.size()) - 1; i > 0; i--) {
        newLayers.erase(newLayers.begin() + realIndices[i]);
    }

    int newIdx = targetIdx;

    auto execute = [this, newLayers, newIdx]() { m_layers = newLayers; m_activeLayerIdx = newIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    auto undo = [this, oldLayers, oldIdx]() { m_layers = oldLayers; m_activeLayerIdx = oldIdx; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Sloučeny vrstvy", undo, execute));
}

// Prompts for width/height and appends a new blank transparent frame to the GFX archive.
void GfxEditor::AddNewCanvasFrame() {
    int defaultW = 800;
    int defaultH = 600;

    if (!m_frames.empty() && m_selectedFrameIdx >= 0 && m_selectedFrameIdx < m_frames.size()) {
        defaultW = m_frames[m_selectedFrameIdx].GetWidth();
        defaultH = m_frames[m_selectedFrameIdx].GetHeight();
    }

    wxDialog dlg(m_canvas, wxID_ANY, L"Nové plátno", wxDefaultPosition, wxDefaultSize);
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    wxFlexGridSizer* grid = new wxFlexGridSizer(2, 2, 10, 10);
    grid->Add(new wxStaticText(&dlg, wxID_ANY, L"Šířka (px):"), 0, wxALIGN_CENTER_VERTICAL);
    wxSpinCtrl* spW = new wxSpinCtrl(&dlg, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(120, -1), wxSP_ARROW_KEYS, 1, 8192, defaultW);
    grid->Add(spW, 1, wxEXPAND);

    grid->Add(new wxStaticText(&dlg, wxID_ANY, L"Výška (px):"), 0, wxALIGN_CENTER_VERTICAL);
    wxSpinCtrl* spH = new wxSpinCtrl(&dlg, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(120, -1), wxSP_ARROW_KEYS, 1, 8192, defaultH);
    grid->Add(spH, 1, wxEXPAND);

    mainSizer->Add(grid, 1, wxALL | wxEXPAND, 15);
    mainSizer->Add(new wxStaticLine(&dlg, wxID_ANY), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 15);

    wxBoxSizer* btnSizer = new wxBoxSizer(wxHORIZONTAL);
    wxButton* btnOk = new wxButton(&dlg, wxID_ANY, L"Vytvořit");
    wxButton* btnCancel = new wxButton(&dlg, wxID_ANY, L"Zrušit");

    btnOk->Bind(wxEVT_BUTTON, [&dlg](wxCommandEvent&) { dlg.EndModal(wxID_OK); });
    btnCancel->Bind(wxEVT_BUTTON, [&dlg](wxCommandEvent&) { dlg.EndModal(wxID_CANCEL); });

    btnSizer->Add(btnOk, 0, wxRIGHT, 10);
    btnSizer->Add(btnCancel, 0, 0);

    mainSizer->Add(btnSizer, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 15);

    dlg.SetSizerAndFit(mainSizer);
    dlg.Centre(wxBOTH);

    if (dlg.ShowModal() != wxID_OK) return;

    long w = spW->GetValue();
    long h = spH->GetValue();

    if (w <= 0 || h <= 0) return;

    if (!m_layers.empty() && m_canvas && m_canvas->IsEditMode()) FlattenLayersToCurrentFrame();

    wxImage newImg(w, h, true);
    newImg.InitAlpha();
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) newImg.SetAlpha(x, y, 0);
    }

    newImg.SetOption("GfxPixelsModified", 1);
    newImg.SetOption("OffsetX", 0);
    newImg.SetOption("OffsetY", 0);
    newImg.SetOption("BPP", 24);

    if (!m_frames.empty()) {
        if (m_frames[0].HasOption("CompMethod")) newImg.SetOption("CompMethod", m_frames[0].GetOptionInt("CompMethod"));
        if (m_frames[0].HasOption("ArchiveFlags")) newImg.SetOption("ArchiveFlags", m_frames[0].GetOptionInt("ArchiveFlags"));
        if (m_frames[0].HasOption("GfxHeaderSig")) newImg.SetOption("GfxHeaderSig", m_frames[0].GetOption("GfxHeaderSig"));
    }

    int newIdx = m_frames.size();
    auto oldFrames = m_frames;
    auto oldIdx = m_selectedFrameIdx;
    auto newFrames = m_frames;
    newFrames.push_back(newImg);

    auto execute = [this, newFrames, newIdx]() {
        m_layers.clear();
        m_frames = newFrames;
        m_selectedFrameIdx = -1;
        SetSelectedFrame(newIdx);
        m_isDirty = true; UpdateTitleDirtyState(); RefreshContentBrowser();
        };

    auto undo = [this, oldFrames, oldIdx]() {
        m_layers.clear();
        m_frames = oldFrames;
        m_selectedFrameIdx = -1;
        SetSelectedFrame(oldIdx);
        m_isDirty = true; UpdateTitleDirtyState(); RefreshContentBrowser();
        };

    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Vytvořeno nové plátno", undo, execute));
}

// Aligns non-transparent bounding boxes of selected unlocked layers within the frame (1=L, 2=HC, 3=R, 4=T, 5=VC, 6=B, 7=Center).
void GfxEditor::AlignActiveLayer(int alignType) {
    if (m_layers.empty() || m_frames.empty()) return;

    std::vector<int> selections;
    long item = -1;
    for (;;) {
        item = m_toolsPanel->LstCtrl_Layers->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (item == -1) break;
        selections.push_back(static_cast<int>(item));
    }
    if (selections.empty()) selections.push_back((m_layers.size() - 1) - m_activeLayerIdx);

    std::vector<int> realIndices;
    for (size_t i = 0; i < selections.size(); i++) {
        int rIdx = (m_layers.size() - 1) - selections[i];
        if (rIdx == 0 || m_layers[rIdx].isLocked) continue;
        realIndices.push_back(rIdx);
    }

    if (realIndices.empty()) {
        wxMessageBox(L"Vybrané vrstvy jsou uzamčeny nebo se jedná o pozadí!", L"Zarovnání zrušeno", wxICON_WARNING);
        return;
    }

    auto oldLayers = m_layers;
    auto newLayers = m_layers;
    int frameW = m_frames[m_selectedFrameIdx].GetWidth();
    int frameH = m_frames[m_selectedFrameIdx].GetHeight();

    for (int rIdx : realIndices) {
        const wxImage& img = newLayers[rIdx].image;
        int w = img.GetWidth();
        int h = img.GetHeight();
        int minX = w, maxX = 0, minY = h, maxY = 0;
        bool found = false;
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                if (img.HasAlpha() ? img.GetAlpha(x, y) > 0 : true) {
                    if (x < minX) minX = x;
                    if (x > maxX) maxX = x;
                    if (y < minY) minY = y;
                    if (y > maxY) maxY = y;
                    found = true;
                }
            }
        }
        if (!found) continue;

        int objW = maxX - minX + 1;
        int objH = maxY - minY + 1;
        int targetX = newLayers[rIdx].x;
        int targetY = newLayers[rIdx].y;

        if (alignType == 1) targetX = -minX;
        else if (alignType == 2) targetX = (frameW / 2) - (minX + objW / 2);
        else if (alignType == 3) targetX = (frameW - 1) - maxX;
        else if (alignType == 4) targetY = -minY;
        else if (alignType == 5) targetY = (frameH / 2) - (minY + objH / 2);
        else if (alignType == 6) targetY = (frameH - 1) - maxY;
        else if (alignType == 7) {
            targetX = (frameW / 2) - (minX + objW / 2);
            targetY = (frameH / 2) - (minY + objH / 2);
        }

        newLayers[rIdx].x = targetX;
        newLayers[rIdx].y = targetY;
    }

    auto execute = [this, newLayers]() { m_layers = newLayers; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    auto undo = [this, oldLayers]() { m_layers = oldLayers; m_isDirty = true; UpdateTitleDirtyState(); SyncLayersUI(); FlattenLayersToCurrentFrame(); UpdateContentBrowserFrame(m_selectedFrameIdx); };
    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxEditCommand>("Zarovnání vrstev", undo, execute));
}