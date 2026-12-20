#include "TxfEncoder.h"
#include <fstream>
#include <wx/log.h>
#include <map>
#include <algorithm>

static size_t FindMagic(const std::vector<unsigned char>& buffer, const std::string& target, size_t startPos = 0) {
    if (buffer.size() < target.length() || startPos > buffer.size() - target.length()) return std::string::npos;

    for (size_t i = startPos; i <= buffer.size() - target.length(); i++) {
        bool match = true;
        for (size_t j = 0; j < target.length(); j++) {
            if (buffer[i + j] != (unsigned char)target[j]) { match = false; break; }
        }
        if (match) return i;
    }
    return std::string::npos;
}

std::vector<unsigned char> TxfEncoder::EncodeUTF16(const wxString& text) {
    std::vector<unsigned char> out;
    for (size_t i = 0; i < text.length(); i++) {
        uint16_t c = text[i];
        out.push_back(c & 0xFF);
        out.push_back((c >> 8) & 0xFF);
    }
    out.push_back(0); out.push_back(0);
    return out;
}

std::vector<unsigned char> TxfEncoder::EncodeCP1250(const wxString& text) {
    wxCSConv conv1250(wxFONTENCODING_CP1250);
    wxCharBuffer cbuf = text.mb_str(conv1250);
    std::vector<unsigned char> out;
    if (cbuf.data()) {
        const char* ptr = cbuf.data();
        while (*ptr) { out.push_back((unsigned char)*ptr); ptr++; }
    }
    else {
        std::string fallback = text.ToStdString();
        for (char c : fallback) out.push_back((unsigned char)c);
    }
    out.push_back(0);
    return out;
}

