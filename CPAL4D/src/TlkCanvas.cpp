#include "TlkCanvas.h"
#include <wx/dcbuffer.h>
#include <queue>
#include "GlobalHistory.h"
#include <sstream>
#include <cmath>

wxDEFINE_EVENT(wxEVT_TLK_AUDIO_SELECTED, wxCommandEvent);

// Decodes raw CP1250/UTF-8/8-bit TXF strings into a single-line wxString for card previews.
static wxString TlkDecodeText(const std::string& raw) {
    wxString result = wxString::FromUTF8(raw.c_str());
    if (result.IsEmpty() && !raw.empty()) {
        wxCSConv conv1250(wxFONTENCODING_CP1250);
        result = wxString(raw.c_str(), conv1250);
    }
    if (result.IsEmpty() && !raw.empty()) result = wxString::From8BitData(raw.c_str());
    result.Replace("\n", " ");
    result.Replace("\r", "");
    return result;
}

// Word-wraps text into lines up to maxChars characters.
static std::vector<wxString> SplitTextToLines(wxString text, int maxChars) {
    std::vector<wxString> lines;
    while (text.Length() > maxChars) {
        int spaceIdx = text.Mid(0, maxChars).Find(' ', true);
        if (spaceIdx == wxNOT_FOUND || spaceIdx == 0) spaceIdx = maxChars;
        lines.push_back(text.Mid(0, spaceIdx));
        text = text.Mid(spaceIdx).Trim(false);
    }
    if (!text.IsEmpty()) lines.push_back(text);
    return lines;
}

// Generic lambda-backed undo/redo command for TLK node edits, additions, deletions, and layout moves.
class TlkChangeCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    TlkChangeCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "TLK Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Serializes node expression and choices into "expr|a,s,n,c,act;..." for SQLite storage.
static std::string SerializeChoices(int expression, const std::vector<TlkChoice>& choices) {
    std::string res = std::to_string(expression) + "|";
    for (size_t i = 0; i < choices.size(); i++) {
        res += std::to_string(choices[i].textIdAudio) + "," +
            std::to_string(choices[i].textIdSubtitle) + "," +
            std::to_string(choices[i].nextNodeId) + "," +
            std::to_string(choices[i].conditionId) + "," +
            std::to_string(choices[i].actionId);
        if (i < choices.size() - 1) res += ";";
    }
    return res;
}

// Restores node expression and choices from a SQLite choiceData string.
static void DeserializeChoices(const std::string& data, int& outExpression, std::vector<TlkChoice>& outChoices) {
    outChoices.clear();
    outExpression = -1;
    if (data.empty()) return;

    size_t sepPos = data.find('|');
    if (sepPos != std::string::npos) {
        try { outExpression = std::stoi(data.substr(0, sepPos)); }
        catch (...) {}
        std::string choicesStr = data.substr(sepPos + 1);
        std::stringstream ss(choicesStr);
        std::string item;
        while (std::getline(ss, item, ';')) {
            if (item.empty()) continue;
            std::stringstream part(item);
            std::string a, s, n, c, act;
            std::getline(part, a, ','); std::getline(part, s, ','); std::getline(part, n, ',');
            std::getline(part, c, ','); std::getline(part, act, ',');
            try {
                TlkChoice ch;
                ch.textIdAudio = std::stoi(a); ch.textIdSubtitle = std::stoi(s); ch.nextNodeId = std::stoi(n);
                ch.conditionId = c.empty() ? 0 : std::stoi(c);
                ch.actionId = act.empty() ? 0 : std::stoi(act);
                outChoices.push_back(ch);
            }
            catch (...) {}
        }
    }
}

TlkCanvas::TlkCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
{
    SetDoubleBuffered(true);
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &TlkCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &TlkCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &TlkCanvas::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &TlkCanvas::OnMouseMotion, this);
    Bind(wxEVT_LEFT_DOWN, &TlkCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &TlkCanvas::OnLeftUp, this);
    Bind(wxEVT_CHAR_HOOK, &TlkCanvas::OnCharHook, this);
}

TlkCanvas::~TlkCanvas() {}

void TlkCanvas::ClearCanvas() {
    m_scene = TlkScene();
    m_txfScene = TxfScene();
    m_isLoaded = false;
    m_filename = "";
    m_uiNodes.clear();
    m_uiWires.clear();
    m_selectedNodes.clear();
    m_zoom = 1.0f;
    m_camX = 50.0f;
    m_camY = 50.0f;
    Refresh();
}

std::map<int, wxString> TlkCanvas::GetAvailableTexts() const {
    std::map<int, wxString> res;
    std::map<int, std::vector<TxfEntry>> sortedMap;

    for (const auto& t : m_txfScene.entries) {
        sortedMap[t.id].push_back(t);
    }

    for (auto& pair : sortedMap) {
        std::sort(pair.second.begin(), pair.second.end(), [](const TxfEntry& a, const TxfEntry& b) {
            return a.partIndex < b.partIndex;
            });

        wxString fullText = "";
        for (const auto& part : pair.second) {
            wxString decoded = TlkDecodeText(part.rawText);
            if (!decoded.IsEmpty()) fullText += decoded + " ";
        }
        fullText.Trim();
        res[pair.first] = fullText;
    }
    return res;
}

void TlkCanvas::LoadTlkScene(
    const TlkScene& scene,
    const TxfScene& txfScene,
    const std::string& filename,
    const std::vector<ProjectManager::DbTlkRow>& dbMods,
    const std::vector<ProjectManager::DbTlkLayoutRow>& dbLayouts
) {
    ClearCanvas();
    m_scene = scene;
    m_txfScene = txfScene;
    m_filename = filename;
    m_isLoaded = true;

    m_modifiedNodes.clear();
    for (const auto& mod : dbMods) {
        for (auto& node : m_scene.nodes) {
            if (node.questionId == mod.questionId) {
                node.isTypeA = (mod.isTypeA > 0);
                node.stateBitmask = mod.stateBitmask;
                DeserializeChoices(mod.choiceData, node.expression, node.choices);
                m_modifiedNodes[node.questionId] = true;
                break;
            }
        }
    }

    BuildGraph(dbLayouts);
    Refresh();
}

