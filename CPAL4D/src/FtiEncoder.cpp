#include "FtiEncoder.h"
#include <fstream>
#include <cstring>

// Serializes an FtiScene back into the binary Centauri .fti format
// (preserved header + int32 count + 64-byte LOGFONT-style font records).
bool FtiEncoder::Encode(const std::filesystem::path& outputPath, const FtiScene& scene) {
    if (outputPath.has_parent_path() && !std::filesystem::exists(outputPath.parent_path())) {
        std::filesystem::create_directories(outputPath.parent_path());
    }

    std::ofstream file(outputPath, std::ios::binary);
    if (!file.is_open()) return false;

    // 1. Write preserved binary header
    if (!scene.rawHeader.empty()) {
        file.write(reinterpret_cast<const char*>(scene.rawHeader.data()), scene.rawHeader.size());
    }

    // 2. Write total font count
    int count = static_cast<int>(scene.entries.size());
    file.write(reinterpret_cast<const char*>(&count), sizeof(int));

    // 3. Write 64-byte font blocks (zero-initialized for clean padding)
    for (const auto& entry : scene.entries) {
        char block[64] = { 0 };

        *reinterpret_cast<int*>(&block[0]) = entry.id;
        *reinterpret_cast<int*>(&block[4]) = entry.height;
        *reinterpret_cast<int*>(&block[8]) = entry.width;

        // Leave Escapement (+12) and Orientation (+16) at 0
        *reinterpret_cast<int*>(&block[12]) = 0;
        *reinterpret_cast<int*>(&block[16]) = 0;

        *reinterpret_cast<int*>(&block[20]) = entry.weight;

        block[24] = entry.italic ? 1 : 0;
        block[25] = entry.underline ? 1 : 0;
        block[26] = entry.strikeOut ? 1 : 0;
        block[27] = static_cast<char>(entry.charSet);

        // Offsets 28..31 (OutPrecision, ClipPrecision, Quality, PitchAndFamily) remain 0
        // Offsets 32..63: null-terminated typeface name (max 31 chars + null)
        std::strncpy(&block[32], entry.faceName.c_str(), 31);
        block[63] = '\0';

        file.write(block, 64);
    }

    file.close();
    return true;
}