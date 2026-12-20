#include "CrsEditor.h"
#include "GfxDecoder.h"
#include "AniDecoder.h"
#include <algorithm>
#include "CrsEncoder.h"
#include "GlobalHistory.h"
#include "DG_AddEditCrs.h"
#include <wx/msgdlg.h>
#include <wx/busyinfo.h>

// Generic lambda-backed undo/redo command for adding or editing CRS cursor entries.
class CrsEditCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
    std::string m_desc;
public:
    CrsEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "CRS Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Modal dialog wrapper for creating or editing a CrsEntry with an inline 2x GFX frame preview.
class CrsAddEditDialogImpl : public DG_AddEditCrs {
private:
    CrsEntry m_entry;
    const std::vector<wxImage>* m_frames;
public:
    CrsAddEditDialogImpl(wxWindow* parent, const CrsEntry* existing, const std::vector<wxImage>* frames)
        : DG_AddEditCrs(parent), m_frames(frames)
    {
        SpnCtrl_GfxIndex->SetRange(-1, 9999);
        if (existing) {
            SetTitle(L"Úprava Kurzoru");
            m_entry = *existing;
            Btn_Edit->SetLabel(L"Upravit");
        }
        else {
            SetTitle(L"Nový Kurzor");
            m_entry = { 0, -1, "", "" };
            Btn_Edit->SetLabel(L"Vytvořit");
        }

        SpnCtrl_CrsIndex->SetValue(m_entry.id);
        SpnCtrl_GfxIndex->SetValue(m_entry.frameIndex);
        TxtCtrl_AniPath->SetValue(m_entry.aniPath);
        TxtCtrl_ResPath->SetValue(m_entry.resPath);

        // Displays a 2x nearest-neighbor preview popup for the selected static GFX frame
        Btn_PreviewGfx->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            int idx = SpnCtrl_GfxIndex->GetValue();
            if (idx >= 0 && m_frames && idx < m_frames->size()) {
                wxImage img = m_frames->at(idx).Scale(m_frames->at(idx).GetWidth() * 2, m_frames->at(idx).GetHeight() * 2, wxIMAGE_QUALITY_NEAREST);
                wxDialog dlg(this, wxID_ANY, L"Náhled", wxDefaultPosition, wxDefaultSize);
                wxBoxSizer* sz = new wxBoxSizer(wxVERTICAL);
                sz->Add(new wxStaticBitmap(&dlg, wxID_ANY, wxBitmap(img)), 1, wxALL | wxALIGN_CENTER, 20);
                dlg.SetSizerAndFit(sz);
                dlg.ShowModal();
            }
            else {
                wxMessageBox(L"Neplatný index snímku nebo je nastaven na Animaci (-1).", L"Chyba", wxICON_ERROR);
            }
            });

        Btn_Edit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            m_entry.id = SpnCtrl_CrsIndex->GetValue();
            m_entry.frameIndex = SpnCtrl_GfxIndex->GetValue();
            m_entry.aniPath = TxtCtrl_AniPath->GetValue().ToStdString();
            m_entry.resPath = TxtCtrl_ResPath->GetValue().ToStdString();
            EndModal(wxID_OK);
            });

        Btn_Cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    }
    CrsEntry GetEntry() const { return m_entry; }
};

// Wires CrsCanvas's virtual list selection event to OnCrsItemSelected.
CrsEditor::CrsEditor(CrsCanvas* canvas, wxListCtrl* browser, wxStatusBar* statusBar, ProjectManager* pm)
    : m_canvas(canvas), m_contentBrowser(browser), m_statusBar(statusBar), m_projectManager(pm)
{
    if (m_canvas && m_canvas->GetList()) {
        m_canvas->GetList()->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& evt) {
            this->OnCrsItemSelected(evt.GetIndex());
            evt.Skip();
            });
    }
}

