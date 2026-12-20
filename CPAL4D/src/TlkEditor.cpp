#include "TlkEditor.h"
#include "TxfDecoder.h"
#include "GidDecoder.h"
#include <filesystem>
#include <map>
#include <wx/textdlg.h>
#include "DG_AddEditTlk.h"
#include "GlobalHistory.h"

// Modal dialog for creating or editing a TLK dialogue node (Type A: 3 choices, Type B: 1 choice, Type C: router).
class TlkAddDialogImpl : public DG_AddEditTlk {
private:
    TlkNode m_originalNode;
    std::map<int, int> m_gidMap;
    TlkNode m_initialSnapshot;

public:
    TlkAddDialogImpl(wxWindow* parent, TlkNode* editNode, const std::map<int, wxString>& textMap, const std::map<int, int>& gidMap, int suggestedId = 1)
        : DG_AddEditTlk(parent), m_gidMap(gidMap) {

        Ntb_NodeDef->SetPageText(0, "Volba 1");
        Ntb_NodeDef->SetPageText(1, "Volba 2");
        Ntb_NodeDef->SetPageText(2, "Volba 3");

        auto fillChoice = [&](wxChoice* chc) {
            chc->Freeze();
            chc->Clear();
            chc->Append("0: [Žádný text / Konec]", (void*)0);
            for (const auto& pair : textMap) {
                int textId = pair.first;
                wxString label = pair.second;
                if (label.Length() > 50) label = label.Mid(0, 47) + "...";

                wxString actorTag = "";
                if (m_gidMap.find(textId) != m_gidMap.end()) {
                    actorTag = wxString::Format("[Postava %d] ", m_gidMap.at(textId));
                }

                chc->Append(wxString::Format("%d: %s%s", textId, actorTag, label), (void*)(intptr_t)textId);
            }
            chc->Thaw();
            };

        fillChoice(ChC_ReplicaP1); fillChoice(ChC_AnswerP1);
        fillChoice(ChC_ReplicaP2); fillChoice(ChC_AnswerP2);
        fillChoice(ChC_ReplicaP3); fillChoice(ChC_AnswerP3);

        auto setChoiceByData = [](wxChoice* chc, int targetId) {
            if (!chc) return;
            bool found = false;
            for (unsigned int i = 0; i < chc->GetCount(); i++) {
                if ((int)(intptr_t)chc->GetClientData(i) == targetId) {
                    chc->SetSelection(i);
                    found = true;
                    break;
                }
            }
            if (!found) chc->SetSelection(0);
            };

        if (editNode) {
            m_originalNode = *editNode;
            SetTitle(wxString::Format("Úprava uzlu %d", editNode->questionId));
            Btn_Create->SetLabel("Upravit");
            SpnCtrl_NodeId->SetValue(editNode->questionId);

            if (editNode->stateBitmask == -1) {
                ChC_NodeType->SetSelection(2);

                std::vector<int> rawTargets;
                for (const auto& c : editNode->choices) {
                    rawTargets.push_back(c.textIdAudio);
                    rawTargets.push_back(c.textIdSubtitle);
                    rawTargets.push_back(c.conditionId);
                    rawTargets.push_back(c.actionId);
                    rawTargets.push_back(c.nextNodeId);
                }
                int targetCount = editNode->expression;
                for (int i = 0; i < targetCount && i < 15; i++) {
                    LstB_TargetArrayNodes->Append(wxString::Format("%d", rawTargets[i]));
                }
            }
            else {
                ChC_NodeType->SetSelection(editNode->isTypeA ? 0 : 1);

                ChB_StateActive->SetValue((editNode->stateBitmask & 1) != 0);
                ChB_StateEnd->SetValue((editNode->stateBitmask & 2) != 0);
                ChB_StateWaitClick->SetValue((editNode->stateBitmask & 16) != 0);
                ChB_StateCinematic->SetValue((editNode->stateBitmask & 32) != 0);
                ChB_StateQuest->SetValue((editNode->stateBitmask & 64) != 0);

                if (editNode->choices.size() > 0) {
                    setChoiceByData(ChC_ReplicaP1, editNode->choices[0].textIdAudio);
                    setChoiceByData(ChC_AnswerP1, editNode->choices[0].textIdSubtitle);
                    SpnCtrl_TargetNodeP1->SetValue(editNode->choices[0].nextNodeId);
                }
                if (editNode->choices.size() > 1) {
                    setChoiceByData(ChC_ReplicaP2, editNode->choices[1].textIdAudio);
                    setChoiceByData(ChC_AnswerP2, editNode->choices[1].textIdSubtitle);
                    SpnCtrl_TargetNodeP2->SetValue(editNode->choices[1].nextNodeId);
                }
                if (editNode->choices.size() > 2) {
                    setChoiceByData(ChC_ReplicaP3, editNode->choices[2].textIdAudio);
                    setChoiceByData(ChC_AnswerP3, editNode->choices[2].textIdSubtitle);
                    SpnCtrl_TargetNodeP3->SetValue(editNode->choices[2].nextNodeId);
                }
            }
        }
        else {
            SetTitle("Nový uzel");
            Btn_Create->SetLabel("Vytvořit");
            m_originalNode.expression = -1;
            m_originalNode.isTypeA = false;

            SpnCtrl_NodeId->SetValue(suggestedId);
            ChC_NodeType->SetSelection(1);

            ChB_StateActive->SetValue(true);
            ChB_StateWaitClick->SetValue(false);
            ChB_StateCinematic->SetValue(false);
            ChB_StateQuest->SetValue(false);
            ChB_StateEnd->SetValue(false);

            SpnCtrl_TargetNodeP1->SetValue(-1);
            SpnCtrl_TargetNodeP2->SetValue(-1);
            SpnCtrl_TargetNodeP3->SetValue(-1);
        }

        auto updateTotalState = [this]() {
            if (ChC_NodeType->GetSelection() == 2) {
                Txt_State->SetLabel("-1");
                return;
            }
            int total = 0;
            if (ChB_StateActive->GetValue())    total += 1;
            if (ChB_StateEnd->GetValue())       total += 2;
            if (ChB_StateWaitClick->GetValue()) total += 16;
            if (ChB_StateCinematic->GetValue()) total += 32;
            if (ChB_StateQuest->GetValue())     total += 64;

            Txt_State->SetLabel(wxString::Format("%d", total));
            };

        ChB_StateActive->Bind(wxEVT_CHECKBOX, [updateTotalState](wxCommandEvent&) { updateTotalState(); });
        ChB_StateEnd->Bind(wxEVT_CHECKBOX, [updateTotalState](wxCommandEvent&) { updateTotalState(); });
        ChB_StateWaitClick->Bind(wxEVT_CHECKBOX, [updateTotalState](wxCommandEvent&) { updateTotalState(); });
        ChB_StateCinematic->Bind(wxEVT_CHECKBOX, [updateTotalState](wxCommandEvent&) { updateTotalState(); });
        ChB_StateQuest->Bind(wxEVT_CHECKBOX, [updateTotalState](wxCommandEvent&) { updateTotalState(); });

        updateTotalState();

        auto updateTabs = [this, updateTotalState]() {
            int sel = ChC_NodeType->GetSelection();
            bool isTypeC = (sel == 2);
            bool isTypeA = (sel == 0);

            Ntb_NodeDef->Enable(!isTypeC);
            if (!isTypeC) {
                Ntb_NodeDef->GetPage(0)->Enable(true);
                Ntb_NodeDef->GetPage(1)->Enable(isTypeA);
                Ntb_NodeDef->GetPage(2)->Enable(isTypeA);
            }

            ChB_StateActive->Enable(!isTypeC);
            ChB_StateEnd->Enable(!isTypeC);
            ChB_StateWaitClick->Enable(!isTypeC);
            ChB_StateCinematic->Enable(!isTypeC);
            ChB_StateQuest->Enable(!isTypeC);

            LstB_TargetArrayNodes->Enable(isTypeC);
            Btn_Add->Enable(isTypeC);
            Btn_Remove->Enable(isTypeC);

            if (isTypeC) {
                Txt_State->SetLabel("-1");
            }
            else {
                updateTotalState();
            }
            this->Layout();
            };

        ChC_NodeType->Bind(wxEVT_CHOICE, [updateTabs](wxCommandEvent&) { updateTabs(); });
        updateTabs();

        Btn_Add->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            wxTextEntryDialog dlg(this, L"Zadejte ID cílového uzlu pro Rozcestník:", L"Přidat cíl", "");
            if (dlg.ShowModal() == wxID_OK) {
                long targetId;
                if (dlg.GetValue().ToLong(&targetId)) {
                    if (LstB_TargetArrayNodes->GetCount() >= 15) {
                        wxMessageBox(L"Rozcestník může mít maximálně 15 cílů!", L"Chyba", wxICON_WARNING);
                        return;
                    }
                    LstB_TargetArrayNodes->Append(wxString::Format("%ld", targetId));
                }
            }
            });

        Btn_Remove->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            int sel = LstB_TargetArrayNodes->GetSelection();
            if (sel != wxNOT_FOUND) LstB_TargetArrayNodes->Delete(sel);
            });

        Btn_Create->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
        Btn_Cancel->Bind(wxEVT_BUTTON, &TlkAddDialogImpl::OnAttemptClose, this);
        this->Bind(wxEVT_CLOSE_WINDOW, &TlkAddDialogImpl::OnWindowClose, this);

        m_initialSnapshot = GetResult();
    }

    bool NodesEqual(const TlkNode& a, const TlkNode& b) {
        if (a.questionId != b.questionId) return false;
        if (a.isTypeA != b.isTypeA) return false;
        if (a.stateBitmask != b.stateBitmask) return false;
        if (a.expression != b.expression) return false;
        if (a.choices.size() != b.choices.size()) return false;

        for (size_t i = 0; i < a.choices.size(); i++) {
            if (a.choices[i].textIdAudio != b.choices[i].textIdAudio) return false;
            if (a.choices[i].textIdSubtitle != b.choices[i].textIdSubtitle) return false;
            if (a.choices[i].nextNodeId != b.choices[i].nextNodeId) return false;
            if (a.choices[i].conditionId != b.choices[i].conditionId) return false;
            if (a.choices[i].actionId != b.choices[i].actionId) return false;
        }
        return true;
    }

    void OnAttemptClose(wxCommandEvent& event) {
        if (!NodesEqual(GetResult(), m_initialSnapshot)) {
            int res = wxMessageBox(L"Máte neuložené změny. Opravdu chcete okno zavřít a zahodit je?", L"Neuložené změny", wxYES_NO | wxICON_QUESTION, this);
            if (res == wxNO) return;
        }
        EndModal(wxID_CANCEL);
    }

    void OnWindowClose(wxCloseEvent& event) {
        if (event.CanVeto() && !NodesEqual(GetResult(), m_initialSnapshot)) {
            int res = wxMessageBox(L"Máte neuložené změny. Opravdu chcete okno zavřít a zahodit je?", L"Neuložené změny", wxYES_NO | wxICON_QUESTION, this);
            if (res == wxNO) { event.Veto(); return; }
        }
        EndModal(wxID_CANCEL);
    }

    TlkNode GetResult() {
        TlkNode n = m_originalNode;
        n.questionId = SpnCtrl_NodeId->GetValue();

        if (ChC_NodeType->GetSelection() == 2) {
            n.isTypeA = true;
            n.stateBitmask = -1;
            n.expression = LstB_TargetArrayNodes->GetCount();

            std::vector<int> rawInts(15, 0);
            for (unsigned int i = 0; i < n.expression && i < 15; i++) {
                long val;
                LstB_TargetArrayNodes->GetString(i).ToLong(&val);
                rawInts[i] = (int)val;
            }

            n.choices.clear();
            for (int c = 0; c < 3; c++) {
                TlkChoice ch;
                ch.textIdAudio = rawInts[c * 5 + 0];
                ch.textIdSubtitle = rawInts[c * 5 + 1];
                ch.conditionId = rawInts[c * 5 + 2];
                ch.actionId = rawInts[c * 5 + 3];
                ch.nextNodeId = rawInts[c * 5 + 4];
                n.choices.push_back(ch);
            }
        }
        else {
            n.isTypeA = (ChC_NodeType->GetSelection() == 0);
            n.stateBitmask = 0;
            if (ChB_StateActive->GetValue())      n.stateBitmask |= 1;
            if (ChB_StateEnd->GetValue())         n.stateBitmask |= 2;
            if (ChB_StateWaitClick->GetValue())   n.stateBitmask |= 16;
            if (ChB_StateCinematic->GetValue())   n.stateBitmask |= 32;
            if (ChB_StateQuest->GetValue())       n.stateBitmask |= 64;

            auto getChoiceData = [](wxChoice* chc) -> int {
                if (!chc) return 0;
                int sel = chc->GetSelection();
                if (sel != wxNOT_FOUND) return (int)(intptr_t)chc->GetClientData(sel);
                return 0;
                };

            n.choices.clear();
            TlkChoice c1 = m_originalNode.choices.size() > 0 ? m_originalNode.choices[0] : TlkChoice{ 0,0,0,0,0 };
            c1.textIdAudio = getChoiceData(ChC_ReplicaP1);
            c1.textIdSubtitle = getChoiceData(ChC_AnswerP1);
            c1.nextNodeId = SpnCtrl_TargetNodeP1->GetValue();
            n.choices.push_back(c1);

            if (n.isTypeA) {
                TlkChoice c2 = m_originalNode.choices.size() > 1 ? m_originalNode.choices[1] : TlkChoice{ 0,0,0,0,0 };
                c2.textIdAudio = getChoiceData(ChC_ReplicaP2);
                c2.textIdSubtitle = getChoiceData(ChC_AnswerP2);
                c2.nextNodeId = SpnCtrl_TargetNodeP2->GetValue();
                n.choices.push_back(c2);

                TlkChoice c3 = m_originalNode.choices.size() > 2 ? m_originalNode.choices[2] : TlkChoice{ 0,0,0,0,0 };
                c3.textIdAudio = getChoiceData(ChC_ReplicaP3);
                c3.textIdSubtitle = getChoiceData(ChC_AnswerP3);
                c3.nextNodeId = SpnCtrl_TargetNodeP3->GetValue();
                n.choices.push_back(c3);
            }

            n.expression = -1;
            int triggerTextId = c1.textIdAudio > 0 ? c1.textIdAudio : c1.textIdSubtitle;
            if (triggerTextId > 0 && m_gidMap.find(triggerTextId) != m_gidMap.end()) {
                n.expression = m_gidMap[triggerTextId];
            }
        }
        return n;
    }
};