std::vector<ProjectManager::DbTlkRow> TlkCanvas::GetModifiedRows() const {
    std::vector<ProjectManager::DbTlkRow> mods;
    for (const auto& node : m_scene.nodes) {
        if (m_modifiedNodes.count(node.questionId) && m_modifiedNodes.at(node.questionId)) {
            ProjectManager::DbTlkRow r;
            r.questionId = node.questionId;
            r.isTypeA = node.isTypeA ? 1 : 0;
            r.stateBitmask = node.stateBitmask;
            r.choiceData = SerializeChoices(node.expression, node.choices);
            mods.push_back(r);
        }
    }
    return mods;
}

std::vector<ProjectManager::DbTlkLayoutRow> TlkCanvas::GetNodeLayouts() const {
    std::vector<ProjectManager::DbTlkLayoutRow> layouts;
    for (const auto& n : m_uiNodes) {
        ProjectManager::DbTlkLayoutRow row;
        row.nodeId = n.id;
        row.x = n.bounds.m_x;
        row.y = n.bounds.m_y;
        layouts.push_back(row);
    }
    return layouts;
}

void TlkCanvas::ExitEditModeAndClear() {
    m_selectedNodes.clear();
    Refresh();
}

// Lays out Init, dialogue/router nodes (by BFS depth when unpositioned), and End into m_uiNodes.
void TlkCanvas::BuildGraph(const std::vector<ProjectManager::DbTlkLayoutRow>& savedLayouts) {
    std::map<int, wxPoint2DDouble> savedPos;
    std::map<int, bool> savedExpanded;

    for (const auto& l : savedLayouts) {
        savedPos[l.nodeId] = wxPoint2DDouble(l.x, l.y);
    }

    for (const auto& n : m_uiNodes) {
        savedPos[n.id] = wxPoint2DDouble(n.bounds.m_x, n.bounds.m_y);
        savedExpanded[n.id] = n.isExpanded;
    }

    m_uiNodes.clear();
    if (m_scene.nodes.empty()) return;

    std::map<int, std::vector<TxfEntry>> txfMap;
    for (const auto& t : m_txfScene.entries) {
        txfMap[t.id].push_back(t);
    }
    for (auto& pair : txfMap) {
        std::sort(pair.second.begin(), pair.second.end(), [](const TxfEntry& a, const TxfEntry& b) {
            return a.partIndex < b.partIndex;
            });
    }

    std::set<int> referencedNodes;
    for (const auto& node : m_scene.nodes) {
        if (node.stateBitmask == -1) {
            std::vector<int> rawTargets;
            for (const auto& c : node.choices) {
                rawTargets.push_back(c.textIdAudio); rawTargets.push_back(c.textIdSubtitle);
                rawTargets.push_back(c.conditionId); rawTargets.push_back(c.actionId); rawTargets.push_back(c.nextNodeId);
            }
            int tCount = node.expression;
            for (int i = 0; i < tCount && i < 15; i++) if (rawTargets[i] > 0) referencedNodes.insert(rawTargets[i]);
        }
        else {
            for (const auto& choice : node.choices) {
                if (choice.nextNodeId > 0) referencedNodes.insert(choice.nextNodeId);
            }
        }
    }

    std::map<int, int> nodeDepths;
    std::map<int, int> depthCounts;
    std::vector<int> queue;

    for (const auto& node : m_scene.nodes) {
        if (referencedNodes.find(node.questionId) == referencedNodes.end()) {
            nodeDepths[node.questionId] = 1;
            queue.push_back(node.questionId);
        }
    }

    if (queue.empty() && !m_scene.nodes.empty()) {
        nodeDepths[m_scene.nodes[0].questionId] = 1;
        queue.push_back(m_scene.nodes[0].questionId);
    }

    size_t head = 0;
    while (head < queue.size()) {
        int currentId = queue[head++];
        int currentDepth = nodeDepths[currentId];
        const TlkNode* n = nullptr;
        for (const auto& node : m_scene.nodes) {
            if (node.questionId == currentId) { n = &node; break; }
        }
        if (n) {
            auto addNext = [&](int nId) {
                if (nId > 0 && nodeDepths.find(nId) == nodeDepths.end()) {
                    nodeDepths[nId] = currentDepth + 1;
                    queue.push_back(nId);
                }
                };
            if (n->stateBitmask == -1) {
                std::vector<int> rawTargets;
                for (const auto& c : n->choices) {
                    rawTargets.push_back(c.textIdAudio); rawTargets.push_back(c.textIdSubtitle);
                    rawTargets.push_back(c.conditionId); rawTargets.push_back(c.actionId); rawTargets.push_back(c.nextNodeId);
                }
                for (int i = 0; i < n->expression && i < 15; i++) addNext(rawTargets[i]);
            }
            else {
                for (const auto& choice : n->choices) addNext(choice.nextNodeId);
            }
        }
    }

    for (const auto& node : m_scene.nodes) {
        if (nodeDepths.find(node.questionId) == nodeDepths.end()) {
            nodeDepths[node.questionId] = 1;
        }
    }

    int maxDepth = 1;
    for (const auto& node : m_scene.nodes) {
        if (nodeDepths[node.questionId] > maxDepth) maxDepth = nodeDepths[node.questionId];
    }

    TlkUiNode initNode;
    initNode.id = 0;
    initNode.type = TlkUiNodeType::Init;
    initNode.title = wxString::Format("Začátek (ID: %d)", m_scene.globalSceneId);
    initNode.stateText = "Vstup ze Scény";
    initNode.headerColor = wxColour(0, 100, 200);
    initNode.bodyColor = wxColour(40, 40, 40, 240);
    initNode.bounds = wxRect2DDouble(50, 160, 180, 80);

    if (savedPos.find(0) != savedPos.end()) {
        initNode.bounds.m_x = savedPos[0].m_x;
        initNode.bounds.m_y = savedPos[0].m_y;
    }
    m_uiNodes.push_back(initNode);

    for (const auto& node : m_scene.nodes) {
        int depth = nodeDepths[node.questionId];
        int count = depthCounts[depth]++;

        TlkUiNode uiNode;
        uiNode.id = node.questionId;
        uiNode.isModified = m_modifiedNodes[node.questionId];

        wxString actorStr = node.expression >= 0 ? wxString::Format("%d", node.expression) : wxString("-1");

        if (node.stateBitmask == -1) {
            uiNode.type = TlkUiNodeType::TypeC;
            uiNode.title = wxString::Format("Rozcestník: %d", node.questionId);
            uiNode.stateText = "Maska: -1 (Typ C)";
            uiNode.headerColor = wxColour(150, 60, 150);
            uiNode.bodyColor = wxColour(45, 30, 45, 240);
            uiNode.isExpanded = false;

            std::vector<int> rawTargets;
            for (const auto& c : node.choices) {
                rawTargets.push_back(c.textIdAudio); rawTargets.push_back(c.textIdSubtitle);
                rawTargets.push_back(c.conditionId); rawTargets.push_back(c.actionId); rawTargets.push_back(c.nextNodeId);
            }
            int tCount = node.expression;
            for (int i = 0; i < tCount && i < 15; i++) {
                TlkUiChoice uic;
                uic.text = wxString::Format("Cíl %d -> ID: %d", i + 1, rawTargets[i]);
                uic.nextNodeId = rawTargets[i];
                uic.choiceIndex = i;
                uiNode.uiChoices.push_back(uic);
            }
        }
        else {
            uiNode.type = node.isTypeA ? TlkUiNodeType::TypeA : TlkUiNodeType::TypeB;
            uiNode.title = wxString::Format("Uzel: %d | Postava: %s", node.questionId, actorStr);
            uiNode.stateText = wxString::Format("Stav: %d (Aktivní: %s)", node.stateBitmask, (node.stateBitmask & 1) ? "Ano" : "Ne");
            uiNode.headerColor = node.isTypeA ? wxColour(50, 100, 180) : wxColour(50, 150, 80);
            uiNode.bodyColor = wxColour(40, 45, 55, 240);

            for (size_t c = 0; c < node.choices.size(); c++) {
                TlkUiChoice uic;
                uic.text = wxString::Format("R: %d | O: %d -> ID: %d", node.choices[c].textIdAudio, node.choices[c].textIdSubtitle, node.choices[c].nextNodeId);
                uic.nextNodeId = node.choices[c].nextNodeId;
                uic.choiceIndex = (int)c;

                wxString repStr = wxString::Format("R [%d]: ", node.choices[c].textIdAudio);
                if (node.choices[c].textIdAudio > 0 && txfMap.count(node.choices[c].textIdAudio)) {
                    for (const auto& p : txfMap[node.choices[c].textIdAudio]) {
                        if (!p.audioPath.empty()) uic.audioPathsRep.push_back(p.audioPath);
                        repStr += TlkDecodeText(p.rawText) + " ";
                    }
                }
                else { repStr += "[Žádný text]"; }
                uic.linesRep = SplitTextToLines(repStr, 40);

                wxString odpStr = wxString::Format("O [%d]: ", node.choices[c].textIdSubtitle);
                if (node.choices[c].textIdSubtitle > 0 && txfMap.count(node.choices[c].textIdSubtitle)) {
                    for (const auto& p : txfMap[node.choices[c].textIdSubtitle]) {
                        if (!p.audioPath.empty()) uic.audioPathsOdp.push_back(p.audioPath);
                        odpStr += TlkDecodeText(p.rawText) + " ";
                    }
                }
                else { odpStr += "[Žádný text]"; }
                uic.linesOdp = SplitTextToLines(odpStr, 40);

                uiNode.uiChoices.push_back(uic);
            }
        }

        if (savedPos.find(node.questionId) != savedPos.end()) {
            uiNode.bounds.m_x = savedPos[node.questionId].m_x;
            uiNode.bounds.m_y = savedPos[node.questionId].m_y;
            if (uiNode.type != TlkUiNodeType::TypeC) uiNode.isExpanded = savedExpanded[node.questionId];
        }
        else {
            uiNode.bounds.m_x = depth * 450;
            uiNode.bounds.m_y = count * 220 + 100;
            uiNode.isExpanded = false;
        }

        m_uiNodes.push_back(uiNode);
    }

    TlkUiNode endNode;
    endNode.id = 9999;
    endNode.type = TlkUiNodeType::End;
    endNode.title = "Konec Scény";
    endNode.stateText = "Návrat do hry";
    endNode.headerColor = wxColour(180, 50, 50);
    endNode.bodyColor = wxColour(40, 40, 40, 240);
    endNode.bounds = wxRect2DDouble((maxDepth + 1) * 450, 160, 180, 80);

    if (savedPos.find(9999) != savedPos.end()) {
        endNode.bounds.m_x = savedPos[9999].m_x;
        endNode.bounds.m_y = savedPos[9999].m_y;
    }
    m_uiNodes.push_back(endNode);

    RecalculateLayouts();
}

