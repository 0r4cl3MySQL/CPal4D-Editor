#pragma once

#include <string>
#include <vector>
#include <filesystem>

/// Single decoded text/dialogue record from a Centauri CPal2D .txf file.
struct TxfEntry {
    int id;                // Unique text ID
    int partIndex;         // Multi-part chunk index (0-based)
    int offset;            // Byte offset inside the TXF data section
    int length;            // Record or text length in bytes
    std::string rawText;   // Decoded text (CP1250 for V22, UTF-8 for V42)
    std::string audioPath; // Linked voiceover/audio resource path
    int animTrigger;       // Animation/event trigger byte (PA byte)
};

/// In-memory representation of a decoded Centauri .txf text table.
struct TxfScene {
    std::string header;
    bool isV42; // True = V42 (UTF-16), false = V22 (Windows-1250)
    std::vector<TxfEntry> entries;
};

/// Internal ID-to-offset dictionary entry used by the V42 parser.
struct V42Map {
    int id;
    size_t offset;
    int parts;
};

/// Binary parser for Centauri CPal2D .txf files (supports both legacy V22 and modern V42 formats).
class TxfDecoder {
public:
    /// Auto-detects V22 vs. V42 and decodes all text entries, audio paths, and animation triggers.
    static TxfScene Decode(
        const std::filesystem::path& txfFile,
        bool isRomanian = false
    );

private:
    static void DecodeV22(
        TxfScene& scene,
        const std::vector<unsigned char>& buffer,
        size_t dataStart,
        int count,
        const std::vector<std::pair<int, int>>& dict
    );

    static void DecodeV42(
        TxfScene& scene,
        const std::vector<unsigned char>& buffer,
        size_t dataBase,
        const std::vector<V42Map>& mapping
    );
};