#include "PaEditor.h"
#include "GfxDecoder.h"
#include "PaEncoder.h"
#include "GlobalHistory.h"
#include "DG_PaBulkEdit.h"
#include <algorithm>

// Generic lambda-backed undo/redo command for PA PropertyGrid and dialog edits.
class PaEditCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    PaEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "PA Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Modal dialog wrapper reusing DG_PaBulkEdit for both Single-Frame Edit (absolute values)
// and Bulk Group Edit (checkbox-gated fields + relative GFX index shift).
class PaBulkEditWrapper : public DG_PaBulkEdit {
public:
    PaBulkEditWrapper(wxWindow* parent, int groupIdx, const PaAction* refAction = nullptr, bool isSingleEdit = false) : DG_PaBulkEdit(parent) {
        SpnCtrl_GfxId->SetRange(-1000, 9999);
        SpnCtrl_Delay->SetRange(0, 9999);
        SpnCtrl_SequenceId->SetRange(-1, 9999);

        ChcB_GfxId->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_GfxId->Enable(ChcB_GfxId->GetValue()); });
        ChcB_Delay->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_Delay->Enable(ChcB_Delay->GetValue()); });
        ChcB_ActionId->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_SequenceId->Enable(ChcB_ActionId->GetValue()); });
        ChcB_ZOffset->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_ZOffset->Enable(ChcB_ZOffset->GetValue()); });
        ChcB_EventId->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_EventId->Enable(ChcB_EventId->GetValue()); });
        ChcB_Parameter->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_Parameter->Enable(ChcB_Parameter->GetValue()); });

        if (isSingleEdit) {
            ChcB_GfxId->SetLabel(L"Obrázek (GFX Index):");

            ChcB_GfxId->SetValue(true);
            ChcB_Delay->SetValue(true);
            ChcB_ActionId->SetValue(true);
            ChcB_ZOffset->SetValue(true);
            ChcB_EventId->SetValue(true);
            ChcB_Parameter->SetValue(true);

            SpnCtrl_GfxId->Enable(true);
            SpnCtrl_Delay->Enable(true);
            SpnCtrl_SequenceId->Enable(true);
            SpnCtrl_ZOffset->Enable(true);
            SpnCtrl_EventId->Enable(true);
            SpnCtrl_Parameter->Enable(true);
        }
        else {
            ChcB_GfxId->SetLabel(L"Posunout GFX ID o:");

            SpnCtrl_GfxId->Enable(false);
            SpnCtrl_Delay->Enable(false);
            SpnCtrl_SequenceId->Enable(false);
            SpnCtrl_ZOffset->Enable(false);
            SpnCtrl_EventId->Enable(false);
            SpnCtrl_Parameter->Enable(false);
        }

        if (refAction) {
            SpnCtrl_GfxId->SetValue(isSingleEdit ? refAction->gfxFrameIndex : 0);
            SpnCtrl_Delay->SetValue(refAction->delay);
            SpnCtrl_SequenceId->SetValue(refAction->seqCounter);
            SpnCtrl_ZOffset->SetValue(refAction->moveY);
            SpnCtrl_EventId->SetValue(refAction->eventId);
            SpnCtrl_Parameter->SetValue(refAction->param);
        }

        Btn_Edit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
        Btn_Close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    }

    bool IsGfxShift() const { return ChcB_GfxId->GetValue(); }
    int GetGfxShift() const { return SpnCtrl_GfxId->GetValue(); }
    bool IsDelaySet() const { return ChcB_Delay->GetValue(); }
    int GetDelaySet() const { return SpnCtrl_Delay->GetValue(); }
    bool IsActionIdSet() const { return ChcB_ActionId->GetValue(); }
    int GetActionIdSet() const { return SpnCtrl_SequenceId->GetValue(); }
    bool IsZOffsetSet() const { return ChcB_ZOffset->GetValue(); }
    int GetZOffsetSet() const { return SpnCtrl_ZOffset->GetValue(); }
    bool IsEventIdSet() const { return ChcB_EventId->GetValue(); }
    int GetEventIdSet() const { return SpnCtrl_EventId->GetValue(); }
    bool IsParameterSet() const { return ChcB_Parameter->GetValue(); }
    int GetParameterSet() const { return SpnCtrl_Parameter->GetValue(); }
};

