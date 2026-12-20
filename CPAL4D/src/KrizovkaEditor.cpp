#include "KrizovkaEditor.h"
#include "KrizovkaEncoder.h"
#include "TxfEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>

#ifdef __WXMSW__
#include <windows.h>
#endif

// Locale-aware Unicode uppercase conversion (handles Czech diacritics reliably on Windows).
static wxString ToUpperUnicode(const wxString& s) {
#ifdef __WXMSW__
    std::wstring ws = s.ToStdWstring();
    if (!ws.empty()) {
        ::CharUpperBuffW(ws.data(), static_cast<DWORD>(ws.size()));
    }
    return wxString(ws);
#else
    return s.Upper();
#endif
}

// Undo/redo command wrapping full KrizovkaEditor state snapshots.
class KrizovkaEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    KrizovkaEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

KrizovkaEditor::KrizovkaEditor(
    RomCanvas* canvas,
    ProjectManager* pm,
    wxListCtrl* contentBrowser,
    wxStatusBar* statusBar,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas),
    m_projectManager(pm),
    m_contentBrowser(contentBrowser),
    m_statusBar(statusBar),
    m_editorTitle(editorTitle),
    m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGameKrizovkaPanel(m_toolsContainer);
        m_panel->Hide();
        BindPanelEvents();
    }
}

KrizovkaEditor::~KrizovkaEditor() {}

KrizovkaLevel* KrizovkaEditor::GetActiveLevel() {
    if (!m_canvas) return nullptr;
    auto& cfg = m_canvas->GetKrizovkaConfigMutable();
    std::string key = m_canvas->GetKrizovkaSelectedLevel();
    auto it = cfg.levels.find(key);
    return (it != cfg.levels.end()) ? &it->second : nullptr;
}

const KrizovkaLevel* KrizovkaEditor::GetActiveLevel() const {
    if (!m_canvas) return nullptr;
    const auto& cfg = m_canvas->GetKrizovkaConfig();
    std::string key = m_canvas->GetKrizovkaSelectedLevel();
    auto it = cfg.levels.find(key);
    return (it != cfg.levels.end()) ? &it->second : nullptr;
}

wxString KrizovkaEditor::ResolveTxfText(int textId, bool* outExists) const {
    if (outExists) *outExists = false;
    auto pendIt = m_pendingTxfEdits.find(textId);
    if (pendIt != m_pendingTxfEdits.end()) {
        if (outExists) *outExists = true;
        return pendIt->second;
    }
    if (!m_canvas) return wxEmptyString;
    const auto& txf = m_canvas->GetTxfScene();
    for (const auto& entry : txf.entries) {
        if (entry.id == textId) {
            if (outExists) *outExists = true;
            wxString res = txf.isV42
                ? wxString::FromUTF8(entry.rawText.c_str())
                : wxString(entry.rawText.c_str(), wxCSConv(wxFONTENCODING_CP1250));
            if (res.IsEmpty() && !entry.rawText.empty()) res = wxString::From8BitData(entry.rawText.c_str());
            res.Replace("\n", " ");
            res.Replace("\r", "");
            return res;
        }
    }
    return wxEmptyString;
}

// Updates or appends an uppercased TXF entry in memory and queues it for dual INI+TXF save.
void KrizovkaEditor::ApplyTxfTextInMemory(int textId, const wxString& newText) {
    if (!m_canvas) return;
    wxString upperText = ToUpperUnicode(newText);
    m_pendingTxfEdits[textId] = upperText;

    auto& txf = m_canvas->GetTxfSceneMutable();
    std::string encoded = txf.isV42
        ? std::string(upperText.ToUTF8().data())
        : std::string(upperText.mb_str(wxCSConv(wxFONTENCODING_CP1250)));

    for (auto& entry : txf.entries) {
        if (entry.id == textId) {
            entry.rawText = encoded;
            return;
        }
    }

    TxfEntry ne;
    ne.id = textId;
    ne.partIndex = 0;
    ne.rawText = encoded;
    ne.animTrigger = 0;
    txf.entries.push_back(ne);
}