// Resolves a game-internal asset path against exported archive roots inside editRoot.
std::filesystem::path CrsEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
    std::string normalized = internalPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    std::filesystem::path tryCdromek = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(tryCdromek)) return tryCdromek;
    std::filesystem::path trySpeech = editRoot / "Exported-speech.res" / normalized;
    if (std::filesystem::exists(trySpeech)) return trySpeech;
    std::filesystem::path tryDirect = editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;
    return std::filesystem::path();
}

// Decodes the .crs file, overlays DB modifications, builds 128x128 browser thumbnails, and populates the canvas.
void CrsEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;
    m_editRoot = editRoot;

    std::filesystem::path fullPath = editRoot / relativePath;
    m_fileName = fullPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání CRS (Kurzorů)...");

    m_scene = CrsDecoder::Decode(fullPath.string());
    m_frames.clear();
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();

    // Overlay any user cursor modifications stored in the project database
    if (m_projectManager) {
        auto dbMods = m_projectManager->GetAllCrsModifications(m_relativePath);
        if (!dbMods.empty()) {
            for (auto& cursor : m_scene.cursors) {
                for (const auto& mod : dbMods) {
                    if (cursor.id == mod.id) {
                        cursor.frameIndex = mod.frameIndex;
                        cursor.aniPath = mod.aniPath;
                        cursor.resPath = mod.resPath;
                        cursor.isEdited = true;
                        break;
                    }
                }
            }
        }
    }

    // Load the main cursor .gfx sheet and generate centered 128x128 thumbnails for the content browser
    if (!m_scene.mainGfxPath.empty()) {
        std::filesystem::path realGfxPath = ResolveInternalPath(editRoot, m_scene.mainGfxPath);
        if (std::filesystem::exists(realGfxPath)) {
            m_frames = GfxDecoder::DecodeInRAM(realGfxPath.string());
            if (!m_frames.empty() && m_contentBrowser) {
                wxImageList* browserImages = new wxImageList(128, 128, true);

                for (size_t i = 0; i < m_frames.size(); ++i) {
                    const wxImage& rawImg = m_frames[i];
                    int w = std::max(1, rawImg.GetWidth());
                    int h = std::max(1, rawImg.GetHeight());

                    double ratio = std::min(128.0 / w, 128.0 / h);
                    if (ratio > 1.0) ratio = 1.0;

                    int newW = std::max(1, static_cast<int>(w * ratio));
                    int newH = std::max(1, static_cast<int>(h * ratio));
                    wxImage scaled = (ratio < 1.0) ? rawImg.Scale(newW, newH, wxIMAGE_QUALITY_HIGH) : rawImg;

                    wxImage paddedImg(128, 128, true);
                    paddedImg.InitAlpha();
                    for (int y = 0; y < 128; ++y) {
                        for (int x = 0; x < 128; ++x) paddedImg.SetAlpha(x, y, 0);
                    }
                    paddedImg.Paste(scaled, (128 - newW) / 2, (128 - newH) / 2);
                    browserImages->Add(wxBitmap(paddedImg));
                }

                m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);

                std::string shortName = std::filesystem::path(m_scene.mainGfxPath).filename().string();
                for (size_t i = 0; i < m_frames.size(); ++i) {
                    wxListItem item; item.SetId((long)i); item.SetImage((int)i);
                    item.SetText(wxString::Format("%s [%d]", shortName.c_str(), (int)i));
                    m_contentBrowser->InsertItem(item);
                }
            }
        }
    }
    m_canvas->LoadCrsScene(m_scene, m_frames);
    m_isDirty = false;
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("CRS soubor načten: Nalezeno %d definic kurzorů.", (int)m_scene.cursors.size()));
}

// Clears the canvas, decoded GFX frames, and content browser items.
void CrsEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_frames.clear();
    m_scene = CrsScene();
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();
}