PaEditor::PaEditor(PaCanvas* canvas, wxListCtrl* browser, wxStatusBar* statusBar, wxToolBar* toolbar, ProjectManager* projectManager)
    : m_canvas(canvas), m_contentBrowser(browser), m_statusBar(statusBar), m_toolbar(toolbar), m_projectManager(projectManager)
{
    if (m_canvas) {
        m_canvas->cb_FrameSelected = [this](int seq, int frameIdx) {
            m_pgSelectedSeq = seq;
            m_pgSelectedFrame = frameIdx;
            if (m_pg) {
                m_pg->Freeze();
                BuildPropertyGrid(m_pg);
                m_pg->Thaw();
            }
            };
    }
}

void PaEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    switch (action) {
    case EditorAction::Play: m_canvas->TogglePlay(); break;
    case EditorAction::Pause: m_canvas->PausePlay(); break;
    case EditorAction::AddString: m_canvas->AddFrame(); break;
    case EditorAction::SaveMemory: Save(); break;
    case EditorAction::ToggleEditMode: OpenSingleEditDialog(); break;
    default: break;
    }
}

// Persists all PA sequence actions to SQLite and encodes the binary .pa file into Edited/.
bool PaEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;

    PaScene sceneToSave = m_canvas->GetScene();

    std::vector<ProjectManager::DbPaActionRow> dbActions;
    for (size_t s = 0; s < sceneToSave.sequences.size(); s++) {
        for (size_t i = 0; i < sceneToSave.sequences[s].size(); i++) {
            const auto& act = sceneToSave.sequences[s][i];
            ProjectManager::DbPaActionRow row;
            row.seqIndex = s;
            row.frameIndex = i;
            row.gfxIndex = act.gfxFrameIndex;
            row.delay = act.delay;
            row.stateId = act.seqCounter;
            row.moveY = act.moveY;
            row.eventId = act.eventId;
            row.param = act.param;
            dbActions.push_back(row);
        }
    }

    if (!m_projectManager->SavePaModifications(m_relativePath, dbActions)) {
        if (!silent) wxMessageBox(L"Chyba při zápisu do databáze!", L"Chyba DB", wxOK | wxICON_ERROR);
        return false;
    }

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (PaEncoder::Encode(sceneToSave, savePath)) {
        if (!silent) {
            wxMessageBox(wxString::Format(L"Animace úspěšně uložena do DB a vyexportována:\n%s", savePath.filename().wstring()), L"Uloženo", wxOK | wxICON_INFORMATION);
        }
        m_canvas->MarkSaved();
        if (m_statusBar) m_statusBar->SetStatusText(L"PA soubor byl úspěšně uložen do DB a složky Edited.");
        return true;
    }
    else {
        if (!silent) wxMessageBox(L"Chyba při exportu .pa souboru na disk!", L"Chyba exportu", wxOK | wxICON_ERROR);
        return false;
    }
}

bool PaEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool PaEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

std::filesystem::path PaEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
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

