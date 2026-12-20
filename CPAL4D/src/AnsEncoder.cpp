#include "AnsEncoder.h"
#include <fstream>
#include <cstring>

// Serializes an AnsScene into a contiguous binary buffer matching the original .ans version stride.
std::vector<uint8_t> AnsEncoder::EncodeToMemory(const AnsScene& scene)
{
    // 1. Determine version & per-entry byte size matching sub_4cd840
    std::string ver = scene.version;
    if (ver != "2.3" && ver != "2.4" && ver != "2.5") {
        if (scene.header.find("2.3") != std::string::npos) ver = "2.3";
        else if (scene.header.find("2.4") != std::string::npos) ver = "2.4";
        else ver = "2.5";
    }

    size_t stride = 0x24; // v2.5 = 36 bytes (9 ints)
    if (ver == "2.4") stride = 0x20; // v2.4 = 32 bytes (8 ints)
    else if (ver == "2.3") stride = 0x1C; // v2.3 = 28 bytes (7 ints)

    int32_t entryCount = static_cast<int32_t>(scene.objects.size());
    size_t totalSize = 0x18 + (static_cast<size_t>(entryCount) * stride);

    std::vector<uint8_t> buffer(totalSize, 0);

    // 2. Write 24-byte (0x18) Header:
    //    0x00..0x10 (17 bytes): "CP ansfile 2.X\n\n\0"
    //    0x11..0x13 (3 bytes):  Header alignment padding (00 00 00)
    //    0x14..0x17 (4 bytes):  int32_t entryCount
    std::string magic = "CP ansfile " + ver + "\n\n";
    std::memcpy(&buffer[0x00], magic.c_str(), 17);
    std::memcpy(&buffer[0x11], scene.headerPadding, 3);
    std::memcpy(&buffer[0x14], &entryCount, sizeof(int32_t));

    // 3. Write fixed-stride Answerer channel records
    size_t offset = 0x18;
    for (const auto& obj : scene.objects) {
        int32_t record[9];
        record[0] = obj.channelId;                             // +0x00: Channel ID
        record[1] = obj.x;                                     // +0x04: Subtitle X & Stereo Pan
        record[2] = obj.y;                                     // +0x08: Subtitle Y
        record[3] = obj.legacyFontId;                          // +0x0C: Legacy Font ID (1)
        record[4] = static_cast<int32_t>(obj.legacyTextColor); // +0x10: Legacy Text Color (0x00FFFFFF)
        record[5] = static_cast<int32_t>(obj.legacyBackColor); // +0x14: Legacy Shadow Color (0x00101010)
        record[6] = obj.legacyTimer;                           // +0x18: Legacy Timer (1000)
        record[7] = obj.personId;                              // +0x1C: Person ID from persons.pid
        record[8] = obj.isDefault;                             // +0x20: Is Default Channel (0 or 1)

        std::memcpy(&buffer[offset], record, stride);
        offset += stride;
    }

    return buffer;
}

// Ensures parent directories exist and writes the encoded .ans buffer to disk.
bool AnsEncoder::EncodeToFile(const AnsScene& scene, const std::filesystem::path& outFile)
{
    if (outFile.has_parent_path() && !std::filesystem::exists(outFile.parent_path())) {
        std::error_code ec;
        std::filesystem::create_directories(outFile.parent_path(), ec);
    }

    std::vector<uint8_t> data = EncodeToMemory(scene);

    std::ofstream file(outFile, std::ios::binary | std::ios::trunc);
    if (!file.is_open())
        return false;

    file.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    return file.good();
}