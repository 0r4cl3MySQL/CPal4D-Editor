#pragma once

#include <string>
#include <vector>

/// In-memory representation of a Centauri .cin engine configuration file.
/// Preserves raw fixed-width binary blocks alongside parsed UI fields for 1:1 re-encoding.
struct CinScene {
    // Raw fixed-width binary blocks preserved verbatim
    std::vector<uint8_t> rawHeader;      // 14 B
    std::vector<uint8_t> rawRegKey;      // 64 B
    std::vector<uint8_t> rawGameName;    // 64 B
    std::vector<uint8_t> rawWindowTitle; // 64 B
    std::vector<uint8_t> rawMagicString; // 64 B

    // Parsed strings for UI display and editing
    std::string header;
    std::string magicString;
    std::string regKey;
    std::string gameName;
    std::string windowTitle;

    // Engine display, memory, and audio parameters
    int memoryLimit = 0;
    int width = 0;
    int height = 0;
    int bpp = 0;
    int audioChannels = 0;
    int audioSampleRate = 0;
    int audioBits = 0;

    // Referenced game/archive files parsed from the trailing file table
    std::vector<std::string> linkedFiles;

    // Raw trailing payload starting at offset 300 (0x12C)
    std::vector<uint8_t> rawFileArray;
};

/// Binary parser for Centauri CPal2D .cin configuration files.
class CinDecoder {
public:
    /// Parses a binary .cin file from disk into a CinScene structure.
    static CinScene Decode(const std::string& filepath);
};