// Recomputes node sizes, expand-button positions, audio button rects, and pin coordinates, then updates wires.
void TlkCanvas::RecalculateLayouts() {
    for (auto& n : m_uiNodes) {
        if (n.type == TlkUiNodeType::Init || n.type == TlkUiNodeType::End) {
            n.inPin = wxPoint2DDouble(n.bounds.m_x, n.bounds.m_y + n.bounds.m_height / 2.0);
            n.outPin = wxPoint2DDouble(n.bounds.m_x + n.bounds.m_width, n.bounds.m_y + n.bounds.m_height / 2.0);
            continue;
        }

        if (n.type == TlkUiNodeType::TypeC) {
            double currentY = 55.0;
            double boxWidth = 200.0;
            n.bounds.m_width = boxWidth;
            n.expandBtnBounds = wxRect2DDouble(0, 0, 0, 0);
            n.inPin = wxPoint2DDouble(n.bounds.m_x, n.bounds.m_y + 25);

            for (auto& c : n.uiChoices) {
                c.outPin = wxPoint2DDouble(n.bounds.m_x + boxWidth, n.bounds.m_y + currentY + 8);
                currentY += 22.0;
            }
            n.bounds.m_height = currentY + 10.0;
            continue;
        }

        double currentY = 55.0;
        double boxWidth = n.isExpanded ? 380.0 : 260.0;
        n.bounds.m_width = boxWidth;
        n.expandBtnBounds = wxRect2DDouble(n.bounds.m_x + boxWidth - 25, n.bounds.m_y + 5, 20, 20);
        n.inPin = wxPoint2DDouble(n.bounds.m_x, n.bounds.m_y + 25);

        for (auto& c : n.uiChoices) {
            if (!n.isExpanded) {
                c.outPin = wxPoint2DDouble(n.bounds.m_x + boxWidth, n.bounds.m_y + currentY + 12);
                currentY += 30.0;
            }
            else {
                double heightRep = std::max(20.0, c.linesRep.size() * 16.0);
                double heightOdp = std::max(20.0, c.linesOdp.size() * 16.0);
                double blockHeight = heightRep + heightOdp + 15.0;

                c.btnRepList.clear();
                c.btnOdpList.clear();

                double btnX = n.bounds.m_x + 10;
                if (c.audioPathsRep.size() > 1) {
                    c.btnRepPlayAll = wxRect2DDouble(btnX, n.bounds.m_y + currentY + 5, 30, 20);
                    btnX += 35;
                }
                else { c.btnRepPlayAll = wxRect2DDouble(); }

                for (size_t i = 0; i < c.audioPathsRep.size(); i++) {
                    c.btnRepList.push_back(wxRect2DDouble(btnX, n.bounds.m_y + currentY + 5, 20, 20));
                    btnX += 25;
                }

                btnX = n.bounds.m_x + 10;
                if (c.audioPathsOdp.size() > 1) {
                    c.btnOdpPlayAll = wxRect2DDouble(btnX, n.bounds.m_y + currentY + heightRep + 10, 30, 20);
                    btnX += 35;
                }
                else { c.btnOdpPlayAll = wxRect2DDouble(); }

                for (size_t i = 0; i < c.audioPathsOdp.size(); i++) {
                    c.btnOdpList.push_back(wxRect2DDouble(btnX, n.bounds.m_y + currentY + heightRep + 10, 20, 20));
                    btnX += 25;
                }

                c.outPin = wxPoint2DDouble(n.bounds.m_x + boxWidth, n.bounds.m_y + currentY + (blockHeight / 2));
                currentY += blockHeight + 10.0;
            }
        }
        n.bounds.m_height = currentY + 10.0;
    }
    UpdateWires();
}

