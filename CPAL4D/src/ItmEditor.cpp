#include "ItmEditor.h"
#include "GfxDecoder.h"
#include "ItmEncoder.h"
#include "GlobalHistory.h"
#include "DG_AddEditItm.h"
#include <wx/msgdlg.h>
#include <algorithm>
#include <wx/busyinfo.h>

// Generic lambda-backed undo/redo command for adding or editing ITM entries.
class ItmEditCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    ItmEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "ITM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Modal dialog wrapper for creating or editing an ItmEntry with 2x CRS cursor and GFX icon previews.
class ItmAddEditDialogImpl : public DG_AddEditItm {
private:
    ItmEntry m_entry;
    const std::vector<wxImage>* m_gfxFrames;
    const CrsScene* m_crsScene;
    const std::vector<wxImage>* m_crsFrames;

    // Displays a 2x nearest-neighbor preview popup for a resolved CRS or GFX frame.
    void ShowPreview(int frameIdx, const std::vector<wxImage>* frames, const wxString& title) {
        if (!frames || frameIdx < 0 || frameIdx >= frames->size()) {
            wxMessageBox(L"Obrázek pro tento index neexistuje!", L"Chyba", wxICON_ERROR);
            return;
        }
        wxImage img = frames->at(frameIdx).Scale(frames->at(frameIdx).GetWidth() * 2, frames->at(frameIdx).GetHeight() * 2, wxIMAGE_QUALITY_NEAREST);
        wxDialog dlg(this, wxID_ANY, title, wxDefaultPosition, wxDefaultSize);
        wxBoxSizer* sz = new wxBoxSizer(wxVERTICAL);
        sz->Add(new wxStaticBitmap(&dlg, wxID_ANY, wxBitmap(img)), 1, wxALL | wxALIGN_CENTER, 20);
        dlg.SetSizerAndFit(sz);
        dlg.ShowModal();
    }

public:
    ItmAddEditDialogImpl(wxWindow* parent, const ItmEntry* existing, const std::vector<wxImage>* gfxFrames, const CrsScene* crsScene, const std::vector<wxImage>* crsFrames)
        : DG_AddEditItm(parent), m_gfxFrames(gfxFrames), m_crsScene(crsScene), m_crsFrames(crsFrames)
    {
        SpnCtrl_ItemId->SetRange(0, 9999);
        SpnCtrl_Param->SetRange(-1, 9999);
        SpnCtrl_CrsId->SetRange(-1, 9999);
        SpnCtrl_ItmId->SetRange(-1, 9999);
        SpnCtrl_Action1->SetRange(-1, 9999);
        SpnCtrl_Action2->SetRange(-1, 9999);

        if (existing) {
            m_entry = *existing;
        }
        else {
            SetTitle(L"Vytvořit nový Itm záznam");
            m_entry = { 0, 0, -1, -1, -1, -1, -1, -1, -1, -1 };
            Btn_Edit->SetLabel(L"Vytvořit");
        }

        SpnCtrl_ItemId->SetValue(m_entry.id);
        SpnCtrl_Param->SetValue(m_entry.unk1);
        SpnCtrl_CrsId->SetValue(m_entry.frame1);
        SpnCtrl_ItmId->SetValue(m_entry.frame2);
        SpnCtrl_Action1->SetValue(m_entry.actionId1);
        SpnCtrl_Action2->SetValue(m_entry.actionId2);

        Btn_CrsPreview->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            int crsId = SpnCtrl_CrsId->GetValue();
            int crsFrameIdx = -1;
            if (m_crsScene) {
                for (const auto& c : m_crsScene->cursors) {
                    if (c.id == crsId) { crsFrameIdx = c.frameIndex; break; }
                }
            }
            ShowPreview(crsFrameIdx, m_crsFrames, L"Náhled Kurzoru (CRS)");
            });

        Btn_ItmPreview->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowPreview(SpnCtrl_ItmId->GetValue(), m_gfxFrames, L"Náhled Ikony (GFX)");
            });

        Btn_Edit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            m_entry.id = SpnCtrl_ItemId->GetValue();
            m_entry.unk1 = SpnCtrl_Param->GetValue();
            m_entry.frame1 = SpnCtrl_CrsId->GetValue();
            m_entry.frame2 = SpnCtrl_ItmId->GetValue();
            m_entry.actionId1 = SpnCtrl_Action1->GetValue();
            m_entry.actionId2 = SpnCtrl_Action2->GetValue();
            EndModal(wxID_OK);
            });

        Btn_Cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    }

    ItmEntry GetEntry() const { return m_entry; }
};

ItmEditor::ItmEditor(ItmCanvas* canvas, wxListCtrl* browser, wxStatusBar* statusBar, ProjectManager* pm)
    : m_canvas(canvas), m_contentBrowser(browser), m_statusBar(statusBar), m_projectManager(pm) {}

