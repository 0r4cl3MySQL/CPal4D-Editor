#include "GidEditor.h"
#include "DG_GidAdd.h"
#include "GlobalHistory.h"

// Defined in GidCanvas.cpp
extern wxString GidDecodeText(const std::string& raw);

// Modal dialog wrapper for creating a new GID entry, with TXF lookup filters (unbound-only / voiced-only).
class GidAddDialogImpl : public DG_AddGID {
private:
    GidCanvas* m_canvas;
    std::vector<int> m_characterIds;
    std::vector<const TxfEntry*> m_filteredTxf;

    // Rebuilds the existing-TXF dropdown based on the Unbound Only and Voiced Only checkboxes.
    void DoUpdateDropdown() {
        if (!m_canvas) return;

        ChC_ExistingId->Clear();
        m_filteredTxf.clear();
        ChC_ExistingId->Append("Vybrat");

        bool unbindedOnly = ChB_UnbindedOnly->GetValue();
        bool dabingOnly = ChB_DabingOnly->GetValue();

        const auto& txfEntries = m_canvas->GetTxfEntries();
        const auto& gidEntries = m_canvas->GetGidEntries();

        for (const auto& txf : txfEntries) {
            if (dabingOnly && txf.audioPath.empty()) continue;
            if (unbindedOnly) {
                bool isBound = false;
                for (const auto& gid : gidEntries) {
                    if (gid.id == txf.id && gid.partIndex == txf.partIndex) {
                        isBound = true;
                        break;
                    }
                }
                if (isBound) continue;
            }

            m_filteredTxf.push_back(&txf);

            wxString shortText = GidDecodeText(txf.rawText);
            shortText.Replace("\n", " ");
            if (shortText.Length() > 40) shortText = shortText.Mid(0, 37) + "...";

            ChC_ExistingId->Append(wxString::Format("ID: %d (Část %d) - %s", txf.id, txf.partIndex, shortText));
        }

        ChC_ExistingId->SetSelection(0);
    }

    void OnFiltersChanged(wxCommandEvent&) {
        DoUpdateDropdown();
    }

public:
    GidAddDialogImpl(GidCanvas* canvas) : DG_AddGID(canvas), m_canvas(canvas) {
        std::vector<std::pair<int, wxString>> chars = {
            { 0, "Fifinka (0)" },{ 1, "Myšpulín (1)" },{ 2, "Pinďa (2)" },{ 3, "Bobík (3)" },
            { 4, "Tim (4)" },{ 15, "Tapetář (15)" },{ 16, "Tělocvikář (16)" },{ 17, "Naštvaná Fifinka (17)" },
            { 18, "Prodavač na nádraží (18)" },{ 19, "Lupič hub (19)" },{ 20, "Lupička hub (20)" },
            { 21, "Slečna Lucie (21)" },{ 22, "Výpravčí (22)" },{ 23, "Všichni (Čtyřlístek) (23)" },
            { 24, "Kamarád (chvatel Lucky) (24)" },{ 25, "Lucka (Ovce) (25)" },{ 26, "Ufon (26)" },
            { 27, "Ufonka (27)" },{ 28, "TV Hlasatel (28)" },{ 29, "Bobék / Čtyřlístek (29)" },
            { 30, "Přednosta stanice (30)" },{ 31, "Výpravčí (31)" },{ 32, "Rytíř 1 (32)" },
            { 33, "Rytíř 2 (33)" },{ 34, "Rytíř 3 (34)" },{ 35, "Rytíř 4 (35)" },{ 36, "Kastelán na hradě (36)" },
            { 37, "Všichni (Čtyřlístek) různě (37)" },{ 38, "Jirka Kos (38)" },{ 39, "Říďa (39)" },
            { 40, "Hlasatel na pouti (40)" },{ 41, "Hlídač bludiště (41)" },{ 42, "Prodavač balónků (42)" },
            { 43, "Prodavačka (43)" },{ 44, "Silák (44)" },{ 45, "Jiskřík (45)" },{ 46, "Pišišmalka (46)" },
            { 47, "Duchové a Myšpulín (47)" },{ 48, "Bonifác (48)" }
        };

        ChC_Person->Clear();
        for (const auto& c : chars) {
            ChC_Person->Append(c.second);
            m_characterIds.push_back(c.first);
        }
        ChC_Person->SetSelection(0);

        ChB_UnbindedOnly->Bind(wxEVT_CHECKBOX, &GidAddDialogImpl::OnFiltersChanged, this);
        ChB_DabingOnly->Bind(wxEVT_CHECKBOX, &GidAddDialogImpl::OnFiltersChanged, this);

        // Selecting a TXF entry auto-fills the ID and Part spinboxes
        ChC_ExistingId->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
            int sel = ChC_ExistingId->GetSelection();
            if (sel > 0 && sel - 1 < m_filteredTxf.size()) {
                const TxfEntry* txf = m_filteredTxf[sel - 1];
                SpnCtrl_GidID->SetValue(txf->id);
                SpnCtrlParts->SetValue(txf->partIndex);
            }
            });

        Btn_Clear->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ChC_ExistingId->SetSelection(0);
            SpnCtrl_GidID->SetValue(0);
            SpnCtrlParts->SetValue(0);
            });

        Btn_Create->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
        Btn_Cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
        this->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
            if (event.GetKeyCode() == WXK_ESCAPE) EndModal(wxID_CANCEL);
            else event.Skip();
            });

        DoUpdateDropdown();
    }

    int GetId() const { return SpnCtrl_GidID->GetValue(); }
    int GetPart() const { return SpnCtrlParts->GetValue(); }
    int GetFlag() const { return SpnCtrl_Extra->GetValue(); }
    int GetType() const {
        int sel = ChC_Person->GetSelection();
        return (sel != wxNOT_FOUND) ? m_characterIds[sel] : 0;
    }
};

