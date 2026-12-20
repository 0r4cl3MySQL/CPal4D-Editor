#include "PoemsEditor.h"
#include "PoemsEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <set>
#include <algorithm>

// Undo/redo command wrapping full PoemsEditor state snapshots.
class PoemsEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    PoemsEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

PoemsEditor::PoemsEditor(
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
        m_panel = new P_MiniGamePoemsPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_PoemID) m_panel->SpnCtrl_PoemID->SetRange(0, 99999);
        if (m_panel->SpnCtrl_AnswerID) m_panel->SpnCtrl_AnswerID->SetRange(0, 99999);
        if (m_panel->SpnCtrl_ExtraTextID) m_panel->SpnCtrl_ExtraTextID->SetRange(0, 99999);
        if (m_panel->TxtCtrl_ExtraText) m_panel->TxtCtrl_ExtraText->SetEditable(false);
        m_panel->Hide();
        BindPanelEvents();
    }
}

PoemsEditor::~PoemsEditor() {}

PoemsEditor::PoemsSnapshot PoemsEditor::CaptureSnapshot() const {
    PoemsSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetPoemsConfig();
        snap.selectedPoem = m_canvas->GetPoemsSelectedPoem();
        snap.txfEntries = m_canvas->GetTxfScene().entries;
    }
    snap.selectedExtra = m_selectedExtraIndex;
    snap.pendingTxf = m_pendingTxfEntries;
    snap.addedTxf = m_addedTxfItems;
    return snap;
}

void PoemsEditor::ApplySnapshot(const PoemsSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetPoemsConfigMutable() = snap.cfg;
    m_canvas->SetPoemsSelectedPoem(snap.selectedPoem);
    m_canvas->GetTxfSceneMutable().entries = snap.txfEntries;
    m_selectedExtraIndex = snap.selectedExtra;
    m_pendingTxfEntries = snap.pendingTxf;
    m_addedTxfItems = snap.addedTxf;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void PoemsEditor::PushHistory(const std::string& desc, const PoemsSnapshot& before, const PoemsSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<PoemsEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void PoemsEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void PoemsEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

wxString PoemsEditor::LookupTxfText(int id) const {
    if (!m_canvas || id <= 0) return wxEmptyString;
    const auto& txf = m_canvas->GetTxfScene();
    for (const auto& entry : txf.entries) {
        if (entry.id == id) {
            if (txf.isV42) {
                return wxString::FromUTF8(entry.rawText.c_str());
            }
            else {
                wxCSConv conv1250(wxFONTENCODING_CP1250);
                wxString s(entry.rawText.c_str(), conv1250);
                if (s.IsEmpty()) s = wxString::From8BitData(entry.rawText.c_str());
                return s;
            }
        }
    }
    return wxString::Format(L"[ID: %d NENALEZENO]", id);
}

int PoemsEditor::FindFirstFreeTxfId() const {
    std::set<int> used;
    if (m_canvas) {
        for (const auto& e : m_canvas->GetTxfScene().entries) {
            used.insert(e.id);
        }
    }
    for (const auto& p : m_pendingTxfEntries) {
        used.insert(p.originalId);
    }
    int candidate = 1;
    while (used.count(candidate)) candidate++;
    return candidate;
}

void PoemsEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetPoemsConfig().isPoems) return;

    m_isActive = true;
    m_canvas->SetPoemsEditMode(true);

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
        m_statusBar->SetStatusText(L"Režim úprav minihry Básničky AKTIVOVÁN.");
    }
}

void PoemsEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->SetPoemsEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void PoemsEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_canvas->SetPoemsSelectedPoem(sel);
            RefreshSelectedPoemFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPoemsConfigMutable();
        if (cfg.poemIds.size() >= 20) {
            wxMessageBox(L"Maximální počet básniček je 20 (hra má pouze 20 tlačítek pro odpovědi)!", L"Limit dosažen", wxOK | wxICON_WARNING);
            return;
        }
        PoemsSnapshot before = CaptureSnapshot();
        int newPoemId = cfg.poemIds.empty() ? 2980 : cfg.poemIds.back();
        cfg.poemIds.push_back(newPoemId);
        // Ensure wordIds always holds at least 20 slots (answers + distractors)
        if (cfg.wordIds.size() < 20) cfg.wordIds.resize(20, 0);
        m_canvas->SetPoemsSelectedPoem(static_cast<int>(cfg.poemIds.size()) - 1);
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Přidání básničky", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPoemsConfigMutable();
        if (cfg.poemIds.size() >= 20) {
            wxMessageBox(L"Maximální počet básniček je 20 (hra má pouze 20 tlačítek pro odpovědi)!", L"Limit dosažen", wxOK | wxICON_WARNING);
            return;
        }
        int idx = m_canvas->GetPoemsSelectedPoem();
        if (idx < 0 || idx >= static_cast<int>(cfg.poemIds.size())) return;

        PoemsSnapshot before = CaptureSnapshot();
        int copyPoem = cfg.poemIds[idx];
        int copyWord = (idx < static_cast<int>(cfg.wordIds.size())) ? cfg.wordIds[idx] : 0;
        size_t newIdx = cfg.poemIds.size();
        cfg.poemIds.push_back(copyPoem);
        if (cfg.wordIds.size() < 20) cfg.wordIds.resize(20, 0);
        if (newIdx < cfg.wordIds.size() && cfg.wordIds[newIdx] == 0) cfg.wordIds[newIdx] = copyWord;
        m_canvas->SetPoemsSelectedPoem(static_cast<int>(newIdx));
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování básničky", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPoemsConfigMutable();
        if (cfg.poemIds.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední básničku!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        int idx = m_canvas->GetPoemsSelectedPoem();
        if (idx < 0 || idx >= static_cast<int>(cfg.poemIds.size())) return;

        PoemsSnapshot before = CaptureSnapshot();
        cfg.poemIds.erase(cfg.poemIds.begin() + idx);
        if (idx < static_cast<int>(cfg.wordIds.size())) {
            // Remove paired answer and pad back to 20 button slots
            cfg.wordIds.erase(cfg.wordIds.begin() + idx);
            if (cfg.wordIds.size() < 20) cfg.wordIds.resize(20, 0);
        }
        m_canvas->SetPoemsSelectedPoem(std::min(idx, static_cast<int>(cfg.poemIds.size()) - 1));
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Smazání básničky", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PoemsSnapshot before = CaptureSnapshot();
        auto& m = m_canvas->GetPoemsConfigMutable().medalsAfter;
        m.resize(3, 0);
        m[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
        m[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí Básničky", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->SpnCtrl_PoemID->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetPoemsConfigMutable();
        int idx = m_canvas->GetPoemsSelectedPoem();
        if (idx < 0 || idx >= static_cast<int>(cfg.poemIds.size())) return;

        int newId = m_panel->SpnCtrl_PoemID->GetValue();
        if (newId == cfg.poemIds[idx]) return;

        PoemsSnapshot before = CaptureSnapshot();
        cfg.poemIds[idx] = newId;
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Změna TXF ID básničky #" + std::to_string(idx + 1), before, after);
        RefreshPoemDropdown();
        RefreshSelectedPoemFields();
        RefreshWordsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_AnswerID->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetPoemsConfigMutable();
        int idx = m_canvas->GetPoemsSelectedPoem();
        if (idx < 0) return;

        int newId = m_panel->SpnCtrl_AnswerID->GetValue();
        if (idx < static_cast<int>(cfg.wordIds.size()) && cfg.wordIds[idx] == newId) return;

        PoemsSnapshot before = CaptureSnapshot();
        if (cfg.wordIds.size() <= static_cast<size_t>(idx)) {
            cfg.wordIds.resize(std::max<size_t>(20, idx + 1), 0);
        }
        cfg.wordIds[idx] = newId;
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Změna TXF ID odpovědi #" + std::to_string(idx + 1), before, after);
        RefreshSelectedPoemFields();
        RefreshWordsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // Distractor word slots (indices poemIds.size() .. 19)
    m_panel->ChC_ExtraTextSelection->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_ExtraTextSelection->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedExtraIndex = sel;
            RefreshExtraTextUI();
        }
        });

    m_panel->SpnCtrl_ExtraTextID->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetPoemsConfigMutable();
        int wordIdx = static_cast<int>(cfg.poemIds.size()) + m_selectedExtraIndex;
        if (wordIdx < 0 || wordIdx >= 20) return;

        int newId = m_panel->SpnCtrl_ExtraTextID->GetValue();
        if (wordIdx < static_cast<int>(cfg.wordIds.size()) && cfg.wordIds[wordIdx] == newId) return;

        PoemsSnapshot before = CaptureSnapshot();
        if (cfg.wordIds.size() < 20) cfg.wordIds.resize(20, 0);
        cfg.wordIds[wordIdx] = newId;
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Změna TXF ID rušivého slova #" + std::to_string(m_selectedExtraIndex + 1), before, after);
        RefreshExtraTextUI();
        RefreshWordsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // Inject a new TXF entry at the first free ID without shifting existing active IDs
    m_panel->Btn_AddText->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        wxString newText = m_panel->TxtCtrl_NewText->GetValue();
        newText.Trim(true).Trim(false);
        if (newText.IsEmpty()) {
            wxMessageBox(L"Zadejte nejprve text básničky nebo odpovědi.", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }

        int textType = m_panel->ChC_TextPoemType ? m_panel->ChC_TextPoemType->GetSelection() : 0;

        PoemsSnapshot before = CaptureSnapshot();
        int newId = FindFirstFreeTxfId();

        UiEntry ui;
        ui.originalId = newId;
        ui.partIndex = 0;
        ui.decodedText = newText;
        ui.translatedText = newText;
        ui.audioPath = "";
        ui.animTrigger = 0;
        ui.isNewInjection = true;
        m_pendingTxfEntries.push_back(ui);
        m_addedTxfItems.push_back({ newId, textType });

        auto& txf = m_canvas->GetTxfSceneMutable();
        TxfEntry liveEntry;
        liveEntry.id = newId;
        liveEntry.partIndex = 0;
        liveEntry.offset = 0;
        liveEntry.length = 0;
        liveEntry.animTrigger = 0;
        if (txf.isV42) {
            liveEntry.rawText = newText.ToUTF8().data();
        }
        else {
            wxCSConv conv1250(wxFONTENCODING_CP1250);
            wxCharBuffer cb = newText.mb_str(conv1250);
            liveEntry.rawText = cb.data() ? std::string(cb.data()) : newText.ToStdString();
        }
        txf.entries.push_back(liveEntry);

        std::string typeLabel = (textType == 0) ? "básničky" : (textType == 1 ? "odpovědi" : "rušivého textu");
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Přidání " + typeLabel + " do TXF (ID: " + std::to_string(newId) + ")", before, after);

        m_panel->TxtCtrl_NewText->Clear();
        RefreshAllUI();
        m_canvas->Refresh(false);

        if (m_statusBar) {
            m_statusBar->SetStatusText(wxString::Format(L"Přidán nový text do TXF s prvním volným ID: %d", newId));
        }
        });

    m_panel->Btn_RemoveText->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int sel = m_panel->LstB_WordsList->GetSelection();
        if (sel == wxNOT_FOUND) return;

        auto& cfg = m_canvas->GetPoemsConfigMutable();
        int poemCount = static_cast<int>(cfg.poemIds.size());
        int wordCount = static_cast<int>(cfg.wordIds.size());

        // 1. Newly injected TXF entries (appended at the end of the list)
        if (sel >= poemCount + wordCount) {
            int addedIdx = sel - (poemCount + wordCount);
            if (addedIdx < 0 || addedIdx >= static_cast<int>(m_addedTxfItems.size())) return;

            PoemsSnapshot before = CaptureSnapshot();
            int targetId = m_addedTxfItems[addedIdx].id;
            m_addedTxfItems.erase(m_addedTxfItems.begin() + addedIdx);
            m_pendingTxfEntries.erase(
                std::remove_if(m_pendingTxfEntries.begin(), m_pendingTxfEntries.end(),
                    [targetId](const UiEntry& e) { return e.originalId == targetId; }),
                m_pendingTxfEntries.end());
            auto& entries = m_canvas->GetTxfSceneMutable().entries;
            entries.erase(
                std::remove_if(entries.begin(), entries.end(),
                    [targetId](const TxfEntry& e) { return e.id == targetId; }),
                entries.end());
            PoemsSnapshot after = CaptureSnapshot();
            PushHistory("Odebrání nově přidaného TXF textu (ID: " + std::to_string(targetId) + ")", before, after);
        }
        // 2. Poem reference — zero out slot without shifting indices
        else if (sel < poemCount) {
            PoemsSnapshot before = CaptureSnapshot();
            cfg.poemIds[sel] = 0;
            PoemsSnapshot after = CaptureSnapshot();
            PushHistory("Vynulování ID básničky #" + std::to_string(sel + 1), before, after);
        }
        // 3. Answer / distractor word reference — zero out slot without shifting indices
        else {
            int wordIdx = sel - poemCount;
            if (wordIdx < 0 || wordIdx >= wordCount) return;

            PoemsSnapshot before = CaptureSnapshot();
            cfg.wordIds[wordIdx] = 0;
            PoemsSnapshot after = CaptureSnapshot();
            PushHistory("Vynulování ID slova #" + std::to_string(wordIdx + 1), before, after);
        }

        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        PoemsSnapshot before = CaptureSnapshot();
        m_canvas->GetPoemsConfigMutable().extraParams[key] = val;
        PoemsSnapshot after = CaptureSnapshot();
        PushHistory("Změna INI parametru Básničky: " + key, before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void PoemsEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPoemsConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s [%s]", fname, cfg.sectionName));

    int b = cfg.medalsAfter.size() > 0 ? cfg.medalsAfter[0] : 0;
    int s = cfg.medalsAfter.size() > 1 ? cfg.medalsAfter[1] : 0;
    int g = cfg.medalsAfter.size() > 2 ? cfg.medalsAfter[2] : 0;
    m_panel->SpnCtrl_BronzeMedal->SetValue(b);
    m_panel->SpnCtrl_SilverMedal->SetValue(s);
    m_panel->SpnCtrl_GoldMedal->SetValue(g);

    m_isUpdatingUI = false;
    RefreshPoemDropdown();
    RefreshSelectedPoemFields();
    RefreshExtraTextUI();
    RefreshWordsList();
    RefreshPropertiesGrid();
}