// Resolves a game-internal asset path against exported archive roots inside editRoot.
std::filesystem::path ItmEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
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

// Decodes the .itm file, overlays DB modifications, loads inventory GFX thumbnails and cursors.crs, and populates the canvas.
void ItmEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;
    m_editRoot = editRoot;

    std::filesystem::path fullPath = editRoot / relativePath;
    m_fileName = fullPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání ITM (Databáze předmětů)...");

    m_scene = ItmDecoder::Decode(fullPath.string());

    // Overlay any user ITM modifications stored in SQLite
    if (m_projectManager) {
        auto dbMods = m_projectManager->GetAllItmModifications(m_relativePath);
        if (!dbMods.empty()) {
            m_scene.items.clear();
            for (const auto& row : dbMods) {
                ItmEntry entry;
                entry.id = row.id;
                entry.unk1 = row.unk1;
                entry.frame1 = row.frame1;
                entry.frame2 = row.frame2;
                entry.actionId1 = row.actionId1;
                entry.actionId2 = row.actionId2;
                entry.isEdited = true;

                m_scene.items.push_back(entry);
            }
            m_scene.itemCount = static_cast<int>(m_scene.items.size());
        }
    }

    m_frames.clear();
    m_crsScene = CrsScene();
    m_crsFrames.clear();

    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();

    // 1. Decode inventory GFX sheet and build centered 128x128 thumbnails for the content browser
    if (!m_scene.gfxFilename.empty()) {
        std::filesystem::path realGfxPath = ResolveInternalPath(editRoot, m_scene.gfxFilename);
        if (std::filesystem::exists(realGfxPath)) {
            auto gfxFrames = GfxDecoder::DecodeInRAM(realGfxPath.string());
            if (!gfxFrames.empty()) {
                m_frames = gfxFrames;

                if (m_contentBrowser) {
                    m_contentBrowser->Freeze();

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
                    std::string shortName = std::filesystem::path(m_scene.gfxFilename).filename().string();
                    for (size_t i = 0; i < m_frames.size(); ++i) {
                        wxListItem item; item.SetId((long)i); item.SetImage((int)i);
                        item.SetText(wxString::Format("%s [%d]", shortName.c_str(), (int)i));
                        m_contentBrowser->InsertItem(item);
                    }

                    m_contentBrowser->Thaw();
                }
            }
        }
    }

    // 2. Decode cursors.crs and its GFX sheet for held-item cursor previews
    std::filesystem::path crsPath = ResolveInternalPath(editRoot, "cursors.crs");
    if (std::filesystem::exists(crsPath)) {
        m_crsScene = CrsDecoder::Decode(crsPath.string());
        if (!m_crsScene.mainGfxPath.empty()) {
            std::filesystem::path crsGfxPath = ResolveInternalPath(editRoot, m_crsScene.mainGfxPath);
            if (std::filesystem::exists(crsGfxPath)) {
                m_crsFrames = GfxDecoder::DecodeInRAM(crsGfxPath.string());
            }
        }
    }

    m_canvas->LoadItmScene(m_scene, m_frames, m_crsScene, m_crsFrames);
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("ITM databáze načtena. Připojeno %d GFX a CRS kurzory.", (int)m_frames.size()));
}

void ItmEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_frames.clear();
    m_scene = ItmScene();
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();
}

// Populates the PropertyGrid with file metadata and collapsed read-only categories for each item.
void ItmEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Základní Vlastnosti", "Cat_ITM_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "itm_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Celkem předmětů", "itm_count", m_scene.itemCount))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catList = pg->Append(new wxPropertyCategory("Databáze Předmětů", "Cat_ITM_List"));
    for (const auto& itm : m_scene.items) {
        wxPGProperty* catItem = pg->AppendIn(catList, new wxPropertyCategory(wxString::Format("Předmět ID: %d", itm.id), wxString::Format("itm_obj_cat_%d", itm.id)));
        pg->AppendIn(catItem, new wxIntProperty("Kurzor (CRS ID)", wxString::Format("itm_obj_%d_fr1", itm.id), itm.frame1))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("Ikona (GFX ID)", wxString::Format("itm_obj_%d_fr2", itm.id), itm.frame2))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("Akce / Text 1", wxString::Format("itm_obj_%d_ac1", itm.id), itm.actionId1))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty("Akce / Text 2", wxString::Format("itm_obj_%d_ac2", itm.id), itm.actionId2))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->Collapse(catItem);
    }
}

bool ItmEditor::IsDirty() const {
    return m_isDirty;
}

