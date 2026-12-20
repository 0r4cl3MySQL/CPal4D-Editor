#include "SprEditor.h"
#include "SprEncoder.h"
#include "GlobalHistory.h"
#include "GfxDecoder.h"
#include "GfxEncoder.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/bookctrl.h>
#include <wx/filedlg.h>
#include <wx/dirdlg.h>
#include <algorithm>

// Generic lambda-backed undo/redo command for SPR layer and property modifications.
class SprModifyCommand : public ICommand {
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_exec;
public:
    SprModifyCommand(const std::string& desc, std::function<void()> undo, std::function<void()> exec)
        : m_desc(desc), m_undo(undo), m_exec(exec) {}
    void Execute() override { m_exec(); }
    void Undo() override { m_undo(); }
    std::string GetDescription() const override { return m_desc; }
    std::string GetModuleName() const override { return "SPR Editor"; }
};

// Initializes the SPR sidebar tools panel, binds layer/property/GFX controls, and wires canvas callbacks.
SprEditor::SprEditor(SprCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* titleLabel, wxScrolledWindow* toolsContainer, wxListCtrl* browser)
    : m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar), m_editorTitleLabel(titleLabel), m_toolsContainer(toolsContainer), m_contentBrowser(browser)
{
    if (m_toolsContainer) {
        m_toolsPanel = new P_SprToolsPanel(m_toolsContainer);
        m_toolsPanel->Hide();

        m_toolsPanel->RdBtn_SelectSprite->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (!m_isUpdatingUI) SetToolMode(0); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->RdBtn_CreateSprite->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) { if (!m_isUpdatingUI) SetToolMode(1); if (m_canvas) m_canvas->SetFocus(); });

        m_toolsPanel->LsB_Layers->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = e.GetSelection();
            if (sel != wxNOT_FOUND) {
                intptr_t sprId = (intptr_t)m_toolsPanel->LsB_Layers->GetClientData(sel);
                m_canvas->SelectSprite(static_cast<int>(sprId));
                m_canvas->SetFocus();
            }
            });

        m_toolsPanel->Btn_MoveUp->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { MoveLayerUp(); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->Btn_MoveDown->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { MoveLayerDown(); if (m_canvas) m_canvas->SetFocus(); });
        m_toolsPanel->Btn_DeleteSprite->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteNode(); if (m_canvas) m_canvas->SetFocus(); });

        auto applyPropertyChange = [this]() {
            if (m_isUpdatingUI || !m_canvas) return;
            int activeId = m_canvas->GetSelectedSpriteId();
            if (activeId != -1) {
                LoadedSprFrame* f = m_canvas->GetSpriteById(activeId);
                if (f) {
                    auto oldFrames = m_canvas->GetFrames();
                    f->sprId = m_toolsPanel->SpnCtrl_SpriteId->GetValue();
                    f->z = m_toolsPanel->SpnCtrl_ZOrder->GetValue();
                    int newFrameIdx = m_toolsPanel->SpnCtrl_GFXID->GetValue();
                    f->x = m_toolsPanel->SpnCtrl_XLocation->GetValue();
                    f->y = m_toolsPanel->SpnCtrl_YLocation->GetValue();
                    f->vis = m_toolsPanel->SpnCtrl_Visibility->GetValue();
                    f->isVisible = (f->vis != 0);

                    wxString selectedGfx = m_toolsPanel->ChC_GFXFile->GetStringSelection();
                    std::string newGfxPath = selectedGfx.empty() ? f->gfxPath : selectedGfx.ToStdString();

                    if (newFrameIdx != f->frameIndex || newGfxPath != f->gfxPath) {
                        f->frameIndex = newFrameIdx;
                        f->gfxPath = newGfxPath;
                        std::filesystem::path fullGfx = ResolveGfxPath(f->gfxPath);
                        if (std::filesystem::exists(fullGfx)) {
                            auto decoded = GfxDecoder::DecodeInRAM(fullGfx);
                            if (f->frameIndex >= 0 && f->frameIndex < static_cast<int>(decoded.size()) && decoded[f->frameIndex].IsOk()) {
                                const wxImage& img = decoded[f->frameIndex];
                                f->bmp = wxBitmap(img);
                                f->offsetX = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
                                f->offsetY = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;
                            }
                        }
                    }

                    m_canvas->SetFramesDirect(m_canvas->GetFrames());
                    if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(oldFrames, m_canvas->GetFrames(), "Úprava vlastností spritu");
                    if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                    UpdateToolsUI();
                }
            }
            };

        m_toolsPanel->SpnCtrl_SpriteId->Bind(wxEVT_SPINCTRL, [applyPropertyChange](wxCommandEvent&) { applyPropertyChange(); });
        m_toolsPanel->SpnCtrl_ZOrder->Bind(wxEVT_SPINCTRL, [applyPropertyChange](wxCommandEvent&) { applyPropertyChange(); });
        m_toolsPanel->SpnCtrl_XLocation->Bind(wxEVT_SPINCTRL, [applyPropertyChange](wxCommandEvent&) { applyPropertyChange(); });
        m_toolsPanel->SpnCtrl_YLocation->Bind(wxEVT_SPINCTRL, [applyPropertyChange](wxCommandEvent&) { applyPropertyChange(); });
        m_toolsPanel->SpnCtrl_Visibility->Bind(wxEVT_SPINCTRL, [applyPropertyChange](wxCommandEvent&) { applyPropertyChange(); });

        m_toolsPanel->SpnCtrl_GFXID->Bind(wxEVT_SPINCTRL, [this, applyPropertyChange](wxCommandEvent&) {
            applyPropertyChange();
            UpdateAddPreview();
            });

        m_toolsPanel->ChC_GFXFile->Bind(wxEVT_CHOICE, [this, applyPropertyChange](wxCommandEvent&) {
            wxString sel = m_toolsPanel->ChC_GFXFile->GetStringSelection();
            m_toolsPanel->TxtCtrl_GFXFilePath->SetValue(sel);
            UpdateGfxFrameLimit();
            applyPropertyChange();
            UpdateAddPreview();
            });

        m_toolsPanel->Btn_AddGFX->Bind(wxEVT_BUTTON, [this, applyPropertyChange](wxCommandEvent&) {
            wxString selected = m_toolsPanel->ChC_GFXSelect->GetStringSelection();
            if (!selected.empty()) {
                if (m_toolsPanel->ChC_GFXFile->FindString(selected) == wxNOT_FOUND) {
                    m_toolsPanel->ChC_GFXFile->Append(selected);
                    RefreshContentBrowser();
                }
                m_toolsPanel->ChC_GFXFile->SetStringSelection(selected);
                m_toolsPanel->TxtCtrl_GFXFilePath->SetValue(selected);
                UpdateGfxFrameLimit();
                applyPropertyChange();
                UpdateAddPreview();
            }
            });

        m_toolsPanel->ChcB_ShowGridSpr->SetId(wxWindow::NewControlId());
        m_toolsPanel->ChcB_SnapGridSpr->SetId(wxWindow::NewControlId());
        m_toolsPanel->Sld_GridSizeSpr->SetId(wxWindow::NewControlId());

        m_toolsPanel->ChcB_ShowGridSpr->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) { m_canvas->SetGridShown(e.IsChecked()); UpdateToolsUI(); m_canvas->SetFocus(); }
            });

        m_toolsPanel->ChcB_SnapGridSpr->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) { m_canvas->SetSnapEnabled(e.IsChecked()); UpdateToolsUI(); m_canvas->SetFocus(); }
            });

        m_toolsPanel->Sld_GridSizeSpr->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) { m_canvas->SetGridSize(e.GetInt()); m_canvas->SetFocus(); }
            });
    }

    if (m_canvas) {
        m_canvas->cb_PushHistory = [this](const std::vector<LoadedSprFrame>& oldFrames, const std::vector<LoadedSprFrame>& newFrames, const std::string& desc) {
            auto execute = [this, newFrames]() { m_canvas->SetFramesDirect(newFrames); if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
            auto undo = [this, oldFrames]() { m_canvas->SetFramesDirect(oldFrames); if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<SprModifyCommand>(desc, undo, execute));
            };
        m_canvas->cb_SelectionChanged = [this]() { UpdateToolsUI(); };
        m_canvas->cb_CancelAddMode = [this]() { SetToolMode(0); };
    }
}