// Wires GidCanvas shortcut callbacks (Add / Save) and audio selection notifications.
GidEditor::GidEditor(GidCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar, wxToolBar* toolbar)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar), m_toolbar(toolbar)
{
    if (m_canvas) {
        m_canvas->cb_AddString = [this]() {
            OnAction(EditorAction::AddString);
            };

        m_canvas->cb_Save = [this]() {
            OnAction(EditorAction::SaveMemory);
            };

        m_canvas->Bind(wxEVT_GID_AUDIO_SELECTED, [this](wxCommandEvent&) {
            if (m_toolbar) {
                bool hasAudio = !m_canvas->GetSelectedAudioPath().empty();
            }
            });
    }
}

// Decodes the .gid file and its paired .txf strings (preferring Edited/ copies), overlays DB mods, and populates the canvas.
void GidEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;

    std::filesystem::path gidFullPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(gidFullPath)) {
        gidFullPath = editRoot / relativePath;
    }
    m_fileName = gidFullPath.filename().string();

    if (m_statusBar) m_statusBar->SetStatusText("Načítání GID (Global ID) slovníku...");
    m_scene = GidDecoder::Decode(gidFullPath.string());

    // Load paired .txf file with the same stem for dialog text & audio path lookup
    std::string txfRelPath = relativePath;
    if (txfRelPath.length() >= 4) txfRelPath.replace(txfRelPath.length() - 4, 4, ".txf");

    std::filesystem::path txfFullPath = m_projectManager->GetEditedFilePath(txfRelPath);
    if (!std::filesystem::exists(txfFullPath)) {
        txfFullPath = editRoot / txfRelPath;
    }

    TxfScene txfScene;
    if (std::filesystem::exists(txfFullPath)) {
        txfScene = TxfDecoder::Decode(txfFullPath);
    }

    std::vector<ProjectManager::DbGidRow> dbMods;
    if (m_projectManager) {
        dbMods = m_projectManager->GetAllGidModifications(relativePath);
    }

    m_canvas->LoadGidScene(m_scene, txfScene, m_fileName, dbMods);

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("GID a TXF načteny: Vygenerováno %d ID položek.", m_canvas->GetCurrentScene().totalCount));
}

void GidEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = GidScene();
}