void PoemsEditor::RefreshPoemDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetPoemsConfig();
    for (size_t i = 0; i < cfg.poemIds.size(); ++i) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Básnička %zu (ID: %d)", i + 1, cfg.poemIds[i]));
    }
    int sel = m_canvas->GetPoemsSelectedPoem();
    if (!cfg.poemIds.empty()) {
        if (sel < 0 || sel >= static_cast<int>(cfg.poemIds.size())) sel = 0;
        m_panel->ChC_LevelSelect->SetSelection(sel);
    }
    m_isUpdatingUI = false;
}

void PoemsEditor::RefreshSelectedPoemFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPoemsConfig();
    int idx = m_canvas->GetPoemsSelectedPoem();

    if (idx >= 0 && idx < static_cast<int>(cfg.poemIds.size())) {
        int poemId = cfg.poemIds[idx];
        m_panel->SpnCtrl_PoemID->SetValue(poemId);
        m_panel->TxtCtrl_PoemText->SetValue(LookupTxfText(poemId));
    }
    else {
        m_panel->SpnCtrl_PoemID->SetValue(0);
        m_panel->TxtCtrl_PoemText->SetValue("");
    }

    if (idx >= 0 && idx < static_cast<int>(cfg.wordIds.size())) {
        int wordId = cfg.wordIds[idx];
        m_panel->SpnCtrl_AnswerID->SetValue(wordId);
        wxString ansTxt = LookupTxfText(wordId);
        ansTxt.Replace("\r", ""); ansTxt.Replace("\n", " ");
        m_panel->TxtCtrl_AnswerText->SetValue(ansTxt);
    }
    else {
        m_panel->SpnCtrl_AnswerID->SetValue(0);
        m_panel->TxtCtrl_AnswerText->SetValue("");
    }

    m_isUpdatingUI = false;
}

