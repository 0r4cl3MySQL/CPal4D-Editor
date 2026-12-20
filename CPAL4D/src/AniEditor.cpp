#include "AniEditor.h"
#include "AniEncoder.h"
#include "GfxDecoder.h"
#include "GlobalHistory.h"
#include "DG_AniBulkEdit.h"
#include <wx/imaglist.h>
#include <wx/msgdlg.h>
#include <algorithm>
#include <map>

// Generic lambda-backed undo/redo command for PropertyGrid and dialog edits.
class AniEditCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    AniEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "ANI Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Configures the shared frame-edit dialog for either single-frame or bulk-sequence mode:
//   - Single Edit: all fields enabled, spin controls hold absolute values.
//   - Bulk Edit:   opt-in checkboxes, GFX/X/Y act as relative deltas, Delay/Z act as overrides.
class AniBulkEditWrapper : public DG_AniBulkEdit {
public:
    AniBulkEditWrapper(wxWindow* parent, const AniFrameDef* refFrame, bool isSingleEdit)
        : DG_AniBulkEdit(parent)
    {
        SpnCtrl_GfxId->SetRange(-1000, 9999);
        SpnCtrl_SequenceLenght->SetRange(1, 60000);
        SpnCtrl_XPosition->SetRange(-9999, 9999);
        SpnCtrl_YPosition->SetRange(-9999, 9999);
        SpnCtrl_ZOrder->SetRange(-1000, 9999);

        // Enable/disable each spin control based on its paired checkbox
        ChcB_GfxId->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_GfxId->Enable(ChcB_GfxId->GetValue()); });
        ChcB_SequenceLenght->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_SequenceLenght->Enable(ChcB_SequenceLenght->GetValue()); });
        ChcB_XPosition->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_XPosition->Enable(ChcB_XPosition->GetValue()); });
        ChcB_YPosition->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_YPosition->Enable(ChcB_YPosition->GetValue()); });
        ChcB_ZOrder->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SpnCtrl_ZOrder->Enable(ChcB_ZOrder->GetValue()); });

        if (isSingleEdit) {
            ChcB_GfxId->SetLabel(L"Obrázek (GFX Index):");
            ChcB_SequenceLenght->SetLabel(L"Trvání snímku (ms):");
            ChcB_XPosition->SetLabel(L"Pozice (X):");
            ChcB_YPosition->SetLabel(L"Pozice (Y):");
            ChcB_ZOrder->SetLabel(L"Z-Order snímku:");

            ChcB_GfxId->SetValue(true);
            ChcB_SequenceLenght->SetValue(true);
            ChcB_XPosition->SetValue(true);
            ChcB_YPosition->SetValue(true);
            ChcB_ZOrder->SetValue(true);

            SpnCtrl_GfxId->Enable(true);
            SpnCtrl_SequenceLenght->Enable(true);
            SpnCtrl_XPosition->Enable(true);
            SpnCtrl_YPosition->Enable(true);
            SpnCtrl_ZOrder->Enable(true);
        }
        else {
            ChcB_GfxId->SetLabel(L"Posunout GFX ID o:");
            ChcB_SequenceLenght->SetLabel(L"Trvání snímku (ms):");
            ChcB_XPosition->SetLabel(L"Posunout X o:");
            ChcB_YPosition->SetLabel(L"Posunout Y o:");
            ChcB_ZOrder->SetLabel(L"Z-Order snímku:");

            SpnCtrl_GfxId->Enable(false);
            SpnCtrl_SequenceLenght->Enable(false);
            SpnCtrl_XPosition->Enable(false);
            SpnCtrl_YPosition->Enable(false);
            SpnCtrl_ZOrder->Enable(false);
        }

        // Seed controls from the reference frame (deltas start at 0 in bulk mode)
        if (refFrame) {
            SpnCtrl_GfxId->SetValue(isSingleEdit ? refFrame->frameIndex : 0);
            SpnCtrl_SequenceLenght->SetValue(refFrame->durationMs);
            SpnCtrl_XPosition->SetValue(isSingleEdit ? refFrame->x : 0);
            SpnCtrl_YPosition->SetValue(isSingleEdit ? refFrame->y : 0);
            SpnCtrl_ZOrder->SetValue(refFrame->zOrder);
        }

        Layout();
        Btn_Edit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
        Btn_Close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    }

    bool IsGfxChecked() const { return ChcB_GfxId->GetValue(); }
    int GetGfxVal() const { return SpnCtrl_GfxId->GetValue(); }
    bool IsDelayChecked() const { return ChcB_SequenceLenght->GetValue(); }
    int GetDelayVal() const { return SpnCtrl_SequenceLenght->GetValue(); }
    bool IsXChecked() const { return ChcB_XPosition->GetValue(); }
    int GetXVal() const { return SpnCtrl_XPosition->GetValue(); }
    bool IsYChecked() const { return ChcB_YPosition->GetValue(); }
    int GetYVal() const { return SpnCtrl_YPosition->GetValue(); }
    bool IsZOrderChecked() const { return ChcB_ZOrder->GetValue(); }
    int GetZOrderVal() const { return SpnCtrl_ZOrder->GetValue(); }
};