std::filesystem::path SprEditor::ResolveGfxPath(const std::string& gfxPath) {
    if (!m_projectManager || gfxPath.empty()) return std::filesystem::path();
    auto editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string normalized = gfxPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');

    std::filesystem::path tryEdited = editRoot / "Edited" / normalized;
    if (std::filesystem::exists(tryEdited)) return tryEdited;

    std::filesystem::path tryCdromek = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(tryCdromek)) return tryCdromek;

    std::filesystem::path trySpeech = editRoot / "Exported-speech.res" / normalized;
    if (std::filesystem::exists(trySpeech)) return trySpeech;

    std::filesystem::path tryDirect = editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;

    return std::filesystem::path();
}

void SprEditor::ImportGfx() { PromptSwitchToGfx(2); }
void SprEditor::ExportSelectedFrameToPng() { PromptSwitchToGfx(3); }
void SprEditor::ExportAllFramesToPng() { PromptSwitchToGfx(4); }

void SprEditor::PromptSwitchToGfx(int action) {
    if (!m_toolsPanel) return;
    wxString targetGfxRel = m_toolsPanel->TxtCtrl_GFXFilePath->GetValue();
    if (targetGfxRel.empty()) return;

    int frameIdx = m_toolsPanel->SpnCtrl_GFXID->GetValue();

    wxString actionStr;
    if (action == 1) actionStr = L"smazání snímku";
    else if (action == 2) actionStr = L"import nového obrázku";
    else if (action == 3) actionStr = L"export snímku";
    else if (action == 4) actionStr = L"hromadný export snímků";

    int answer = wxMessageBox(
        wxString::Format(
            L"Pro %s v archivu '%s' vás aplikace přepne do GFX Editoru.\n\n"
            L"Chcete pokračovat?",
            actionStr,
            std::filesystem::path(targetGfxRel.ToStdString()).filename().wstring()
        ),
        L"Přepnout do GFX Editoru?",
        wxYES_NO | wxICON_QUESTION
    );

    if (answer == wxYES && cb_RequestOpenGfx) {
        cb_RequestOpenGfx(targetGfxRel.ToStdString(), frameIdx, action);
    }
}