int KrizovkaEditor::FindNextFreeTxfId() const {
    int maxKrizId = -1;
    if (m_canvas) {
        for (const auto& [name, lvl] : m_canvas->GetKrizovkaConfig().levels) {
            for (int tid : lvl.texts) {
                if (tid > maxKrizId) maxKrizId = tid;
            }
        }
    }

    int candidate = (maxKrizId >= 0) ? (maxKrizId + 1) : 6620;

    auto isUsed = [&](int id) -> bool {
        if (m_pendingTxfEdits.count(id)) return true;
        if (m_canvas) {
            for (const auto& e : m_canvas->GetTxfScene().entries) {
                if (e.id == id) return true;
            }
            for (const auto& [name, lvl] : m_canvas->GetKrizovkaConfig().levels) {
                for (int tid : lvl.texts) {
                    if (tid == id) return true;
                }
            }
        }
        return false;
        };

    while (isUsed(candidate)) ++candidate;
    return candidate;
}

KrizovkaEditor::KrizovkaSnapshot KrizovkaEditor::CaptureSnapshot() const {
    KrizovkaSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetKrizovkaConfig();
        snap.selectedLevel = m_canvas->GetKrizovkaSelectedLevel();
    }
    snap.selectedWord = m_selectedWord;
    snap.pendingTxfEdits = m_pendingTxfEdits;
    return snap;
}

void KrizovkaEditor::ApplySnapshot(const KrizovkaSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetKrizovkaConfigMutable() = snap.cfg;
    m_canvas->SetKrizovkaSelectedLevel(snap.selectedLevel);
    m_selectedWord = snap.selectedWord;
    m_pendingTxfEdits = snap.pendingTxfEdits;
    for (const auto& kv : m_pendingTxfEdits) {
        ApplyTxfTextInMemory(kv.first, kv.second);
    }
    m_canvas->SetKrizovkaSelectedWord(m_selectedWord);
    MarkDirty();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void KrizovkaEditor::PushHistory(const std::string& desc, const KrizovkaSnapshot& before, const KrizovkaSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<KrizovkaEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void KrizovkaEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void KrizovkaEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void KrizovkaEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetKrizovkaConfig().isKrizovka) return;

    m_isActive = true;
    m_selectedWord = -1;

    m_canvas->SetKrizovkaEditMode(true);
    m_canvas->SetKrizovkaToolMode(0);
    m_canvas->SetKrizovkaSelectedWord(-1);
    m_canvas->cb_OnKrizovkaCanvasAction = [this](float wx, float wy, bool isRight) {
        OnCanvasAction(wx, wy, isRight);
        };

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
    PopulateContentBrowser();

    if (m_statusBar) {
        const auto& cfg = m_canvas->GetKrizovkaConfig();
        if (!cfg.isEnabledInMainMenu) {
            m_statusBar->SetStatusText(L"Křížovka Editor (POZOR: Křížovka je zakomentovaná v [mainmenu] — zaškrtněte 'Povolit Křížovku').");
        }
        else {
            m_statusBar->SetStatusText(L"Křížovka Editor AKTIVOVÁN (V: Výběr | A: Přidat slovo | Del: Odebrat slovo).");
        }
    }
}

void KrizovkaEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnKrizovkaCanvasAction = nullptr;
        m_canvas->SetKrizovkaSelectedWord(-1);
        m_canvas->SetKrizovkaEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void KrizovkaEditor::SetToolMode(int mode) {
    if (m_canvas) m_canvas->SetKrizovkaToolMode(mode);
}

void KrizovkaEditor::OnExternalLevelChanged() {
    m_selectedWord = -1;
    if (m_canvas) m_canvas->SetKrizovkaSelectedWord(-1);
    RefreshAllUI();
    PopulateContentBrowser();
}