// Wires AniCanvas step/modification callbacks to keep the PropertyGrid and dirty title in sync.
AniEditor::AniEditor(
    AniCanvas* canvas,
    wxListCtrl* browser,
    wxStatusBar* statusBar,
    wxToolBar* toolbar,
    ProjectManager* pm,
    wxStaticText* titleLabel
)
    : m_canvas(canvas)
    , m_contentBrowser(browser)
    , m_statusBar(statusBar)
    , m_toolbar(toolbar)
    , m_projectManager(pm)
    , m_titleLabel(titleLabel)
{
    if (m_canvas) {
        m_canvas->cb_StepChanged = [this](int stepIdx) {
            SyncLivePropertyGrid(stepIdx);
            };
        m_canvas->cb_FramesModified = [this]() {
            UpdateTitleDirtyState();
            };
    }
}

// Appends or strips the " *" suffix on the editor title label based on unsaved changes.
void AniEditor::UpdateTitleDirtyState() {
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

// Resolves a game-internal path by checking Edited overrides first, then exported archive roots.
std::filesystem::path AniEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
    if (internalPath.empty()) return std::filesystem::path();
    std::string normalized = internalPath;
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

// Decodes the .ani file, loads its referenced .gfx sprite sheet, populates browser thumbnails, and initializes the canvas.
void AniEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;

    // Prefer the user's edited copy if one already exists
    std::filesystem::path fullPath = editRoot / relativePath;
    if (m_projectManager) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
        if (std::filesystem::exists(editedPath)) {
            fullPath = editedPath;
        }
    }
    m_fileName = fullPath.filename().string();

    m_canvas->ClearAnimation();
    if (m_statusBar) m_statusBar->SetStatusText(L"Dekódování animace (.ani)...");

    m_scene = AniDecoder::Decode(fullPath);
    m_frames.clear();
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();

    if (!m_scene.gfxPath.empty()) {
        std::filesystem::path realGfxPath = ResolveInternalPath(editRoot, m_scene.gfxPath);
        // Fallback: look for the referenced .gfx in the same directory as the .ani file
        if (!std::filesystem::exists(realGfxPath)) {
            std::filesystem::path origAniPath = editRoot / relativePath;
            std::filesystem::path localGfx = origAniPath.parent_path() / std::filesystem::path(m_scene.gfxPath).filename();
            if (std::filesystem::exists(localGfx)) {
                realGfxPath = localGfx;
            }
        }

        if (std::filesystem::exists(realGfxPath)) {
            auto rawGfxFrames = GfxDecoder::DecodeInRAM(realGfxPath);
            if (!rawGfxFrames.empty()) {
                m_frames = rawGfxFrames;
                wxImageList* browserImages = new wxImageList(128, 128, true);

                // Build aspect-preserved, centered 128x128 transparent thumbnails for the content browser
                for (size_t fIdx = 0; fIdx < rawGfxFrames.size(); ++fIdx) {
                    const wxImage& img = rawGfxFrames[fIdx];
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
                    paddedImg.Paste(scaledImg, (128 - newW) / 2, (128 - newH) / 2);

                    int imgListIdx = browserImages->Add(wxBitmap(paddedImg));

                    int ox = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
                    int oy = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;

                    wxListItem item;
                    item.SetId(static_cast<long>(fIdx));
                    item.SetImage(imgListIdx);
                    item.SetText(wxString::Format("Snímek [%zu] (%+d,%+d)", fIdx, ox, oy));
                    if (m_contentBrowser) m_contentBrowser->InsertItem(item);
                }

                if (m_contentBrowser) m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);
                m_canvas->LoadAnimation(m_scene, rawGfxFrames);
            }
        }
    }
    UpdateTitleDirtyState();
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Animace načtena: %d kroků (%d ms/snímek).", static_cast<int>(m_canvas->GetSequence().frames.size()), m_scene.defaultDurationMs));
}