TlkEditor::TlkEditor(TlkCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar, wxToolBar* toolbar)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar), m_toolbar(toolbar)
{
    if (m_canvas) {
        m_canvas->cb_AddString = [this]() { OnAction(EditorAction::AddString); };
        m_canvas->cb_Save = [this]() { OnAction(EditorAction::SaveMemory); };
        m_canvas->Bind(wxEVT_TLK_AUDIO_SELECTED, [this](wxCommandEvent& event) { event.Skip(); });

        m_canvas->cb_GraphChanged = [this]() {
            if (m_pg) {
                m_isDirty = true;
                m_scene = m_canvas->GetCurrentScene();
                m_pg->Freeze();
                BuildPropertyGrid(m_pg);
                m_pg->Thaw();
            }
            };
    }
}

// Loads a .tlk file (preferring Edited/), locates matching .txf and .gid files,
// records characters present in vanilla/edited nodes, and loads DB modifications and layouts.
void TlkEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas || !m_projectManager) return;

    m_relativePath = relativePath;
    std::filesystem::path tlkFullPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(tlkFullPath)) {
        tlkFullPath = editRoot / relativePath;
    }
    m_fileName = tlkFullPath.filename().string();

    if (m_statusBar) m_statusBar->SetStatusText("Načítání TLK dialogového stromu...");

    m_scene = TlkDecoder::Decode(tlkFullPath.string());

    std::filesystem::path originalPath = editRoot / relativePath;
    std::filesystem::path currentDir = originalPath.parent_path();

    // Look for a sibling .txf first, then walk up parent folders for texts.txf
    std::filesystem::path txfPath = originalPath;
    txfPath.replace_extension(".txf");
    if (!std::filesystem::exists(txfPath)) txfPath.replace_extension(".TXF");

    if (!std::filesystem::exists(txfPath)) {
        txfPath.clear();
        while (!currentDir.empty()) {
            if (std::filesystem::exists(currentDir / "texts.txf")) { txfPath = currentDir / "texts.txf"; break; }
            if (std::filesystem::exists(currentDir / "TEXTS.TXF")) { txfPath = currentDir / "TEXTS.TXF"; break; }
            if (std::filesystem::exists(currentDir / "Texts.txf")) { txfPath = currentDir / "Texts.txf"; break; }
            if (currentDir == currentDir.parent_path()) break;
            currentDir = currentDir.parent_path();
        }
    }

    m_gidMap.clear();
    std::filesystem::path gidPath;

    if (!txfPath.empty()) {
        gidPath = txfPath;
        gidPath.replace_extension(".gid");
        if (!std::filesystem::exists(gidPath)) gidPath.replace_extension(".GID");
    }

    if (gidPath.empty() || !std::filesystem::exists(gidPath)) {
        gidPath = originalPath;
        gidPath.replace_extension(".gid");
        if (!std::filesystem::exists(gidPath)) gidPath.replace_extension(".GID");
    }

    if (std::filesystem::exists(gidPath)) {
        GidScene gScene = GidDecoder::Decode(gidPath.string());
        for (const auto& entry : gScene.entries) {
            m_gidMap[entry.id] = entry.type;
        }
    }

    TxfScene txfScene;
    if (!txfPath.empty() && std::filesystem::exists(txfPath)) {
        txfScene = TxfDecoder::Decode(txfPath.string());
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Nalezeny texty: %s | Postavy: %s", txfPath.filename().string(), gidPath.filename().string()));
    }
    else {
        if (m_statusBar) m_statusBar->SetStatusText("POZOR: texts.txf nebyl nalezen!");
    }

    m_allowedCharacters.clear();
    std::filesystem::path vanillaTlkPath = editRoot / relativePath;

    if (std::filesystem::exists(vanillaTlkPath)) {
        TlkScene vanillaScene = TlkDecoder::Decode(vanillaTlkPath.string());
        for (const auto& node : vanillaScene.nodes) {
            for (const auto& choice : node.choices) {
                if (choice.textIdAudio > 0 && m_gidMap.find(choice.textIdAudio) != m_gidMap.end()) {
                    m_allowedCharacters.insert(m_gidMap[choice.textIdAudio]);
                }
                if (choice.textIdSubtitle > 0 && m_gidMap.find(choice.textIdSubtitle) != m_gidMap.end()) {
                    m_allowedCharacters.insert(m_gidMap[choice.textIdSubtitle]);
                }
            }
        }
    }

    for (const auto& node : m_scene.nodes) {
        for (const auto& choice : node.choices) {
            if (choice.textIdAudio > 0 && m_gidMap.find(choice.textIdAudio) != m_gidMap.end()) {
                m_allowedCharacters.insert(m_gidMap[choice.textIdAudio]);
            }
            if (choice.textIdSubtitle > 0 && m_gidMap.find(choice.textIdSubtitle) != m_gidMap.end()) {
                m_allowedCharacters.insert(m_gidMap[choice.textIdSubtitle]);
            }
        }
    }

    std::vector<ProjectManager::DbTlkRow> dbMods = m_projectManager->GetAllTlkModifications(relativePath);
    std::vector<ProjectManager::DbTlkLayoutRow> dbLayouts = m_projectManager->GetAllTlkLayouts(relativePath);

    for (auto& node : m_scene.nodes) {
        if (!node.choices.empty() && node.stateBitmask != -1) {
            int triggerTextId = node.choices[0].textIdAudio > 0 ? node.choices[0].textIdAudio : node.choices[0].textIdSubtitle;
            if (triggerTextId > 0 && m_gidMap.find(triggerTextId) != m_gidMap.end()) {
                node.expression = m_gidMap[triggerTextId];
            }
        }
    }

    m_canvas->LoadTlkScene(m_scene, txfScene, m_fileName, dbMods, dbLayouts);
}

void TlkEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = TlkScene();
}

void TlkEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Konfigurace Scény (.tlk)", "Cat_TLK_Base"));

    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "tlk_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Globální Scene ID", "tlk_scene_id", m_scene.globalSceneId))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Globální Stav Scény", "tlk_scene_state", m_scene.globalState))->ChangeFlag(wxPG_PROP_READONLY, true);

    if (m_scene.uiColors.size() >= 3) {
        wxPGProperty* catColors = pg->Append(new wxPropertyCategory("Parametry Scény (RGB)", "Cat_TLK_Colors"));
        for (size_t i = 0; i < m_scene.uiColors.size(); i++) {
            wxString hexColor = wxString::Format("#%06X", m_scene.uiColors[i] >> 8);
            pg->AppendIn(catColors, new wxStringProperty(wxString::Format("Parametr %d", (int)i + 1), wxString::Format("tlk_col_%d", (int)i), hexColor))->ChangeFlag(wxPG_PROP_READONLY, true);
        }
    }

    wxPGProperty* catNodes = pg->Append(new wxPropertyCategory("Otázky (Talk Questions)", "Cat_TLK_Nodes"));

    std::vector<TlkNode> sortedNodes = m_scene.nodes;
    std::sort(sortedNodes.begin(), sortedNodes.end(), [](const TlkNode& a, const TlkNode& b) {
        return a.questionId < b.questionId;
        });

    for (const auto& node : sortedNodes) {
        wxString nodeTypeStr = node.stateBitmask == -1 ? "Typ C (Rozcestník)" : (node.isTypeA ? "Typ A (3 Volby)" : "Typ B (1 Volba)");
        wxString nodeTitle = wxString::Format("Otázka [%d] - %s", node.questionId, nodeTypeStr);

        wxPGProperty* pNode = pg->AppendIn(catNodes, new wxStringProperty(nodeTitle, wxString::Format("tlk_node_%d", node.questionId), "<Rozbalit>"));
        pNode->ChangeFlag(wxPG_PROP_READONLY, true);

        if (node.stateBitmask == -1) pg->SetPropertyBackgroundColour(pNode, wxColour(60, 30, 60));
        else if (node.isTypeA) pg->SetPropertyBackgroundColour(pNode, wxColour(30, 45, 60));
        else pg->SetPropertyBackgroundColour(pNode, wxColour(45, 60, 30));

        pg->SetPropertyTextColour(pNode, wxColour(255, 255, 255));

        wxString stateFlags = wxString::Format("Mask: %d", node.stateBitmask);
        if (node.stateBitmask != -1) stateFlags += wxString::Format(" (Aktivní: %s)", (node.stateBitmask & 1) ? "Ano" : "Ne");
        pg->AppendIn(pNode, new wxStringProperty("  Stavový Bitmask", wxString::Format("tlk_state_%d", node.questionId), stateFlags))->ChangeFlag(wxPG_PROP_READONLY, true);

        if (node.stateBitmask == -1) {
            std::vector<int> rawTargets;
            for (const auto& c : node.choices) {
                rawTargets.push_back(c.textIdAudio); rawTargets.push_back(c.textIdSubtitle);
                rawTargets.push_back(c.conditionId); rawTargets.push_back(c.actionId); rawTargets.push_back(c.nextNodeId);
            }
            wxString targets = "";
            int targetCount = node.expression;
            for (int i = 0; i < targetCount && i < 15; i++) targets += wxString::Format("%d, ", rawTargets[i]);
            if (!targets.IsEmpty() && targets.Length() >= 2) targets.Truncate(targets.Length() - 2);
            pg->AppendIn(pNode, new wxStringProperty(wxString::Format("  Cíle (%d)", targetCount), wxString::Format("tlk_tgts_%d", node.questionId), targets))->ChangeFlag(wxPG_PROP_READONLY, true);
        }
        else {
            wxString actorStr = node.expression >= 0 ? wxString::Format("Postava %d", node.expression) : wxString("-1 (Výchozí)");
            pg->AppendIn(pNode, new wxStringProperty("  ID Postavy (Actor)", wxString::Format("tlk_actor_%d", node.questionId), actorStr))->ChangeFlag(wxPG_PROP_READONLY, true);

            for (size_t c = 0; c < node.choices.size(); c++) {
                const auto& choice = node.choices[c];
                wxString choiceData = wxString::Format("Replika TXF: %d | Odpověď TXF: %d -> Jít na: %d", choice.textIdAudio, choice.textIdSubtitle, choice.nextNodeId);
                wxPGProperty* pChoice = pg->AppendIn(pNode, new wxStringProperty(wxString::Format("  Akce %d", (int)c + 1), wxString::Format("tlk_c_%d_%d", node.questionId, (int)c), choiceData));
                pChoice->ChangeFlag(wxPG_PROP_READONLY, true);
            }
        }
    }
}