void SprEditor::UpdateGfxFrameLimit() {
    if (!m_toolsPanel) return;
    wxString sel = m_toolsPanel->ChC_GFXFile->GetStringSelection();
    if (sel.empty()) return;

    std::filesystem::path full = ResolveGfxPath(sel.ToStdString());
    if (std::filesystem::exists(full)) {
        auto frames = GfxDecoder::DecodeInRAM(full);
        int maxFr = frames.empty() ? 0 : static_cast<int>(frames.size()) - 1;
        m_toolsPanel->SpnCtrl_GFXID->SetRange(0, maxFr);
    }
}

void SprEditor::UpdateAddPreview() {
    if (!m_canvas || !m_toolsPanel) return;
    wxString sel = m_toolsPanel->ChC_GFXFile->GetStringSelection();
    int fr = m_toolsPanel->SpnCtrl_GFXID->GetValue();
    if (sel.empty()) return;

    std::filesystem::path full = ResolveGfxPath(sel.ToStdString());
    if (std::filesystem::exists(full)) {
        auto frames = GfxDecoder::DecodeInRAM(full);
        if (fr >= 0 && fr < static_cast<int>(frames.size()) && frames[fr].IsOk()) {
            int ox = 0, oy = 0;
            if (frames[fr].HasOption("OffsetX")) ox = frames[fr].GetOptionInt("OffsetX");
            if (frames[fr].HasOption("OffsetY")) oy = frames[fr].GetOptionInt("OffsetY");
            m_canvas->SetAddPreview(sel.ToStdString(), fr, frames[fr], ox, oy);
        }
    }
}

void SprEditor::OnListItemSelected(long itemIndex) {
    if (itemIndex >= 0 && itemIndex < static_cast<long>(m_browserAssets.size())) {
        std::string selectedGfx = m_browserAssets[itemIndex].first;
        int selectedFrame = m_browserAssets[itemIndex].second;

        if (m_toolsPanel) {
            if (m_toolsPanel->ChC_GFXFile->FindString(selectedGfx) != wxNOT_FOUND) {
                m_toolsPanel->ChC_GFXFile->SetStringSelection(selectedGfx);
            }
            else {
                m_toolsPanel->ChC_GFXFile->Append(selectedGfx);
                m_toolsPanel->ChC_GFXFile->SetStringSelection(selectedGfx);
            }

            m_toolsPanel->TxtCtrl_GFXFilePath->SetValue(selectedGfx);

            UpdateGfxFrameLimit();
            m_toolsPanel->SpnCtrl_GFXID->SetValue(selectedFrame);
            UpdateAddPreview();
        }
    }
}

