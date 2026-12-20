#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>

/// Single 36-byte Answerer channel entry parsed from a Centauri .ans file (sub_4cd840).
struct AnsObject {
    int channelId = 0;                     // +0x00 (rawInts[0]): Unique Answerer Channel ID (1..N)
    int x = 0;                             // +0x04 (rawInts[1]): Subtitle X position & stereo pan
    int y = 0;                             // +0x08 (rawInts[2]): Subtitle Y position
    int legacyFontId = 1;                  // +0x0C (rawInts[3]): Legacy Font ID (used if personId == -1)
    uint32_t legacyTextColor = 0x00FFFFFF; // +0x10 (rawInts[4]): Legacy Text Color (RGB)
    uint32_t legacyBackColor = 0x00101010; // +0x14 (rawInts[5]): Legacy Shadow/Outline Color (RGB)
    int legacyTimer = 1000;                // +0x18 (rawInts[6]): Legacy Timer/Speed (1000)
    int personId = -1;                     // +0x1C (rawInts[7]): Person ID from persons.pid (-1 = legacy)
    int isDefault = 1;                     // +0x20 (rawInts[8]): 1 = Default channel for personId, 0 = Alternate

    // Compatibility aliases used by RomEditor
    int objectId = 0;
    int isVisible = 1;

    // Raw 9-int32 binary record as stored on disk
    int rawInts[9] = { 0 };

    /// Copies all typed fields and compatibility aliases from rawInts[].
    void SyncAliasesFromRaw() {
        channelId = rawInts[0];
        x = rawInts[1];
        y = rawInts[2];
        legacyFontId = rawInts[3];
        legacyTextColor = static_cast<uint32_t>(rawInts[4]);
        legacyBackColor = static_cast<uint32_t>(rawInts[5]);
        legacyTimer = rawInts[6];
        personId = rawInts[7];
        isDefault = rawInts[8];

        objectId = channelId;
        isVisible = isDefault;
    }
};

/// In-memory representation of a Centauri .ans Answerer definition file.
struct AnsScene {
    std::string header;
    std::string version = "2.5";
    uint8_t headerPadding[3] = { 0, 0, 0 };

    int masterCount = 0; // Offset 0x14: Number of 36-byte Answerer channels

    size_t fileSize = 0;
    std::vector<unsigned char> rawData;
    std::vector<AnsObject> objects;
};

/// Binary parser and writer facade for Centauri CPal2D .ans files.
class AnsDecoder {
public:
    /// Parses an .ans binary file into an AnsScene structure.
    static AnsScene Decode(const std::filesystem::path& ansFile);
    /// Writes an AnsScene back to disk in binary .ans format.
    static bool Encode(const AnsScene& scene, const std::filesystem::path& outFile);
};