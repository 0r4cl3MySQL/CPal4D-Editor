#pragma once

#include <string>
#include <vector>
#include <filesystem>

/// Single dialogue choice/transition branch inside a TLK node.
struct TlkChoice {
    int textIdAudio;    // TXF ID for spoken replica / audio line
    int textIdSubtitle; // TXF ID for subtitle / player response text
    int conditionId;    // Condition ID controlling choice visibility
    int actionId;       // Action ID triggered upon selection
    int nextNodeId;     // Target questionId (<= 0 typically ends/exits dialogue)
};

/// Single dialogue node ("Talk Question") in a Centauri .tlk file.
struct TlkNode {
    int questionId;     // Node identifier
    int stateBitmask;   // Bitmask (1=Active, 2=End, 16=WaitClick, 32=Cinematic, 64=Quest; -1 = Type C router)
    int expression;     // Character/expression ID, or target count when stateBitmask == -1
    bool isTypeA;       // True = 72-byte node (up to 3 choices), false = 36-byte node (1 choice)

    std::vector<TlkChoice> choices;
};

/// Dialogue entry point defined in the .tlk header.
struct TlkEntryPoint {
    int unknown1;
    int unknown2;
    int startNodeId;
    int unknown4;
    int unknown5;
    int unknown6;
};

/// Decoded Centauri CPal2D .tlk ("CP talk 2.4") dialogue graph container.
struct TlkScene {
    std::string header;         // e.g. "CP talk 2.4"
    int globalSceneId;          // Scene/room identifier
    int globalState;            // Global dialogue state
    std::vector<int> uiColors;  // UI/subtitle color palette entries

    std::vector<TlkEntryPoint> entryPoints;
    std::vector<TlkNode> nodes;
};

/// Binary parser for Centauri CPal2D .tlk dialogue files.
class TlkDecoder {
public:
    /// Parses a .tlk file from disk into a TlkScene structure.
    static TlkScene Decode(const std::filesystem::path& tlkFile);
};