void KrizovkaEditor::AddWord() {
    KrizovkaLevel* lvl = GetActiveLevel();
    if (!lvl || !m_canvas) return;

    // If a row is selected, write the current input text directly into its TXF entry
    if (m_selectedWord >= 0 && m_selectedWord < static_cast<int>(lvl->texts.size())) {
        int textId = lvl->texts[m_selectedWord];
        wxString newTxt = m_panel ? m_panel->TxtCtrl_LineText->GetValue().Trim(true).Trim(false) : wxString();
        if (newTxt.IsEmpty()) newTxt = "SLOVO";

        KrizovkaSnapshot before = CaptureSnapshot();
        ApplyTxfTextInMemory(textId, newTxt);
        KrizovkaSnapshot after = CaptureSnapshot();

        PushHistory(wxString::Format("Zápis slova do řádku #%d (TXF #%d)", m_selectedWord + 1, textId).ToStdString(), before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        return;
    }

    // Otherwise append a new crossword row with a newly allocated TXF ID
    KrizovkaSnapshot before = CaptureSnapshot();
    int newTxfId = FindNextFreeTxfId();
    ApplyTxfTextInMemory(newTxfId, "SLOVO");

    lvl->texts.push_back(newTxfId);
    lvl->places.push_back(0);
    lvl->icons.push_back(0);

    m_selectedWord = static_cast<int>(lvl->texts.size()) - 1;
    m_canvas->SetKrizovkaSelectedWord(m_selectedWord);
    KrizovkaSnapshot after = CaptureSnapshot();

    PushHistory("Přidání nového řádku do Křížovky", before, after);
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void KrizovkaEditor::RemoveSelectedWord() {
    KrizovkaLevel* lvl = GetActiveLevel();
    if (!lvl || !m_canvas || m_selectedWord < 0 || m_selectedWord >= static_cast<int>(lvl->texts.size())) return;

    int textId = lvl->texts[m_selectedWord];
    wxString curTxt = ResolveTxfText(textId).Trim(true).Trim(false);

    KrizovkaSnapshot before = CaptureSnapshot();

    // First press clears the row's text; pressing again on an empty row removes the row itself
    if (!curTxt.IsEmpty()) {
        ApplyTxfTextInMemory(textId, "");
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory(wxString::Format("Vymazání textu řádku #%d (TXF #%d)", m_selectedWord + 1, textId).ToStdString(), before, after);
    }
    else {
        if (m_selectedWord < static_cast<int>(lvl->texts.size())) lvl->texts.erase(lvl->texts.begin() + m_selectedWord);
        if (m_selectedWord < static_cast<int>(lvl->places.size())) lvl->places.erase(lvl->places.begin() + m_selectedWord);
        if (m_selectedWord < static_cast<int>(lvl->icons.size())) lvl->icons.erase(lvl->icons.begin() + m_selectedWord);

        if (m_selectedWord >= static_cast<int>(lvl->texts.size())) m_selectedWord = static_cast<int>(lvl->texts.size()) - 1;
        m_canvas->SetKrizovkaSelectedWord(m_selectedWord);
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Odebrání prázdného řádku z Křížovky", before, after);
    }

    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void KrizovkaEditor::MoveSelectedWord(int delta) {
    KrizovkaLevel* lvl = GetActiveLevel();
    if (!lvl || !m_canvas || m_selectedWord < 0) return;

    int target = m_selectedWord + delta;
    if (target < 0 || target >= static_cast<int>(lvl->texts.size())) return;

    KrizovkaSnapshot before = CaptureSnapshot();
    std::swap(lvl->texts[m_selectedWord], lvl->texts[target]);
    if (m_selectedWord < static_cast<int>(lvl->places.size()) && target < static_cast<int>(lvl->places.size()))
        std::swap(lvl->places[m_selectedWord], lvl->places[target]);
    if (m_selectedWord < static_cast<int>(lvl->icons.size()) && target < static_cast<int>(lvl->icons.size()))
        std::swap(lvl->icons[m_selectedWord], lvl->icons[target]);

    m_selectedWord = target;
    m_canvas->SetKrizovkaSelectedWord(m_selectedWord);
    KrizovkaSnapshot after = CaptureSnapshot();

    PushHistory("Posun slova v Křížovce", before, after);
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void KrizovkaEditor::RemoveCurrentLevel() {
    if (!m_canvas) return;
    auto& cfg = m_canvas->GetKrizovkaConfigMutable();
    if (cfg.levelNames.size() <= 1) {
        wxMessageBox(L"Nelze smazat poslední křížovku!", L"Upozornění", wxOK | wxICON_WARNING);
        return;
    }
    std::string curKey = m_canvas->GetKrizovkaSelectedLevel();
    if (!cfg.levels.count(curKey)) return;

    KrizovkaSnapshot before = CaptureSnapshot();
    cfg.levels.erase(curKey);
    cfg.levelNames.erase(std::remove(cfg.levelNames.begin(), cfg.levelNames.end(), curKey), cfg.levelNames.end());
    m_canvas->SetKrizovkaSelectedLevel(cfg.levelNames[0]);
    m_selectedWord = -1;
    m_canvas->SetKrizovkaSelectedWord(-1);
    KrizovkaSnapshot after = CaptureSnapshot();

    PushHistory("Smazání křížovky: " + curKey, before, after);
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void KrizovkaEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick) {
    if (!m_canvas) return;
    int hit = isRightClick ? -1 : m_canvas->HitTestKrizovkaWord(worldX, worldY);
    m_selectedWord = hit;
    m_canvas->SetKrizovkaSelectedWord(hit);
    RefreshWordsList();
    RefreshSelectedWordFields();
}

void KrizovkaEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();

    const auto& imgs = m_canvas->GetKrizovkaIconImages();
    if (imgs.empty()) return;

    wxImageList* il = new wxImageList(64, 64, true);
    int idx = 0;
    for (size_t i = 0; i < imgs.size(); ++i) {
        const wxImage& src = imgs[i];
        wxImage pad(64, 64, true);
        pad.InitAlpha();
        std::memset(pad.GetAlpha(), 0, 64 * 64);

        if (src.IsOk()) {
            float scale = std::min(64.0f / static_cast<float>(src.GetWidth()), 64.0f / static_cast<float>(src.GetHeight()));
            if (scale > 1.0f) scale = 1.0f;
            int nw = std::max(1, static_cast<int>(src.GetWidth() * scale));
            int nh = std::max(1, static_cast<int>(src.GetHeight() * scale));
            wxImage scaled = (scale < 1.0f) ? src.Scale(nw, nh, wxIMAGE_QUALITY_HIGH) : src;
            pad.Paste(scaled, (64 - nw) / 2, (64 - nh) / 2);
        }
        il->Add(wxBitmap(pad));

        wxListItem li;
        li.SetId(idx);
        li.SetImage(idx);
        li.SetData(static_cast<long>(i));
        li.SetText(wxString::Format("Ikona #%zu", i));
        m_contentBrowser->InsertItem(li);
        idx++;
    }
    m_contentBrowser->AssignImageList(il, wxIMAGE_LIST_NORMAL);
}

void KrizovkaEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (!m_contentBrowser || !m_canvas || itemIndex < 0) return;
    int iconId = static_cast<int>(m_contentBrowser->GetItemData(itemIndex));

    KrizovkaLevel* lvl = GetActiveLevel();
    if (lvl && m_selectedWord >= 0 && m_selectedWord < static_cast<int>(lvl->icons.size())) {
        if (lvl->icons[m_selectedWord] != iconId) {
            KrizovkaSnapshot before = CaptureSnapshot();
            lvl->icons[m_selectedWord] = iconId;
            KrizovkaSnapshot after = CaptureSnapshot();
            PushHistory(wxString::Format("Změna ikony slova #%d na %d", m_selectedWord, iconId).ToStdString(), before, after);
            RefreshWordsList();
            RefreshSelectedWordFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh(false);
        }
    }
    m_canvas->SetFocus();
}

void KrizovkaEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChcB_EnableKrizovka->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaSnapshot before = CaptureSnapshot();
        m_canvas->GetKrizovkaConfigMutable().isEnabledInMainMenu = m_panel->ChcB_EnableKrizovka->GetValue();
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Přepnutí povolení Křížovky v [mainmenu]", before, after);
        });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxString sel = m_panel->ChC_LevelSelect->GetStringSelection();
        if (!sel.IsEmpty()) {
            m_canvas->SetKrizovkaSelectedLevel(sel.ToStdString());
            m_selectedWord = -1;
            m_canvas->SetKrizovkaSelectedWord(-1);
            RefreshAllUI();
            PopulateContentBrowser();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetKrizovkaConfigMutable();
        KrizovkaSnapshot before = CaptureSnapshot();

        int num = static_cast<int>(cfg.levelNames.size()) + 1;
        std::string newId = "kriz" + std::to_string(num);
        while (cfg.levels.count(newId)) newId = "kriz" + std::to_string(++num);

        KrizovkaLevel lvl;
        lvl.name = newId;
        if (const KrizovkaLevel* cur = GetActiveLevel()) lvl.iconGfx = cur->iconGfx;
        else lvl.iconGfx = "krizovka\\icons42.gfx";

        cfg.levels[newId] = lvl;
        cfg.levelNames.push_back(newId);
        m_canvas->SetKrizovkaSelectedLevel(newId);
        m_selectedWord = -1;
        m_canvas->SetKrizovkaSelectedWord(-1);

        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Přidání křížovky: " + newId, before, after);
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        const KrizovkaLevel* cur = GetActiveLevel();
        if (!cur) return;
        auto& cfg = m_canvas->GetKrizovkaConfigMutable();
        KrizovkaSnapshot before = CaptureSnapshot();

        int num = static_cast<int>(cfg.levelNames.size()) + 1;
        std::string newId = "kriz" + std::to_string(num);
        while (cfg.levels.count(newId)) newId = "kriz" + std::to_string(++num);

        KrizovkaLevel copy = *cur;
        copy.name = newId;
        cfg.levels[newId] = copy;
        cfg.levelNames.push_back(newId);
        m_canvas->SetKrizovkaSelectedLevel(newId);
        m_selectedWord = -1;
        m_canvas->SetKrizovkaSelectedWord(-1);

        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování křížovky: " + newId, before, after);
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RemoveCurrentLevel(); });
    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RemoveCurrentLevel(); });

    auto bindMedal = [this](wxSpinCtrl* spn, size_t idx) {
        spn->Bind(wxEVT_SPINCTRL, [this, spn, idx](wxSpinEvent&) {
            if (m_isUpdatingUI || !m_canvas) return;
            auto& cfg = m_canvas->GetKrizovkaConfigMutable();
            if (cfg.medalsAfter.size() < 3) cfg.medalsAfter.resize(3, 0);
            int val = spn->GetValue();
            if (cfg.medalsAfter[idx] == val) return;

            KrizovkaSnapshot before = CaptureSnapshot();
            cfg.medalsAfter[idx] = val;
            KrizovkaSnapshot after = CaptureSnapshot();
            PushHistory("Změna medailí Křížovky", before, after);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
        };
    bindMedal(m_panel->SpnCtrl_BronzeMedal, 0);
    bindMedal(m_panel->SpnCtrl_SilverMedal, 1);
    bindMedal(m_panel->SpnCtrl_GoldMedal, 2);

    m_panel->LstB_Tajenka->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_Tajenka->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedWord = sel;
            m_canvas->SetKrizovkaSelectedWord(sel);
            RefreshSelectedWordFields();
        }
        });

    m_panel->Btn_AddWord->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AddWord(); });
    m_panel->Btn_RemoveWord->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RemoveSelectedWord(); });
    m_panel->Btn_MoveUp->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { MoveSelectedWord(-1); });
    m_panel->Btn_MoveDown->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { MoveSelectedWord(1); });

    auto commitWordText = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaLevel* lvl = GetActiveLevel();
        if (!lvl || m_selectedWord < 0 || m_selectedWord >= static_cast<int>(lvl->texts.size())) return;

        int textId = lvl->texts[m_selectedWord];
        wxString newTxt = ToUpperUnicode(m_panel->TxtCtrl_LineText->GetValue());
        m_isUpdatingUI = true;
        m_panel->TxtCtrl_LineText->ChangeValue(newTxt);
        m_isUpdatingUI = false;
        if (ToUpperUnicode(ResolveTxfText(textId)) == newTxt) return;

        KrizovkaSnapshot before = CaptureSnapshot();
        ApplyTxfTextInMemory(textId, newTxt);
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory(wxString::Format("Úprava textu TXF #%d", textId).ToStdString(), before, after);
        RefreshWordsList();
        RefreshTajenkaPreview();
        m_canvas->Refresh(false);
        };
    m_panel->TxtCtrl_LineText->Bind(wxEVT_TEXT_ENTER, [commitWordText](wxCommandEvent&) { commitWordText(); });
    m_panel->TxtCtrl_LineText->Bind(wxEVT_KILL_FOCUS, [commitWordText](wxFocusEvent& e) { commitWordText(); e.Skip(); });

    m_panel->SpnCtrl_TxfId->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaLevel* lvl = GetActiveLevel();
        if (!lvl || m_selectedWord < 0 || m_selectedWord >= static_cast<int>(lvl->texts.size())) return;

        int val = m_panel->SpnCtrl_TxfId->GetValue();
        if (lvl->texts[m_selectedWord] == val) return;

        KrizovkaSnapshot before = CaptureSnapshot();
        lvl->texts[m_selectedWord] = val;
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Změna TXF ID slova", before, after);
        RefreshWordsList();
        RefreshSelectedWordFields();
        RefreshTajenkaPreview();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_HitPlace->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaLevel* lvl = GetActiveLevel();
        if (!lvl || m_selectedWord < 0 || m_selectedWord >= static_cast<int>(lvl->places.size())) return;

        int val = m_panel->SpnCtrl_HitPlace->GetValue();
        if (lvl->places[m_selectedWord] == val) return;

        KrizovkaSnapshot before = CaptureSnapshot();
        lvl->places[m_selectedWord] = val;
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Změna pozice protnutí slova", before, after);
        RefreshWordsList();
        RefreshTajenkaPreview();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_IconId->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaLevel* lvl = GetActiveLevel();
        if (!lvl || m_selectedWord < 0 || m_selectedWord >= static_cast<int>(lvl->icons.size())) return;

        int val = m_panel->SpnCtrl_IconId->GetValue();
        if (lvl->icons[m_selectedWord] == val) return;

        KrizovkaSnapshot before = CaptureSnapshot();
        lvl->icons[m_selectedWord] = val;
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Změna ID ikony slova", before, after);
        RefreshWordsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    auto commitGfx = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaLevel* lvl = GetActiveLevel();
        if (!lvl) return;
        std::string newPath = m_panel->TxtCtrl_GfxIcon->GetValue().ToStdString();
        if (lvl->iconGfx == newPath) return;

        KrizovkaSnapshot before = CaptureSnapshot();
        lvl->iconGfx = newPath;
        m_canvas->SetKrizovkaSelectedLevel(lvl->name);
        KrizovkaSnapshot after = CaptureSnapshot();
        PushHistory("Změna icongfx Křížovky", before, after);
        RefreshPropertiesGrid();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_GfxIcon->Bind(wxEVT_TEXT_ENTER, [commitGfx](wxCommandEvent&) { commitGfx(); });
    m_panel->TxtCtrl_GfxIcon->Bind(wxEVT_KILL_FOCUS, [commitGfx](wxFocusEvent& e) { commitGfx(); e.Skip(); });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        KrizovkaLevel* lvl = GetActiveLevel();
        wxPGProperty* prop = e.GetProperty();
        if (!lvl || !prop) return;

        if (prop->GetName() == "icongfx") {
            KrizovkaSnapshot before = CaptureSnapshot();
            lvl->iconGfx = prop->GetValueAsString().ToStdString();
            m_canvas->SetKrizovkaSelectedLevel(lvl->name);
            KrizovkaSnapshot after = CaptureSnapshot();
            PushHistory("Změna icongfx Křížovky", before, after);
            RefreshAllUI();
            PopulateContentBrowser();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });
}

void KrizovkaEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetKrizovkaConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", fname));
    m_panel->ChcB_EnableKrizovka->SetValue(cfg.isEnabledInMainMenu);

    m_panel->SpnCtrl_BronzeMedal->SetValue(cfg.medalsAfter.size() > 0 ? cfg.medalsAfter[0] : 0);
    m_panel->SpnCtrl_SilverMedal->SetValue(cfg.medalsAfter.size() > 1 ? cfg.medalsAfter[1] : 0);
    m_panel->SpnCtrl_GoldMedal->SetValue(cfg.medalsAfter.size() > 2 ? cfg.medalsAfter[2] : 0);

    if (const KrizovkaLevel* lvl = GetActiveLevel()) {
        m_panel->TxtCtrl_GfxIcon->SetValue(lvl->iconGfx);
    }

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshWordsList();
    RefreshSelectedWordFields();
    RefreshTajenkaPreview();
    RefreshPropertiesGrid();
}

void KrizovkaEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetKrizovkaConfig();
    std::string active = m_canvas->GetKrizovkaSelectedLevel();
    int selIdx = 0;
    for (size_t i = 0; i < cfg.levelNames.size(); ++i) {
        m_panel->ChC_LevelSelect->Append(cfg.levelNames[i]);
        if (cfg.levelNames[i] == active) selIdx = static_cast<int>(i);
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void KrizovkaEditor::RefreshWordsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int topItem = m_panel->LstB_Tajenka->GetTopItem();
    m_panel->LstB_Tajenka->Freeze();
    m_panel->LstB_Tajenka->Clear();

    if (const KrizovkaLevel* lvl = GetActiveLevel()) {
        wxArrayString items;
        items.Alloc(lvl->texts.size());
        for (size_t i = 0; i < lvl->texts.size(); ++i) {
            int tid = lvl->texts[i];
            int pl = (i < lvl->places.size()) ? lvl->places[i] : 0;
            int ic = (i < lvl->icons.size()) ? lvl->icons[i] : -1;
            bool exists = false;
            wxString word = ToUpperUnicode(ResolveTxfText(tid, &exists));
            if (!exists) word = L"[CHYBÍ V TXF!]";
            items.Add(wxString::Format(L"#%zu | %s (TXF:%d | P:%d | Ik:%d)", i + 1, word, tid, pl, ic));
        }
        if (!items.IsEmpty()) m_panel->LstB_Tajenka->Append(items);

        if (m_selectedWord >= 0 && m_selectedWord < static_cast<int>(lvl->texts.size())) {
            m_panel->LstB_Tajenka->SetSelection(m_selectedWord);
            if (topItem >= 0 && topItem < static_cast<int>(lvl->texts.size())) {
                m_panel->LstB_Tajenka->SetFirstItem(topItem);
            }
        }
        else {
            m_panel->LstB_Tajenka->SetSelection(wxNOT_FOUND);
            if (!items.IsEmpty()) m_panel->LstB_Tajenka->SetFirstItem(0);
        }
    }

    m_panel->LstB_Tajenka->Thaw();
    m_panel->LstB_Tajenka->Refresh();
    m_panel->LstB_Tajenka->Update();
    m_isUpdatingUI = false;
}