// Populates the PropertyGrid with file metadata and collapsed read-only categories for each cursor.
void CrsEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Základní Vlastnosti", "Cat_CRS_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "crs_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Základní GFX", "crs_gfx", m_scene.mainGfxPath))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Aktuálně Záznamů", "crs_count", (int)m_scene.cursors.size()))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catList = pg->Append(new wxPropertyCategory("Seznam Kurzorů", "Cat_CRS_List"));
    for (const auto& crs : m_scene.cursors) {
        wxPGProperty* catItem = pg->AppendIn(catList, new wxPropertyCategory(wxString::Format("Kurzor ID: %d", crs.id), wxString::Format("crs_obj_cat_%d", crs.id)));
        pg->AppendIn(catItem, new wxIntProperty("Index snímku", wxString::Format("crs_obj_%d_fr", crs.id), crs.frameIndex))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxStringProperty("Animace", wxString::Format("crs_obj_%d_ani", crs.id), crs.aniPath))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxStringProperty("Zdroj (RES)", wxString::Format("crs_obj_%d_res", crs.id), crs.resPath))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->Collapse(catItem);
    }
}

// Jumps the virtual cursor table to the row corresponding to a clicked PropertyGrid entry.
void CrsEditor::OnPropertySelected(wxPropertyGridEvent& event) {
    wxString name = event.GetProperty()->GetName();
    if (name.StartsWith("crs_obj_") && m_canvas) {
        long objId;
        if (name.Mid(8).BeforeFirst('_').ToLong(&objId)) {
            m_canvas->SetSelectedItemId((int)objId);
        }
    }
}