// Clears the active animation, decoded GFX frames, PropertyGrid pointer, and browser items.
void AniEditor::Clear() {
    if (m_canvas) m_canvas->ClearAnimation();
    m_frames.clear();
    m_scene = AniSequence();
    m_pg = nullptr;
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();
}

// Jumps the timeline to the first sequence step that references the clicked GFX thumbnail.
void AniEditor::OnListItemSelected(long index) {
    if (!m_canvas) return;
    const auto& seq = m_canvas->GetSequence();
    for (size_t i = 0; i < seq.frames.size(); ++i) {
        if (seq.frames[i].frameIndex == static_cast<int>(index)) {
            m_canvas->Pause();
            m_canvas->SetCurrentStep(static_cast<int>(i), true);
            return;
        }
    }
}

// Populates the PropertyGrid with read-only file metadata, global playback override, and live step fields.
void AniEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!pg || !m_canvas) return;
    m_pg = pg;
    m_isUpdatingPG = true;

    pg->Clear();

    const auto& seq = m_canvas->GetSequence();
    const auto& cached = m_canvas->GetCachedFrames();
    int step = m_canvas->GetCurrentStep();
    bool hasStep = (step >= 0 && step < static_cast<int>(seq.frames.size()));

    // Read-only .ani header and linked asset metadata
    wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Vlastnosti Animace (.ani)", "Cat_ANI"));
    pg->AppendIn(cat, new wxStringProperty(L"Zdrojový soubor", "ani_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxStringProperty(L"Hlavička", "ani_hdr", seq.header))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxIntProperty(L"Počet CHNK bloků", "ani_chunks", seq.totalChunks))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxStringProperty(L"Závislost GFX", "ani_gfx", seq.gfxPath))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxStringProperty(L"Archiv GFX", "ani_gfx_arc", seq.gfxArchive))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxStringProperty(L"Zvukový efekt", "ani_snd", seq.soundPath))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxIntProperty(L"Počet snímků (CHNK 2)", "ani_cnt", static_cast<int>(seq.frames.size())))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxStringProperty(L"Původní délka (CHNK 7)", "ani_orig_dur", std::to_string(seq.defaultDurationMs) + " ms"))->ChangeFlag(wxPG_PROP_READONLY, true);

    // Non-destructive preview speed override
    wxPGProperty* catDur = pg->Append(new wxPropertyCategory(L"Přehrávání (Globální Override)", "Cat_ANI_Dur"));
    pg->AppendIn(catDur, new wxIntProperty(L"Aktivní délka přehrávání (ms)", "trvani_ms", m_canvas->GetActiveStepDuration()));

    // Editable fields for the currently active timeline step
    wxPGProperty* catStep = pg->Append(new wxPropertyCategory(L"Vlastnosti aktivního snímku (Live / Edit)", "Cat_ANI_Step"));
    if (hasStep) {
        const auto& f = seq.frames[step];
        int offX = 0, offY = 0;
        if (f.frameIndex >= 0 && f.frameIndex < static_cast<int>(cached.size())) {
            offX = cached[f.frameIndex].offsetX;
            offY = cached[f.frameIndex].offsetY;
        }
        int drawX = f.x + offX;
        int drawY = f.y + offY;

        pg->AppendIn(catStep, new wxStringProperty(L"Krok sekvence", "ani_cur_step", wxString::Format("%d / %zu", step + 1, seq.frames.size())))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catStep, new wxIntProperty(L"Obrázek (GFX Snímek)", "ani_fr_idx", f.frameIndex));
        pg->AppendIn(catStep, new wxIntProperty(L"Trvání snímku CHNK 7 (ms)", "ani_fr_dur", f.durationMs));
        pg->AppendIn(catStep, new wxIntProperty(L"Pivot X (+0x04)", "ani_fr_x", f.x));
        pg->AppendIn(catStep, new wxIntProperty(L"Pivot Y (+0x08)", "ani_fr_y", f.y));
        pg->AppendIn(catStep, new wxIntProperty(L"Z-Order (+0x0C)", "ani_fr_z", f.zOrder));
        pg->AppendIn(catStep, new wxStringProperty(L"GFX Offset [X, Y]", "ani_gfx_off", wxString::Format("[%d, %d]", offX, offY)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catStep, new wxStringProperty(L"Vykresleno [X, Y]", "ani_draw_pos", wxString::Format("[%d, %d]", drawX, drawY)))->ChangeFlag(wxPG_PROP_READONLY, true);
    }

    m_isUpdatingPG = false;
}

// Updates live step values in-place during playback or scrubbing without rebuilding the grid.
void AniEditor::SyncLivePropertyGrid(int stepIdx) {
    if (!m_pg || !m_canvas || m_isUpdatingPG) return;
    const auto& seq = m_canvas->GetSequence();
    const auto& cached = m_canvas->GetCachedFrames();
    if (stepIdx < 0 || stepIdx >= static_cast<int>(seq.frames.size())) return;

    m_isUpdatingPG = true;
    const auto& f = seq.frames[stepIdx];
    int offX = 0, offY = 0;
    if (f.frameIndex >= 0 && f.frameIndex < static_cast<int>(cached.size())) {
        offX = cached[f.frameIndex].offsetX;
        offY = cached[f.frameIndex].offsetY;
    }
    int drawX = f.x + offX;
    int drawY = f.y + offY;

    if (wxPGProperty* p = m_pg->GetProperty("ani_cnt")) p->SetValueFromInt(static_cast<int>(seq.frames.size()));
    if (wxPGProperty* p = m_pg->GetProperty("trvani_ms")) p->SetValueFromInt(m_canvas->GetActiveStepDuration());
    if (wxPGProperty* p = m_pg->GetProperty("ani_cur_step")) p->SetValueFromString(wxString::Format("%d / %zu", stepIdx + 1, seq.frames.size()));
    if (wxPGProperty* p = m_pg->GetProperty("ani_fr_idx")) p->SetValueFromInt(f.frameIndex);
    if (wxPGProperty* p = m_pg->GetProperty("ani_fr_dur")) p->SetValueFromInt(f.durationMs);
    if (wxPGProperty* p = m_pg->GetProperty("ani_fr_x")) p->SetValueFromInt(f.x);
    if (wxPGProperty* p = m_pg->GetProperty("ani_fr_y")) p->SetValueFromInt(f.y);
    if (wxPGProperty* p = m_pg->GetProperty("ani_fr_z")) p->SetValueFromInt(f.zOrder);
    if (wxPGProperty* p = m_pg->GetProperty("ani_gfx_off")) p->SetValueFromString(wxString::Format("[%d, %d]", offX, offY));
    if (wxPGProperty* p = m_pg->GetProperty("ani_draw_pos")) p->SetValueFromString(wxString::Format("[%d, %d]", drawX, drawY));

    m_pg->Refresh();
    m_isUpdatingPG = false;
}

// Applies user edits from the PropertyGrid to either the global playback override or the active keyframe.
void AniEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas || m_isUpdatingPG) return;
    wxString name = event.GetProperty()->GetName();

    if (name == "trvani_ms") {
        m_canvas->SetCustomDuration(event.GetProperty()->GetValue().GetInteger());
        return;
    }

    if (name.StartsWith("ani_fr_")) {
        int step = m_canvas->GetCurrentStep();
        auto oldFrames = m_canvas->GetSequence().frames;
        if (step < 0 || step >= static_cast<int>(oldFrames.size())) return;

        auto newFrames = oldFrames;
        AniFrameDef& f = newFrames[step];

        if (name == "ani_fr_idx") f.frameIndex = std::max(0L, event.GetProperty()->GetValue().GetInteger());
        else if (name == "ani_fr_dur") f.durationMs = std::max(1L, event.GetProperty()->GetValue().GetInteger());
        else if (name == "ani_fr_x") f.x = event.GetProperty()->GetValue().GetInteger();
        else if (name == "ani_fr_y") f.y = event.GetProperty()->GetValue().GetInteger();
        else if (name == "ani_fr_z") f.zOrder = event.GetProperty()->GetValue().GetInteger();

        f.isEdited = true;

        auto execute = [this, newFrames]() { m_canvas->ReplaceFrames(newFrames); };
        auto undo = [this, oldFrames]() { m_canvas->ReplaceFrames(oldFrames); };
        execute();
        GlobalHistory::GetInstance().AddCommand(std::make_shared< AniEditCommand >("Úprava vlastností ANI snímku", undo, execute));
    }
}