void SprEditor::ScanAvailableGfxFiles() {
    if (!m_toolsPanel || !m_projectManager) return;
    m_toolsPanel->ChC_GFXSelect->Clear();

    auto rootPath = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::vector<std::string> availableGfx;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(rootPath)) {
        if (entry.is_regular_file() && entry.path().extension() == ".gfx") {
            std::string relPath = std::filesystem::relative(entry.path(), rootPath).string();
            std::replace(relPath.begin(), relPath.end(), '\\', '/');
            if (relPath.find("Exported-cdromek.res/") == 0) relPath = relPath.substr(21);
            else if (relPath.find("Exported-speech.res/") == 0) relPath = relPath.substr(20);
            else if (relPath.find("Edited/") == 0) relPath = relPath.substr(7);

            if (std::find(availableGfx.begin(), availableGfx.end(), relPath) == availableGfx.end()) {
                availableGfx.push_back(relPath);
            }
        }
    }
    std::sort(availableGfx.begin(), availableGfx.end());
    for (const auto& path : availableGfx) m_toolsPanel->ChC_GFXSelect->Append(path);
    if (!availableGfx.empty()) m_toolsPanel->ChC_GFXSelect->SetSelection(0);
}

// Populates the Content Browser with centered 128x128 thumbnails for all frames in every referenced .gfx file.
void SprEditor::RefreshContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;

    m_contentBrowser->DeleteAllItems();
    m_browserAssets.clear();

    wxImageList* browserImages = new wxImageList(128, 128, true);
    int itemIndex = 0;

    std::vector<std::string> usedGfx;
    for (const auto& f : m_canvas->GetFrames()) {
        if (!f.gfxPath.empty() && std::find(usedGfx.begin(), usedGfx.end(), f.gfxPath) == usedGfx.end()) {
            usedGfx.push_back(f.gfxPath);
        }
    }

    if (m_toolsPanel && m_toolsPanel->ChC_GFXFile) {
        for (unsigned int i = 0; i < m_toolsPanel->ChC_GFXFile->GetCount(); ++i) {
            std::string gfxRel = m_toolsPanel->ChC_GFXFile->GetString(i).ToStdString();
            if (!gfxRel.empty() && std::find(usedGfx.begin(), usedGfx.end(), gfxRel) == usedGfx.end()) {
                usedGfx.push_back(gfxRel);
            }
        }
    }

    for (const auto& gfxRel : usedGfx) {
        std::filesystem::path fullGfx = ResolveGfxPath(gfxRel);

        if (std::filesystem::exists(fullGfx)) {
            auto frames = GfxDecoder::DecodeInRAM(fullGfx);
            std::string shortName = fullGfx.filename().string();

            for (size_t f = 0; f < frames.size(); ++f) {
                const wxImage& img = frames[f];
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

                m_browserAssets.push_back({ gfxRel, static_cast<int>(f) });

                wxListItem item;
                item.SetId(itemIndex);
                item.SetImage(itemIndex);
                item.SetText(wxString::Format("[%s] Sn: %d", shortName, static_cast<int>(f)));
                m_contentBrowser->InsertItem(item);

                itemIndex++;
            }
        }
    }
    m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);
}

void SprEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas || !m_projectManager) return;
    m_relativePath = relativePath;

    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(relativePath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
    std::filesystem::path fullPath = std::filesystem::exists(editedPath) ? editedPath : originalPath;

    m_fileName = fullPath.filename().string();

    m_internalPath = relativePath;
    std::replace(m_internalPath.begin(), m_internalPath.end(), '\\', '/');
    if (m_internalPath.find("Exported-cdromek.res/") == 0) m_internalPath = m_internalPath.substr(21);

    if (m_statusBar) m_statusBar->SetStatusText("Načítání SPR manifestu...");
    m_canvas->LoadSprFile(fullPath, editRoot);

    ScanAvailableGfxFiles();
    UpdateToolsUI();
    RefreshContentBrowser();

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("SPR načten: Nalezeno %d definic.", m_canvas->GetSpriteCount()));
    ShowTools();
}