std::string TlkEditor::GetAudioPreviewPath() const {
    return m_canvas ? m_canvas->GetSelectedAudioPath() : "";
}

bool TlkEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;

    m_canvas->ExitEditModeAndClear();

    auto modifiedRows = m_canvas->GetModifiedRows();
    for (const auto& row : modifiedRows) {
        m_projectManager->SaveTlkModification(m_relativePath, row.questionId, row.isTypeA, row.stateBitmask, row.choiceData);
    }

    auto layoutRows = m_canvas->GetNodeLayouts();
    for (const auto& layout : layoutRows) {
        m_projectManager->SaveTlkLayout(m_relativePath, layout.nodeId, layout.x, layout.y);
    }

    TlkScene currentScene = m_canvas->GetCurrentScene();
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (TlkEncoder::Encode(currentScene, savePath)) {
        if (!silent) {
            wxMessageBox(wxString::Format("TLK změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()),
                "Uloženo", wxOK | wxICON_INFORMATION);
        }

        m_isDirty = false;
        m_canvas->MarkSaved();
        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: TLK úspěšně uložen." : "TLK soubor úspěšně uložen do Edited složky.");
        return true;
    }
    else {
        if (!silent) {
            wxMessageBox("Nepodařilo se zapsat fyzický TLK soubor!", "Chyba uložení", wxOK | wxICON_ERROR);
        }
        return false;
    }
}