void TlkCanvas::UpdateWires() {
    m_uiWires.clear();
    std::map<int, size_t> nodeMap;
    size_t endNodeIdx = 0;
    for (size_t i = 0; i < m_uiNodes.size(); i++) {
        nodeMap[m_uiNodes[i].id] = i;
        if (m_uiNodes[i].type == TlkUiNodeType::End) endNodeIdx = i;
    }

    std::set<int> referencedNodes;
    for (const auto& node : m_scene.nodes) {
        if (node.stateBitmask == -1) {
            std::vector<int> rawTargets;
            for (const auto& c : node.choices) {
                rawTargets.push_back(c.textIdAudio); rawTargets.push_back(c.textIdSubtitle);
                rawTargets.push_back(c.conditionId); rawTargets.push_back(c.actionId); rawTargets.push_back(c.nextNodeId);
            }
            int tCount = node.expression;
            for (int i = 0; i < tCount && i < 15; i++) if (rawTargets[i] > 0) referencedNodes.insert(rawTargets[i]);
        }
        else {
            for (const auto& choice : node.choices) {
                if (choice.nextNodeId > 0) referencedNodes.insert(choice.nextNodeId);
            }
        }
    }

    for (const auto& node : m_scene.nodes) {
        if (referencedNodes.find(node.questionId) == referencedNodes.end()) {
            if (nodeMap.find(node.questionId) != nodeMap.end()) {
                TlkUiWire w;
                w.from = m_uiNodes[0].outPin;
                w.to = m_uiNodes[nodeMap[node.questionId]].inPin;
                w.color = wxColour(100, 180, 255, 200);
                w.sourceNodeId = 0;
                w.targetNodeId = node.questionId;
                w.choiceIndex = 0;
                m_uiWires.push_back(w);
            }
        }
    }

    for (const auto& uiNode : m_uiNodes) {
        if (uiNode.type == TlkUiNodeType::Init || uiNode.type == TlkUiNodeType::End) continue;

        for (const auto& choice : uiNode.uiChoices) {
            TlkUiWire w;
            w.from = choice.outPin;
            w.sourceNodeId = uiNode.id;
            w.targetNodeId = choice.nextNodeId;
            w.choiceIndex = choice.choiceIndex;

            if (choice.nextNodeId <= 0) {
                w.color = wxColour(255, 60, 60, 200);
                w.to = m_uiNodes[endNodeIdx].inPin;
                m_uiWires.push_back(w);
            }
            else if (nodeMap.find(choice.nextNodeId) != nodeMap.end()) {
                w.color = uiNode.headerColor;
                w.to = m_uiNodes[nodeMap[choice.nextNodeId]].inPin;
                m_uiWires.push_back(w);
            }
        }
    }
}

void TlkCanvas::DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color) {
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(startX, startY);

    double dx = endX - startX;
    double dy = endY - startY;
    double dist = std::max(50.0, std::abs(dx) * 0.5);

    double cp1x = startX + dist;
    double cp1y = startY;
    double cp2x = endX - dist;
    double cp2y = endY;

    if (dx < 0) {
        double yOffset = (dy >= 0) ? 80.0 : -80.0;
        if (std::abs(dx) < 150.0) dist = 80.0;

        cp1x = startX + dist;
        cp1y = startY + yOffset;
        cp2x = endX - dist;
        cp2y = endY + yOffset;
    }

    path.AddCurveToPoint(cp1x, cp1y, cp2x, cp2y, endX, endY);
    gc->SetPen(wxPen(color, 3, wxPENSTYLE_SOLID));
    gc->StrokePath(path);
}