void SprEditor::Clear() {
    if (m_canvas) {
        m_canvas->SetEditMode(false);
        m_canvas->ClearCanvas();
    }
    if (m_toolsPanel) {
        m_toolsPanel->LsB_Layers->Clear();
    }
    if (m_contentBrowser) {
        m_contentBrowser->DeleteAllItems();
    }
    m_browserAssets.clear();
    m_pg = nullptr;
}

void SprEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas) return;
    m_pg = pg;
    int count = m_canvas->GetSpriteCount();
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti SPR", "Cat_SPR"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "spr_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Počet definic", "spr_count", count))->ChangeFlag(wxPG_PROP_READONLY, true);

    for (int i = 0; i < count; ++i) {
        LoadedSprFrame* spr = m_canvas->GetSprite(i);
        wxString catName = wxString::Format("Sprite [%d]", spr->sprId);
        wxPGProperty* catItem = pg->Append(new wxPropertyCategory(catName, catName));

        std::string savedName = m_projectManager->GetSpriteName(m_internalPath, i);
        pg->AppendIn(catItem, new wxStringProperty("Uživatelský název", wxString::Format("spr_obj_%d_name", spr->id), savedName));
        pg->AppendIn(catItem, new wxStringProperty("GFX Soubor", wxString::Format("spr_obj_%d_path", spr->id), spr->gfxPath))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("Snímek", wxString::Format("spr_obj_%d_fr", spr->id), spr->frameIndex))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("X Pivot", wxString::Format("spr_obj_%d_x", spr->id), spr->x))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("Y Pivot", wxString::Format("spr_obj_%d_y", spr->id), spr->y))->ChangeFlag(wxPG_PROP_READONLY, true);

        wxPGProperty* pVis = pg->AppendIn(catItem, new wxBoolProperty("Viditelnost", wxString::Format("spr_obj_%d_vis", spr->id), spr->isVisible));
        pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
    }
}

void SprEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxString name = event.GetProperty()->GetName();

    if (name.StartsWith("spr_obj_")) {
        long objId;
        if (name.Mid(8).BeforeFirst('_').ToLong(&objId)) {
            if (name.EndsWith("_vis")) {
                bool isVis = event.GetProperty()->GetValue().GetBool();
                m_canvas->SetSpriteVisibility(static_cast<int>(objId), isVis);

                LoadedSprFrame* f = m_canvas->GetSpriteById(static_cast<int>(objId));
                if (f) f->vis = isVis ? 1 : 0;

                UpdateToolsUI();
            }
            else if (name.EndsWith("_name")) {
                std::string newName = event.GetProperty()->GetValueAsString().ToStdString();

                int arrayIndex = -1;
                for (int i = 0; i < m_canvas->GetSpriteCount(); ++i) {
                    if (m_canvas->GetSprite(i)->id == static_cast<int>(objId)) {
                        arrayIndex = i;
                        break;
                    }
                }
                if (arrayIndex != -1) {
                    m_projectManager->SaveSpriteName(m_internalPath, arrayIndex, newName);
                }

                if (m_editorTitleLabel) m_editorTitleLabel->SetLabel(L"Editor - SPR *");
            }
        }
    }
}

bool SprEditor::Save() {
    if (!IsDirty()) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    return InternalSave(false);
}

bool SprEditor::SilentSave() { return InternalSave(true); }

