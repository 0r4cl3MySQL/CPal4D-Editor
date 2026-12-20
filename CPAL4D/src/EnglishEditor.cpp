#include "EnglishEditor.h"
#include "EnglishEncoder.h"
#include "TxfEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full EnglishEditor state snapshots.
class EnglishEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    EnglishEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

EnglishEditor::EnglishEditor(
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
        m_panel = new P_MiniGameEnglishPanel(m_toolsContainer);
        m_panel->SpnCtrl_CbxLink->SetRange(-1, 999);
        m_panel->SpnCtrl_AnsLink->SetRange(-1, 999);
        m_panel->SpnCtrl_DsLink->SetRange(-1, 999);
        m_panel->SpnCtrl_IconLink->SetRange(-1, 999);

        m_panel->SpnCtrl_EnId->SetRange(-1, 99999);
        m_panel->SpnCtrl_CzId->SetRange(-1, 99999);

        m_panel->Hide();
        BindPanelEvents();
    }
}

EnglishEditor::~EnglishEditor() {}

wxString EnglishEditor::ResolveTxfText(int textId, bool* outExists) const {
    if (outExists) *outExists = false;
    if (textId < 0) return wxEmptyString;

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

// Updates or appends a TXF entry in memory and queues it for dual INI+TXF save.
void EnglishEditor::ApplyTxfTextInMemory(int textId, const wxString& newText) {
    if (!m_canvas || textId < 0) return;
    m_pendingTxfEdits[textId] = newText;

    auto& txf = m_canvas->GetTxfSceneMutable();
    std::string encoded = txf.isV42
        ? std::string(newText.ToUTF8().data())
        : std::string(newText.mb_str(wxCSConv(wxFONTENCODING_CP1250)));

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

int EnglishEditor::FindNextFreeTxfId() const {
    int maxEngId = -1;
    if (m_canvas) {
        const auto& cfg = m_canvas->GetEnglishConfig();
        for (const auto& it : cfg.lessonItems) {
            if (it.eTextId > maxEngId) maxEngId = it.eTextId;
            if (it.cTextId > maxEngId) maxEngId = it.cTextId;
        }
        for (const auto& it : cfg.examItems) {
            if (it.textId > maxEngId) maxEngId = it.textId;
        }
    }

    int candidate = (maxEngId >= 0) ? (maxEngId + 1) : 5000;
    auto isUsed = [&](int id) -> bool {
        if (m_pendingTxfEdits.count(id)) return true;
        if (m_canvas) {
            for (const auto& e : m_canvas->GetTxfScene().entries) {
                if (e.id == id) return true;
            }
        }
        return false;
        };

    while (isUsed(candidate)) ++candidate;
    return candidate;
}

EnglishEditor::EnglishSnapshot EnglishEditor::CaptureSnapshot() const {
    EnglishSnapshot snap;
    if (m_canvas) snap.cfg = m_canvas->GetEnglishConfig();
    snap.activeMode = m_activeMode;
    snap.selectedItem = m_selectedItem;
    snap.pendingTxfEdits = m_pendingTxfEdits;
    return snap;
}

void EnglishEditor::ApplySnapshot(const EnglishSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetEnglishConfigMutable() = snap.cfg;
    m_activeMode = snap.activeMode;
    m_selectedItem = snap.selectedItem;
    m_pendingTxfEdits = snap.pendingTxfEdits;
    for (const auto& kv : m_pendingTxfEdits) {
        ApplyTxfTextInMemory(kv.first, kv.second);
    }
    MarkDirty();
    RefreshAllUI();
    SyncCanvasHighlight();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void EnglishEditor::PushHistory(const std::string& desc, const EnglishSnapshot& before, const EnglishSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<EnglishEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void EnglishEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void EnglishEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void EnglishEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetEnglishConfig().isEnglish) return;

    m_isActive = true;
    m_activeMode = 0;
    m_selectedItem = -1;

    m_canvas->SetEnglishEditMode(true);
    m_canvas->SetEnglishToolMode(0);
    m_canvas->cb_OnEnglishCanvasAction = [this](float wx, float wy, bool isRight) {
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

    if (m_statusBar) {
        m_statusBar->SetStatusText(L"English Editor AKTIVOVÁN (V: Výběr | A: Přidat položku | Del: Odebrat | Klik na CBX vybere slovíčko).");
    }
}

void EnglishEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnEnglishCanvasAction = nullptr;
        m_canvas->SetEnglishSelectedInspectorItem("none");
        m_canvas->SetEnglishEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void EnglishEditor::SetToolMode(int mode) {
    if (m_canvas) m_canvas->SetEnglishToolMode(mode);
}

void EnglishEditor::AddItem() {
    if (!m_canvas) return;
    auto& cfg = m_canvas->GetEnglishConfigMutable();

    EnglishSnapshot before = CaptureSnapshot();
    if (m_activeMode == 0) {
        int enId = FindNextFreeTxfId();
        ApplyTxfTextInMemory(enId, "WORD");
        int czId = FindNextFreeTxfId();
        ApplyTxfTextInMemory(czId, "SLOVO");

        EnglishLessonItem item;
        item.cbxId = static_cast<int>(cfg.lessonItems.size()) + 2;
        item.eTextId = enId;
        item.cTextId = czId;
        item.ansId = static_cast<int>(cfg.lessonItems.size()) + 1;
        cfg.lessonItems.push_back(item);
        m_selectedItem = static_cast<int>(cfg.lessonItems.size()) - 1;
    }
    else {
        int txtId = FindNextFreeTxfId();
        ApplyTxfTextInMemory(txtId, "QUESTION");

        EnglishExamItem item;
        item.cbxId = static_cast<int>(cfg.examItems.size()) + 2;
        item.textId = txtId;
        item.ansId = static_cast<int>(cfg.examItems.size()) + 1;
        item.dsId = (cfg.examType == 2) ? (static_cast<int>(cfg.examItems.size()) + 2) : -1;
        item.iconFrame = (cfg.examType == 2) ? static_cast<int>(cfg.examItems.size()) : -1;
        item.okTextId = cfg.goodTextId;
        item.badTextId = cfg.badTextId;
        cfg.examItems.push_back(item);
        m_selectedItem = static_cast<int>(cfg.examItems.size()) - 1;
    }

    EnglishSnapshot after = CaptureSnapshot();
    PushHistory("Přidání položky do Angličtiny", before, after);
    RefreshAllUI();
    SyncCanvasHighlight();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void EnglishEditor::RemoveSelectedItem() {
    if (!m_canvas || m_selectedItem < 0) return;
    auto& cfg = m_canvas->GetEnglishConfigMutable();

    EnglishSnapshot before = CaptureSnapshot();
    if (m_activeMode == 0) {
        if (m_selectedItem >= static_cast<int>(cfg.lessonItems.size())) return;
        cfg.lessonItems.erase(cfg.lessonItems.begin() + m_selectedItem);
        if (m_selectedItem >= static_cast<int>(cfg.lessonItems.size())) m_selectedItem = static_cast<int>(cfg.lessonItems.size()) - 1;
    }
    else {
        if (m_selectedItem >= static_cast<int>(cfg.examItems.size())) return;
        cfg.examItems.erase(cfg.examItems.begin() + m_selectedItem);
        if (m_selectedItem >= static_cast<int>(cfg.examItems.size())) m_selectedItem = static_cast<int>(cfg.examItems.size()) - 1;
    }

    EnglishSnapshot after = CaptureSnapshot();
    PushHistory("Odebrání položky z Angličtiny", before, after);
    RefreshAllUI();
    SyncCanvasHighlight();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void EnglishEditor::SyncCanvasHighlight() {
    if (!m_canvas) return;
    const auto& cfg = m_canvas->GetEnglishConfig();
    int cbxId = -1;
    if (m_activeMode == 0 && m_selectedItem >= 0 && m_selectedItem < static_cast<int>(cfg.lessonItems.size())) {
        cbxId = cfg.lessonItems[m_selectedItem].cbxId;
    }
    else if (m_activeMode == 1 && m_selectedItem >= 0 && m_selectedItem < static_cast<int>(cfg.examItems.size())) {
        cbxId = cfg.examItems[m_selectedItem].cbxId;
    }

    if (cbxId >= 0) m_canvas->SetEnglishSelectedInspectorItem("cbx_" + std::to_string(cbxId));
    else m_canvas->SetEnglishSelectedInspectorItem("none");
}

void EnglishEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick) {
    if (!m_canvas) return;
    if (isRightClick) {
        m_selectedItem = -1;
        RefreshItemsList();
        RefreshSelectedItemFields();
        SyncCanvasHighlight();
        return;
    }

    int hitCbx = m_canvas->HitTestCbxPolygon(worldX, worldY);
    if (hitCbx < 0) return;

    const auto& cfg = m_canvas->GetEnglishConfig();
    if (m_activeMode == 0) {
        for (size_t i = 0; i < cfg.lessonItems.size(); ++i) {
            if (cfg.lessonItems[i].cbxId == hitCbx) {
                m_selectedItem = static_cast<int>(i);
                RefreshItemsList();
                RefreshSelectedItemFields();
                SyncCanvasHighlight();
                return;
            }
        }
    }
    else {
        for (size_t i = 0; i < cfg.examItems.size(); ++i) {
            if (cfg.examItems[i].cbxId == hitCbx) {
                m_selectedItem = static_cast<int>(i);
                RefreshItemsList();
                RefreshSelectedItemFields();
                SyncCanvasHighlight();
                return;
            }
        }
    }
}

void EnglishEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_GameType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeMode = m_panel->ChC_GameType->GetSelection();
        m_selectedItem = -1;
        RefreshItemsList();
        RefreshSelectedItemFields();
        SyncCanvasHighlight();
        });

    auto bindMedal = [this](wxSpinCtrl* spn, size_t idx) {
        spn->Bind(wxEVT_SPINCTRL, [this, spn, idx](wxSpinEvent&) {
            if (m_isUpdatingUI || !m_canvas) return;
            auto& cfg = m_canvas->GetEnglishConfigMutable();
            if (cfg.medalsAfter.size() < 3) cfg.medalsAfter.resize(3, 0);
            int val = spn->GetValue();
            if (cfg.medalsAfter[idx] == val) return;

            EnglishSnapshot before = CaptureSnapshot();
            cfg.medalsAfter[idx] = val;
            EnglishSnapshot after = CaptureSnapshot();
            PushHistory("Změna medailí Angličtiny", before, after);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
        };
    bindMedal(m_panel->SpnCtrl_BronzeMedal, 0);
    bindMedal(m_panel->SpnCtrl_SilverMedal, 1);
    bindMedal(m_panel->SpnCtrl_GoldMedal, 2);

    m_panel->LstB_Items->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        int sel = m_panel->LstB_Items->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedItem = sel;
            RefreshSelectedItemFields();
            SyncCanvasHighlight();
        }
        });

    m_panel->Btn_Add->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { AddItem(); });
    m_panel->Btn_Remove->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RemoveSelectedItem(); });

    auto commitEnText = [this]() {
        if (m_isUpdatingUI || !m_canvas || m_selectedItem < 0) return;
        const auto& cfg = m_canvas->GetEnglishConfig();
        int tid = -1;
        if (m_activeMode == 0 && m_selectedItem < static_cast<int>(cfg.lessonItems.size())) tid = cfg.lessonItems[m_selectedItem].eTextId;
        else if (m_activeMode == 1 && m_selectedItem < static_cast<int>(cfg.examItems.size())) tid = cfg.examItems[m_selectedItem].textId;
        if (tid < 0) return;

        wxString newTxt = m_panel->TxtCtrl_TXTEN->GetValue();
        if (ResolveTxfText(tid) == newTxt) return;

        EnglishSnapshot before = CaptureSnapshot();
        ApplyTxfTextInMemory(tid, newTxt);
        EnglishSnapshot after = CaptureSnapshot();
        PushHistory(wxString::Format("Úprava ENG textu TXF #%d", tid).ToStdString(), before, after);
        RefreshItemsList();
        m_canvas->Refresh(false);
        };
    m_panel->TxtCtrl_TXTEN->Bind(wxEVT_TEXT_ENTER, [commitEnText](wxCommandEvent&) { commitEnText(); });
    m_panel->TxtCtrl_TXTEN->Bind(wxEVT_KILL_FOCUS, [commitEnText](wxFocusEvent& e) { commitEnText(); e.Skip(); });

    auto commitCzText = [this]() {
        if (m_isUpdatingUI || !m_canvas || m_selectedItem < 0 || m_activeMode != 0) return;
        const auto& cfg = m_canvas->GetEnglishConfig();
        if (m_selectedItem >= static_cast<int>(cfg.lessonItems.size())) return;
        int tid = cfg.lessonItems[m_selectedItem].cTextId;
        if (tid < 0) return;

        wxString newTxt = m_panel->TxtCtrl_TXTCZ->GetValue();
        if (ResolveTxfText(tid) == newTxt) return;

        EnglishSnapshot before = CaptureSnapshot();
        ApplyTxfTextInMemory(tid, newTxt);
        EnglishSnapshot after = CaptureSnapshot();
        PushHistory(wxString::Format("Úprava CZE textu TXF #%d", tid).ToStdString(), before, after);
        RefreshItemsList();
        m_canvas->Refresh(false);
        };
    m_panel->TxtCtrl_TXTCZ->Bind(wxEVT_TEXT_ENTER, [commitCzText](wxCommandEvent&) { commitCzText(); });
    m_panel->TxtCtrl_TXTCZ->Bind(wxEVT_KILL_FOCUS, [commitCzText](wxFocusEvent& e) { commitCzText(); e.Skip(); });

    m_panel->SpnCtrl_EnId->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedItem < 0) return;
        auto& cfg = m_canvas->GetEnglishConfigMutable();
        int val = m_panel->SpnCtrl_EnId->GetValue();

        EnglishSnapshot before = CaptureSnapshot();
        if (m_activeMode == 0 && m_selectedItem < static_cast<int>(cfg.lessonItems.size())) {
            if (cfg.lessonItems[m_selectedItem].eTextId == val) return;
            cfg.lessonItems[m_selectedItem].eTextId = val;
        }
        else if (m_activeMode == 1 && m_selectedItem < static_cast<int>(cfg.examItems.size())) {
            if (cfg.examItems[m_selectedItem].textId == val) return;
            cfg.examItems[m_selectedItem].textId = val;
        }
        else return;

        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna ENG TXF ID", before, after);
        RefreshItemsList();
        RefreshSelectedItemFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_CzId->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_activeMode != 0 || m_selectedItem < 0) return;
        auto& cfg = m_canvas->GetEnglishConfigMutable();
        if (m_selectedItem >= static_cast<int>(cfg.lessonItems.size())) return;
        int val = m_panel->SpnCtrl_CzId->GetValue();
        if (cfg.lessonItems[m_selectedItem].cTextId == val) return;

        EnglishSnapshot before = CaptureSnapshot();
        cfg.lessonItems[m_selectedItem].cTextId = val;
        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna CZE TXF ID", before, after);
        RefreshItemsList();
        RefreshSelectedItemFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_CbxLink->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedItem < 0) return;
        auto& cfg = m_canvas->GetEnglishConfigMutable();
        int val = m_panel->SpnCtrl_CbxLink->GetValue();

        EnglishSnapshot before = CaptureSnapshot();
        if (m_activeMode == 0 && m_selectedItem < static_cast<int>(cfg.lessonItems.size())) {
            if (cfg.lessonItems[m_selectedItem].cbxId == val) return;
            cfg.lessonItems[m_selectedItem].cbxId = val;
        }
        else if (m_activeMode == 1 && m_selectedItem < static_cast<int>(cfg.examItems.size())) {
            if (cfg.examItems[m_selectedItem].cbxId == val) return;
            cfg.examItems[m_selectedItem].cbxId = val;
        }
        else return;

        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna CBX vazby Angličtiny", before, after);
        RefreshItemsList();
        SyncCanvasHighlight();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->SpnCtrl_AnsLink->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedItem < 0) return;
        auto& cfg = m_canvas->GetEnglishConfigMutable();
        int val = m_panel->SpnCtrl_AnsLink->GetValue();

        EnglishSnapshot before = CaptureSnapshot();
        if (m_activeMode == 0 && m_selectedItem < static_cast<int>(cfg.lessonItems.size())) {
            if (cfg.lessonItems[m_selectedItem].ansId == val) return;
            cfg.lessonItems[m_selectedItem].ansId = val;
        }
        else if (m_activeMode == 1 && m_selectedItem < static_cast<int>(cfg.examItems.size())) {
            if (cfg.examItems[m_selectedItem].ansId == val) return;
            cfg.examItems[m_selectedItem].ansId = val;
        }
        else return;

        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna ANS vazby Angličtiny", before, after);
        RefreshItemsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->SpnCtrl_DsLink->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_activeMode != 1 || m_selectedItem < 0) return;
        auto& cfg = m_canvas->GetEnglishConfigMutable();
        if (m_selectedItem >= static_cast<int>(cfg.examItems.size())) return;
        int val = m_panel->SpnCtrl_DsLink->GetValue();
        if (cfg.examItems[m_selectedItem].dsId == val) return;

        EnglishSnapshot before = CaptureSnapshot();
        cfg.examItems[m_selectedItem].dsId = val;
        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna DS vazby Angličtiny", before, after);
        RefreshItemsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->SpnCtrl_IconLink->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_activeMode != 1 || m_selectedItem < 0) return;
        auto& cfg = m_canvas->GetEnglishConfigMutable();
        if (m_selectedItem >= static_cast<int>(cfg.examItems.size())) return;
        int val = m_panel->SpnCtrl_IconLink->GetValue();
        if (cfg.examItems[m_selectedItem].iconFrame == val) return;

        EnglishSnapshot before = CaptureSnapshot();
        cfg.examItems[m_selectedItem].iconFrame = val;
        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna Icon Frame Angličtiny", before, after);
        RefreshItemsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;

        auto& cfg = m_canvas->GetEnglishConfigMutable();
        std::string key = prop->GetName().ToStdString();
        EnglishSnapshot before = CaptureSnapshot();

        if (key == "exitcbx") cfg.exitCbx = prop->GetValue().GetInteger();
        else if (key == "examcbx") cfg.examCbx = prop->GetValue().GetInteger();
        else if (key == "titlescbx") cfg.titlesCbx = prop->GetValue().GetInteger();
        else if (key == "learncbx") cfg.learnCbx = prop->GetValue().GetInteger();
        else if (key == "globans") cfg.globAns = prop->GetValue().GetInteger();
        else if (key == "e_globans") cfg.eGlobAns = prop->GetValue().GetInteger();
        else if (key == "goodtextid") cfg.goodTextId = prop->GetValue().GetInteger();
        else if (key == "badtextid") cfg.badTextId = prop->GetValue().GetInteger();
        else if (key == "icongfxdata") cfg.iconGfxData = prop->GetValueAsString().ToStdString();
        else if (key.find("lext_") == 0) {
            std::string k = key.substr(5);
            cfg.lessonExtraParams[k] = prop->GetValueAsString().ToStdString();
            cfg.extraParams[k] = cfg.lessonExtraParams[k];
        }
        else if (key.find("eext_") == 0) {
            std::string k = key.substr(5);
            cfg.examExtraParams[k] = prop->GetValueAsString().ToStdString();
            cfg.extraParams[k] = cfg.examExtraParams[k];
        }
        else return;

        EnglishSnapshot after = CaptureSnapshot();
        PushHistory("Změna vlastnosti Angličtiny: " + key, before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void EnglishEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetEnglishConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", fname));
    m_panel->ChC_GameType->SetSelection(m_activeMode);

    m_panel->SpnCtrl_BronzeMedal->SetValue(cfg.medalsAfter.size() > 0 ? cfg.medalsAfter[0] : 0);
    m_panel->SpnCtrl_SilverMedal->SetValue(cfg.medalsAfter.size() > 1 ? cfg.medalsAfter[1] : 0);
    m_panel->SpnCtrl_GoldMedal->SetValue(cfg.medalsAfter.size() > 2 ? cfg.medalsAfter[2] : 0);

    m_isUpdatingUI = false;
    RefreshItemsList();
    RefreshSelectedItemFields();
    RefreshPropertiesGrid();
}

