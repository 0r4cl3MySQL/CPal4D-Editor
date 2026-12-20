#include "FltEditor.h"
#include "FltEncoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>
#include <wx/dcscreen.h>
#include <wx/colordlg.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/image.h>
#include <wx/graphics.h>
#include <wx/stattext.h>
#include <wx/dataview.h>
#include <wx/spinctrl.h>
#include <functional>
#include <memory>
#include <utility>
#include <string>
#include <algorithm>

// Custom HSV saturation/value square + hue bar + RGB spinbox color picker with canvas eyedropper hook.
class FltColorPickerCtrl : public wxPanel {
private:
    float m_h = 0.0f, m_s = 0.0f, m_v = 0.0f;
    wxColour m_currentColor;
    wxBitmap m_svBitmap;
    wxBitmap m_hueBitmap;

    wxPanel* m_svPanel;
    wxPanel* m_huePanel;
    wxButton* m_dropperBtn;
    wxStaticText* m_lblMultiplier;

    wxSpinCtrl* m_spinR;
    wxSpinCtrl* m_spinG;
    wxSpinCtrl* m_spinB;
    bool m_isUpdatingSpins = false;

    bool m_draggingSV = false;
    bool m_draggingHue = false;

    std::function<void(wxColour)> m_onColorChange;
    std::function<void()> m_onColorChangeStart;
    std::function<void()> m_onColorChangeEnd;
    std::function<void()> m_onRequestEyedropper;

    static wxColour HSVtoRGB(float h, float s, float v) {
        if (s <= 0.0f) return wxColour(v * 255, v * 255, v * 255);
        float hh = h; if (hh >= 360.0f) hh = 0.0f; hh /= 60.0f;
        int i = (int)hh; float ff = hh - i;
        float p = v * (1.0f - s); float q = v * (1.0f - (s * ff)); float t = v * (1.0f - (s * (1.0f - ff)));
        switch (i) {
        case 0: return wxColour(v * 255, t * 255, p * 255);
        case 1: return wxColour(q * 255, v * 255, p * 255);
        case 2: return wxColour(p * 255, v * 255, t * 255);
        case 3: return wxColour(p * 255, q * 255, v * 255);
        case 4: return wxColour(t * 255, p * 255, v * 255);
        case 5: default: return wxColour(v * 255, p * 255, q * 255);
        }
    }

    static void RGBtoHSV(const wxColour& c, float& h, float& s, float& v) {
        float r = c.Red() / 255.0f; float g = c.Green() / 255.0f; float b = c.Blue() / 255.0f;
        float cmax = std::max({ r, g, b }), cmin = std::min({ r, g, b });
        v = cmax; float diff = cmax - cmin;
        if (cmax == 0.0f) s = 0.0f; else s = diff / cmax;
        if (diff > 0.0f) {
            if (cmax == r) h = 60.0f * (g - b) / diff;
            else if (cmax == g) h = 60.0f * (b - r) / diff + 120.0f;
            else if (cmax == b) h = 60.0f * (r - g) / diff + 240.0f;
            if (h < 0.0f) h += 360.0f;
        }
    }

    void GenerateSVBitmap(int w, int h) {
        if (w <= 0 || h <= 0) return;
        wxImage img(w, h); unsigned char* data = img.GetData();
        for (int y = 0; y < h; y++) {
            float v = 1.0f - (float)y / (h - 1);
            for (int x = 0; x < w; x++) {
                float s = (float)x / (w - 1);
                wxColour c = HSVtoRGB(m_h, s, v);
                *data++ = c.Red(); *data++ = c.Green(); *data++ = c.Blue();
            }
        }
        m_svBitmap = wxBitmap(img);
    }

    void GenerateHueBitmap(int h) {
        if (h <= 0) return;
        wxImage img(20, h); unsigned char* data = img.GetData();
        for (int y = 0; y < h; y++) {
            float hue = 360.0f - (((float)y / (h - 1)) * 360.0f);
            wxColour c = HSVtoRGB(hue, 1.0f, 1.0f);
            for (int x = 0; x < 20; x++) { *data++ = c.Red(); *data++ = c.Green(); *data++ = c.Blue(); }
        }
        m_hueBitmap = wxBitmap(img);
    }

    void UpdateLabels() {
        m_isUpdatingSpins = true;
        m_spinR->SetValue(m_currentColor.Red());
        m_spinG->SetValue(m_currentColor.Green());
        m_spinB->SetValue(m_currentColor.Blue());
        m_isUpdatingSpins = false;

        m_lblMultiplier->SetLabelMarkup(wxString::Format("**Stín/Barva:** R:%d G:%d B:%d", m_currentColor.Red(), m_currentColor.Green(), m_currentColor.Blue()));
    }