bool SprEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(m_relativePath);

    if (SprEncoder::Encode(savePath.string(), m_canvas->GetFrames())) {
        m_projectManager->SaveSprModification(m_relativePath, "1");
        m_canvas->MarkSaved();

        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
        UpdateToolsUI();

        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: SPR uložen." : "SPR filtry úspěšně uloženy.");
        if (!silent) wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()), L"Uloženo", wxOK | wxICON_INFORMATION);

        return true;
    }
    wxMessageBox(L"Nepodařilo se zapsat fyzický SPR soubor!", L"Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

void SprEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;
    int answer = wxMessageBox(L"Opravdu chcete obnovit původní SPR soubor a smazat záznam z databáze?", L"Obnova", wxYES_NO | wxICON_WARNING);
    if (answer == wxYES) {
        m_projectManager->ClearSprModifications(m_relativePath);
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);
        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
        wxMessageBox(L"Soubor byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

bool SprEditor::IsDirty() const { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }

void SprEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;
    if (action == EditorAction::ToggleEditMode) {
        bool isEditing = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(isEditing);
        SetToolMode(isEditing ? 0 : -1);
        if (isEditing) m_canvas->SetFocus();
        if (m_statusBar) m_statusBar->SetStatusText(isEditing ? L"Režim úprav SPR AKTIVOVÁN." : L"Režim úprav SPR VYPNUT.");
        UpdateToolsUI();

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

        if (m_toolsPanel) {
            m_toolsPanel->Refresh(true);
            m_toolsPanel->Update();
        }
    }
    else if (action == EditorAction::SaveMemory) { Save(); }

    if (m_canvas->IsEditMode()) {
        if (action == EditorAction::ToolSelect) SetToolMode(0);
        else if (action == EditorAction::ToolDrawPoly || action == EditorAction::ToolDrawLine || action == EditorAction::AddString) SetToolMode(1);
        else if (action == EditorAction::DeleteSelected) DeleteNode();
    }
}

void SprEditor::SetToolMode(int mode) {
    if (m_canvas) {
        m_canvas->SetToolMode(mode);
        UpdateAddPreview();
        UpdateToolsUI();
    }
}

void SprEditor::DeleteNode() { if (m_canvas) m_canvas->DeleteSelectedNode(); }
void SprEditor::ToggleGrid() { if (m_canvas) { m_canvas->SetGridShown(!m_canvas->IsGridShown()); UpdateToolsUI(); } }
void SprEditor::ToggleSnap() { if (m_canvas) { m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled()); UpdateToolsUI(); } }

void SprEditor::MoveLayerUp() {
    if (!m_canvas) return;
    int activeId = m_canvas->GetSelectedSpriteId();
    if (activeId == -1) return;

    auto frames = m_canvas->GetFrames();
    int idx = -1;
    for (size_t i = 0; i < frames.size(); i++) {
        if (frames[i].id == activeId) { idx = static_cast<int>(i); break; }
    }

    if (idx > 0) {
        auto oldState = frames;
        std::swap(frames[idx], frames[idx - 1]);
        m_canvas->SetFramesDirect(frames);
        if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(oldState, frames, "Posun vrstvy výš (do pozadí)");
        UpdateToolsUI();
    }
}

void SprEditor::MoveLayerDown() {
    if (!m_canvas) return;
    int activeId = m_canvas->GetSelectedSpriteId();
    if (activeId == -1) return;

    auto frames = m_canvas->GetFrames();
    int idx = -1;
    for (size_t i = 0; i < frames.size(); i++) {
        if (frames[i].id == activeId) { idx = static_cast<int>(i); break; }
    }

    if (idx >= 0 && idx < static_cast<int>(frames.size()) - 1) {
        auto oldState = frames;
        std::swap(frames[idx], frames[idx + 1]);
        m_canvas->SetFramesDirect(frames);
        if (m_canvas->cb_PushHistory) m_canvas->cb_PushHistory(oldState, frames, "Posun vrstvy níž (do popředí)");
        UpdateToolsUI();
    }
}

void SprEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) { if (node->GetData() != m_toolsPanel) node->GetData()->Hide(); }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
    sizer->Clear(false); sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0); m_toolsPanel->Show();
    UpdateToolsUI();
    m_toolsContainer->Layout(); sizer->FitInside(m_toolsContainer);
}

void SprEditor::HideTools() { if (m_toolsPanel) m_toolsPanel->Hide(); }