// Decodes the .pa file, overlays saved DB modifications, loads its linked .gfx sheet into the browser, and populates the canvas.
void PaEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;
    std::filesystem::path fullPath = editRoot / relativePath;
    m_fileName = fullPath.filename().string();

    if (m_statusBar) m_statusBar->SetStatusText("Načítání PA skriptu akce a závislostí...");

    PaScene scene = PaDecoder::Decode(fullPath.string());

    // Overlay saved DB modifications if present
    auto dbModifications = m_projectManager->GetAllPaModifications(m_relativePath);
    if (!dbModifications.empty()) {
        for (auto& seq : scene.sequences) seq.clear();

        for (const auto& row : dbModifications) {
            if (row.seqIndex >= scene.sequences.size()) scene.sequences.resize(row.seqIndex + 1);

            PaAction act;
            act.gfxFrameIndex = row.gfxIndex;
            act.delay = row.delay;
            act.seqCounter = row.stateId;
            act.moveY = row.moveY;
            act.eventId = row.eventId;
            act.param = row.param;
            act.isEdited = false;

            scene.sequences[row.seqIndex].push_back(act);
        }
    }

    std::vector<wxImage> loadedGfxFrames;
    if (!scene.gfxPath.empty()) {
        std::filesystem::path realGfxPath = ResolveInternalPath(editRoot, scene.gfxPath);
        if (std::filesystem::exists(realGfxPath)) {
            loadedGfxFrames = GfxDecoder::DecodeInRAM(realGfxPath.string());
        }
    }

    // Populate content browser with centered 128x128 thumbnails of the linked GFX frames
    if (m_contentBrowser && !loadedGfxFrames.empty()) {
        m_contentBrowser->Freeze();
        m_contentBrowser->ClearAll();
        wxImageList* browserImages = new wxImageList(128, 128, true);

        for (size_t i = 0; i < loadedGfxFrames.size(); ++i) {
            const wxImage& rawImg = loadedGfxFrames[i];
            wxImage paddedImg(128, 128, true);
            paddedImg.InitAlpha();
            for (int y = 0; y < 128; ++y) {
                for (int x = 0; x < 128; ++x) paddedImg.SetAlpha(x, y, 0);
            }

            if (rawImg.IsOk()) {
                int w = std::max(1, rawImg.GetWidth());
                int h = std::max(1, rawImg.GetHeight());
                double ratio = std::min(128.0 / w, 128.0 / h);
                if (ratio > 1.0) ratio = 1.0;

                int nw = std::max(1, static_cast<int>(w * ratio));
                int nh = std::max(1, static_cast<int>(h * ratio));
                wxImage scaled = (ratio < 1.0) ? rawImg.Scale(nw, nh, wxIMAGE_QUALITY_HIGH) : rawImg;
                paddedImg.Paste(scaled, (128 - nw) / 2, (128 - nh) / 2);
            }
            browserImages->Add(wxBitmap(paddedImg));
        }

        m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);

        for (size_t i = 0; i < loadedGfxFrames.size(); ++i) {
            wxListItem item;
            item.SetId((long)i);
            item.SetImage((int)i);
            item.SetText(wxString::Format("Snímek [%d]", (int)i));
            m_contentBrowser->InsertItem(item);
        }
        m_contentBrowser->Thaw();
    }

    m_pgSelectedSeq = -1;
    m_pgSelectedFrame = -1;
    m_canvas->LoadPaScene(scene, loadedGfxFrames, m_fileName);

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("PA Skript načten: Detekováno %d skupin animací.", (int)scene.sequences.size()));
}

void PaEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_pgSelectedSeq = -1;
    m_pgSelectedFrame = -1;
}

// Populates the PropertyGrid with file metadata, timeline sequence filter, and editable fields for the selected frame.
void PaEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti Action Skriptu (.pa)", "Cat_PA_Base"));

    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "pa_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);

    const PaScene& liveScene = m_canvas->GetScene();
    pg->AppendIn(catBase, new wxStringProperty("Cílová Animace (GFX)", "pa_gfx", liveScene.gfxPath))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGChoices dirChoices;
    dirChoices.Add(L"Zobrazit vše (All)", -1);
    for (size_t i = 0; i < liveScene.sequences.size(); i++) {
        dirChoices.Add(wxString::Format(L"Skupina %d", (int)i + 1), i);
    }

    int currentFilter = m_canvas->GetFilterSequence();
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    wxPGProperty* pFilter = pg->AppendIn(catBase, new wxEnumProperty("Filtr časové osy", "pa_filter", dirChoices, currentFilter));
    pg->SetPropertyBackgroundColour(pFilter, isDark ? wxColour(40, 60, 80) : wxColour(210, 228, 248));

    wxPGProperty* catFrame = pg->Append(new wxPropertyCategory("Vlastnosti vybraného snímku", "Cat_PA_Frame"));

    if (m_pgSelectedSeq != -1 && m_pgSelectedFrame != -1 && m_pgSelectedSeq < liveScene.sequences.size() && m_pgSelectedFrame < liveScene.sequences[m_pgSelectedSeq].size()) {
        const PaAction& action = liveScene.sequences[m_pgSelectedSeq][m_pgSelectedFrame];

        pg->AppendIn(catFrame, new wxIntProperty("Obrázek (GFX Index)", "pa_fr_idx", action.gfxFrameIndex));
        pg->AppendIn(catFrame, new wxIntProperty("Délka trvání (Delay)", "pa_fr_delay", action.delay));
        pg->AppendIn(catFrame, new wxIntProperty("Stav akce (Action ID)", "pa_fr_x", action.seqCounter));
        pg->AppendIn(catFrame, new wxIntProperty("Z-Offset (Neznámé)", "pa_fr_y", action.moveY));

        wxPGProperty* pEvent = pg->AppendIn(catFrame, new wxIntProperty("Událost (Event ID)", "pa_fr_event", action.eventId));
        if (action.eventId > 0) pg->SetPropertyBackgroundColour(pEvent, wxColour(150, 50, 50));

        pg->AppendIn(catFrame, new wxIntProperty("Parametr", "pa_fr_p", action.param));
    }
    else {
        pg->AppendIn(catFrame, new wxStringProperty("Info", "pa_info", "Vyberte snímek na časové ose"))->ChangeFlag(wxPG_PROP_READONLY, true);
    }
}

