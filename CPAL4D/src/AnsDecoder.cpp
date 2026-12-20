#include "AnsDecoder.h"
#include <fstream>
#include <cstring>

// Parses a Centauri CPal2D .ans Answerer file:
//   [0x00..0x10] Magic string ("CP ansfile 2.X\n\n\0", 17 bytes)
//   [0x11..0x13] 3-byte header alignment padding
//   [0x14..0x17] Channel count (int32)
//   [0x18..EOF ] Fixed-stride channel records (v2.3 = 28B, v2.4 = 32B, v2.5 = 36B)
AnsScene AnsDecoder::Decode(const std::filesystem::path& ansFile)
{
    AnsScene scene;

    if (!std::filesystem::exists(ansFile))
        return scene;

    std::ifstream file(ansFile, std::ios::binary);
    if (!file.is_open())
        return scene;

    std::vector<unsigned char> buffer(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    scene.rawData = buffer;
    scene.fileSize = buffer.size();

    if (buffer.size() < 0x18)
        return scene;

    // Identify format version from the 17-byte header magic
    char magicBuf[18] = { 0 };
    std::memcpy(magicBuf, buffer.data(), 17);
    std::string rawMagic(magicBuf);

    if (rawMagic == "CP ansfile 2.5\n\n") {
        scene.version = "2.5";
        scene.header = "CP ansfile 2.5";
    }
    else if (rawMagic == "CP ansfile 2.4\n\n") {
        scene.version = "2.4";
        scene.header = "CP ansfile 2.4";
    }
    else if (rawMagic == "CP ansfile 2.3\n\n") {
        scene.version = "2.3";
        scene.header = "CP ansfile 2.3";
    }
    else {
        // Fallback to v2.5 layout for unrecognized minor headers
        scene.version = "2.5";
        scene.header = rawMagic;
        while (!scene.header.empty() && (scene.header.back() == '\n' || scene.header.back() == '\r' || scene.header.back() == '\0')) {
            scene.header.pop_back();
        }
    }

    std::memcpy(scene.headerPadding, &buffer[0x11], 3);
    scene.masterCount = *reinterpret_cast<const int32_t*>(&buffer[0x14]);

    // Select per-channel record stride based on file version
    size_t offset = 0x18;
    size_t stride = 0x24; // v2.5 = 36 bytes (9 int32s)
    if (scene.version == "2.4") stride = 0x20; // v2.4 = 32 bytes (8 int32s)
    else if (scene.version == "2.3") stride = 0x1C; // v2.3 = 28 bytes (7 int32s)

    for (int i = 0; i < scene.masterCount; i++) {
        if (offset + stride > buffer.size())
            break;

        AnsObject obj;

        int numIntsOnDisk = static_cast<int>(stride / 4);
        for (int j = 0; j < numIntsOnDisk; j++) {
            obj.rawInts[j] = *reinterpret_cast<const int32_t*>(&buffer[offset + (j * 4)]);
        }

        // Fill in fields that did not exist in older format versions with engine defaults
        if (scene.version == "2.4") {
            obj.rawInts[8] = 1; // isDefault
        }
        else if (scene.version == "2.3") {
            obj.rawInts[7] = -1; // personId (legacy mode)
            obj.rawInts[8] = 1;  // isDefault
        }

        obj.SyncAliasesFromRaw();
        scene.objects.push_back(obj);
        offset += stride;
    }

    return scene;
}

// Writes an AnsScene back to disk using its version-specific record stride.
bool AnsDecoder::Encode(const AnsScene& scene, const std::filesystem::path& outFile)
{
    std::ofstream file(outFile, std::ios::binary);
    if (!file.is_open())
        return false;

    std::string ver = scene.version.empty() ? "2.5" : scene.version;
    std::string magic = "CP ansfile " + ver + "\n\n";

    file.write(magic.c_str(), 17);
    file.write(reinterpret_cast<const char*>(scene.headerPadding), 3);

    int32_t count = static_cast<int32_t>(scene.objects.size());
    file.write(reinterpret_cast<const char*>(&count), 4);

    for (const auto& obj : scene.objects) {
        int32_t data[9];
        data[0] = obj.channelId;
        data[1] = obj.x;
        data[2] = obj.y;
        data[3] = obj.legacyFontId;
        data[4] = static_cast<int32_t>(obj.legacyTextColor);
        data[5] = static_cast<int32_t>(obj.legacyBackColor);
        data[6] = obj.legacyTimer;
        data[7] = obj.personId;
        data[8] = obj.isDefault;

        if (ver == "2.3") {
            file.write(reinterpret_cast<const char*>(data), 28);
        }
        else if (ver == "2.4") {
            file.write(reinterpret_cast<const char*>(data), 32);
        }
        else {
            file.write(reinterpret_cast<const char*>(data), 36);
        }
    }

    return file.good();
}