// Synchronizes SPR sidebar controls, layer list, and GFX dropdowns with the active edit/selection state.
void SprEditor::UpdateToolsUI() {
    if (!m_toolsPanel || !m_canvas || m_isUpdatingUI) return;
    m_isUpdatingUI = true;

    bool isEdit = m_canvas->IsEditMode();

    // Keep panel enabled so TxtCtrl_GFXFilePath never inherits a disabled state
    if (!m_toolsPanel->IsEnabled()) m_toolsPanel->Enable(true);

    m_toolsPanel->RdBtn_SelectSprite->Enable(isEdit);
    m_toolsPanel->RdBtn_CreateSprite->Enable(isEdit);
    m_toolsPanel->LsB_Layers->Enable(isEdit);
    m_toolsPanel->ChC_GFXSelect->Enable(isEdit);
    m_toolsPanel->Btn_AddGFX->Enable(isEdit);
    m_toolsPanel->ChcB_ShowGridSpr->Enable(isEdit);
    m_toolsPanel->ChcB_SnapGridSpr->Enable(isEdit);
    m_toolsPanel->Sld_GridSizeSpr->Enable(isEdit);

    if (!isEdit) {
        m_toolsPanel->Btn_MoveUp->Enable(false);
        m_toolsPanel->Btn_MoveDown->Enable(false);
        m_toolsPanel->Btn_DeleteSprite->Enable(false);
        m_toolsPanel->SpnCtrl_SpriteId->Enable(false);
        m_toolsPanel->SpnCtrl_Visibility->Enable(false);
        m_toolsPanel->SpnCtrl_XLocation->Enable(false);
        m_toolsPanel->SpnCtrl_YLocation->Enable(false);
        m_toolsPanel->SpnCtrl_ZOrder->Enable(false);
        m_toolsPanel->SpnCtrl_GFXID->Enable(false);
        m_toolsPanel->ChC_GFXFile->Enable(false);

        m_toolsPanel->TxtCtrl_GFXFilePath->Enable(true);
        m_toolsPanel->TxtCtrl_GFXFilePath->SetEditable(false);

        m_toolsPanel->Refresh(true);
        m_isUpdatingUI = false;
        return;
    }

    int mode = m_canvas->GetToolMode();
    m_toolsPanel->RdBtn_SelectSprite->SetValue(mode == 0);
    m_toolsPanel->RdBtn_CreateSprite->SetValue(mode == 1);

    if (m_toolsPanel->ChcB_ShowGridSpr->GetValue() != m_canvas->IsGridShown()) m_toolsPanel->ChcB_ShowGridSpr->SetValue(m_canvas->IsGridShown());
    if (m_toolsPanel->ChcB_SnapGridSpr->GetValue() != m_canvas->IsSnapEnabled()) m_toolsPanel->ChcB_SnapGridSpr->SetValue(m_canvas->IsSnapEnabled());
    if (m_canvas->GetGridSize() > 0 && m_toolsPanel->Sld_GridSizeSpr->GetValue() != m_canvas->GetGridSize()) m_toolsPanel->Sld_GridSizeSpr->SetValue(m_canvas->GetGridSize());

    auto frames = m_canvas->GetFrames();
    bool needsRebuildLayers = false;

    if (m_toolsPanel->LsB_Layers->GetCount() != static_cast<unsigned int>(frames.size())) {
        needsRebuildLayers = true;
    }
    else {
        for (size_t i = 0; i < frames.size(); i++) {
            if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) != frames[i].id) { needsRebuildLayers = true; break; }
        }
    }

    if (needsRebuildLayers) {
        m_toolsPanel->LsB_Layers->Clear();
        for (const auto& f : frames) m_toolsPanel->LsB_Layers->Append(wxString::Format("Layer %d [ID: %d]", static_cast<int>(f.id), f.sprId), (void*)(intptr_t)f.id);
    }

    std::vector<std::string> usedGfx;
    for (const auto& f : frames) {
        if (std::find(usedGfx.begin(), usedGfx.end(), f.gfxPath) == usedGfx.end()) {
            usedGfx.push_back(f.gfxPath);
        }
    }
    wxString currentGfx = m_toolsPanel->ChC_GFXFile->GetStringSelection();
    m_toolsPanel->ChC_GFXFile->Clear();
    for (const auto& g : usedGfx) m_toolsPanel->ChC_GFXFile->Append(g);

    if (!currentGfx.empty() && m_toolsPanel->ChC_GFXFile->FindString(currentGfx) == wxNOT_FOUND) {
        m_toolsPanel->ChC_GFXFile->Append(currentGfx);
    }
    m_toolsPanel->ChC_GFXFile->SetStringSelection(currentGfx);

    int activeId = m_canvas->GetSelectedSpriteId();
    if (activeId != -1) {
        for (unsigned int i = 0; i < m_toolsPanel->LsB_Layers->GetCount(); i++) {
            if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) == activeId) {
                if (m_toolsPanel->LsB_Layers->GetSelection() != static_cast<int>(i)) m_toolsPanel->LsB_Layers->SetSelection(i);
                break;
            }
        }

        LoadedSprFrame* f = m_canvas->GetSpriteById(activeId);
        if (f) {
            m_toolsPanel->SpnCtrl_SpriteId->Enable(true);
            m_toolsPanel->SpnCtrl_Visibility->Enable(true);
            m_toolsPanel->SpnCtrl_XLocation->Enable(true);
            m_toolsPanel->SpnCtrl_YLocation->Enable(true);
            m_toolsPanel->SpnCtrl_ZOrder->Enable(true);
            m_toolsPanel->SpnCtrl_GFXID->Enable(true);
            m_toolsPanel->ChC_GFXFile->Enable(true);
            m_toolsPanel->TxtCtrl_GFXFilePath->Enable(true);
            m_toolsPanel->TxtCtrl_GFXFilePath->SetEditable(true);

            if (m_toolsPanel->SpnCtrl_SpriteId->GetValue() != f->sprId) m_toolsPanel->SpnCtrl_SpriteId->SetValue(f->sprId);
            if (m_toolsPanel->SpnCtrl_Visibility->GetValue() != f->vis) m_toolsPanel->SpnCtrl_Visibility->SetValue(f->vis);
            if (m_toolsPanel->SpnCtrl_XLocation->GetValue() != f->x) m_toolsPanel->SpnCtrl_XLocation->SetValue(f->x);
            if (m_toolsPanel->SpnCtrl_YLocation->GetValue() != f->y) m_toolsPanel->SpnCtrl_YLocation->SetValue(f->y);
            if (m_toolsPanel->SpnCtrl_ZOrder->GetValue() != f->z) m_toolsPanel->SpnCtrl_ZOrder->SetValue(f->z);

            if (m_toolsPanel->SpnCtrl_GFXID->GetValue() != f->frameIndex) {
                UpdateGfxFrameLimit();
                m_toolsPanel->SpnCtrl_GFXID->SetValue(f->frameIndex);
            }

            if (m_toolsPanel->ChC_GFXFile->FindString(f->gfxPath) != wxNOT_FOUND) {
                m_toolsPanel->ChC_GFXFile->SetStringSelection(f->gfxPath);
            }
            if (m_toolsPanel->TxtCtrl_GFXFilePath->GetValue() != f->gfxPath) {
                m_toolsPanel->TxtCtrl_GFXFilePath->ChangeValue(f->gfxPath);
            }
        }
    }
    else {
        m_toolsPanel->LsB_Layers->SetSelection(wxNOT_FOUND);
        m_toolsPanel->SpnCtrl_SpriteId->Enable(false); m_toolsPanel->SpnCtrl_SpriteId->SetValue(0);
        m_toolsPanel->SpnCtrl_Visibility->Enable(false); m_toolsPanel->SpnCtrl_Visibility->SetValue(0);
        m_toolsPanel->SpnCtrl_XLocation->Enable(false); m_toolsPanel->SpnCtrl_XLocation->SetValue(0);
        m_toolsPanel->SpnCtrl_YLocation->Enable(false); m_toolsPanel->SpnCtrl_YLocation->SetValue(0);
        m_toolsPanel->SpnCtrl_ZOrder->Enable(false); m_toolsPanel->SpnCtrl_ZOrder->SetValue(0);

        bool isCreateMode = (mode == 1);
        m_toolsPanel->SpnCtrl_GFXID->Enable(isCreateMode);
        m_toolsPanel->ChC_GFXFile->Enable(isCreateMode);
        m_toolsPanel->TxtCtrl_GFXFilePath->Enable(true);
        m_toolsPanel->TxtCtrl_GFXFilePath->SetEditable(isCreateMode);
        if (!isCreateMode) {
            m_toolsPanel->SpnCtrl_GFXID->SetValue(0);
        }
    }

    m_toolsPanel->Btn_DeleteSprite->Enable(activeId != -1);
    bool isSelectMode = (mode == 0);
    m_toolsPanel->Btn_MoveUp->Enable(activeId != -1 && isSelectMode && m_toolsPanel->LsB_Layers->GetSelection() > 0);
    m_toolsPanel->Btn_MoveDown->Enable(activeId != -1 && isSelectMode && m_toolsPanel->LsB_Layers->GetSelection() < static_cast<int>(frames.size()) - 1);

    m_isUpdatingUI = false;
}