void KrizovkaEditor::RefreshSelectedWordFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const KrizovkaLevel* lvl = GetActiveLevel();
    bool hasSel = (lvl && m_selectedWord >= 0 && m_selectedWord < static_cast<int>(lvl->texts.size()));

    m_panel->TxtCtrl_LineText->SetEditable(hasSel);
    m_panel->SpnCtrl_TxfId->Enable(hasSel);
    m_panel->SpnCtrl_HitPlace->Enable(hasSel);
    m_panel->SpnCtrl_IconId->Enable(hasSel);
    m_panel->Btn_RemoveWord->Enable(hasSel);
    m_panel->Btn_MoveUp->Enable(hasSel && m_selectedWord > 0);
    m_panel->Btn_MoveDown->Enable(hasSel && lvl && m_selectedWord + 1 < static_cast<int>(lvl->texts.size()));

    if (hasSel) {
        int tid = lvl->texts[m_selectedWord];
        m_panel->SpnCtrl_TxfId->SetValue(tid);
        m_panel->TxtCtrl_LineText->SetValue(ToUpperUnicode(ResolveTxfText(tid)));
        m_panel->SpnCtrl_HitPlace->SetValue(m_selectedWord < static_cast<int>(lvl->places.size()) ? lvl->places[m_selectedWord] : 0);
        m_panel->SpnCtrl_IconId->SetValue(m_selectedWord < static_cast<int>(lvl->icons.size()) ? lvl->icons[m_selectedWord] : 0);
    }
    else {
        m_panel->TxtCtrl_LineText->Clear();
    }

    m_isUpdatingUI = false;
}

