#include "PidEncoder.h"
#include <fstream>

// Serializes a PidScene into the binary Centauri "CP personidfile" format
// (4-byte-aligned header + int32 count + 16B v1.0 or 20B v1.1 records).
bool PidEncoder::Encode(const std::filesystem::path& outputPath, const PidScene& scene) {
    if (outputPath.has_parent_path() && !std::filesystem::exists(outputPath.parent_path())) {
        std::filesystem::create_directories(outputPath.parent_path());
    }

    std::ofstream file(outputPath, std::ios::binary);
    if (!file.is_open()) return false;

    // 1. Write 4-byte-aligned header
    std::string header = "CP personidfile " + scene.version + "\n\n";
    file.write(header.c_str(), header.length());

    int mod = header.length() % 4;
    int paddingLen = (mod != 0) ? (4 - mod) : 0;
    if (paddingLen > 0) {
        std::vector<char> padding(paddingLen, 0x00);
        file.write(padding.data(), paddingLen);
    }

    // 2. Write entry count
    int count = static_cast<int>(scene.entries.size());
    file.write(reinterpret_cast<const char*>(&count), sizeof(int));

    // 3. Write sequential character profile records
    for (const auto& entry : scene.entries) {
        file.write(reinterpret_cast<const char*>(&entry.characterId), sizeof(int));
        file.write(reinterpret_cast<const char*>(&entry.unk1), sizeof(int));

        unsigned char rgba[4] = { entry.color.Red(), entry.color.Green(), entry.color.Blue(), 0 };
        file.write(reinterpret_cast<const char*>(rgba), 4);

        file.write(reinterpret_cast<const char*>(&entry.shad), sizeof(int));

        if (scene.version == "1.1") {
            file.write(reinterpret_cast<const char*>(&entry.fontId), sizeof(int));
        }
    }

    return true;
}