// Applies PropertyGrid edits (timeline filter or selected frame fields) and pushes an undoable command.
void PaEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxString name = event.GetProperty()->GetName();

    if (name == "pa_filter") {
        int filterVal = event.GetProperty()->GetValue().GetInteger();
        m_canvas->SetSequenceFilter(filterVal);
    }
    else if (name.StartsWith("pa_fr_") && m_pgSelectedSeq != -1 && m_pgSelectedFrame != -1) {
        auto oldSeqs = m_canvas->GetScene().sequences;
        auto newSeqs = oldSeqs;

        if (m_pgSelectedSeq < newSeqs.size() && m_pgSelectedFrame < newSeqs[m_pgSelectedSeq].size()) {
            PaAction& action = newSeqs[m_pgSelectedSeq][m_pgSelectedFrame];

            if (name == "pa_fr_idx") action.gfxFrameIndex = event.GetProperty()->GetValue().GetInteger();
            else if (name == "pa_fr_delay") action.delay = event.GetProperty()->GetValue().GetInteger();
            else if (name == "pa_fr_x") action.seqCounter = event.GetProperty()->GetValue().GetInteger();
            else if (name == "pa_fr_y") action.moveY = event.GetProperty()->GetValue().GetInteger();
            else if (name == "pa_fr_event") action.eventId = event.GetProperty()->GetValue().GetInteger();
            else if (name == "pa_fr_p") action.param = event.GetProperty()->GetValue().GetInteger();

            action.isEdited = true;

            auto execute = [this, newSeqs]() { m_canvas->ReplaceSequences(newSeqs); };
            auto undo = [this, oldSeqs]() { m_canvas->ReplaceSequences(oldSeqs); };

            GlobalHistory::GetInstance().AddCommand(std::make_shared<PaEditCommand>("Úprava vlastností PA snímku", undo, execute));
        }
    }
}

// Deletes the Edited .pa file and DB records, clears undo history, and reloads the original file.
void PaEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní animaci ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearPaModifications(m_relativePath);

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

