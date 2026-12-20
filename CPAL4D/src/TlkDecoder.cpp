#include "TlkDecoder.h"
#include <fstream>
#include <set>

// Parses a Centauri CPal2D .tlk file:
//   - Header terminated by "\n\n" or "\r\n\r\n", padded to 4-byte alignment
//   - 29 int32 header fields (globalSceneId, globalState, 6 uiColors, countA, countB, epCount + 3x6 entry-point ints)
//   - countA x 72-byte Type A nodes (3 choices x 20B) followed by countB x 36-byte Type B nodes (1 choice x 20B + 4B padding)
TlkScene TlkDecoder::Decode(const std::filesystem::path& tlkFile) {
    TlkScene scene;
    if (!std::filesystem::exists(tlkFile)) return scene;

    std::ifstream file(tlkFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (buffer.size() < 132) return scene;

    size_t offset = 0;
    for (size_t i = 0; i < buffer.size() - 3; i++) {
        if (buffer[i] == '\n' && buffer[i + 1] == '\n') { offset = i + 2; break; }
        if (buffer[i] == '\r' && buffer[i + 1] == '\n' && buffer[i + 2] == '\r' && buffer[i + 3] == '\n') { offset = i + 4; break; }
    }
    for (size_t i = 0; i < offset; i++) scene.header += buffer[i];
    while (offset % 4 != 0 && offset < buffer.size()) offset++;

    std::vector<int> headerInts;
    for (int i = 0; i < 29; i++) {
        if (offset + 4 > buffer.size()) break;
        headerInts.push_back(*reinterpret_cast<int*>(&buffer[offset]));
        offset += 4;
    }
    if (headerInts.size() < 29) return scene;

    scene.globalSceneId = headerInts[0];
    scene.globalState = headerInts[1];

    for (int i = 2; i <= 7; i++) scene.uiColors.push_back(headerInts[i]);

    int countA = headerInts[8];
    int countB = headerInts[9];

    int epCount = headerInts[10];
    for (int i = 0; i < epCount && i < 3; i++) {
        TlkEntryPoint ep;
        ep.startNodeId = headerInts[11 + (i * 6) + 1];
        scene.entryPoints.push_back(ep);
    }

    // Type A: 72-byte nodes with up to 3 choice slots (20 bytes each)
    for (int i = 0; i < countA; i++) {
        if (offset + 72 > buffer.size()) break;

        TlkNode node;
        node.isTypeA = true;
        node.questionId = *reinterpret_cast<int*>(&buffer[offset]);
        node.stateBitmask = *reinterpret_cast<int*>(&buffer[offset + 4]);
        node.expression = *reinterpret_cast<int*>(&buffer[offset + 8]);

        for (int c = 0; c < 3; c++) {
            int base = offset + 12 + (c * 20);
            TlkChoice choice;
            choice.textIdAudio = *reinterpret_cast<int*>(&buffer[base]);
            choice.textIdSubtitle = *reinterpret_cast<int*>(&buffer[base + 4]);
            choice.conditionId = *reinterpret_cast<int*>(&buffer[base + 8]);
            choice.actionId = *reinterpret_cast<int*>(&buffer[base + 12]);
            choice.nextNodeId = *reinterpret_cast<int*>(&buffer[base + 16]);

            if (choice.textIdAudio != 0 || choice.textIdSubtitle != 0 || choice.nextNodeId != 0 || choice.nextNodeId == -1 || node.stateBitmask == -1) {
                node.choices.push_back(choice);
            }
        }
        scene.nodes.push_back(node);
        offset += 72;
    }

    // Type B: 36-byte single-choice nodes with 4-byte trailing padding
    for (int i = 0; i < countB; i++) {
        if (offset + 36 > buffer.size()) break;

        TlkNode node;
        node.isTypeA = false;
        node.questionId = *reinterpret_cast<int*>(&buffer[offset]);
        node.stateBitmask = *reinterpret_cast<int*>(&buffer[offset + 4]);
        node.expression = *reinterpret_cast<int*>(&buffer[offset + 8]);

        TlkChoice choice;
        choice.textIdAudio = *reinterpret_cast<int*>(&buffer[offset + 12]);
        choice.textIdSubtitle = *reinterpret_cast<int*>(&buffer[offset + 16]);
        choice.conditionId = *reinterpret_cast<int*>(&buffer[offset + 20]);
        choice.actionId = *reinterpret_cast<int*>(&buffer[offset + 24]);
        choice.nextNodeId = *reinterpret_cast<int*>(&buffer[offset + 28]);

        node.choices.push_back(choice);
        scene.nodes.push_back(node);
        offset += 36;
    }

    return scene;
}