// Opens the modal dialog to edit absolute properties of the currently selected keyframe.
void AniEditor::OpenSingleEditDialog() {
    if (!m_canvas || m_canvas->IsPlaying()) return;
    int step = m_canvas->GetSelectedStep();
    if (step < 0) step = m_canvas->GetCurrentStep();

    const auto& frames = m_canvas->GetSequence().frames;
    if (step < 0 || step >= static_cast<int>(frames.size())) {
        wxMessageBox(L"Vyberte konkrétní snímek na časové ose pro jeho úpravu.", L"Info", wxICON_INFORMATION);
        return;
    }

    m_activeDialog = 1;
    AniBulkEditWrapper dlg(m_canvas, &frames[step], true);
    dlg.SetTitle(wxString::Format(L"Úprava snímku %d (.ani)", step + 1));

    if (dlg.ShowModal() == wxID_OK) {
        auto oldFrames = frames;
        auto newFrames = frames;
        AniFrameDef& f = newFrames[step];
        bool changed = false;

        if (dlg.IsGfxChecked()) { f.frameIndex = std::max(0, dlg.GetGfxVal()); changed = true; }
        if (dlg.IsDelayChecked()) { f.durationMs = std::max(1, dlg.GetDelayVal()); changed = true; }
        if (dlg.IsXChecked()) { f.x = dlg.GetXVal(); changed = true; }
        if (dlg.IsYChecked()) { f.y = dlg.GetYVal(); changed = true; }
        if (dlg.IsZOrderChecked()) { f.zOrder = dlg.GetZOrderVal(); changed = true; }

        if (changed) {
            f.isEdited = true;
            auto execute = [this, newFrames]() { m_canvas->ReplaceFrames(newFrames); };
            auto undo = [this, oldFrames]() { m_canvas->ReplaceFrames(oldFrames); };
            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared< AniEditCommand >("Úprava ANI snímku přes dialog", undo, execute));
        }
    }
    m_activeDialog = 0;
}