    void UpdateSVFromMouse(wxPoint pt) {
        wxSize sz = m_svPanel->GetClientSize(); if (sz.x <= 0 || sz.y <= 0) return;
        if (pt.x < 0) pt.x = 0; if (pt.x >= sz.x) pt.x = sz.x - 1;
        if (pt.y < 0) pt.y = 0; if (pt.y >= sz.y) pt.y = sz.y - 1;
        m_s = (float)pt.x / (sz.x - 1); m_v = 1.0f - ((float)pt.y / (sz.y - 1));
        wxColour base = HSVtoRGB(m_h, m_s, m_v);
        m_currentColor.Set(base.Red(), base.Green(), base.Blue(), 0);
        m_svPanel->Refresh(); UpdateLabels();
        if (m_onColorChange) m_onColorChange(m_currentColor);
    }

    void UpdateHueFromMouse(wxPoint pt) {
        wxSize sz = m_huePanel->GetClientSize(); if (sz.y <= 0) return;
        if (pt.y < 0) pt.y = 0; if (pt.y >= sz.y) pt.y = sz.y - 1;
        m_h = 360.0f - (((float)pt.y / (sz.y - 1)) * 360.0f);
        wxSize svSz = m_svPanel->GetClientSize(); if (svSz.x > 0 && svSz.y > 0) GenerateSVBitmap(svSz.x, svSz.y);
        wxColour base = HSVtoRGB(m_h, m_s, m_v);
        m_currentColor.Set(base.Red(), base.Green(), base.Blue(), 0);
        m_huePanel->Refresh(); m_svPanel->Refresh(); UpdateLabels();
        if (m_onColorChange) m_onColorChange(m_currentColor);
    }

public:
    FltColorPickerCtrl(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
        wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
        wxBoxSizer* topSizer = new wxBoxSizer(wxHORIZONTAL);

        // Saturation/Value gradient square (double-click opens system wxColourDialog)
        m_svPanel = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxSize(-1, 150), wxBORDER_SUNKEN);
        m_svPanel->SetBackgroundStyle(wxBG_STYLE_PAINT);
        m_svPanel->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) { GenerateSVBitmap(e.GetSize().GetWidth(), e.GetSize().GetHeight()); m_svPanel->Refresh(); e.Skip(); });
        m_svPanel->Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(m_svPanel);
            if (m_svBitmap.IsOk()) dc.DrawBitmap(m_svBitmap, 0, 0, false);
            wxSize sz = m_svPanel->GetClientSize(); if (sz.x <= 0 || sz.y <= 0) return;
            int cx = (int)(m_s * (sz.x - 1)); int cy = (int)((1.0f - m_v) * (sz.y - 1));
            dc.SetPen(wxPen(*wxWHITE, 1)); dc.SetBrush(*wxTRANSPARENT_BRUSH); dc.DrawCircle(cx, cy, 4);
            dc.SetPen(wxPen(*wxBLACK, 1)); dc.DrawCircle(cx, cy, 5);
            });

        m_svPanel->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& e) { if (m_onColorChangeStart) m_onColorChangeStart(); m_draggingSV = true; m_svPanel->CaptureMouse(); UpdateSVFromMouse(e.GetPosition()); });
        m_svPanel->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) { if (m_draggingSV) { m_draggingSV = false; m_svPanel->ReleaseMouse(); if (m_onColorChangeEnd) m_onColorChangeEnd(); } });
        m_svPanel->Bind(wxEVT_MOTION, [this](wxMouseEvent& e) { if (m_draggingSV) UpdateSVFromMouse(e.GetPosition()); });

        m_svPanel->Bind(wxEVT_LEFT_DCLICK, [this](wxMouseEvent& e) {
            wxColourData data; data.SetColour(m_currentColor);
            wxColourDialog dialog(this, &data);
            if (dialog.ShowModal() == wxID_OK) {
                if (m_onColorChangeStart) m_onColorChangeStart();
                wxColour newCol = dialog.GetColourData().GetColour();
                SetColor(wxColour(newCol.Red(), newCol.Green(), newCol.Blue(), 0));
                if (m_onColorChange) m_onColorChange(m_currentColor);
                if (m_onColorChangeEnd) m_onColorChangeEnd();
            }
            });

        // Vertical Hue spectrum bar
        m_huePanel = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxSize(20, 150), wxBORDER_SUNKEN);
        m_huePanel->SetBackgroundStyle(wxBG_STYLE_PAINT);
        m_huePanel->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) { GenerateHueBitmap(e.GetSize().GetHeight()); m_huePanel->Refresh(); e.Skip(); });
        m_huePanel->Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(m_huePanel);
            if (m_hueBitmap.IsOk()) dc.DrawBitmap(m_hueBitmap, 0, 0, false);
            wxSize sz = m_huePanel->GetClientSize(); if (sz.y <= 0) return;
            int cy = (int)((1.0f - (m_h / 360.0f)) * (sz.y - 1));
            dc.SetPen(wxPen(*wxBLACK, 2)); dc.DrawLine(0, cy, 20, cy);
            });

        m_huePanel->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& e) { if (m_onColorChangeStart) m_onColorChangeStart(); m_draggingHue = true; m_huePanel->CaptureMouse(); UpdateHueFromMouse(e.GetPosition()); });
        m_huePanel->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) { if (m_draggingHue) { m_draggingHue = false; m_huePanel->ReleaseMouse(); if (m_onColorChangeEnd) m_onColorChangeEnd(); } });
        m_huePanel->Bind(wxEVT_MOTION, [this](wxMouseEvent& e) { if (m_draggingHue) UpdateHueFromMouse(e.GetPosition()); });

        topSizer->Add(m_svPanel, 1, wxEXPAND | wxRIGHT, 5); topSizer->Add(m_huePanel, 0, wxEXPAND | wxRIGHT, 5);
        mainSizer->Add(topSizer, 0, wxEXPAND | wxALL, 5);

        // Numeric RGB spinboxes
        wxBoxSizer* spinSizer = new wxBoxSizer(wxHORIZONTAL);
        m_spinR = new wxSpinCtrl(this, wxID_ANY, "", wxDefaultPosition, wxSize(50, -1), wxSP_ARROW_KEYS, 0, 255, 255);
        m_spinG = new wxSpinCtrl(this, wxID_ANY, "", wxDefaultPosition, wxSize(50, -1), wxSP_ARROW_KEYS, 0, 255, 255);
        m_spinB = new wxSpinCtrl(this, wxID_ANY, "", wxDefaultPosition, wxSize(50, -1), wxSP_ARROW_KEYS, 0, 255, 255);

        spinSizer->Add(new wxStaticText(this, wxID_ANY, "R:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        spinSizer->Add(m_spinR, 1, wxRIGHT, 8);
        spinSizer->Add(new wxStaticText(this, wxID_ANY, "G:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        spinSizer->Add(m_spinG, 1, wxRIGHT, 8);
        spinSizer->Add(new wxStaticText(this, wxID_ANY, "B:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        spinSizer->Add(m_spinB, 1, 0, 0);

        mainSizer->Add(spinSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

        auto onSpin = [this](wxCommandEvent&) {
            if (m_isUpdatingSpins) return;
            if (m_onColorChangeStart) m_onColorChangeStart();
            wxColour c(m_spinR->GetValue(), m_spinG->GetValue(), m_spinB->GetValue(), 0);
            m_currentColor = c;
            RGBtoHSV(c, m_h, m_s, m_v);
            wxSize svSz = m_svPanel->GetClientSize(); if (svSz.x > 0 && svSz.y > 0) GenerateSVBitmap(svSz.x, svSz.y);
            wxSize hueSz = m_huePanel->GetClientSize(); if (hueSz.y > 0) GenerateHueBitmap(hueSz.y);
            m_svPanel->Refresh(); m_huePanel->Refresh();
            UpdateLabels();
            if (m_onColorChange) m_onColorChange(m_currentColor);
            if (m_onColorChangeEnd) m_onColorChangeEnd();
            };

        m_spinR->Bind(wxEVT_SPINCTRL, onSpin); m_spinR->Bind(wxEVT_TEXT, onSpin);
        m_spinG->Bind(wxEVT_SPINCTRL, onSpin); m_spinG->Bind(wxEVT_TEXT, onSpin);
        m_spinB->Bind(wxEVT_SPINCTRL, onSpin); m_spinB->Bind(wxEVT_TEXT, onSpin);

        m_lblMultiplier = new wxStaticText(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxALIGN_CENTER);
        mainSizer->Add(m_lblMultiplier, 0, wxEXPAND | wxALL, 2);
        m_dropperBtn = new wxButton(this, wxID_ANY, "Kapátko (Klikni do plátna)");
        m_dropperBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_onRequestEyedropper) m_onRequestEyedropper(); });
        mainSizer->Add(m_dropperBtn, 0, wxEXPAND | wxALL, 5);
        SetSizer(mainSizer);

        m_currentColor = wxColour(255, 255, 255, 0); RGBtoHSV(m_currentColor, m_h, m_s, m_v); UpdateLabels();
    }

    void SetColor(const wxColour& c) {
        if (c == m_currentColor) return;
        m_currentColor = c;
        RGBtoHSV(c, m_h, m_s, m_v);
        wxSize svSz = m_svPanel->GetClientSize(); if (svSz.x > 0 && svSz.y > 0) GenerateSVBitmap(svSz.x, svSz.y);
        wxSize hueSz = m_huePanel->GetClientSize(); if (hueSz.y > 0) GenerateHueBitmap(hueSz.y);
        m_svPanel->Refresh(); m_huePanel->Refresh(); UpdateLabels();
    }

    void SetOnColorChange(std::function<void(wxColour)> cb) { m_onColorChange = cb; }
    void SetOnColorChangeStart(std::function<void()> cb) { m_onColorChangeStart = cb; }
    void SetOnColorChangeEnd(std::function<void()> cb) { m_onColorChangeEnd = cb; }
    void SetOnDropperRequest(std::function<void()> cb) { m_onRequestEyedropper = cb; }
};

// Generic lambda-backed undo/redo command for FLT polygon and material edits.
class FltModifyCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute; std::string m_desc;
public:
    FltModifyCommand(std::string desc, std::function<void()> undo, std::function<void()> execute) : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); } void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "FLT Editor"; } std::string GetDescription() const override { return m_desc; }
};