bool TlkEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool TlkEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

bool TlkEditor::IsDirty() const { return m_isDirty; }

void TlkEditor::OnAction(EditorAction action) {
    if (!m_canvas || !m_projectManager) return;

    if (action == EditorAction::ToggleEditMode || action == EditorAction::AddString) {
        TlkNode* selNode = nullptr;
        if (action == EditorAction::ToggleEditMode) {
            selNode = m_canvas->GetSelectedNode();
            if (!selNode) {
                wxMessageBox(L"Vyberte na plátně alespoň jeden uzel pro úpravu!", L"Chyba", wxICON_WARNING);
                return;
            }
            m_activeDialog = 1;
        }
        else {
            m_activeDialog = 2;
        }

        std::set<int> allowedTextIds;
        for (const auto& pair : m_gidMap) {
            int textId = pair.first;
            int charId = pair.second;

            if (m_allowedCharacters.find(charId) != m_allowedCharacters.end()) {
                allowedTextIds.insert(textId);
            }
        }

        std::map<int, wxString> allTexts = m_canvas->GetAvailableTexts();
        std::map<int, wxString> filteredTexts;

        if (allowedTextIds.empty()) {
            filteredTexts = allTexts;
        }
        else {
            for (int validId : allowedTextIds) {
                if (allTexts.find(validId) != allTexts.end()) {
                    filteredTexts[validId] = allTexts[validId];
                }
            }
        }

        int suggestedId = 1;
        for (const auto& n : m_canvas->GetCurrentScene().nodes) {
            if (n.questionId >= suggestedId) suggestedId = n.questionId + 1;
        }

        TlkAddDialogImpl dlg(m_canvas, selNode, filteredTexts, m_gidMap, suggestedId);

        if (dlg.ShowModal() == wxID_OK) {
            TlkNode updatedNode = dlg.GetResult();
            m_canvas->InjectOrUpdateNode(updatedNode);
            if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(action == EditorAction::ToggleEditMode ? "Upraven uzel: %d" : "Přidán nový uzel: %d", updatedNode.questionId));
        }

        m_activeDialog = 0;
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

void TlkEditor::OnPropertyChanged(wxPropertyGridEvent& event) {}
void TlkEditor::OnGridCellSelected(int row, int col) {}

void TlkEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní TLK dialogy ze hry?\n\nPoznámka: Toto smaže i vaše rozvržení uzlů!",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearTlkModifications(m_relativePath);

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