// Populates the PropertyGrid with file metadata and editable Type/Flag fields for the selected GID row.
void GidEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    pg->Clear();
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti GID", "Cat_GID_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "gid_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);

    int count = m_canvas ? m_canvas->GetCurrentScene().totalCount : m_scene.totalCount;
    pg->AppendIn(catBase, new wxIntProperty("Záznamů v hlavičce", "gid_count", count))->ChangeFlag(wxPG_PROP_READONLY, true);

    if (!m_canvas) return;
    long selectedIdx = m_canvas->GetSelectedRow();

    if (selectedIdx >= 0) {
        const GidEntry& entry = m_canvas->GetEntry(selectedIdx);

        wxPGProperty* catEntry = pg->Append(new wxPropertyCategory(wxString::Format("Detail záznamu: ID %d (Část %d)", entry.id, entry.partIndex), "Cat_GID_Entry"));
        pg->AppendIn(catEntry, new wxIntProperty("Typ / Postava", "gid_type", entry.type));
        pg->AppendIn(catEntry, new wxIntProperty("Příznak / Extra", "gid_flag", entry.flag));
    }
}

// Applies PropertyGrid edits to the selected GID entry's type or flag.
void GidEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxPGProperty* property = event.GetProperty();
    if (!property) return;

    wxString name = property->GetName();
    long selectedIdx = m_canvas->GetSelectedRow();

    if (selectedIdx >= 0) {
        if (name == "gid_type") {
            m_canvas->SetEntryType(selectedIdx, property->GetValue().GetInteger());
        }
        else if (name == "gid_flag") {
            m_canvas->SetEntryFlag(selectedIdx, property->GetValue().GetInteger());
        }
    }
}

void GidEditor::OnGridCellSelected(int row, int col) {
    // Hook used by MainAppUI to trigger a PropertyGrid rebuild on row change.
}

// Routes shared toolbar actions: Edit Mode toggle, Add GID dialog, Save, and voiceover Play.
void GidEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        m_canvas->ToggleEditMode();
        if (m_canvas->IsEditMode()) {
            if (m_statusBar) m_statusBar->SetStatusText("GID Režim úprav zapnut.");
        }
        else {
            if (m_statusBar) m_statusBar->SetStatusText("GID Režim úprav vypnut.");
        }
    }
    else if (action == EditorAction::AddString) {
        SetDialogOpen(true);

        GidAddDialogImpl dlg(m_canvas);
        if (dlg.ShowModal() == wxID_OK) {
            if (m_canvas->InjectNewEntry(dlg.GetId(), dlg.GetPart(), dlg.GetType(), dlg.GetFlag())) {
                if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Vytvořen nový GID záznam: ID %d", dlg.GetId()));
            }
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
    else if (action == EditorAction::Play) {
        if (m_canvas->cb_PlaySound) m_canvas->cb_PlaySound();
    }
}

std::string GidEditor::GetAudioPreviewPath() const {
    return m_canvas ? m_canvas->GetSelectedAudioPath() : "";
}

// Deletes the Edited .gid file and DB records, clears undo history, and reloads the original file.
void GidEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní GID slovník ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearGidModifications(m_relativePath);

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

// Saves modified GID rows to SQLite and encodes the binary .gid file into Edited/.
bool GidEditor::InternalSave(bool silent) {
    if (!m_projectManager || !m_canvas) return false;

    m_canvas->ExitEditModeAndClear();

    auto modifiedRows = m_canvas->GetModifiedRows();
    for (const auto& row : modifiedRows) {
        m_projectManager->SaveGidModification(m_relativePath, row.id, row.partIndex, row.type, row.flag);
    }

    GidScene currentScene = m_canvas->GetCurrentScene();
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (GidEncoder::Encode(currentScene, savePath)) {
        m_canvas->MarkSaved();

        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: GID uložen." : "GID soubor úspěšně uložen do Edited složky.");

        if (!silent) {
            wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()),
                "Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }
    else {
        if (!silent) {
            wxMessageBox("Nepodařilo se zapsat fyzický soubor!", "Chyba uložení", wxOK | wxICON_ERROR);
        }
        return false;
    }
}

bool GidEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool GidEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

bool GidEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}