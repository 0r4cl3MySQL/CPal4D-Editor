#include "CinDecoder.h"
#include <fstream>
#include <algorithm>
#include <cctype>

// Parses a Centauri CPal2D .cin engine boot configuration file:
//   [0x000..0x00D] 14 B  Header string
//   [0x00E..0x04D] 64 B  Registry key path
//   [0x04E..0x08D] 64 B  Game name
//   [0x08E..0x0CD] 64 B  Window title
//   [0x0CE..0x10D] 64 B  Magic / signature string
//   [0x10E..0x10F]  2 B  Alignment padding
//   [0x110..0x12B] 28 B  7 x int32 (memoryLimit, width, height, bpp, audioChannels, sampleRate, audioBits)
//   [0x12C..EOF  ]       Trailing file dependency table (preserved verbatim in rawFileArray)
CinScene CinDecoder::Decode(const std::string& filepath) {
    CinScene scene;
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    size_t fileSize = static_cast<size_t>(file.tellg());
    if (fileSize == static_cast<size_t>(-1) || fileSize < 300) {
        return scene;
    }

    file.seekg(0, std::ios::beg);

    auto readRaw = [&file](size_t size) {
        std::vector<uint8_t> buf(size, 0);
        file.read(reinterpret_cast<char*>(buf.data()), size);
        return buf;
        };

    // Extracts printable ASCII characters up to the first null terminator
    auto extractStr = [](const std::vector<uint8_t>& raw) {
        std::string res(reinterpret_cast<const char*>(raw.data()), raw.size());
        size_t nullPos = res.find('\0');
        if (nullPos != std::string::npos) res = res.substr(0, nullPos);
        std::string clean = "";
        for (char c : res) { if (c >= 32 && c <= 126) clean += c; }
        return clean;
        };

    // 1. Read fixed-width string blocks (270 bytes total)
    scene.rawHeader = readRaw(14);
    scene.rawRegKey = readRaw(64);
    scene.rawGameName = readRaw(64);
    scene.rawWindowTitle = readRaw(64);
    scene.rawMagicString = readRaw(64);

    scene.header = extractStr(scene.rawHeader);
    scene.magicString = extractStr(scene.rawMagicString);
    scene.regKey = extractStr(scene.rawRegKey);
    scene.gameName = extractStr(scene.rawGameName);
    scene.windowTitle = extractStr(scene.rawWindowTitle);

    // 2. Read 7 engine configuration integers (skipping 2-byte alignment padding at 270..271)
    file.seekg(272, std::ios::beg);
    file.read(reinterpret_cast<char*>(&scene.memoryLimit), 4);
    file.read(reinterpret_cast<char*>(&scene.width), 4);
    file.read(reinterpret_cast<char*>(&scene.height), 4);
    file.read(reinterpret_cast<char*>(&scene.bpp), 4);
    file.read(reinterpret_cast<char*>(&scene.audioChannels), 4);
    file.read(reinterpret_cast<char*>(&scene.audioSampleRate), 4);
    file.read(reinterpret_cast<char*>(&scene.audioBits), 4);

    // 3. Preserve the trailing file-table payload verbatim for 1:1 re-encoding
    if (fileSize > 300) {
        size_t arraySize = fileSize - 300;
        scene.rawFileArray.resize(arraySize);
        file.seekg(300, std::ios::beg);
        file.read(reinterpret_cast<char*>(scene.rawFileArray.data()), arraySize);
    }

    // 4. Heuristically scan rawFileArray for known engine asset extensions to display in the UI
    for (size_t i = 0; i < scene.rawFileArray.size(); i++) {
        if (scene.rawFileArray[i] >= 32 && scene.rawFileArray[i] <= 126) {
            std::string tempStr = "";
            size_t j = i;

            while (j < scene.rawFileArray.size() && scene.rawFileArray[j] >= 32 && scene.rawFileArray[j] <= 126 && tempStr.length() < 128) {
                char c = scene.rawFileArray[j];
                if (std::isalnum(c) || c == '.' || c == '\\' || c == '/' || c == '_') {
                    tempStr += c;
                }
                j++;
            }

            if (tempStr.length() >= 4) {
                std::string ext = tempStr.substr(tempStr.length() - 4);
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

                if (ext == ".itm" || ext == ".mnu" || ext == ".txt" || ext == ".txf" ||
                    ext == ".pa" || ext == ".crs" || ext == ".ani" || ext == ".spr" ||
                    ext == ".dsk" || ext == ".fti" || ext == ".res")
                {
                    bool exists = false;
                    for (const auto& existing : scene.linkedFiles) {
                        if (existing == tempStr) exists = true;
                    }
                    if (!exists) scene.linkedFiles.push_back(tempStr);
                }
            }
            i = j;
        }
    }
    return scene;
}