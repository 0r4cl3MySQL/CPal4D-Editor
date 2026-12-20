#include "TlkEncoder.h"
#include <fstream>
#include <vector>
#include <algorithm>
#include <set>

// Rebuilds the binary .tlk file by recomputing Type A/B counts and unreferenced entry points,
// writing the 4-byte-aligned header and 29-int32 table, and serializing sorted Type A and Type B nodes.
bool TlkEncoder::Encode(const TlkScene& scene, const std::filesystem::path& outputPath) {
    std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;

    std::string header = scene.header;
    if (header.empty()) header = "CP talk 2.4\n\n";
    file.write(header.c_str(), header.length());

    int mod = header.length() % 4;
    int paddingLen = (mod != 0) ? (4 - mod) : 0;
    if (paddingLen > 0) {
        std::vector<char> padding(paddingLen, 0x00);
        file.write(padding.data(), paddingLen);
    }

    int headerInts[29] = { 0 };
    headerInts[0] = scene.globalSceneId;
    headerInts[1] = scene.globalState;

    for (size_t i = 0; i < 6; i++) {
        if (i < scene.uiColors.size()) headerInts[2 + i] = scene.uiColors[i];
    }

    std::vector<TlkNode> typeA;
    std::vector<TlkNode> typeB;
    for (const auto& node : scene.nodes) {
        if (node.isTypeA) typeA.push_back(node);
        else typeB.push_back(node);
    }

    std::sort(typeA.begin(), typeA.end(), [](const TlkNode& a, const TlkNode& b) { return a.questionId < b.questionId; });
    std::sort(typeB.begin(), typeB.end(), [](const TlkNode& a, const TlkNode& b) { return a.questionId < b.questionId; });

    headerInts[8] = static_cast<int>(typeA.size());
    headerInts[9] = static_cast<int>(typeB.size());

    // Collect nodes referenced as targets so unreferenced root nodes become entry points
    std::set<int> referencedNodes;
    for (const auto& node : scene.nodes) {
        if (node.stateBitmask == -1) {
            std::vector<int> rawTargets;
            for (const auto& c : node.choices) {
                rawTargets.push_back(c.textIdAudio); rawTargets.push_back(c.textIdSubtitle);
                rawTargets.push_back(c.conditionId); rawTargets.push_back(c.actionId); rawTargets.push_back(c.nextNodeId);
            }
            for (int i = 0; i < node.expression && i < 15; i++) if (rawTargets[i] > 0) referencedNodes.insert(rawTargets[i]);
        }
        else {
            for (const auto& choice : node.choices) {
                if (choice.nextNodeId > 0) referencedNodes.insert(choice.nextNodeId);
            }
        }
    }

    std::vector<int> actualEntryPoints;
    for (const auto& node : scene.nodes) {
        if (referencedNodes.find(node.questionId) == referencedNodes.end()) {
            actualEntryPoints.push_back(node.questionId);
        }
    }

    std::sort(actualEntryPoints.begin(), actualEntryPoints.end());

    int epCount = std::min(static_cast<int>(actualEntryPoints.size()), 3);
    headerInts[10] = epCount;

    for (int i = 0; i < 3; i++) {
        int baseIdx = 11 + (i * 6);
        if (i < epCount) {
            headerInts[baseIdx + 0] = -1;
            headerInts[baseIdx + 1] = actualEntryPoints[i];
        }
    }

    file.write(reinterpret_cast<const char*>(headerInts), 29 * sizeof(int));

    for (const auto& node : typeA) {
        file.write(reinterpret_cast<const char*>(&node.questionId), sizeof(int));
        file.write(reinterpret_cast<const char*>(&node.stateBitmask), sizeof(int));
        int expr = (node.expression != 0) ? node.expression : -1;
        file.write(reinterpret_cast<const char*>(&expr), sizeof(int));

        for (int c = 0; c < 3; c++) {
            int audio = 0, sub = 0, cond = 0, act = 0, next = 0;
            if (c < node.choices.size()) {
                audio = node.choices[c].textIdAudio;
                sub = node.choices[c].textIdSubtitle;
                cond = node.choices[c].conditionId;
                act = node.choices[c].actionId;
                next = node.choices[c].nextNodeId;
            }
            file.write(reinterpret_cast<const char*>(&audio), sizeof(int));
            file.write(reinterpret_cast<const char*>(&sub), sizeof(int));
            file.write(reinterpret_cast<const char*>(&cond), sizeof(int));
            file.write(reinterpret_cast<const char*>(&act), sizeof(int));
            file.write(reinterpret_cast<const char*>(&next), sizeof(int));
        }
    }

    for (const auto& node : typeB) {
        file.write(reinterpret_cast<const char*>(&node.questionId), sizeof(int));
        file.write(reinterpret_cast<const char*>(&node.stateBitmask), sizeof(int));
        int expr = (node.expression != 0) ? node.expression : -1;
        file.write(reinterpret_cast<const char*>(&expr), sizeof(int));

        int audio = 0, sub = 0, cond = 0, act = 0, next = 0;
        if (!node.choices.empty()) {
            audio = node.choices[0].textIdAudio;
            sub = node.choices[0].textIdSubtitle;
            cond = node.choices[0].conditionId;
            act = node.choices[0].actionId;
            next = node.choices[0].nextNodeId;
        }
        file.write(reinterpret_cast<const char*>(&audio), sizeof(int));
        file.write(reinterpret_cast<const char*>(&sub), sizeof(int));
        file.write(reinterpret_cast<const char*>(&cond), sizeof(int));
        file.write(reinterpret_cast<const char*>(&act), sizeof(int));
        file.write(reinterpret_cast<const char*>(&next), sizeof(int));

        int paddingB = -1;
        file.write(reinterpret_cast<const char*>(&paddingB), sizeof(int));
    }

    return file.good();
}