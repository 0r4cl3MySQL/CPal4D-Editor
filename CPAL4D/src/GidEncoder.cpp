#include "GidEncoder.h"
#include <fstream>
#include <vector>

// Serializes a GidScene back into the binary Centauri "CP globalidfile 1.1" format
// (4-byte-aligned header + int32 count + 16-byte entry records).
bool GidEncoder::Encode(const GidScene& scene, const std::filesystem::path& outputPath) {
    std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;

    // 1. Write file header magic
    std::string header = "CP globalidfile 1.1\n\n";
    file.write(header.c_str(), header.length());

    // 2. Zero-pad header to a 4-byte boundary
    int mod = header.length() % 4;
    int paddingLen = (mod != 0) ? (4 - mod) : 0;
    if (paddingLen > 0) {
        std::vector<char> padding(paddingLen, 0x00);
        file.write(padding.data(), paddingLen);
    }

    // 3. Write entry count
    int count = static_cast<int>(scene.entries.size());
    file.write(reinterpret_cast<const char*>(&count), sizeof(int));

    // 4. Write 16-byte GID records (id, partIndex, type, flag)
    for (const auto& entry : scene.entries) {
        file.write(reinterpret_cast<const char*>(&entry.id), sizeof(int));
        file.write(reinterpret_cast<const char*>(&entry.partIndex), sizeof(int));
        file.write(reinterpret_cast<const char*>(&entry.type), sizeof(int));
        file.write(reinterpret_cast<const char*>(&entry.flag), sizeof(int));
    }

    return file.good();
}