void EnglishEditor::RefreshItemsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int topItem = m_panel->LstB_Items->GetTopItem();
    m_panel->LstB_Items->Freeze();
    m_panel->LstB_Items->Clear();

    const auto& cfg = m_canvas->GetEnglishConfig();
    wxArrayString items;

    if (m_activeMode == 0) {
        items.Alloc(cfg.lessonItems.size());
        for (size_t i = 0; i < cfg.lessonItems.size(); ++i) {
            const auto& it = cfg.lessonItems[i];
            wxString en = ResolveTxfText(it.eTextId);
            wxString cz = ResolveTxfText(it.cTextId);
            if (en.IsEmpty()) en = wxString::Format("TXF#%d", it.eTextId);
            if (it.cTextId >= 0 && !cz.IsEmpty())
                items.Add(wxString::Format(L"#%zu | %s — %s (CBX:%d | ANS:%d)", i + 1, en, cz, it.cbxId, it.ansId));
            else
                items.Add(wxString::Format(L"#%zu | %s (CBX:%d | ANS:%d)", i + 1, en, it.cbxId, it.ansId));
        }
    }
    else {
        items.Alloc(cfg.examItems.size());
        for (size_t i = 0; i < cfg.examItems.size(); ++i) {
            const auto& it = cfg.examItems[i];
            wxString en = ResolveTxfText(it.textId);
            if (en.IsEmpty()) en = wxString::Format("TXF#%d", it.textId);
            items.Add(wxString::Format(L"#%zu | %s (CBX:%d | ANS:%d | DS:%d | Fr:%d)", i + 1, en, it.cbxId, it.ansId, it.dsId, it.iconFrame));
        }
    }

    if (!items.IsEmpty()) m_panel->LstB_Items->Append(items);
    if (m_selectedItem >= 0 && m_selectedItem < static_cast<int>(items.size())) {
        m_panel->LstB_Items->SetSelection(m_selectedItem);
        if (topItem >= 0 && topItem < static_cast<int>(items.size())) m_panel->LstB_Items->SetFirstItem(topItem);
    }
    else {
        m_panel->LstB_Items->SetSelection(wxNOT_FOUND);
        if (!items.IsEmpty()) m_panel->LstB_Items->SetFirstItem(0);
    }

    m_panel->LstB_Items->Thaw();
    m_panel->LstB_Items->Refresh();
    m_panel->LstB_Items->Update();
    m_isUpdatingUI = false;
}