void PoemsEditor::RefreshExtraTextUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPoemsConfig();
    int poemCount = static_cast<int>(cfg.poemIds.size());
    int extraCount = std::max(0, 20 - poemCount);

    m_panel->ChC_ExtraTextSelection->Clear();
    if (extraCount == 0) {
        m_panel->ChC_ExtraTextSelection->Enable(false);
        m_panel->SpnCtrl_ExtraTextID->Enable(false);
        m_panel->SpnCtrl_ExtraTextID->SetValue(0);
        m_panel->TxtCtrl_ExtraText->SetValue(L"(Žádné rušivé sloty — 20/20 básniček)");
        m_selectedExtraIndex = 0;
    }
    else {
        m_panel->ChC_ExtraTextSelection->Enable(true);
        m_panel->SpnCtrl_ExtraTextID->Enable(true);
        for (int i = 0; i < extraCount; ++i) {
            int wordIdx = poemCount + i;
            int id = (wordIdx < static_cast<int>(cfg.wordIds.size())) ? cfg.wordIds[wordIdx] : 0;
            m_panel->ChC_ExtraTextSelection->Append(wxString::Format(L"Rušivý %d (Tlačítko %d, ID: %d)", i + 1, wordIdx + 1, id));
        }
        m_selectedExtraIndex = std::clamp(m_selectedExtraIndex, 0, extraCount - 1);
        m_panel->ChC_ExtraTextSelection->SetSelection(m_selectedExtraIndex);

        int activeWordIdx = poemCount + m_selectedExtraIndex;
        int activeId = (activeWordIdx < static_cast<int>(cfg.wordIds.size())) ? cfg.wordIds[activeWordIdx] : 0;
        m_panel->SpnCtrl_ExtraTextID->SetValue(activeId);
        wxString txt = (activeId > 0) ? LookupTxfText(activeId) : wxString(L"(Prázdný slot)");
        txt.Replace("\r", ""); txt.Replace("\n", " ");
        m_panel->TxtCtrl_ExtraText->SetValue(txt);
    }

    m_isUpdatingUI = false;
}