// Syncs the content browser selection for static cursors, or loads and plays the .ani/.gfx pair for animated cursors.
void CrsEditor::OnCrsItemSelected(long itemIndex) {
    if (!m_canvas || itemIndex < 0 || itemIndex >= m_scene.cursors.size()) return;

    const CrsEntry& cursor = m_scene.cursors[itemIndex];

    if (cursor.frameIndex >= 0) {
        m_canvas->StopAnimation();

        if (m_contentBrowser && cursor.frameIndex < m_contentBrowser->GetItemCount()) {
            wxEventBlocker blocker(m_contentBrowser);

            // Clear existing browser selection without iterating every item
            long item = -1;
            while ((item = m_contentBrowser->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != wxNOT_FOUND) {
                m_contentBrowser->SetItemState(item, 0, wxLIST_STATE_SELECTED);
            }

            // Omit wxLIST_STATE_FOCUSED so the browser scrolls smoothly without stealing focus
            m_contentBrowser->SetItemState(cursor.frameIndex, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
            m_contentBrowser->EnsureVisible(cursor.frameIndex);
        }
    }
    else if (cursor.frameIndex == -1) {
        std::string aniPath = cursor.aniPath;
        if (!aniPath.empty() && m_statusBar) {
            m_statusBar->SetStatusText("Načítání animace: " + aniPath + "...");
            std::filesystem::path realAniPath = ResolveInternalPath(m_editRoot, aniPath);

            if (std::filesystem::exists(realAniPath)) {
                AniSequence seq = AniDecoder::Decode(realAniPath.string());
                if (!seq.gfxPath.empty()) {
                    std::filesystem::path realGfxPath = ResolveInternalPath(m_editRoot, seq.gfxPath);
                    if (std::filesystem::exists(realGfxPath)) {
                        auto gfxFrames = GfxDecoder::DecodeInRAM(realGfxPath.string());
                        m_canvas->PlayPreviewAnimation(seq, gfxFrames);
                        m_statusBar->SetStatusText("Přehrávání animace: " + aniPath);
                    }
                    else {
                        m_statusBar->SetStatusText("Chyba: GFX závislost pro animaci nenalezena!");
                    }
                }
            }
            else {
                m_statusBar->SetStatusText("Chyba: ANI soubor nenalezen na disku!");
            }
        }
    }
}

// Handles shared toolbar actions: edit selected cursor, add new cursor, or save changes.
void CrsEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        long selItem = m_canvas->GetList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (selItem >= 0) {
            m_canvas->SetEditMode(true);

            CrsScene oldScene = m_scene;
            CrsEntry existing = oldScene.cursors[selItem];

            CrsAddEditDialogImpl dlg(m_canvas, &existing, &m_frames);
            if (dlg.ShowModal() == wxID_OK) {
                CrsScene newScene = oldScene;
                newScene.cursors[selItem] = dlg.GetEntry();
                newScene.cursors[selItem].isEdited = true;

                auto execute = [this, newScene, selItem]() {
                    m_scene = newScene;
                    m_canvas->UpdateEntry(selItem, m_scene.cursors[selItem]);
                    m_isDirty = true;
                    if (m_pg) BuildPropertyGrid(m_pg);
                    };
                auto undo = [this, oldScene, selItem]() {
                    m_scene = oldScene;
                    m_canvas->UpdateEntry(selItem, m_scene.cursors[selItem]);
                    m_isDirty = true;
                    };

                GlobalHistory::GetInstance().AddCommand(std::make_shared<CrsEditCommand>("Úprava kurzoru", undo, execute));
                execute();
            }

            m_canvas->SetEditMode(false);
        }
        else {
            wxMessageBox(L"Nejprve vyberte kurzor z tabulky.", L"Info", wxICON_INFORMATION);
        }
    }
    else if (action == EditorAction::AddString) {
        SetDialogOpen(true);

        CrsScene oldScene = m_scene;
        CrsAddEditDialogImpl dlg(m_canvas, nullptr, &m_frames);
        if (dlg.ShowModal() == wxID_OK) {
            CrsScene newScene = oldScene;
            CrsEntry newEntry = dlg.GetEntry();
            newEntry.isEdited = true;
            newScene.cursors.push_back(newEntry);

            if (newScene.cursors.size() > newScene.maxCursors) {
                newScene.maxCursors = static_cast<int>(newScene.cursors.size());
            }

            auto execute = [this, newScene]() {
                m_scene = newScene;
                m_canvas->LoadCrsScene(m_scene, m_frames);
                m_canvas->SetSelectedItemId(newScene.cursors.back().id);
                m_isDirty = true;
                if (m_pg) BuildPropertyGrid(m_pg);
                };
            auto undo = [this, oldScene]() {
                m_scene = oldScene;
                m_canvas->LoadCrsScene(m_scene, m_frames);
                m_isDirty = true;
                };

            GlobalHistory::GetInstance().AddCommand(std::make_shared<CrsEditCommand>("Přidání nového kurzoru", undo, execute));
            execute();
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

bool CrsEditor::IsDirty() const {
    return m_isDirty;
}

// Saves edited cursor rows to the project database and writes the binary .crs file to Edited/.
bool CrsEditor::InternalSave(bool silent) {
    if (!m_projectManager) return false;

    for (const auto& cursor : m_scene.cursors) {
        if (cursor.isEdited) {
            m_projectManager->SaveCrsModification(m_relativePath, cursor.id, cursor.frameIndex, cursor.aniPath, cursor.resPath);
        }
    }

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    bool success = CrsEncoder::Encode(savePath.string(), m_scene);

    if (success) {
        m_isDirty = false;
        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: CRS uloženo." : "CRS úspěšně uloženo!");

        if (!silent) {
            wxMessageBox(wxString::Format(L"Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().wstring()), L"Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }
    else {
        if (!silent) wxMessageBox(L"Nepodařilo se zapsat CRS soubor na disk!", L"Chyba uložení", wxOK | wxICON_ERROR);
        return false;
    }
}

bool CrsEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool CrsEditor::SilentSave() {
    if (!m_isDirty) return true;
    return InternalSave(true);
}

// Deletes the Edited .crs file and DB records, clears undo history, and reloads the original file.
void CrsEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní CRS soubor ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

        m_projectManager->ClearCrsModifications(m_relativePath);
        GlobalHistory::GetInstance().ClearHistory();
        m_isDirty = false;

        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) BuildPropertyGrid(m_pg);

        wxMessageBox(L"Soubor byl úspěšně obnoven.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}