// Handles node expand/collapse (pushing downstream nodes right to avoid overlap), audio preview buttons,
// node selection/drag start, and marquee start.
void TlkCanvas::OnLeftDown(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    SetFocus();

    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;
    wxPoint2DDouble clickPt(worldX, worldY);

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();

    for (size_t i = 0; i < m_uiNodes.size(); i++) {
        if (m_uiNodes[i].type != TlkUiNodeType::Init && m_uiNodes[i].type != TlkUiNodeType::End && m_uiNodes[i].type != TlkUiNodeType::TypeC) {
            if (m_uiNodes[i].expandBtnBounds.Contains(clickPt)) {
                bool expanding = !m_uiNodes[i].isExpanded;
                m_uiNodes[i].isExpanded = expanding;

                double currentX = m_uiNodes[i].bounds.m_x;
                if (expanding) {
                    double requiredX = currentX + 380.0 + 40.0;
                    double closestX = 999999;
                    for (const auto& n : m_uiNodes) {
                        if (n.id != m_uiNodes[i].id && n.bounds.m_x > currentX + 50 && n.bounds.m_x < closestX) closestX = n.bounds.m_x;
                    }
                    if (closestX < requiredX) {
                        double shiftDelta = requiredX - closestX;
                        m_uiNodes[i].lastShiftAmount = shiftDelta;
                        for (auto& n : m_uiNodes) {
                            if (n.id != m_uiNodes[i].id && n.bounds.m_x > currentX + 50) n.bounds.m_x += shiftDelta;
                        }
                    }
                    else { m_uiNodes[i].lastShiftAmount = 0.0; }
                }
                else {
                    double pullDelta = m_uiNodes[i].lastShiftAmount;
                    if (pullDelta > 0.0) {
                        for (auto& n : m_uiNodes) {
                            if (n.id != m_uiNodes[i].id && n.bounds.m_x > currentX + 50) n.bounds.m_x -= pullDelta;
                        }
                    }
                    m_uiNodes[i].lastShiftAmount = 0.0;
                }

                RecalculateLayouts();
                Refresh();
                return;
            }

            if (m_uiNodes[i].isExpanded) {
                for (const auto& c : m_uiNodes[i].uiChoices) {
                    auto fireAudioEvent = [&](const std::vector<std::string>& paths) {
                        m_selectedAudio = "";
                        for (const auto& p : paths) m_selectedAudio += p + "|";
                        if (!m_selectedAudio.empty()) m_selectedAudio.pop_back();

                        wxCommandEvent evt(wxEVT_TLK_AUDIO_SELECTED);
                        wxPostEvent(this, evt);
                        if (cb_PlaySound) cb_PlaySound();
                        };

                    if (c.btnRepPlayAll.Contains(clickPt)) { fireAudioEvent(c.audioPathsRep); return; }
                    if (c.btnOdpPlayAll.Contains(clickPt)) { fireAudioEvent(c.audioPathsOdp); return; }
                    for (size_t r = 0; r < c.btnRepList.size(); r++) if (c.btnRepList[r].Contains(clickPt)) { fireAudioEvent({ c.audioPathsRep[r] }); return; }
                    for (size_t o = 0; o < c.btnOdpList.size(); o++) if (c.btnOdpList[o].Contains(clickPt)) { fireAudioEvent({ c.audioPathsOdp[o] }); return; }
                }
            }
        }

        if (m_uiNodes[i].bounds.Contains(clickPt)) {
            m_selectedAudio = "";
            if (m_uiNodes[i].type != TlkUiNodeType::TypeC) {
                for (const auto& c : m_uiNodes[i].uiChoices) {
                    for (const auto& p : c.audioPathsRep) if (!p.empty()) m_selectedAudio += p + "|";
                    for (const auto& p : c.audioPathsOdp) if (!p.empty()) m_selectedAudio += p + "|";
                }
                if (!m_selectedAudio.empty() && m_selectedAudio.back() == '|') m_selectedAudio.pop_back();
            }

            wxCommandEvent evt(wxEVT_TLK_AUDIO_SELECTED);
            wxPostEvent(this, evt);

            if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) == m_selectedNodes.end()) {
                if (!event.ShiftDown() && !event.ControlDown()) {
                    m_selectedNodes.clear();
                }
                m_selectedNodes.push_back((int)i);
            }

            m_dragStartNodePos.clear();
            for (int idx : m_selectedNodes) {
                m_dragStartNodePos.push_back({ m_uiNodes[idx].id, wxPoint2DDouble(m_uiNodes[idx].bounds.m_x, m_uiNodes[idx].bounds.m_y) });
            }
            m_didDragMove = false;

            m_isDragging = true;
            Refresh();
            return;
        }
    }

    if (!event.ShiftDown() && !event.ControlDown()) {
        m_selectedNodes.clear();
        m_selectedAudio = "";
    }
    m_isMarquee = true;
    m_marqueeStart = clickPt;
    m_marqueeCurrent = clickPt;
    Refresh();
}

void TlkCanvas::OnLeftUp(wxMouseEvent& event) {
    if (m_isDragging && m_didDragMove && !m_dragStartNodePos.empty()) {
        auto oldPos = m_dragStartNodePos;
        std::vector<std::pair<int, wxPoint2DDouble>> newPos;
        for (const auto& p : oldPos) {
            for (const auto& n : m_uiNodes) {
                if (n.id == p.first) {
                    newPos.push_back({ n.id, wxPoint2DDouble(n.bounds.m_x, n.bounds.m_y) });
                    break;
                }
            }
        }
        auto applyNodes = [this](const std::vector<std::pair<int, wxPoint2DDouble>>& posList) {
            for (const auto& p : posList) {
                for (auto& n : m_uiNodes) {
                    if (n.id == p.first) {
                        n.bounds.m_x = p.second.m_x;
                        n.bounds.m_y = p.second.m_y;
                        break;
                    }
                }
            }
            m_hasUnsavedChanges = true;
            RecalculateLayouts();
            Refresh();
            };
        GlobalHistory::GetInstance().AddCommand(std::make_shared<TlkChangeCommand>(
            "Posun uzlu TLK",
            [applyNodes, oldPos]() { applyNodes(oldPos); },
            [applyNodes, newPos]() { applyNodes(newPos); }
        ));
    }
    m_didDragMove = false;
    m_isDragging = false;

    if (m_isMarquee) {
        double minX = std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x);
        double minY = std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y);
        double w = std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x);
        double h = std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y);
        wxRect2DDouble marquee(minX, minY, w, h);

        for (size_t i = 0; i < m_uiNodes.size(); i++) {
            if (marquee.Intersects(m_uiNodes[i].bounds)) {
                if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) == m_selectedNodes.end()) {
                    m_selectedNodes.push_back(i);
                }
            }
        }
        m_isMarquee = false;
        Refresh();
    }
}

void TlkCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (!m_isLoaded) return;

    if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
        Refresh();
    }
    else if (m_isDragging) {
        float dx = (event.GetX() - m_lastMouseX) / m_zoom;
        float dy = (event.GetY() - m_lastMouseY) / m_zoom;

        if (dx != 0.0f || dy != 0.0f) m_didDragMove = true;

        for (int idx : m_selectedNodes) {
            m_uiNodes[idx].bounds.m_x += dx;
            m_uiNodes[idx].bounds.m_y += dy;
        }
        m_hasUnsavedChanges = true;
        RecalculateLayouts();
        Refresh();
    }
    else if (m_isMarquee) {
        float worldX = (event.GetX() / m_zoom) - m_camX;
        float worldY = (event.GetY() / m_zoom) - m_camY;
        m_marqueeCurrent = wxPoint2DDouble(worldX, worldY);
        Refresh();
    }
    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

void TlkCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    float mouseX = (float)event.GetX();
    float mouseY = (float)event.GetY();

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh();
}

void TlkCanvas::OnSize(wxSizeEvent& event) { Refresh(); event.Skip(); }

void TlkCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBrush(wxBrush(isDark ? wxColour(25, 25, 25) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded) return;

    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    double viewX = -m_camX, viewY = -m_camY;
    double viewW = size.GetWidth() / m_zoom, viewH = size.GetHeight() / m_zoom;
    int startX_grid = (int)(std::floor(viewX / 40.0) - 1) * 40;
    int startY_grid = (int)(std::floor(viewY / 40.0) - 1) * 40;
    int endX_grid = startX_grid + (int)viewW + 80;
    int endY_grid = startY_grid + (int)viewH + 80;

    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100, 30) : wxColour(160, 165, 175, 65), 1, wxPENSTYLE_SOLID));
    for (int gx = startX_grid; gx < endX_grid; gx += 40) gc->StrokeLine(gx, startY_grid, gx, endY_grid);
    for (int gy = startY_grid; gy < endY_grid; gy += 40) gc->StrokeLine(startX_grid, gy, endX_grid, gy);

    for (const auto& w : m_uiWires) {
        DrawWire(gc.get(), w.from.m_x, w.from.m_y, w.to.m_x, w.to.m_y, w.color);
    }

    wxRect2DDouble liveMarquee;
    if (m_isMarquee) {
        liveMarquee = wxRect2DDouble(
            std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x),
            std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y),
            std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x),
            std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y)
        );
    }

    for (size_t i = 0; i < m_uiNodes.size(); i++) {
        const auto& n = m_uiNodes[i];

        bool isSel = (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) != m_selectedNodes.end())
            || (m_isMarquee && liveMarquee.Intersects(n.bounds));

        if (isSel) {
            gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
            gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
            gc->DrawRoundedRectangle(n.bounds.m_x - 3, n.bounds.m_y - 3, n.bounds.m_width + 6, n.bounds.m_height + 6, 8);
        }

        gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRoundedRectangle(n.bounds.m_x + 5, n.bounds.m_y + 5, n.bounds.m_width, n.bounds.m_height, 6);

        wxColour cardBody = isDark ? n.bodyColor : wxColour(255, 255, 255, 245);
        gc->SetBrush(wxBrush(cardBody));
        if (n.isModified) gc->SetPen(wxPen(wxColour(0, 180, 0), 2));
        else gc->SetPen(wxPen(isDark ? wxColour(80, 90, 110) : wxColour(180, 185, 195), 1));
        gc->DrawRoundedRectangle(n.bounds.m_x, n.bounds.m_y, n.bounds.m_width, n.bounds.m_height, 6);

        gc->SetBrush(wxBrush(n.headerColor));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRoundedRectangle(n.bounds.m_x, n.bounds.m_y, n.bounds.m_width, 30, 6);
        gc->DrawRectangle(n.bounds.m_x, n.bounds.m_y + 15, n.bounds.m_width, 15);

        if (n.type != TlkUiNodeType::Init) {
            gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
            gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
            gc->DrawEllipse(n.inPin.m_x - 6, n.inPin.m_y - 6, 12, 12);
        }
        if (n.type == TlkUiNodeType::Init) {
            gc->SetBrush(wxBrush(wxColour(100, 200, 255)));
            gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
            gc->DrawEllipse(n.outPin.m_x - 6, n.outPin.m_y - 6, 12, 12);
        }

        gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
        gc->DrawText(n.title, n.bounds.m_x + 10, n.bounds.m_y + 8);

        if (n.type != TlkUiNodeType::Init && n.type != TlkUiNodeType::End && n.type != TlkUiNodeType::TypeC) {
            gc->SetBrush(wxBrush(wxColour(30, 30, 30, 200)));
            gc->SetPen(wxPen(wxColour(150, 150, 150), 1));
            gc->DrawRoundedRectangle(n.expandBtnBounds.m_x, n.expandBtnBounds.m_y, n.expandBtnBounds.m_width, n.expandBtnBounds.m_height, 3);

            wxGraphicsPath arrow = gc->CreatePath();
            if (n.isExpanded) {
                arrow.MoveToPoint(n.expandBtnBounds.m_x + 5, n.expandBtnBounds.m_y + 7);
                arrow.AddLineToPoint(n.expandBtnBounds.m_x + 15, n.expandBtnBounds.m_y + 7);
                arrow.AddLineToPoint(n.expandBtnBounds.m_x + 10, n.expandBtnBounds.m_y + 14);
            }
            else {
                arrow.MoveToPoint(n.expandBtnBounds.m_x + 8, n.expandBtnBounds.m_y + 5);
                arrow.AddLineToPoint(n.expandBtnBounds.m_x + 8, n.expandBtnBounds.m_y + 15);
                arrow.AddLineToPoint(n.expandBtnBounds.m_x + 15, n.expandBtnBounds.m_y + 10);
            }
            gc->SetBrush(wxBrush(wxColour(200, 200, 200)));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->FillPath(arrow);

            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
                isDark ? wxColour(200, 200, 200) : wxColour(70, 75, 85));
            gc->DrawText(n.stateText, n.bounds.m_x + 10, n.bounds.m_y + 35);
        }
        else if (n.type == TlkUiNodeType::TypeC) {
            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
                isDark ? wxColour(220, 150, 220) : wxColour(130, 40, 130));
            gc->DrawText(n.stateText, n.bounds.m_x + 10, n.bounds.m_y + 35);
        }
        else {
            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
                isDark ? wxColour(200, 200, 200) : wxColour(70, 75, 85));
            gc->DrawText(n.stateText, n.bounds.m_x + 10, n.bounds.m_y + 35);
        }

        if (n.type != TlkUiNodeType::Init && n.type != TlkUiNodeType::End) {
            double currentY = 55.0;

            for (size_t c = 0; c < n.uiChoices.size(); c++) {
                if (n.type == TlkUiNodeType::TypeC) {
                    gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD),
                        isDark ? wxColour(255, 180, 255) : wxColour(110, 30, 110));
                    gc->DrawText(n.uiChoices[c].text, n.bounds.m_x + 10, n.bounds.m_y + currentY);

                    gc->SetBrush(wxBrush(wxColour(200, 80, 200)));
                    gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                    gc->DrawEllipse(n.uiChoices[c].outPin.m_x - 6, n.uiChoices[c].outPin.m_y - 6, 12, 12);
                    currentY += 22.0;
                }
                else {
                    if (!n.isExpanded) {
                        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
                            isDark ? wxColour(200, 220, 255) : wxColour(30, 60, 110));
                        gc->DrawText(n.uiChoices[c].text, n.bounds.m_x + 10, n.bounds.m_y + currentY);
                        currentY += 30.0;
                    }
                    else {
                        double heightRep = std::max(20.0, n.uiChoices[c].linesRep.size() * 16.0);
                        double heightOdp = std::max(20.0, n.uiChoices[c].linesOdp.size() * 16.0);
                        double blockHeight = heightRep + heightOdp + 15.0;

                        gc->SetBrush(wxBrush(isDark ? wxColour(20, 25, 30, 200) : wxColour(236, 240, 246, 235)));
                        gc->SetPen(*wxTRANSPARENT_PEN);
                        gc->DrawRoundedRectangle(n.bounds.m_x + 5, n.bounds.m_y + currentY, n.bounds.m_width - 10, blockHeight, 4);

                        auto drawPlayAllBtn = [&](wxRect2DDouble rect, wxColour color) {
                            if (rect.m_width == 0) return;
                            gc->SetBrush(wxBrush(color));
                            gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                            gc->DrawRoundedRectangle(rect.m_x, rect.m_y, 30, 20, 3);
                            wxGraphicsPath p = gc->CreatePath();
                            p.MoveToPoint(rect.m_x + 5, rect.m_y + 5); p.AddLineToPoint(rect.m_x + 12, rect.m_y + 10); p.AddLineToPoint(rect.m_x + 5, rect.m_y + 15);
                            p.MoveToPoint(rect.m_x + 13, rect.m_y + 5); p.AddLineToPoint(rect.m_x + 20, rect.m_y + 10); p.AddLineToPoint(rect.m_x + 13, rect.m_y + 15);
                            gc->SetBrush(wxBrush(wxColour(255, 255, 255))); gc->FillPath(p);
                            };

                        auto drawPlayBtn = [&](wxRect2DDouble rect, wxColour color) {
                            gc->SetBrush(wxBrush(color));
                            gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                            gc->DrawRoundedRectangle(rect.m_x, rect.m_y, 20, 20, 3);
                            wxGraphicsPath p = gc->CreatePath();
                            p.MoveToPoint(rect.m_x + 6, rect.m_y + 5); p.AddLineToPoint(rect.m_x + 15, rect.m_y + 10); p.AddLineToPoint(rect.m_x + 6, rect.m_y + 15);
                            gc->SetBrush(wxBrush(wxColour(255, 255, 255))); gc->FillPath(p);
                            };

                        drawPlayAllBtn(n.uiChoices[c].btnRepPlayAll, wxColour(30, 100, 50));
                        drawPlayAllBtn(n.uiChoices[c].btnOdpPlayAll, wxColour(130, 70, 20));

                        for (const auto& rRect : n.uiChoices[c].btnRepList) drawPlayBtn(rRect, wxColour(50, 150, 80));
                        for (const auto& oRect : n.uiChoices[c].btnOdpList) drawPlayBtn(oRect, wxColour(180, 100, 40));

                        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
                            isDark ? wxColour(220, 220, 220) : wxColour(35, 40, 48));

                        double textOffRep = (n.uiChoices[c].audioPathsRep.size() > 1 ? 35 : 0) + (n.uiChoices[c].btnRepList.size() * 25);
                        double textY = n.bounds.m_y + currentY + 5;
                        for (const auto& line : n.uiChoices[c].linesRep) {
                            gc->DrawText(line, n.bounds.m_x + 35 + textOffRep, textY);
                            textY += 16.0;
                        }

                        double textOffOdp = (n.uiChoices[c].audioPathsOdp.size() > 1 ? 35 : 0) + (n.uiChoices[c].btnOdpList.size() * 25);
                        textY = n.bounds.m_y + currentY + heightRep + 10;
                        for (const auto& line : n.uiChoices[c].linesOdp) {
                            gc->DrawText(line, n.bounds.m_x + 35 + textOffOdp, textY);
                            textY += 16.0;
                        }

                        currentY += blockHeight + 10.0;
                    }

                    if (n.uiChoices[c].nextNodeId <= 0) gc->SetBrush(wxBrush(wxColour(255, 50, 50)));
                    else gc->SetBrush(wxBrush(wxColour(100, 200, 255)));
                    gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                    gc->DrawEllipse(n.uiChoices[c].outPin.m_x - 6, n.uiChoices[c].outPin.m_y - 6, 12, 12);
                }
            }
        }
    }

    if (m_isMarquee) {
        double mX = std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x);
        double mY = std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y);
        double mW = std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x);
        double mH = std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y);

        gc->SetBrush(wxBrush(wxColour(100, 200, 255, 50)));
        gc->SetPen(wxPen(wxColour(100, 200, 255), 1, wxPENSTYLE_SOLID));
        gc->DrawRectangle(mX, mY, mW, mH);
    }
}

