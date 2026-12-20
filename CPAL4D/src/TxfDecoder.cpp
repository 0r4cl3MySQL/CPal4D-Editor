#include "TxfDecoder.h"
#include <fstream>
#include <algorithm>
#include <cctype>
#include <vector>

static size_t FindInBuffer(const std::vector<unsigned char>& buffer, const std::string& target, size_t startPos = 0) {
    for (size_t i = startPos; i <= buffer.size() - target.length(); i++) {
        bool match = true;
        for (size_t j = 0; j < target.length(); j++) {
            if (buffer[i + j] != (unsigned char)target[j]) { match = false; break; }
        }
        if (match) return i;
    }
    return std::string::npos;
}

// Parses a Centauri CPal2D .txf file, auto-detecting V42 (sentinel -8142, UTF-16) vs. V22 (count, CP1250).
TxfScene TxfDecoder::Decode(const std::filesystem::path& txfFile, bool isRomanian) {
    TxfScene scene;
    scene.isV42 = false;

    if (!std::filesystem::exists(txfFile)) return scene;

    std::ifstream file(txfFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (buffer.size() < 16) return scene;

    size_t magicIdx = FindInBuffer(buffer, "CP ");
    if (magicIdx == std::string::npos) return scene;

    size_t headerEnd = FindInBuffer(buffer, "\n\n", magicIdx);
    int newlineLen = 2;

    if (headerEnd == std::string::npos) {
        headerEnd = FindInBuffer(buffer, "\r\n\r\n", magicIdx);
        newlineLen = 4;
    }
    if (headerEnd == std::string::npos) {
        headerEnd = magicIdx;
        while (headerEnd < buffer.size() && buffer[headerEnd] >= 0x20 && buffer[headerEnd] <= 0x7E) headerEnd++;
        newlineLen = 0;
    }

    headerEnd += newlineLen;
    int mod = headerEnd % 4;
    size_t startIdx = headerEnd + (mod != 0 ? 4 - mod : 0);
    if (startIdx + 4 > buffer.size()) return scene;

    int initialRead = *reinterpret_cast<int*>(&buffer[startIdx]);

    if (initialRead == -8142) {
        // V42 format (UTF-16LE)
        scene.isV42 = true;
        size_t tableStart = startIdx + 4;
        int firstInt = *reinterpret_cast<int*>(&buffer[tableStart]);
        if (firstInt != 0 && *reinterpret_cast<int*>(&buffer[tableStart + 12]) == 0) {
            tableStart += 12;
        }

        size_t dataBase = 0;
        std::vector<V42Map> mapping;

        for (int i = 0; i < 15000; i++) {
            size_t loc = tableStart + i * 8;
            if (loc + 8 > buffer.size()) break;

            int offset = *reinterpret_cast<int*>(&buffer[loc]);
            int flag = *reinterpret_cast<int*>(&buffer[loc + 4]);

            if (offset >= 0 && offset < 256 && flag > 256) {
                int temp = offset; offset = flag; flag = temp;
            }

            if (offset < 0 || offset > 5000000 || flag > 255) {
                dataBase = loc;
                break;
            }
            mapping.push_back({ i, (size_t)offset, flag });
        }

        if (dataBase == 0) dataBase = 0xFE80;
        DecodeV42(scene, buffer, dataBase, mapping);
    }
    else {
        // V22 format (Windows-1250)
        int count = initialRead;
        if (count <= 0 || count >= 200000) return scene;

        size_t tableStart = startIdx + 4;
        size_t dataStart = tableStart + (count * 8);

        std::vector<std::pair<int, int>> dict(count);
        for (int i = 0; i < count; i++) {
            size_t loc = tableStart + i * 8;
            if (loc + 8 <= buffer.size()) {
                int offset = *reinterpret_cast<int*>(&buffer[loc]);
                int parts = *reinterpret_cast<int*>(&buffer[loc + 4]);
                dict[i] = { offset, parts };
            }
            else {
                dict[i] = { 0, 0 };
            }
        }

        scene.isV42 = false;
        DecodeV22(scene, buffer, dataStart, count, dict);
    }

    return scene;
}

// Multi-part V22 parser: each part has a 4B partSize, 260B header (audio paths + animTrigger at +132), and CP1250 text at +264.
void TxfDecoder::DecodeV22(TxfScene& scene, const std::vector<unsigned char>& buffer, size_t dataStart, int count, const std::vector<std::pair<int, int>>& dict) {
    auto isValidAudio = [](const std::string& p) {
        if (p.empty()) return false;
        std::string low = p;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        return low.find(".ogg") != std::string::npos || low.find(".wav") != std::string::npos;
        };

    for (int i = 0; i < count; i++) {
        int off = dict[i].first;
        int parts = dict[i].second;

        if (off == 0 && i != 0) continue;

        size_t ptr = dataStart + off;
        if (ptr + 4 > buffer.size()) continue;

        // Entries with parts == 0 (such as ID 0) still carry a single standard part block
        int actualParts = (parts == 0) ? 1 : parts;
        if (actualParts > 50) continue;

        for (int p = 0; p < actualParts; p++) {
            if (ptr + 4 > buffer.size()) break;

            int partSize = *reinterpret_cast<const int*>(&buffer[ptr]);
            if (partSize < 264 || ptr + partSize > buffer.size()) break;

            size_t headerStart = ptr + 4;
            size_t textStart = ptr + 264;
            int textLen = partSize - 264;

            std::string primaryPath = "";
            for (size_t k = headerStart; k < headerStart + 64; k++) {
                if (buffer[k] == 0) break;
                primaryPath += (char)buffer[k];
            }

            std::string secondaryPath = "";
            for (size_t k = headerStart + 64; k < headerStart + 128; k++) {
                if (buffer[k] == 0) break;
                secondaryPath += (char)buffer[k];
            }

            std::string audioPath = isValidAudio(primaryPath) ? primaryPath : (isValidAudio(secondaryPath) ? secondaryPath : "");
            int animTrigger = *reinterpret_cast<const int*>(&buffer[headerStart + 128]);

            std::string rawText = "";
            for (int k = 0; k < textLen; k++) {
                size_t tIdx = textStart + k;
                if (buffer[tIdx] == 0) break;

                unsigned char b = buffer[tIdx];
                if (b == 0x2B && tIdx + 1 < textStart + textLen && buffer[tIdx + 1] < 0x20) {
                    char hexTag[16]; snprintf(hexTag, sizeof(hexTag), "[ESC_%02X]", buffer[tIdx + 1]);
                    rawText += hexTag;
                    k++;
                }
                else if (b >= 0x20 || b == 0x0A || b == 0x0D || b == 0x09) {
                    rawText += (char)b;
                }
            }

            std::string cleanText = rawText;
            cleanText.erase(std::remove_if(cleanText.begin(), cleanText.end(), [](char c) {
                return isspace((unsigned char)c) || c == '[' || c == ']';
                }), cleanText.end());

            if (!cleanText.empty() || !audioPath.empty()) {
                TxfEntry entry;
                entry.id = i;
                entry.partIndex = p;
                entry.offset = (int)(ptr - dataStart);
                entry.length = partSize;
                entry.animTrigger = animTrigger;
                entry.rawText = rawText;
                entry.audioPath = audioPath;
                scene.entries.push_back(entry);
            }

            ptr += partSize;
        }
    }
}

// Multi-part V42 parser: dictionary offsets point directly to UTF-16LE text, with the 264-byte part header immediately preceding it.
void TxfDecoder::DecodeV42(TxfScene& scene, const std::vector<unsigned char>& buffer, size_t dataBase, const std::vector<V42Map>& mapping) {
    for (size_t i = 0; i < mapping.size(); i++) {
        int gameId = mapping[i].id;
        size_t offset = mapping[i].offset;
        int parts = mapping[i].parts;

        if (offset == 0 && gameId != 0) continue;

        size_t textPtr = dataBase + offset;
        if (textPtr >= buffer.size()) continue;

        int loopParts = (parts == 0) ? 1 : parts;
        if (loopParts > 50) continue;

        size_t currentTextPtr = textPtr;

        for (int p = 0; p < loopParts; p++) {
            if (currentTextPtr >= buffer.size()) break;

            // 1. Decode UTF-16LE text into UTF-8
            std::string textUtf8 = "";
            size_t sPtr = currentTextPtr;

            while (sPtr + 1 < buffer.size()) {
                uint16_t c = buffer[sPtr] | (buffer[sPtr + 1] << 8);
                if (c == 0) {
                    sPtr += 2;
                    break;
                }

                if (c == 0x2B && sPtr + 3 < buffer.size() && buffer[sPtr + 2] < 0x20 && buffer[sPtr + 3] == 0) {
                    char hexTag[16]; snprintf(hexTag, sizeof(hexTag), "[ESC_%02X]", buffer[sPtr + 2]);
                    textUtf8 += hexTag;
                    sPtr += 4;
                    continue;
                }

                if (c < 0x80) {
                    textUtf8 += (char)c;
                }
                else if (c < 0x800) {
                    textUtf8 += (char)(0xC0 | (c >> 6));
                    textUtf8 += (char)(0x80 | (c & 0x3F));
                }
                else {
                    textUtf8 += (char)(0xE0 | (c >> 12));
                    textUtf8 += (char)(0x80 | ((c >> 6) & 0x3F));
                    textUtf8 += (char)(0x80 | (c & 0x3F));
                }
                sPtr += 2;
            }

            // 2. Read audio path and animTrigger from the 264-byte header preceding text
            std::string audioPath = "";
            int animTrigger = 0;
            size_t blockStart = 0;

            if (currentTextPtr >= 264) {
                blockStart = currentTextPtr - 264;

                for (size_t k = blockStart + 4; k < blockStart + 68; k++) {
                    if (buffer[k] == 0) break;
                    audioPath += (char)buffer[k];
                }

                if (audioPath.empty()) {
                    for (size_t k = blockStart + 68; k < blockStart + 132; k++) {
                        if (buffer[k] == 0) break;
                        audioPath += (char)buffer[k];
                    }
                }

                animTrigger = *reinterpret_cast<const int*>(&buffer[blockStart + 132]);
            }

            TxfEntry entry;
            entry.id = gameId;
            entry.partIndex = p;
            entry.offset = (int)currentTextPtr;
            entry.length = (int)(sPtr - currentTextPtr);
            entry.animTrigger = animTrigger;
            entry.rawText = textUtf8;
            entry.audioPath = audioPath;
            scene.entries.push_back(entry);

            // 3. Advance to the next part's text pointer
            if (p + 1 < loopParts) {
                if (blockStart + 4 > buffer.size()) break;

                int partSize = *reinterpret_cast<const int*>(&buffer[blockStart]);
                if (partSize < 264 || partSize > 50000) break;

                currentTextPtr = blockStart + partSize + 264;
            }
        }
    }
}