// Jumps the item table (and content browser when clicking the GFX icon property) to the selected PropertyGrid item.
void ItmEditor::OnPropertySelected(wxPropertyGridEvent& event) {
    wxString name = event.GetProperty()->GetName();
    if (name.StartsWith("itm_obj_") && m_canvas) {
        long objId;
        if (name.Mid(8).BeforeFirst('_').ToLong(&objId)) {
            m_canvas->SetSelectedItemId((int)objId);
            if (name.EndsWith("_fr2") && m_contentBrowser) {
                long frameIdx = event.GetProperty()->GetValue().GetInteger();
                if (frameIdx >= 0 && frameIdx < m_contentBrowser->GetItemCount()) {
                    for (int i = 0; i < m_contentBrowser->GetItemCount(); i++) m_contentBrowser->SetItemState(i, 0, wxLIST_STATE_SELECTED);
                    m_contentBrowser->SetItemState(frameIdx, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                    m_contentBrowser->EnsureVisible(frameIdx);
                }
            }
        }
    }
}

// Handles shared toolbar actions: edit selected item, add new item, or save changes.
void ItmEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        long selItem = m_canvas->GetList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (selItem >= 0) {
            m_canvas->SetEditMode(true);

            ItmScene oldScene = m_scene;
            ItmEntry existing = oldScene.items[selItem];

            ItmAddEditDialogImpl dlg(m_canvas, &existing, &m_frames, &m_crsScene, &m_crsFrames);
            if (dlg.ShowModal() == wxID_OK) {
                ItmScene newScene = oldScene;
                newScene.items[selItem] = dlg.GetEntry();
                newScene.items[selItem].isEdited = true;

                auto execute = [this, newScene, selItem]() {
                    m_scene = newScene;
                    m_canvas->UpdateEntry(selItem, m_scene.items[selItem]);
                    };
                auto undo = [this, oldScene, selItem]() {
                    m_scene = oldScene;
                    m_canvas->UpdateEntry(selItem, m_scene.items[selItem]);
                    };

                GlobalHistory::GetInstance().AddCommand(std::make_shared<ItmEditCommand>("Úprava předmětu ITM", undo, execute));
                execute();
                m_isDirty = true;
                if (m_pg) BuildPropertyGrid(m_pg);
            }

            m_canvas->SetEditMode(false);
        }
        else {
            wxMessageBox(L"Nejprve vyberte předmět z tabulky, který chcete upravit.", L"Info", wxICON_INFORMATION);
        }
    }
    else if (action == EditorAction::AddString) {
        SetDialogOpen(true);

        ItmScene oldScene = m_scene;
        ItmAddEditDialogImpl dlg(m_canvas, nullptr, &m_frames, &m_crsScene, &m_crsFrames);
        if (dlg.ShowModal() == wxID_OK) {
            ItmScene newScene = oldScene;
            ItmEntry newEntry = dlg.GetEntry();
            newEntry.isEdited = true;

            newScene.items.push_back(newEntry);
            newScene.itemCount = static_cast<int>(newScene.items.size());

            auto execute = [this, newScene]() {
                m_scene = newScene;
                m_canvas->LoadItmScene(m_scene, m_frames, m_crsScene, m_crsFrames);
                m_canvas->SetSelectedItemId(newScene.items.back().id);
                };
            auto undo = [this, oldScene]() {
                m_scene = oldScene;
                m_canvas->LoadItmScene(m_scene, m_frames, m_crsScene, m_crsFrames);
                };

            GlobalHistory::GetInstance().AddCommand(std::make_shared<ItmEditCommand>("Přidání nového předmětu ITM", undo, execute));
            execute();
            m_isDirty = true;
            if (m_pg) BuildPropertyGrid(m_pg);
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

// Saves edited item rows to SQLite and writes the binary .itm file into Edited/.
bool ItmEditor::InternalSave(bool silent) {
    if (!m_projectManager) return false;

    for (const auto& item : m_scene.items) {
        if (item.isEdited) {
            m_projectManager->SaveItmModification(m_relativePath, item.id, item.unk1, item.frame1, item.frame2, item.actionId1, item.actionId2);
        }
    }

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    bool success = ItmEncoder::Encode(savePath.string(), m_scene);

    if (success) {
        m_isDirty = false;
        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: ITM databáze uložena." : "ITM soubor úspěšně uložen do Edited složky!");
        if (!silent) {
            wxMessageBox(wxString::Format(L"Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().wstring()), L"Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }
    else {
        if (!silent) wxMessageBox(L"Nepodařilo se zapsat ITM soubor na disk!", L"Chyba uložení", wxOK | wxICON_ERROR);
        return false;
    }
}

bool ItmEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool ItmEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

// Deletes the Edited .itm file and DB records, clears undo history, and reloads the original file.
void ItmEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní soubor ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

        m_projectManager->ClearItmModifications(m_relativePath);
        GlobalHistory::GetInstance().ClearHistory();

        m_isDirty = false;

        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) BuildPropertyGrid(m_pg);

        wxMessageBox(L"Soubor byl úspěšně obnoven.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}