// Initializes the FLT tools panel, mounts primary/edge color pickers, and wires bidirectional canvas callbacks.
FltEditor::FltEditor(FltCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxScrolledWindow* toolsContainer)
    : m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar), m_toolsContainer(toolsContainer) {

    if (m_toolsContainer) {
        m_toolsPanel = new P_FltToolsPanel(m_toolsContainer); m_toolsPanel->Hide();

        // 1. Primary fill/center color picker (maps to material Block 1)
        m_colorPicker = new FltColorPickerCtrl(m_toolsPanel->VP_FilterColorFill);
        wxBoxSizer* pickerSizer = new wxBoxSizer(wxVERTICAL);
        pickerSizer->Add(m_colorPicker, 1, wxEXPAND | wxALL, 0);
        m_toolsPanel->VP_FilterColorFill->SetSizer(pickerSizer); m_toolsPanel->VP_FilterColorFill->Layout();

        m_colorPicker->SetOnColorChangeStart([this]() { if (m_canvas) m_colorStartScene = m_canvas->GetScene(); });
        m_colorPicker->SetOnColorChange([this](wxColour c) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    flt->color.Set(c.Red(), c.Green(), c.Blue(), 0);
                    m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                }
            }
            });
        m_colorPicker->SetOnColorChangeEnd([this]() { if (m_canvas && m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(m_colorStartScene, m_canvas->GetScene(), "Změna barvy filtru"); });
        m_colorPicker->SetOnDropperRequest([this]() { if (m_canvas) { m_colorStartScene = m_canvas->GetScene(); m_canvas->SetEyedropperMode(true); } });

        // 2. Secondary edge color picker (maps to material Block 2)
        m_colorPickerEdge = new FltColorPickerCtrl(m_toolsPanel->VP_FilterColorEdge);
        wxBoxSizer* pickerEdgeSizer = new wxBoxSizer(wxVERTICAL);
        pickerEdgeSizer->Add(m_colorPickerEdge, 1, wxEXPAND | wxALL, 0);
        m_toolsPanel->VP_FilterColorEdge->SetSizer(pickerEdgeSizer); m_toolsPanel->VP_FilterColorEdge->Layout();

        m_colorPickerEdge->SetOnColorChangeStart([this]() { if (m_canvas) m_colorStartScene = m_canvas->GetScene(); });
        m_colorPickerEdge->SetOnColorChange([this](wxColour c) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    flt->colorEdge.Set(c.Red(), c.Green(), c.Blue(), 0);
                    m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                }
            }
            });
        m_colorPickerEdge->SetOnColorChangeEnd([this]() { if (m_canvas && m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(m_colorStartScene, m_canvas->GetScene(), "Změna barvy na okraji filtru"); });

        // 3. Gradient toggle checkbox
        m_toolsPanel->ChcB_GradientPolygon->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    FltScene oldScene = m_canvas->GetScene();
                    flt->isGradient = e.IsChecked();
                    flt->colorEdgeFlag = flt->isGradient ? 16 : 0;
                    m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(oldScene, m_canvas->GetScene(), "Přepnutí režimu gradientu");
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                    UpdateToolsUI();
                }
            }
            });

        // 4. Tool mode buttons, filter parameter spinners, grid controls, and layer listbox
        m_toolsPanel->RdBtn_SelectFilter->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (!m_isUpdatingUI) SetToolMode(0); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->RdBtn_CreatePolygonFilter->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (!m_isUpdatingUI) SetToolMode(1); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->Btn_DeleteFilter->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteNode(); if (m_canvas) m_canvas->SetFocus(); });

        auto onIdChange = [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    flt->filterId = m_toolsPanel->SpnCtrl_FilterId->GetValue(); m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                }
            }
            };
        m_toolsPanel->SpnCtrl_FilterId->Bind(wxEVT_SPINCTRL, onIdChange); m_toolsPanel->SpnCtrl_FilterId->Bind(wxEVT_TEXT, onIdChange);

        auto onFlagChange = [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    flt->flag = m_toolsPanel->SpnCtrl_FilterFlag->GetValue(); m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                }
            }
            };
        m_toolsPanel->SpnCtrl_FilterFlag->Bind(wxEVT_SPINCTRL, onFlagChange); m_toolsPanel->SpnCtrl_FilterFlag->Bind(wxEVT_TEXT, onFlagChange);

        m_toolsPanel->ChcB_ShowGridCbx->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) { if (m_canvas && !m_isUpdatingUI) { m_canvas->SetGridShown(e.IsChecked()); UpdateToolsUI(); m_canvas->SetFocus(); } });
        m_toolsPanel->ChcB_SnapGridCbx->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) { if (m_canvas && !m_isUpdatingUI) { m_canvas->SetSnapEnabled(e.IsChecked()); UpdateToolsUI(); m_canvas->SetFocus(); } });
        m_toolsPanel->Sld_GridSizeCbx->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) { if (m_canvas && !m_isUpdatingUI) { m_canvas->SetGridSize(e.GetInt()); m_canvas->SetFocus(); } });

        m_toolsPanel->ChC_BlendMode->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    flt->blendMode = e.GetSelection();
                    m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                }
            }
            });

        auto onPolyIdChange = [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    flt->type = m_toolsPanel->SpnCtrl_FilterID->GetValue();
                    m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                }
            }
            };
        m_toolsPanel->SpnCtrl_FilterID->Bind(wxEVT_SPINCTRL, onPolyIdChange);
        m_toolsPanel->SpnCtrl_FilterID->Bind(wxEVT_TEXT, onPolyIdChange);

        m_toolsPanel->ChC_Dummy->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) {
                m_canvas->SetDummyCharacter(e.GetSelection());
                m_canvas->SetFocus();
            }
            });

        m_toolsPanel->LsB_Layers->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            int sel = e.GetSelection();
            if (sel != wxNOT_FOUND && m_canvas) {
                intptr_t polyId = (intptr_t)m_toolsPanel->LsB_Layers->GetClientData(sel);
                m_canvas->SelectFilter((int)polyId); m_canvas->SetFocus();
            }
            });

        // Forward canvas shortcuts (Ctrl+D, Ctrl+P, arrows, Delete) when focus is inside the sidebar
        auto hijackFocus = [this](wxKeyEvent& e) {
            int key = e.GetKeyCode();
            bool ctrl = e.GetModifiers() == wxMOD_CONTROL;
            if ((ctrl && key == 'D') || (ctrl && key == 'P') ||
                key == WXK_UP || key == WXK_DOWN || key == WXK_LEFT || key == WXK_RIGHT ||
                key == WXK_DELETE || key == WXK_NUMPAD_DELETE) {
                if (m_canvas) {
                    m_canvas->SetFocus();
                    m_canvas->GetEventHandler()->ProcessEvent(e);
                }
                return;
            }
            e.Skip();
            };
        m_toolsPanel->Bind(wxEVT_CHAR_HOOK, hijackFocus);
    }

    // Wire canvas history, selection, eyedropper, and preview-toggle callbacks
    if (m_canvas) {
        m_canvas->cb_PushHistory = [this](const FltScene& oldScene, const FltScene& newScene, const std::string& actionDesc) {
            auto execute = [this, newScene]() { m_canvas->SetSceneDirect(newScene); if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
            auto undo = [this, oldScene]() { m_canvas->SetSceneDirect(oldScene); if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
            GlobalHistory::GetInstance().AddCommand(std::make_shared< FltModifyCommand >(actionDesc, undo, execute));
            };
        m_canvas->cb_PathsChanged = [this]() { if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
        m_canvas->cb_SelectionChanged = [this]() { UpdateToolsUI(); };

        m_canvas->cb_ColorPicked = [this](wxColour c) {
            if (m_isUpdatingUI) return;
            int activeId = m_canvas->GetSelectedFilterId();
            if (activeId != -1) {
                FltPolygon* flt = m_canvas->GetFilterById(activeId);
                if (flt) {
                    c.Set(c.Red(), c.Green(), c.Blue(), 0);
                    m_colorPicker->SetColor(c); flt->color.Set(c.Red(), c.Green(), c.Blue(), c.Alpha()); m_canvas->SetSceneDirect(m_canvas->GetScene());
                    if (m_pg) {
                        wxString rgbStr = wxString::Format("RGBA(%d, %d, %d, %d)", c.Red(), c.Green(), c.Blue(), c.Alpha());
                        wxString propName = wxString::Format("flt_obj_%d_color", flt->id);
                        if (m_pg->GetProperty(propName)) m_pg->SetPropertyValue(propName, rgbStr);
                    }
                    if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(m_colorStartScene, m_canvas->GetScene(), "Kapátko použito");
                }
            }
            };

        m_canvas->cb_ToggleDummyMode = [this]() { ToggleDummyMode(); };
        m_canvas->cb_ToggleShowPaths = [this]() { ToggleShowPaths(); };
    }
}

// Loads a .flt file (preferring Edited/), populates the canvas, and shows the FLT tools panel.
void FltEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas || !m_projectManager) return;
    m_relativePath = relativePath;
    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(relativePath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
    std::filesystem::path dataPath = std::filesystem::exists(editedPath) ? editedPath : originalPath;

    m_fileName = dataPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText("Načítáni FLT filtrů...");
    m_canvas->LoadFltFile(dataPath, originalPath, editRoot);
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("FLT filtry načteny: Nalezeno %d zón.", m_canvas->GetFilterCount()));
    ShowTools();
}