void TlkCanvas::OnCharHook(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    bool ctrl = event.ControlDown();

    if (ctrl && (key == 'N' || key == 'n')) {
        if (cb_AddString) cb_AddString();
        return;
    }

    if (ctrl && (key == 'S' || key == 's')) {
        ExitEditModeAndClear();
        if (cb_Save) cb_Save();
        return;
    }

    if (key == WXK_SPACE) {
        if (cb_PlaySound) cb_PlaySound();
        return;
    }

    if (key == WXK_DELETE || key == WXK_BACK) {
        DeleteSelectedNode();
        return;
    }
    event.Skip();
}

TlkNode* TlkCanvas::GetSelectedNode() {
    if (!m_selectedNodes.empty()) {
        int uiIdx = m_selectedNodes[0];
        int qId = m_uiNodes[uiIdx].id;
        if (qId > 0 && qId != 9999) {
            for (auto& n : m_scene.nodes) {
                if (n.questionId == qId) return &n;
            }
        }
    }
    return nullptr;
}

bool TlkCanvas::InjectOrUpdateNode(const TlkNode& newNode) {
    bool exists = false;
    TlkNode oldNode;
    int nodeIndex = -1;

    for (size_t i = 0; i < m_scene.nodes.size(); i++) {
        if (m_scene.nodes[i].questionId == newNode.questionId) {
            exists = true;
            oldNode = m_scene.nodes[i];
            nodeIndex = i;
            break;
        }
    }

    bool wasModified = exists ? m_modifiedNodes[newNode.questionId] : false;

    auto execute = [this, newNode, exists, nodeIndex]() {
        if (exists) {
            m_scene.nodes[nodeIndex] = newNode;
        }
        else {
            m_scene.nodes.push_back(newNode);
        }
        m_modifiedNodes[newNode.questionId] = true;
        m_hasUnsavedChanges = true;
        BuildGraph();
        Refresh();
        if (cb_GraphChanged) cb_GraphChanged();
        };

    auto undo = [this, newNode, exists, oldNode, nodeIndex, wasModified]() {
        if (exists) {
            m_scene.nodes[nodeIndex] = oldNode;
            m_modifiedNodes[newNode.questionId] = wasModified;
        }
        else {
            for (size_t i = 0; i < m_scene.nodes.size(); i++) {
                if (m_scene.nodes[i].questionId == newNode.questionId) {
                    m_scene.nodes.erase(m_scene.nodes.begin() + i);
                    break;
                }
            }
            m_modifiedNodes.erase(newNode.questionId);
        }
        m_hasUnsavedChanges = true;
        BuildGraph();
        Refresh();
        if (cb_GraphChanged) cb_GraphChanged();
        };

    std::string desc = exists ?
        wxString::Format("Úprava TLK uzlu %d", newNode.questionId).ToStdString() :
        wxString::Format("Přidání TLK uzlu %d", newNode.questionId).ToStdString();

    GlobalHistory::GetInstance().AddCommand(std::make_shared<TlkChangeCommand>(desc, undo, execute));
    return true;
}