void PoemsEditor::RefreshWordsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    int prevSel = m_panel->LstB_WordsList->GetSelection();
    m_panel->LstB_WordsList->Clear();

    const auto& cfg = m_canvas->GetPoemsConfig();

    for (size_t i = 0; i < cfg.poemIds.size(); ++i) {
        int id = cfg.poemIds[i];
        wxString txt = (id > 0) ? LookupTxfText(id) : wxString(L"(Prázdné)");
        txt.Replace("\r", "");
        txt.Replace("\n", " / ");
        m_panel->LstB_WordsList->Append(wxString::Format(L"[Básnička %zu] ID %d: %s", i + 1, id, txt));
    }

    for (size_t i = 0; i < cfg.wordIds.size(); ++i) {
        int id = cfg.wordIds[i];
        wxString txt = (id > 0) ? LookupTxfText(id) : wxString(L"(Prázdné)");
        txt.Replace("\r", "");
        txt.Replace("\n", " ");
        wxString tag = (i < cfg.poemIds.size())
            ? wxString::Format(L"[Odpověď %zu]", i + 1)
            : wxString::Format(L"[Rušivý text %zu]", i - cfg.poemIds.size() + 1);
        m_panel->LstB_WordsList->Append(wxString::Format(L"%s ID %d: %s", tag, id, txt));
    }

    for (const auto& added : m_addedTxfItems) {
        wxString txt = LookupTxfText(added.id);
        txt.Replace("\r", "");
        txt.Replace("\n", " / ");
        wxString tag = (added.type == 0) ? L"[Nová básnička TXF]"
            : (added.type == 1 ? L"[Nová odpověď TXF]" : L"[Nový rušivý TXF]");
        m_panel->LstB_WordsList->Append(wxString::Format(L"%s ID %d: %s", tag, added.id, txt));
    }

    int totalItems = static_cast<int>(cfg.poemIds.size() + cfg.wordIds.size() + m_addedTxfItems.size());
    if (prevSel != wxNOT_FOUND && prevSel < totalItems) {
        m_panel->LstB_WordsList->SetSelection(prevSel);
    }
    m_isUpdatingUI = false;
}

void PoemsEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetPoemsConfig();
    wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Ostatní INI parametry", "poems_cat_extra"));
    for (const auto& [k, v] : cfg.extraParams) {
        pg->AppendIn(cat, new wxStringProperty(k, k, v));
    }
    m_isUpdatingUI = false;
}

// Validates that all 20 word buttons have valid TXF IDs, then saves master INI and any pending TXF injections.
bool PoemsEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;

    const auto& cfg = m_canvas->GetPoemsConfig();
    if (cfg.wordIds.size() < 20) {
        wxMessageBox(
            wxString::Format(L"Nedostatek slov v seznamu slov (%zu / 20)!\nDoplňte rušivé texty tak, aby všech 20 tlačítek mělo platné ID.", cfg.wordIds.size()),
            L"Chybějící slova", wxOK | wxICON_WARNING);
        return false;
    }
    for (size_t i = 0; i < 20; ++i) {
        if (cfg.wordIds[i] <= 0) {
            wxMessageBox(
                wxString::Format(L"Tlačítko #%zu nemá přiřazené platné TXF ID (ID = 0)!\nVyplňte odpověď nebo rušivý text.", i + 1),
                L"Chybějící ID", wxOK | wxICON_WARNING);
            return false;
        }
    }

    std::string relPath = "Exported-cdromek.res/cdromek.ini";
    if (!cfg.masterIniPath.empty()) {
        relPath = "Exported-cdromek.res/" + cfg.masterIniPath.filename().string();
    }

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    bool ok = PoemsEncoder::SaveMasterIni(cfg, origPath, editedPath);
    if (ok) {
        std::ifstream in(editedPath, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());
    }

    if (ok && !m_pendingTxfEntries.empty()) {
        std::string txfRel = "Exported-cdromek.res/texts.txf";
        std::filesystem::path origTxf = m_projectManager->GetOriginalFilePath(txfRel);
        std::filesystem::path editedTxf = m_projectManager->GetEditedFilePath(txfRel);

        std::filesystem::create_directories(editedTxf.parent_path());
        if (!std::filesystem::exists(editedTxf) && std::filesystem::exists(origTxf)) {
            std::error_code ec;
            std::filesystem::copy_file(origTxf, editedTxf, std::filesystem::copy_options::overwrite_existing, ec);
        }

        if (TxfEncoder::Save(editedTxf, m_pendingTxfEntries)) {
            for (const auto& entry : m_pendingTxfEntries) {
                m_projectManager->SaveTxfTranslation(
                    "texts.txf",
                    entry.originalId,
                    entry.partIndex,
                    std::string(entry.translatedText.ToUTF8().data()),
                    entry.animTrigger,
                    std::string(entry.audioPath.ToUTF8().data()),
                    entry.isNewInjection
                );
            }
            m_pendingTxfEntries.clear();
        }
        else {
            ok = false;
        }
    }

    if (ok) {
        m_isDirty = false;
        UpdateTitleDirtyState();
    }
    return ok;
}

bool PoemsEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Básničky byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Básničky byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void PoemsEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Básničky a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetPoemsConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) {
        std::error_code ec;
        std::filesystem::remove(editedPath, ec);
    }

    m_pendingTxfEntries.clear();
    m_addedTxfItems.clear();
    m_selectedExtraIndex = 0;
    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}