void FltEditor::Clear() {
    if (m_canvas) { m_canvas->SetEditMode(false); m_canvas->ClearCanvas(); }
    if (m_toolsPanel) m_toolsPanel->LsB_Layers->Clear();
    m_pg = nullptr;
}

bool FltEditor::Save() {
    if (!IsDirty()) { wxMessageBox(L"Nejsou k dispozici žadné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    return InternalSave(false);
}

bool FltEditor::SilentSave() { return InternalSave(true); }

// Encodes the filter scene to the Edited folder and records the modification in the project database.
bool FltEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(m_relativePath);

    if (FltEncoder::Encode(originalPath.string(), savePath.string(), m_canvas->GetScene())) {
        m_projectManager->SaveFltModification(m_relativePath, "1"); m_canvas->MarkSaved();
        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI();
        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: FLT uložen." : "FLT filtry úspěšně uloženy.");
        if (!silent) wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()), L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Nepodařilo se zapsat fyzický FLT soubor!", L"Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

// Deletes the Edited .flt file and DB flag, clears undo history, and reloads the original file.
void FltEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;
    int answer = wxMessageBox(L"Opravdu chcete obnovit původní FLT soubor a smazat záznam z databáze?", L"Obnova", wxYES_NO | wxICON_WARNING);
    if (answer == wxYES) {
        m_projectManager->ClearFltModifications(m_relativePath);
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);
        GlobalHistory::GetInstance().ClearHistory(); LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
        wxMessageBox(L"Soubor byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

bool FltEditor::IsDirty() const { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }

// Routes shared main-toolbar actions (Edit Mode + notebook tab switch, Save, Select/Draw tools, Delete).
void FltEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        bool isEditing = !m_canvas->IsEditMode();

        // Turn off dummy character and path overlays when leaving Edit Mode
        if (!isEditing) {
            m_canvas->SetDummyModeEnabled(false);
            m_canvas->SetShowPathsEnabled(false);
        }

        m_canvas->SetEditMode(isEditing);
        SetToolMode(isEditing ? 0 : -1);

        if (isEditing) m_canvas->SetFocus();

        if (m_statusBar) m_statusBar->SetStatusText(isEditing ? L"Režim úprav FLT AKTIVOVÁN." : L"Režim úprav FLT VYPNUT.");
        UpdateToolsUI();

        // Automatically switch the sidebar notebook between Properties (0) and the FLT Tools tab
        if (m_toolsContainer) {
            wxWindow* current = m_toolsContainer->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    for (size_t i = 0; i < book->GetPageCount(); i++) {
                        wxWindow* page = book->GetPage(i);
                        if (page == m_toolsContainer || m_toolsContainer->GetParent() == page || (m_toolsContainer->GetParent() && m_toolsContainer->GetParent()->GetParent() == page)) {
                            book->SetSelection(m_canvas->IsEditMode() ? i : 0); break;
                        }
                    }
                    break;
                }
                current = current->GetParent();
            }
        }
    }
    else if (action == EditorAction::SaveMemory) { Save(); }

    if (m_canvas->IsEditMode() && !m_canvas->IsDummyModeEnabled()) {
        if (action == EditorAction::ToolSelect) SetToolMode(0);
        else if (action == EditorAction::ToolDrawPoly) SetToolMode(1);
        else if (action == EditorAction::DeleteSelected) DeleteNode();
    }
}