void EnglishEditor::RefreshSelectedItemFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetEnglishConfig();
    bool hasSel = (m_activeMode == 0)
        ? (m_selectedItem >= 0 && m_selectedItem < static_cast<int>(cfg.lessonItems.size()))
        : (m_selectedItem >= 0 && m_selectedItem < static_cast<int>(cfg.examItems.size()));

    m_panel->TxtCtrl_TXTEN->SetEditable(hasSel);
    m_panel->TxtCtrl_TXTCZ->SetEditable(hasSel && m_activeMode == 0);
    m_panel->SpnCtrl_EnId->Enable(hasSel);
    m_panel->SpnCtrl_CzId->Enable(hasSel && m_activeMode == 0);
    m_panel->SpnCtrl_CbxLink->Enable(hasSel);
    m_panel->SpnCtrl_AnsLink->Enable(hasSel);
    m_panel->SpnCtrl_DsLink->Enable(hasSel && m_activeMode == 1);
    m_panel->SpnCtrl_IconLink->Enable(hasSel && m_activeMode == 1);
    m_panel->Btn_Remove->Enable(hasSel);

    if (hasSel && m_activeMode == 0) {
        const auto& it = cfg.lessonItems[m_selectedItem];
        m_panel->SpnCtrl_EnId->SetValue(it.eTextId);
        m_panel->SpnCtrl_CzId->SetValue(it.cTextId);
        m_panel->TxtCtrl_TXTEN->SetValue(ResolveTxfText(it.eTextId));
        m_panel->TxtCtrl_TXTCZ->SetValue(ResolveTxfText(it.cTextId));
        m_panel->SpnCtrl_CbxLink->SetValue(it.cbxId);
        m_panel->SpnCtrl_AnsLink->SetValue(it.ansId);
        m_panel->SpnCtrl_DsLink->SetValue(-1);
        m_panel->SpnCtrl_IconLink->SetValue(-1);
    }
    else if (hasSel && m_activeMode == 1) {
        const auto& it = cfg.examItems[m_selectedItem];
        m_panel->SpnCtrl_EnId->SetValue(it.textId);
        m_panel->SpnCtrl_CzId->SetValue(-1);
        m_panel->TxtCtrl_TXTEN->SetValue(ResolveTxfText(it.textId));
        m_panel->TxtCtrl_TXTCZ->Clear();
        m_panel->SpnCtrl_CbxLink->SetValue(it.cbxId);
        m_panel->SpnCtrl_AnsLink->SetValue(it.ansId);
        m_panel->SpnCtrl_DsLink->SetValue(it.dsId);
        m_panel->SpnCtrl_IconLink->SetValue(it.iconFrame);
    }
    else {
        m_panel->SpnCtrl_EnId->SetValue(-1);
        m_panel->SpnCtrl_CzId->SetValue(-1);
        m_panel->TxtCtrl_TXTEN->Clear();
        m_panel->TxtCtrl_TXTCZ->Clear();
    }

    m_isUpdatingUI = false;
}

void EnglishEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetEnglishConfig();
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    wxPGProperty* catUi = pg->Append(new wxPropertyCategory(L"UI & Zkoušení (INI)", "eng_ed_ui"));
    pg->AppendIn(catUi, new wxIntProperty("exitcbx", "exitcbx", cfg.exitCbx));
    pg->AppendIn(catUi, new wxIntProperty("examcbx", "examcbx", cfg.examCbx));
    pg->AppendIn(catUi, new wxIntProperty("titlescbx", "titlescbx", cfg.titlesCbx));
    pg->AppendIn(catUi, new wxIntProperty("learncbx", "learncbx", cfg.learnCbx));
    pg->AppendIn(catUi, new wxIntProperty("globans", "globans", cfg.globAns));
    pg->AppendIn(catUi, new wxIntProperty("e_globans", "e_globans", cfg.eGlobAns));
    pg->AppendIn(catUi, new wxIntProperty("goodTextId", "goodtextid", cfg.goodTextId));
    pg->AppendIn(catUi, new wxIntProperty("badTextId", "badtextid", cfg.badTextId));
    pg->AppendIn(catUi, new wxStringProperty("GFX ikony / objekty", "icongfxdata", cfg.iconGfxData));

    if (!cfg.lessonExtraParams.empty()) {
        wxPGProperty* catLExt = pg->Append(new wxPropertyCategory(L"Extra parametry (Výuka)", "eng_ed_lext"));
        for (const auto& [k, v] : cfg.lessonExtraParams) {
            pg->AppendIn(catLExt, new wxStringProperty(k, "lext_" + k, v));
        }
    }
    if (!cfg.examExtraParams.empty()) {
        wxPGProperty* catEExt = pg->Append(new wxPropertyCategory(L"Extra parametry (Zkoušení)", "eng_ed_eext"));
        for (const auto& [k, v] : cfg.examExtraParams) {
            pg->AppendIn(catEExt, new wxStringProperty(k, "eext_" + k, v));
        }
    }

    m_isUpdatingUI = false;
}

// Saves both the master cdromek INI sections and any pending TXF string edits into Edited/ and DB.
bool EnglishEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    const auto& cfg = m_canvas->GetEnglishConfig();

    std::string fname = cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string();
    std::string relPath = "Exported-" + m_projectManager->GetCurrentProject().primaryGameRes + "/" + fname;
    std::filesystem::path origPath = m_projectManager->ResolveGameFile(fname);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (!EnglishEncoder::SaveMasterIni(cfg, origPath, editedPath)) return false;

    std::ifstream in(editedPath, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    m_projectManager->SaveIniModification(relPath, ss.str());

    if (!m_pendingTxfEdits.empty()) {
        std::filesystem::path txfOrig = m_projectManager->ResolveGameFile("texts.txf");
        std::filesystem::path txfEdited = m_projectManager->GetEditedFilePath("texts.txf");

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

bool EnglishEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Angličtina byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Angličtina byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void EnglishEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Angličtina a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetEnglishConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    m_pendingTxfEdits.clear();
    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_selectedItem = -1;

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    SyncCanvasHighlight();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}