// Opens the modal dialog to apply relative offsets (GFX/X/Y) or overrides (Delay/Z) across all frames.
void AniEditor::OpenBulkEditDialog() {
    if (!m_canvas || m_canvas->IsPlaying()) return;
    const auto& frames = m_canvas->GetSequence().frames;
    if (frames.empty()) return;

    int step = std::clamp(m_canvas->GetCurrentStep(), 0, static_cast<int>(frames.size()) - 1);

    m_activeDialog = 2;
    AniBulkEditWrapper dlg(m_canvas, &frames[step], false);
    dlg.SetTitle(L"Hromadné úpravy všech snímků (.ani)");

    if (dlg.ShowModal() == wxID_OK) {
        auto oldFrames = frames;
        auto newFrames = frames;
        bool changed = false;

        for (auto& f : newFrames) {
            bool mod = false;
            if (dlg.IsGfxChecked()) { f.frameIndex = std::max(0, f.frameIndex + dlg.GetGfxVal()); mod = true; }
            if (dlg.IsDelayChecked()) { f.durationMs = std::max(1, dlg.GetDelayVal()); mod = true; }
            if (dlg.IsXChecked()) { f.x += dlg.GetXVal(); mod = true; }
            if (dlg.IsYChecked()) { f.y += dlg.GetYVal(); mod = true; }
            if (dlg.IsZOrderChecked()) { f.zOrder = dlg.GetZOrderVal(); mod = true; }
            if (mod) {
                f.isEdited = true;
                changed = true;
            }
        }

        if (changed) {
            auto execute = [this, newFrames]() { m_canvas->ReplaceFrames(newFrames); };
            auto undo = [this, oldFrames]() { m_canvas->ReplaceFrames(oldFrames); };
            execute();
            GlobalHistory::GetInstance().AddCommand(std::make_shared< AniEditCommand >("Hromadná úprava ANI sekvence", undo, execute));
        }
    }
    m_activeDialog = 0;
}