void FltEditor::SetToolMode(int mode) { if (m_canvas) { m_canvas->SetToolMode(mode); UpdateToolsUI(); } }
void FltEditor::DeleteNode() { if (m_canvas) m_canvas->DeleteSelectedNode(); }
void FltEditor::ToggleGrid() { if (m_canvas) { m_canvas->SetGridShown(!m_canvas->IsGridShown()); UpdateToolsUI(); } }
void FltEditor::ToggleSnap() { if (m_canvas) { m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled()); UpdateToolsUI(); } }

void FltEditor::ToggleDummyMode() {
    if (m_canvas) {
        m_canvas->SetDummyModeEnabled(!m_canvas->IsDummyModeEnabled());
        UpdateToolsUI();
        m_canvas->SetFocus();
    }
}

void FltEditor::ToggleShowPaths() {
    if (m_canvas) {
        m_canvas->SetShowPathsEnabled(!m_canvas->IsShowPathsEnabled());
        UpdateToolsUI();
        m_canvas->SetFocus();
    }
}

// Mounts the FLT tools panel inside the shared sidebar container, hiding any other editor's panel.
void FltEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) { if (node->GetData() != m_toolsPanel) node->GetData()->Hide(); }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
    sizer->Clear(false); sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0); m_toolsPanel->Show(); UpdateToolsUI(); m_toolsContainer->Layout(); sizer->FitInside(m_toolsContainer);
}