void KrizovkaEditor::RefreshTajenkaPreview() {
    if (!m_panel || !m_canvas) return;
    wxString tajenka;
    if (const KrizovkaLevel* lvl = GetActiveLevel()) {
        for (size_t i = 0; i < lvl->texts.size(); ++i) {
            wxString w = ToUpperUnicode(ResolveTxfText(lvl->texts[i]));
            int pl = (i < lvl->places.size()) ? lvl->places[i] : 0;
            if (pl >= 0 && pl < static_cast<int>(w.Length())) tajenka += w.Mid(pl, 1);
            else tajenka += "?";
        }
    }
    m_panel->TxtCtrl_Tajenka->SetValue(tajenka);
}

void KrizovkaEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    if (const KrizovkaLevel* lvl = GetActiveLevel()) {
        wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Soubory úrovně", "krz_cat_lvl"));
        pg->AppendIn(cat, new wxStringProperty("icongfx", "icongfx", lvl->iconGfx));
    }
    m_isUpdatingUI = false;
}

// Saves both the master INI sections and any pending TXF string edits into Edited/ and DB.
bool KrizovkaEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    const auto& cfg = m_canvas->GetKrizovkaConfig();

    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (!KrizovkaEncoder::SaveMasterIni(cfg, origPath, editedPath)) return false;

    std::ifstream in(editedPath, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    m_projectManager->SaveIniModification(relPath, ss.str());

    if (!m_pendingTxfEdits.empty()) {
        std::string txfRel = "Exported-cdromek.res/texts.txf";
        std::filesystem::path txfOrig = m_projectManager->GetOriginalFilePath(txfRel);
        std::filesystem::path txfEdited = m_projectManager->GetEditedFilePath(txfRel);

        if (!std::filesystem::exists(txfEdited) && std::filesystem::exists(txfOrig)) {
            std::filesystem::create_directories(txfEdited.parent_path());
            std::filesystem::copy_file(txfOrig, txfEdited, std::filesystem::copy_options::overwrite_existing);
        }

        if (std::filesystem::exists(txfEdited)) {
            std::vector<UiEntry> txfExport;
            for (const auto& kv : m_pendingTxfEdits) {
                UiEntry ue;
                ue.originalId = kv.first;
                ue.partIndex = 0;
                ue.translatedText = kv.second;
                ue.decodedText = kv.second;
                ue.isEdited = true;
                ue.isNewInjection = true;
                txfExport.push_back(ue);

                m_projectManager->SaveTxfTranslation(
                    "texts.txf", kv.first, 0,
                    std::string(kv.second.ToUTF8().data()), 0, "", true
                );
            }
            TxfEncoder::Save(txfEdited, txfExport);
        }
        m_pendingTxfEdits.clear();
    }

    m_isDirty = false;
    UpdateTitleDirtyState();
    return true;
}

bool KrizovkaEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Křížovka byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Křížovka byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void KrizovkaEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Křížovka a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetKrizovkaConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    m_pendingTxfEdits.clear();
    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_selectedWord = -1;
    m_canvas->SetKrizovkaSelectedWord(-1);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}