void TlkCanvas::DeleteSelectedNode() {
    if (m_selectedNodes.empty()) return;

    if (m_scene.nodes.size() <= 1) {
        wxMessageBox(L"Nelze smazat poslední uzel! Scéna musí obsahovat alespoň jeden uzel.", L"Upozornění", wxICON_WARNING);
        return;
    }

    int uiIdx = m_selectedNodes[0];
    int qId = m_uiNodes[uiIdx].id;

    if (qId <= 0 || qId == 9999) return;

    TlkNode nodeToDelete;
    int nodeIndex = -1;
    for (size_t i = 0; i < m_scene.nodes.size(); i++) {
        if (m_scene.nodes[i].questionId == qId) {
            nodeToDelete = m_scene.nodes[i];
            nodeIndex = i;
            break;
        }
    }
    if (nodeIndex == -1) return;

    bool wasModified = m_modifiedNodes[qId];

    auto execute = [this, qId]() {
        for (size_t i = 0; i < m_scene.nodes.size(); i++) {
            if (m_scene.nodes[i].questionId == qId) {
                m_scene.nodes.erase(m_scene.nodes.begin() + i);
                break;
            }
        }
        m_modifiedNodes.erase(qId);
        m_selectedNodes.clear();
        m_hasUnsavedChanges = true;
        BuildGraph();
        Refresh();
        if (cb_GraphChanged) cb_GraphChanged();
        };

    auto undo = [this, nodeToDelete, wasModified]() {
        m_scene.nodes.push_back(nodeToDelete);
        m_modifiedNodes[nodeToDelete.questionId] = wasModified;
        m_hasUnsavedChanges = true;
        BuildGraph();
        Refresh();
        if (cb_GraphChanged) cb_GraphChanged();
        };

    std::string desc = wxString::Format("Smazán TLK uzel %d", qId).ToStdString();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<TlkChangeCommand>(desc, undo, execute));
}