void FltEditor::HideTools() { if (m_toolsPanel) m_toolsPanel->Hide(); }

// Synchronizes tool radio buttons, grid controls, filter list, blend/radius/flag fields, and both color pickers.
void FltEditor::UpdateToolsUI() {
    if (!m_toolsPanel || !m_canvas || m_isUpdatingUI) return;
    m_isUpdatingUI = true;

    bool isEdit = m_canvas->IsEditMode();
    if (m_toolsPanel->IsEnabled() != isEdit) m_toolsPanel->Enable(isEdit);

    if (isEdit) {
        int mode = m_canvas->GetToolMode();
        bool noDummy = !m_canvas->IsDummyModeEnabled();

        m_toolsPanel->RdBtn_SelectFilter->Enable(noDummy);
        m_toolsPanel->RdBtn_CreatePolygonFilter->Enable(noDummy);
        m_toolsPanel->Btn_DeleteFilter->Enable(noDummy);
        m_toolsPanel->ChC_Dummy->Enable(!noDummy);
        m_toolsPanel->RdBtn_SelectFilter->SetValue(mode == 0);
        m_toolsPanel->RdBtn_CreatePolygonFilter->SetValue(mode == 1);

        if (m_toolsPanel->ChcB_ShowGridCbx->GetValue() != m_canvas->IsGridShown()) m_toolsPanel->ChcB_ShowGridCbx->SetValue(m_canvas->IsGridShown());
        if (m_toolsPanel->ChcB_SnapGridCbx->GetValue() != m_canvas->IsSnapEnabled()) m_toolsPanel->ChcB_SnapGridCbx->SetValue(m_canvas->IsSnapEnabled());
        if (m_canvas->GetGridSize() > 0 && m_toolsPanel->Sld_GridSizeCbx->GetValue() != m_canvas->GetGridSize()) m_toolsPanel->Sld_GridSizeCbx->SetValue(m_canvas->GetGridSize());

        // Rebuild layer listbox only when polygon count or IDs have changed
        const auto& polys = m_canvas->GetScene().polygons; bool needsRebuildLayers = false;
        if (m_toolsPanel->LsB_Layers->GetCount() != polys.size()) { needsRebuildLayers = true; }
        else {
            for (size_t i = 0; i < polys.size(); i++) {
                if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) != polys[i].id) { needsRebuildLayers = true; break; }
            }
        }

        if (needsRebuildLayers) {
            m_toolsPanel->LsB_Layers->Clear();
            for (const auto& poly : polys) m_toolsPanel->LsB_Layers->Append(wxString::Format("Filtr: %d", poly.filterId), (void*)(intptr_t)poly.id);
        }

        int activeId = m_canvas->GetSelectedFilterId();
        if (activeId != -1 && noDummy) {
            for (unsigned int i = 0; i < m_toolsPanel->LsB_Layers->GetCount(); i++) {
                if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) == activeId) {
                    if (m_toolsPanel->LsB_Layers->GetSelection() != i) m_toolsPanel->LsB_Layers->SetSelection(i); break;
                }
            }

            FltPolygon* flt = m_canvas->GetFilterById(activeId);
            if (flt) {
                m_toolsPanel->SpnCtrl_FilterId->Enable(true);
                m_toolsPanel->SpnCtrl_FilterFlag->Enable(true);
                m_toolsPanel->ChcB_GradientPolygon->Enable(true);

                if (m_colorPicker) m_colorPicker->Enable(true);
                if (m_colorPickerEdge) m_colorPickerEdge->Enable(flt->isGradient);

                m_toolsPanel->ChC_BlendMode->Enable(true);
                if (m_toolsPanel->ChC_BlendMode->GetSelection() != flt->blendMode) m_toolsPanel->ChC_BlendMode->SetSelection(flt->blendMode);

                m_toolsPanel->SpnCtrl_FilterID->Enable(true);
                if (m_toolsPanel->SpnCtrl_FilterID->GetValue() != flt->type) m_toolsPanel->SpnCtrl_FilterID->SetValue(flt->type);

                if (m_toolsPanel->SpnCtrl_FilterId->GetValue() != flt->filterId) m_toolsPanel->SpnCtrl_FilterId->SetValue(flt->filterId);
                if (m_toolsPanel->SpnCtrl_FilterFlag->GetValue() != flt->flag) m_toolsPanel->SpnCtrl_FilterFlag->SetValue(flt->flag);
                if (m_toolsPanel->ChcB_GradientPolygon->GetValue() != flt->isGradient) m_toolsPanel->ChcB_GradientPolygon->SetValue(flt->isGradient);

                if (m_colorPicker) m_colorPicker->SetColor(flt->color);
                if (m_colorPickerEdge) m_colorPickerEdge->SetColor(flt->colorEdge);
            }
        }
        else {
            m_toolsPanel->LsB_Layers->SetSelection(wxNOT_FOUND);
            m_toolsPanel->SpnCtrl_FilterId->Enable(false); m_toolsPanel->SpnCtrl_FilterId->SetValue(0);
            m_toolsPanel->SpnCtrl_FilterFlag->Enable(false); m_toolsPanel->SpnCtrl_FilterFlag->SetValue(0);
            m_toolsPanel->ChcB_GradientPolygon->Enable(false); m_toolsPanel->ChcB_GradientPolygon->SetValue(false);

            m_toolsPanel->ChC_BlendMode->Enable(false);

            m_toolsPanel->SpnCtrl_FilterID->Enable(false);
            m_toolsPanel->SpnCtrl_FilterID->SetValue(1);

            if (m_colorPicker) m_colorPicker->Enable(false);
            if (m_colorPickerEdge) m_colorPickerEdge->Enable(false);
        }

        m_toolsPanel->Btn_DeleteFilter->Enable(activeId != -1 && noDummy);
    }
    m_isUpdatingUI = false;
}