// Patches modified/injected UiEntry records into txfFile (handling both V42 UTF-16 and multi-part V22 CP1250).
bool TxfEncoder::Save(const std::filesystem::path& txfFile, const std::vector<UiEntry>& entries) {
    if (!std::filesystem::exists(txfFile) || entries.empty()) return false;

    std::ifstream inFile(txfFile, std::ios::binary);
    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
    inFile.close();

    size_t magicIdx = FindMagic(buffer, "CP ");
    if (magicIdx == std::string::npos) return false;

    size_t headerEnd = FindMagic(buffer, "\n\n", magicIdx);
    int newlineLen = 2;
    if (headerEnd == std::string::npos) {
        headerEnd = FindMagic(buffer, "\r\n\r\n", magicIdx);
        newlineLen = 4;
    }
    headerEnd += newlineLen;
    int mod = headerEnd % 4;
    size_t startIdx = headerEnd + (mod != 0 ? 4 - mod : 0);

    int initialRead = *reinterpret_cast<int*>(&buffer[startIdx]);
    size_t tableStart = startIdx + 4;

    // V42 branch (UTF-16LE)
    if (initialRead == -8142) {
        int firstInt = *reinterpret_cast<int*>(&buffer[tableStart]);
        if (firstInt != 0 && *reinterpret_cast<int*>(&buffer[tableStart + 12]) == 0) tableStart += 12;

        size_t dataBase = 0;
        for (int i = 0; i < 15000; i++) {
            size_t loc = tableStart + i * 8;
            if (loc + 8 > buffer.size()) break;
            int offset = *reinterpret_cast<int*>(&buffer[loc]);
            int flag = *reinterpret_cast<int*>(&buffer[loc + 4]);
            if (offset >= 0 && offset < 256 && flag > 256) { int temp = offset; offset = flag; flag = temp; }
            if (offset < 0 || offset > 5000000 || flag > 255) { dataBase = loc; break; }
        }
        if (dataBase == 0) dataBase = 0xFE80;

        int maxId = 0;
        for (const auto& entry : entries) {
            if (entry.originalId > maxId) maxId = entry.originalId;
        }

        size_t requiredTableSize = (maxId + 1) * 8;
        size_t currentTableSize = dataBase - tableStart;

        if (requiredTableSize > currentTableSize) {
            size_t shift = requiredTableSize - currentTableSize;
            buffer.insert(buffer.begin() + dataBase, shift, 0);
            dataBase += shift;
        }

        for (const auto& entry : entries) {
            size_t entryLoc = tableStart + (entry.originalId * 8);

            if (entry.originalId == 0 && firstInt == 0) continue;
            if (entryLoc + 8 > dataBase) continue;

            wxString targetText = entry.translatedText.IsEmpty() ? entry.decodedText : entry.translatedText;
            std::vector<unsigned char> utf16Text = EncodeUTF16(targetText);

            int rawOffset = *reinterpret_cast<int*>(&buffer[entryLoc]);
            int rawFlag = *reinterpret_cast<int*>(&buffer[entryLoc + 4]);

            int oldOffset = rawOffset;
            if (rawOffset >= 0 && rawOffset < 256 && rawFlag > 256) {
                oldOffset = rawFlag;
            }

            bool wroteInPlace = false;

            if (oldOffset > 0 && !entry.isNewInjection) {
                size_t currentTextAbs = dataBase + static_cast<size_t>(oldOffset);
                bool headerValid = (currentTextAbs >= 264 && currentTextAbs <= buffer.size());
                size_t currentHeaderAbs = headerValid ? (currentTextAbs - 264) : 0;

                for (int p = 0; p < entry.partIndex && headerValid; p++) {
                    if (currentHeaderAbs + 4 > buffer.size()) { headerValid = false; break; }

                    int partSize = *reinterpret_cast<int*>(&buffer[currentHeaderAbs]);
                    if (partSize < 264 || partSize > 50000 || currentHeaderAbs + static_cast<size_t>(partSize) > buffer.size()) {
                        headerValid = false;
                        break;
                    }

                    currentHeaderAbs += static_cast<size_t>(partSize);
                    currentTextAbs = currentHeaderAbs + 264;
                }

                if (headerValid && currentHeaderAbs + 264 <= buffer.size()) {
                    int originalChunkLen = *reinterpret_cast<int*>(&buffer[currentHeaderAbs]);
                    if (originalChunkLen >= 264 && originalChunkLen <= 50000 &&
                        currentHeaderAbs + static_cast<size_t>(originalChunkLen) <= buffer.size())
                    {
                        int availableSpace = originalChunkLen - 264;

                        if (static_cast<int>(utf16Text.size()) <= availableSpace &&
                            currentTextAbs + static_cast<size_t>(availableSpace) <= buffer.size())
                        {
                            for (size_t i = 0; i < utf16Text.size(); i++) {
                                buffer[currentTextAbs + i] = utf16Text[i];
                            }
                            for (size_t i = utf16Text.size(); i < static_cast<size_t>(availableSpace); i++) {
                                buffer[currentTextAbs + i] = 0;
                            }

                            std::string audio = entry.audioPath.ToStdString();
                            for (size_t i = 0; i < 64; i++) {
                                buffer[currentHeaderAbs + 4 + i] = (i < audio.length()) ? audio[i] : 0;
                            }
                            *reinterpret_cast<int*>(&buffer[currentHeaderAbs + 132]) = entry.animTrigger;

                            wroteInPlace = true;
                        }
                    }
                }
            }

            if (!wroteInPlace) {
                size_t headerAbsOffset = buffer.size();
                buffer.insert(buffer.end(), 264, 0);

                int chunkLen = 264 + static_cast<int>(utf16Text.size());
                *reinterpret_cast<int*>(&buffer[headerAbsOffset]) = chunkLen;

                std::string audio = entry.audioPath.ToStdString();
                for (size_t i = 0; i < audio.length() && i < 63; i++) {
                    buffer[headerAbsOffset + 4 + i] = audio[i];
                }
                *reinterpret_cast<int*>(&buffer[headerAbsOffset + 132]) = entry.animTrigger;

                size_t textAbsOffset = buffer.size();
                buffer.insert(buffer.end(), utf16Text.begin(), utf16Text.end());

                if (entry.partIndex == 0) {
                    int tableOffset = static_cast<int>(textAbsOffset - dataBase);
                    *reinterpret_cast<int*>(&buffer[entryLoc]) = tableOffset;

                    if (*reinterpret_cast<int*>(&buffer[entryLoc + 4]) == 0) {
                        *reinterpret_cast<int*>(&buffer[entryLoc + 4]) = 1;
                    }
                }
            }
        }
    }
    // V22 branch (Windows-1250, multi-part contiguous relocation)
    else {
        int count = initialRead;
        size_t dataStart = tableStart + (count * 8);

        int maxId = 0;
        for (const auto& entry : entries) {
            if (entry.originalId > maxId) maxId = entry.originalId;
        }

        if (maxId >= count) {
            size_t shiftAmount = (maxId + 1 - count) * 8;
            buffer.insert(buffer.begin() + dataStart, shiftAmount, 0);
            dataStart += shiftAmount;

            count = maxId + 1;
            *reinterpret_cast<int*>(&buffer[startIdx]) = count;
        }

        // Group edits by ID so all parts of a multi-part V22 entry stay contiguous
        std::map<int, std::vector<UiEntry>> groupedV22Edits;
        for (const auto& entry : entries) {
            groupedV22Edits[entry.originalId].push_back(entry);
        }

        for (const auto& kv : groupedV22Edits) {
            int id = kv.first;
            const auto& edits = kv.second;

            size_t entryLoc = tableStart + (id * 8);
            if (entryLoc + 8 > dataStart) continue;

            int oldOffset = *reinterpret_cast<int*>(&buffer[entryLoc]);
            int numParts = *reinterpret_cast<int*>(&buffer[entryLoc + 4]);
            bool isNewInjection = edits[0].isNewInjection;

            if (oldOffset > 0 && !isNewInjection) {
                if (numParts == 0) {
                    size_t newOffsetAbs = buffer.size();
                    wxString targetText = edits[0].translatedText.IsEmpty() ? edits[0].decodedText : edits[0].translatedText;
                    std::vector<unsigned char> cp1250Text = EncodeCP1250(targetText);
                    buffer.insert(buffer.end(), cp1250Text.begin(), cp1250Text.end());
                    *reinterpret_cast<int*>(&buffer[entryLoc]) = (int)(newOffsetAbs - dataStart);
                    continue;
                }

                size_t seqAbs = dataStart + oldOffset;
                size_t tempPtr = seqAbs;

                std::vector<int> partSizes;
                for (int p = 0; p < numParts; p++) {
                    if (tempPtr + 4 > buffer.size()) break;
                    int pSize = *reinterpret_cast<int*>(&buffer[tempPtr]);
                    partSizes.push_back(pSize);
                    tempPtr += pSize;
                }

                bool needsExpansion = false;
                std::vector<std::vector<unsigned char>> newChunks;
                tempPtr = seqAbs;

                for (int p = 0; p < numParts; p++) {
                    int pSize = (p < partSizes.size()) ? partSizes[p] : 0;
                    if (pSize < 264 || tempPtr + pSize > buffer.size()) break;

                    std::vector<unsigned char> chunk(buffer.begin() + tempPtr, buffer.begin() + tempPtr + pSize);

                    const UiEntry* activeEdit = nullptr;
                    for (const auto& ed : edits) {
                        if (ed.partIndex == p) { activeEdit = &ed; break; }
                    }

                    if (activeEdit) {
                        wxString targetText = activeEdit->translatedText.IsEmpty() ? activeEdit->decodedText : activeEdit->translatedText;
                        std::vector<unsigned char> cp1250Text = EncodeCP1250(targetText);
                        int requiredLen = 264 + (int)cp1250Text.size();

                        if (requiredLen > pSize) {
                            chunk.resize(requiredLen, 0);
                            *reinterpret_cast<int*>(chunk.data()) = requiredLen;
                            needsExpansion = true;
                        }

                        std::string audio = activeEdit->audioPath.ToStdString();
                        for (size_t i = 0; i < 64; i++) {
                            chunk[4 + i] = (i < audio.length()) ? audio[i] : 0;
                        }
                        *reinterpret_cast<int*>(&chunk[132]) = activeEdit->animTrigger;

                        for (size_t i = 0; i < cp1250Text.size(); i++) {
                            chunk[264 + i] = cp1250Text[i];
                        }
                        for (size_t i = 264 + cp1250Text.size(); i < chunk.size(); i++) {
                            chunk[i] = 0;
                        }
                    }
                    newChunks.push_back(chunk);
                    tempPtr += pSize;
                }

                if (!needsExpansion) {
                    tempPtr = seqAbs;
                    for (const auto& chunk : newChunks) {
                        std::copy(chunk.begin(), chunk.end(), buffer.begin() + tempPtr);
                        tempPtr += chunk.size();
                    }
                }
                else {
                    size_t newAbsOffset = buffer.size();
                    for (const auto& chunk : newChunks) {
                        buffer.insert(buffer.end(), chunk.begin(), chunk.end());
                    }
                    *reinterpret_cast<int*>(&buffer[entryLoc]) = (int)(newAbsOffset - dataStart);
                }
            }
            else if (isNewInjection) {
                size_t newAbsOffset = buffer.size();
                std::vector<UiEntry> sortedEdits = edits;
                std::sort(sortedEdits.begin(), sortedEdits.end(), [](const UiEntry& a, const UiEntry& b) {
                    return a.partIndex < b.partIndex;
                    });

                for (const auto& ed : sortedEdits) {
                    wxString targetText = ed.translatedText.IsEmpty() ? ed.decodedText : ed.translatedText;
                    std::vector<unsigned char> cp1250Text = EncodeCP1250(targetText);
                    int chunkLen = 264 + (int)cp1250Text.size();

                    size_t chunkAbs = buffer.size();
                    buffer.insert(buffer.end(), 264, 0);
                    *reinterpret_cast<int*>(&buffer[chunkAbs]) = chunkLen;

                    std::string audio = ed.audioPath.ToStdString();
                    for (size_t i = 0; i < audio.length() && i < 63; i++) {
                        buffer[chunkAbs + 4 + i] = audio[i];
                    }
                    *reinterpret_cast<int*>(&buffer[chunkAbs + 132]) = ed.animTrigger;

                    buffer.insert(buffer.end(), cp1250Text.begin(), cp1250Text.end());
                }

                *reinterpret_cast<int*>(&buffer[entryLoc]) = (int)(newAbsOffset - dataStart);
                *reinterpret_cast<int*>(&buffer[entryLoc + 4]) = (int)sortedEdits.size();
            }
        }
    }

    std::ofstream outFile(txfFile, std::ios::binary | std::ios::trunc);
    if (!outFile.is_open()) return false;
    outFile.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    outFile.close();

    return true;
}