// Encodes the current sequence into the project's Edited folder and records the modification in the DB.
bool AniEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager || m_relativePath.empty()) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    if (AniEncoder::Encode(m_canvas->GetSequence(), savePath)) {
        m_projectManager->SaveAniModification(m_relativePath, "1");
        m_canvas->MarkSaved();
        UpdateTitleDirtyState();
        if (m_pg) SyncLivePropertyGrid(m_canvas->GetCurrentStep());
        if (m_statusBar) m_statusBar->SetStatusText(silent ? L"Auto-Save: ANI uložen." : L"ANI soubor úspěšně uložen do DB a složky Edited.");
        if (!silent) {
            wxMessageBox(wxString::Format(L"Animace byla úspěšně uložena do DB a fyzického souboru:\n%s", savePath.filename().wstring()), L"Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }

    if (!silent) wxMessageBox(L"Chyba při zápisu .ani souboru na disk!", L"Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

bool AniEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

// Performs an unattended save without confirmation dialogs (used by auto-save and pack-and-play).
bool AniEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

// Deletes the Edited .ani file and DB flag, clears undo history, and reloads the original game asset.
void AniEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní .ani animaci ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearAniModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::error_code ec;
            std::filesystem::remove(editedPath, ec);
        }

        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) BuildPropertyGrid(m_pg);

        wxMessageBox(L"Soubor .ani byl úspěšně obnoven do původního stavu.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Routes shared main-toolbar actions to the corresponding ANI canvas or dialog operation.
void AniEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    switch (action) {
    case EditorAction::Play:
        m_canvas->TogglePlay();
        break;
    case EditorAction::Pause:
        m_canvas->Pause();
        break;
    case EditorAction::AddString:
        m_canvas->AddFrame();
        break;
    case EditorAction::DeleteSelected:
        m_canvas->RemoveSelectedFrame();
        break;
    case EditorAction::ToggleEditMode:
        OpenSingleEditDialog();
        break;
    case EditorAction::SaveMemory:
        Save();
        break;
    default:
        break;
    }
}