// Populates the PropertyGrid with file metadata, display toggles, and per-filter parameters and vertices.
void FltEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas) return;
    m_pg = pg; int count = m_canvas->GetFilterCount(); pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti FLT", "Cat_FLT"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "flt_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Počet filtrů", "flt_count", count))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catDisp = pg->Append(new wxPropertyCategory("Nastavení zobrazení", "Cat_FLT_Disp"));
    wxPGProperty* pBgW = pg->AppendIn(catDisp, new wxBoolProperty("Bílé testovací pozadí", "flt_bg_white", m_canvas->IsWhiteBackground()));
    pg->SetPropertyAttribute(pBgW, wxPG_BOOL_USE_CHECKBOX, true);

    for (int i = 0; i < count; ++i) {
        FltPolygon* flt = m_canvas->GetFilter(i);
        wxPGProperty* catItem = pg->Append(new wxPropertyCategory(wxString::Format("Filtr [ID: %d]", flt->filterId), wxString::Format("flt_cat_%d", flt->id)));
        pg->AppendIn(catItem, new wxIntProperty("Počet bodů", wxString::Format("flt_obj_%d_pts", flt->id), (int)flt->points.size()))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("Reřim prolnutí (0-3)", wxString::Format("flt_obj_%d_blend", flt->id), flt->blendMode));
        pg->AppendIn(catItem, new wxIntProperty("Poloměr prolnutí", wxString::Format("flt_obj_%d_fltid", flt->id), flt->filterId));
        pg->AppendIn(catItem, new wxIntProperty("Flag", wxString::Format("flt_obj_%d_flag", flt->id), flt->flag));

        pg->AppendIn(catItem, new wxIntProperty("Polygon ID (typ)", wxString::Format("flt_obj_%d_type", flt->id), flt->type));

        pg->AppendIn(catItem, new wxIntProperty("Střed: Flag", wxString::Format("flt_obj_%d_cflag", flt->id), flt->colorFlag));
        wxString rgbStr = wxString::Format("RGBA(%d, %d, %d, %d)", flt->color.Red(), flt->color.Green(), flt->color.Blue(), flt->color.Alpha());
        pg->AppendIn(catItem, new wxStringProperty("Střed: Barva", wxString::Format("flt_obj_%d_color", flt->id), rgbStr))->ChangeFlag(wxPG_PROP_READONLY, true);

        pg->AppendIn(catItem, new wxIntProperty("Okraj: Flag (0=Prolnutí)", wxString::Format("flt_obj_%d_eflag", flt->id), flt->colorEdgeFlag));
        wxString rgbEdgeStr = wxString::Format("RGBA(%d, %d, %d, %d)", flt->colorEdge.Red(), flt->colorEdge.Green(), flt->colorEdge.Blue(), flt->colorEdge.Alpha());
        pg->AppendIn(catItem, new wxStringProperty("Okraj: Barva", wxString::Format("flt_obj_%d_ecolor", flt->id), rgbEdgeStr))->ChangeFlag(wxPG_PROP_READONLY, true);

        for (size_t p = 0; p < flt->points.size(); ++p) {
            wxPGProperty* prop = pg->AppendIn(catItem, new wxStringProperty(wxString::Format("Bod %d", (int)p), wxString::Format("flt_obj_%d_p_%d", flt->id, (int)p), wxString::Format("[%.1f, %.1f]", flt->points[p].m_x, flt->points[p].m_y)));
            prop->ChangeFlag(wxPG_PROP_READONLY, true);
        }
        wxPGProperty* pVis = pg->AppendIn(catItem, new wxBoolProperty("Viditelnost", wxString::Format("flt_obj_%d_vis", flt->id), flt->isVisible));
        pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
    }
}

