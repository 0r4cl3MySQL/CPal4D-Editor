#include "KsichtyEditor.h"
#include "KsichtyEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/dcbuffer.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full KsichtyEditor state snapshots.
class KsichtyEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    KsichtyEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

KsichtyEditor::KsichtyEditor(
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
        m_panel = new P_MiniGameKsichtyPanel(m_toolsContainer);
        if (m_panel->WP_PreviewPanel) {
            m_panel->WP_PreviewPanel->SetMinSize(wxSize(-1, 140));
            m_panel->WP_PreviewPanel->SetBackgroundStyle(wxBG_STYLE_PAINT);
            m_panel->WP_PreviewPanel->Bind(wxEVT_PAINT, &KsichtyEditor::OnPreviewPaint, this);
        }
        m_panel->Hide();
        BindPanelEvents();
    }
}

KsichtyEditor::~KsichtyEditor() {}

KsichtyEditor::KsichtySnapshot KsichtyEditor::CaptureSnapshot() const {
    KsichtySnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetKsichtyConfig();
        for (int i = 0; i < 8; ++i) snap.selectedParts[i] = m_canvas->GetKsichtyPart(i);
    }
    snap.selectedCategory = m_selectedCategory;
    return snap;
}

void KsichtyEditor::ApplySnapshot(const KsichtySnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetKsichtyConfigMutable() = snap.cfg;
    m_selectedCategory = snap.selectedCategory;
    for (int i = 0; i < 8; ++i) m_canvas->SetKsichtyPart(i, snap.selectedParts[i]);
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void KsichtyEditor::PushHistory(const std::string& desc, const KsichtySnapshot& before, const KsichtySnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<KsichtyEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void KsichtyEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void KsichtyEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void KsichtyEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetKsichtyConfig().isKsichty) return;

    m_isActive = true;
    m_canvas->SetKsichtyEditMode(true);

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
        m_statusBar->SetStatusText(L"Režim úprav minihry Ksichty AKTIVOVÁN.");
    }
}

void KsichtyEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->SetKsichtyEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

// Draws the currently selected face-part variant centered inside WP_PreviewPanel.
void KsichtyEditor::OnPreviewPaint(wxPaintEvent& /*evt*/) {
    if (!m_panel || !m_panel->WP_PreviewPanel) return;
    wxAutoBufferedPaintDC dc(m_panel->WP_PreviewPanel);
    wxSize sz = m_panel->WP_PreviewPanel->GetClientSize();

    dc.SetBrush(wxBrush(wxColour(35, 35, 35)));
    dc.SetPen(wxPen(wxColour(70, 70, 70)));
    dc.DrawRectangle(0, 0, sz.GetWidth(), sz.GetHeight());

    if (!m_canvas || !m_canvas->GetKsichtyConfig().isKsichty) return;

    wxBitmap bmp = m_canvas->GetKsichtyPartBitmap(m_selectedCategory, m_canvas->GetKsichtyPart(m_selectedCategory));
    if (!bmp.IsOk()) {
        dc.SetTextForeground(wxColour(150, 150, 150));
        wxString msg = L"(Žádný náhled)";
        wxSize tsz = dc.GetTextExtent(msg);
        dc.DrawText(msg, (sz.GetWidth() - tsz.GetWidth()) / 2, (sz.GetHeight() - tsz.GetHeight()) / 2);
        return;
    }

    int pad = 8;
    int availW = std::max(1, sz.GetWidth() - pad * 2);
    int availH = std::max(1, sz.GetHeight() - pad * 2);
    float scale = std::min(static_cast<float>(availW) / bmp.GetWidth(), static_cast<float>(availH) / bmp.GetHeight());
    if (scale > 1.0f) scale = 1.0f;

    int drawW = std::max(1, static_cast<int>(bmp.GetWidth() * scale));
    int drawH = std::max(1, static_cast<int>(bmp.GetHeight() * scale));
    wxImage img = bmp.ConvertToImage();
    if (scale < 1.0f) img = img.Scale(drawW, drawH, wxIMAGE_QUALITY_HIGH);

    dc.DrawBitmap(wxBitmap(img), (sz.GetWidth() - drawW) / 2, (sz.GetHeight() - drawH) / 2, true);
}

void KsichtyEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        KsichtySnapshot before = CaptureSnapshot();
        auto& m = m_canvas->GetKsichtyConfigMutable().medalsafter;
        m.resize(3, 0);
        m[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
        m[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
        KsichtySnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí Ksichty", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_FaceType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_FaceType->GetSelection();
        if (sel != wxNOT_FOUND && sel >= 0 && sel < 8) {
            m_selectedCategory = sel;
            RefreshCategoryFields();
            RefreshVariantDropdown();
            if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        }
        });

    m_panel->SpnCtrl_StartGfx->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetKsichtyConfigMutable();
        if (cfg.startgfx.size() < 8) cfg.startgfx.resize(8, 0);
        int val = m_panel->SpnCtrl_StartGfx->GetValue();
        if (cfg.startgfx[m_selectedCategory] == val) return;

        KsichtySnapshot before = CaptureSnapshot();
        cfg.startgfx[m_selectedCategory] = val;
        KsichtySnapshot after = CaptureSnapshot();
        PushHistory("Změna startgfx Ksichty", before, after);
        RefreshVariantDropdown();
        if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_NumSprites->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetKsichtyConfigMutable();
        if (cfg.numgfx.size() < 8) cfg.numgfx.resize(8, 0);
        int val = m_panel->SpnCtrl_NumSprites->GetValue();
        if (cfg.numgfx[m_selectedCategory] == val) return;

        KsichtySnapshot before = CaptureSnapshot();
        cfg.numgfx[m_selectedCategory] = val;
        if (m_canvas->GetKsichtyPart(m_selectedCategory) >= val) {
            m_canvas->SetKsichtyPart(m_selectedCategory, val > 0 ? 0 : -1);
        }
        KsichtySnapshot after = CaptureSnapshot();
        PushHistory("Změna numgfx Ksichty", before, after);
        RefreshVariantDropdown();
        if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_DefSprites->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetKsichtyConfigMutable();
        if (cfg.defsprites.size() < 8) cfg.defsprites.resize(8, -1);
        int val = m_panel->SpnCtrl_DefSprites->GetValue();
        if (cfg.defsprites[m_selectedCategory] == val) return;

        KsichtySnapshot before = CaptureSnapshot();
        cfg.defsprites[m_selectedCategory] = val;
        KsichtySnapshot after = CaptureSnapshot();
        PushHistory("Změna defsprites Ksichty", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->ChC_Variant->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_Variant->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_canvas->SetKsichtyPart(m_selectedCategory, sel - 1); // 0 = -1 (None)
            if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        KsichtySnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetKsichtyConfigMutable();
        if (key == "gfxfname") {
            if (cfg.gfxFiles.empty()) cfg.gfxFiles.push_back(val);
            else cfg.gfxFiles[0] = val;
            cfg.hasGfxFname = !val.empty();
        }
        else {
            cfg.extraParams[key] = val;
        }
        KsichtySnapshot after = CaptureSnapshot();
        PushHistory("Změna INI parametru Ksichty: " + key, before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void KsichtyEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetKsichtyConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s [%s]", fname, cfg.name));

    int b = cfg.medalsafter.size() > 0 ? cfg.medalsafter[0] : 0;
    int s = cfg.medalsafter.size() > 1 ? cfg.medalsafter[1] : 0;
    int g = cfg.medalsafter.size() > 2 ? cfg.medalsafter[2] : 0;
    m_panel->SpnCtrl_BronzeMedal->SetValue(b);
    m_panel->SpnCtrl_SilverMedal->SetValue(s);
    m_panel->SpnCtrl_GoldMedal->SetValue(g);

    m_panel->ChC_FaceType->SetSelection(std::clamp(m_selectedCategory, 0, 7));

    m_isUpdatingUI = false;
    RefreshCategoryFields();
    RefreshVariantDropdown();
    RefreshPropertiesGrid();
    if (m_panel->WP_PreviewPanel) m_panel->WP_PreviewPanel->Refresh();
}

void KsichtyEditor::RefreshCategoryFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetKsichtyConfig();
    int cat = std::clamp(m_selectedCategory, 0, 7);

    m_panel->SpnCtrl_StartGfx->SetValue(cat < static_cast<int>(cfg.startgfx.size()) ? cfg.startgfx[cat] : 0);
    m_panel->SpnCtrl_NumSprites->SetValue(cat < static_cast<int>(cfg.numgfx.size()) ? cfg.numgfx[cat] : 0);
    m_panel->SpnCtrl_DefSprites->SetValue(cat < static_cast<int>(cfg.defsprites.size()) ? cfg.defsprites[cat] : -1);
    m_panel->SpnCtrl_DefSprites->Enable(cfg.hasDefSprites);

    m_isUpdatingUI = false;
}

void KsichtyEditor::RefreshVariantDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    m_panel->ChC_Variant->Clear();
    m_panel->ChC_Variant->Append(L"Žádné (-1)");

    const auto& cfg = m_canvas->GetKsichtyConfig();
    int cat = std::clamp(m_selectedCategory, 0, 7);
    int num = (cat < static_cast<int>(cfg.numgfx.size())) ? cfg.numgfx[cat] : 0;
    int start = (cat < static_cast<int>(cfg.startgfx.size())) ? cfg.startgfx[cat] : 0;

    for (int v = 0; v < num; ++v) {
        m_panel->ChC_Variant->Append(wxString::Format(L"Varianta %d (Frame %d)", v + 1, start + v));
    }

    int activeVar = m_canvas->GetKsichtyPart(cat);
    int selIdx = activeVar + 1;
    if (selIdx < 0 || selIdx >= static_cast<int>(m_panel->ChC_Variant->GetCount())) selIdx = 0;
    m_panel->ChC_Variant->SetSelection(selIdx);

    m_isUpdatingUI = false;
}

void KsichtyEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetKsichtyConfig();
    wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"INI parametry", "ksh_cat_extra"));
    if (cfg.hasGfxFname && !cfg.gfxFiles.empty()) {
        pg->AppendIn(cat, new wxStringProperty("gfxfname", "gfxfname", cfg.gfxFiles[0]));
    }
    for (const auto& [k, v] : cfg.extraParams) {
        pg->AppendIn(cat, new wxStringProperty(k, k, v));
    }
    m_isUpdatingUI = false;
}

bool KsichtyEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    const auto& cfg = m_canvas->GetKsichtyConfig();

    std::string fname = cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string();
    std::string relPath = "Exported-" + m_projectManager->GetCurrentProject().primaryGameRes + "/" + fname;
    std::filesystem::path origPath = m_projectManager->ResolveGameFile(fname);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (KsichtyEncoder::SaveMasterIni(cfg, origPath, editedPath)) {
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

bool KsichtyEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Ksichty byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Ksichty byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void KsichtyEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Ksichty a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetKsichtyConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) {
        std::error_code ec;
        std::filesystem::remove(editedPath, ec);
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}