// Opens the Single-Frame Edit dialog (assigns absolute values to the selected frame) with undo support.
void PaEditor::OpenSingleEditDialog() {
    if (!m_canvas) return;

    m_activeDialog = 1;

    int seq = m_pgSelectedSeq;
    int fr = m_pgSelectedFrame;

    if (seq == -1 || fr == -1) {
        wxMessageBox(L"Vyberte konkrétní snímek na časové ose pro jeho úpravu.", L"Info", wxICON_INFORMATION);
        return;
    }

    const PaAction* refAct = &m_canvas->GetScene().sequences[seq][fr];
    PaBulkEditWrapper dlg(m_canvas, seq, refAct, true);
    dlg.SetTitle(wxString::Format(L"Úprava snímku %d (Skupina %d)", fr, seq + 1));

    if (dlg.ShowModal() == wxID_OK) {
        auto oldSeqs = m_canvas->GetScene().sequences;
        auto newSeqs = oldSeqs;

        PaAction& pa_action = newSeqs[seq][fr];
        bool changed = false;

        if (dlg.IsGfxShift()) { pa_action.gfxFrameIndex = dlg.GetGfxShift(); if (pa_action.gfxFrameIndex < 0) pa_action.gfxFrameIndex = 0; changed = true; }
        if (dlg.IsDelaySet()) { pa_action.delay = dlg.GetDelaySet(); changed = true; }
        if (dlg.IsActionIdSet()) { pa_action.seqCounter = dlg.GetActionIdSet(); changed = true; }
        if (dlg.IsZOffsetSet()) { pa_action.moveY = dlg.GetZOffsetSet(); changed = true; }
        if (dlg.IsEventIdSet()) { pa_action.eventId = dlg.GetEventIdSet(); changed = true; }
        if (dlg.IsParameterSet()) { pa_action.param = dlg.GetParameterSet(); changed = true; }

        if (changed) {
            pa_action.isEdited = true;
            auto execute = [this, newSeqs]() { m_canvas->ReplaceSequences(newSeqs); };
            auto undo = [this, oldSeqs]() { m_canvas->ReplaceSequences(oldSeqs); };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<PaEditCommand>("Úprava PA snímku přes dialog", undo, execute));
        }
    }

    m_activeDialog = 0;
}

// Opens the Bulk Group Edit dialog (applies relative GFX index shift and checked fields across the filtered sequence).
void PaEditor::OpenBulkEditDialog() {
    if (!m_canvas) return;

    m_activeDialog = 2;

    int filterSeq = m_canvas->GetFilterSequence();

    if (filterSeq == -1) {
        wxMessageBox(L"Pro hromadné úpravy prosím nejprve vyberte konkrétní Skupinu z rozbalovacího menu v Property Gridu.", L"Info", wxICON_INFORMATION);
        return;
    }

    const PaAction* refAct = nullptr;
    if (m_pgSelectedSeq == filterSeq && m_pgSelectedFrame != -1) {
        refAct = &m_canvas->GetScene().sequences[filterSeq][m_pgSelectedFrame];
    }

    PaBulkEditWrapper dlg(m_canvas, filterSeq, refAct, false);
    dlg.SetTitle(wxString::Format(L"Hromadné úpravy (Skupina %d)", filterSeq + 1));

    if (dlg.ShowModal() == wxID_OK) {
        auto oldSeqs = m_canvas->GetScene().sequences;
        auto newSeqs = oldSeqs;
        bool changed = false;

        for (auto& pa_action : newSeqs[filterSeq]) {
            bool frameMod = false;

            if (dlg.IsGfxShift()) { pa_action.gfxFrameIndex += dlg.GetGfxShift(); if (pa_action.gfxFrameIndex < 0) pa_action.gfxFrameIndex = 0; frameMod = true; }
            if (dlg.IsDelaySet()) { pa_action.delay = dlg.GetDelaySet(); frameMod = true; }
            if (dlg.IsActionIdSet()) { pa_action.seqCounter = dlg.GetActionIdSet(); frameMod = true; }
            if (dlg.IsZOffsetSet()) { pa_action.moveY = dlg.GetZOffsetSet(); frameMod = true; }
            if (dlg.IsEventIdSet()) { pa_action.eventId = dlg.GetEventIdSet(); frameMod = true; }
            if (dlg.IsParameterSet()) { pa_action.param = dlg.GetParameterSet(); frameMod = true; }

            if (frameMod) {
                pa_action.isEdited = true;
                changed = true;
            }
        }

        if (changed) {
            auto execute = [this, newSeqs]() { m_canvas->ReplaceSequences(newSeqs); };
            auto undo = [this, oldSeqs]() { m_canvas->ReplaceSequences(oldSeqs); };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<PaEditCommand>("Hromadná úprava PA skupiny", undo, execute));
        }
    }

    m_activeDialog = 0;
}