// Applies PropertyGrid edits (white background, visibility, fade radius, flags) to the canvas.
void FltEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxString name = event.GetProperty()->GetName();
    if (name == "flt_bg_white") { m_canvas->SetWhiteBackground(event.GetProperty()->GetValue().GetBool()); }
    else if (name.StartsWith("flt_obj_")) {
        long objId;
        if (name.Mid(8).BeforeFirst('_').ToLong(&objId)) {
            FltPolygon* flt = m_canvas->GetFilterById((int)objId);
            if (flt) {
                if (name.EndsWith("_vis")) { m_canvas->SetFilterVisibility((int)objId, event.GetProperty()->GetValue().GetBool()); }
                else if (name.EndsWith("_fltid")) { flt->filterId = event.GetProperty()->GetValue().GetInteger(); m_canvas->SetSceneDirect(m_canvas->GetScene()); UpdateToolsUI(); }
                else if (name.EndsWith("_flag")) { flt->flag = event.GetProperty()->GetValue().GetInteger(); m_canvas->SetSceneDirect(m_canvas->GetScene()); UpdateToolsUI(); }
                else if (name.EndsWith("_cflag")) { flt->colorFlag = event.GetProperty()->GetValue().GetInteger(); m_canvas->SetSceneDirect(m_canvas->GetScene()); }
                else if (name.EndsWith("_eflag")) { flt->colorEdgeFlag = event.GetProperty()->GetValue().GetInteger(); m_canvas->SetSceneDirect(m_canvas->GetScene()); }
            }
        }
    }
}