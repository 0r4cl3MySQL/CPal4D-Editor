#include "ResPacker.h"
#include <fstream>
#include <iostream>
#include <zlib.h>
#include <algorithm>
#include <set>
#include <cstring>

namespace fs = std::filesystem;

// Internal directory record preserved from the original .res archive during repacking.
struct PackEntry {
    std::string cleanName;
    std::vector<char> fnameBytes;
    std::vector<char> filetime;
    std::vector<char> spacer;
    uint32_t origOffset;
    uint32_t origCompSize;
    uint32_t origUncompSize;
    uint32_t origCrc;
};

std::string ResPacker::CleanFilename(const std::string& input) {
    std::string clean;
    const std::string illegalChars = "<>:\"|?*";
    for (unsigned char c : input) {
        if (c >= 32 && c <= 126 && illegalChars.find(c) == std::string::npos) clean += c;
    }
    while (!clean.empty() && (clean[0] == '/' || clean[0] == '\\' || clean[0] == ' ' || clean[0] == '+')) {
        clean.erase(0, 1);
    }
    return clean;
}

// Rebuilds origResPath into outputResPath:
//   - Preserves the 48-byte header and any hidden pre-data between offset 48 and the first file
//   - Replaces any entry found in editedFolder (stored uncompressed with inverted CRC32)
//   - Appends brand-new files from editedFolder (routing music/ and dabing/ to speech.res, others to cdromek.res)
//   - Rewrites the directory table and updates header fileCount (and dirOffset when valid in the original)
bool ResPacker::PackArchive(const fs::path& origResPath, const fs::path& editedFolder, const fs::path& outputResPath, const std::string& cdrIssue, std::function<bool(int, int, const std::string&)> progressCb) {
    (void)cdrIssue;
    if (!fs::exists(origResPath)) return false;

    if (outputResPath.has_parent_path() && !fs::exists(outputResPath.parent_path())) {
        fs::create_directories(outputResPath.parent_path());
    }

    std::ifstream fOrig(origResPath, std::ios::binary | std::ios::ate);
    if (!fOrig.is_open()) return false;

    std::streamsize fileSize = fOrig.tellg();
    fOrig.seekg(0, std::ios::beg);

    if (fileSize < 52) return false;

    std::vector<char> header(48);
    fOrig.read(header.data(), 48);

    uint32_t rawDirOffset = *reinterpret_cast<uint32_t*>(&header[40]);
    uint32_t fileCount = *reinterpret_cast<uint32_t*>(&header[44]);

    if (fileCount == 0 || fileCount > 500000) return false;

    uint32_t dirOffset = rawDirOffset;
    uint32_t entrySize = 92;

    // 1. Detect directory offset and entry stride (supports standard and V17/CDR-38 end-of-file layouts)
    auto checkCandidateSize = [&](uint32_t testSize) -> bool {
        if (fileSize < (std::streamsize)(fileCount * testSize + 48)) return false;
        uint32_t testOffset = static_cast<uint32_t>(fileSize) - (fileCount * testSize);
        if (testOffset < 48) return false;

        fOrig.clear();
        fOrig.seekg(testOffset, std::ios::beg);
        uint32_t checks = std::min(fileCount, 5U);

        for (uint32_t i = 0; i < checks; ++i) {
            std::vector<char> entry(testSize);
            fOrig.read(entry.data(), testSize);
            if (fOrig.gcount() < testSize) return false;
            if (testSize < 27) return false;

            uint32_t offset = *reinterpret_cast<uint32_t*>(&entry[testSize - 16]);
            if (offset < 48 || offset >= testOffset) return false;

            bool hasNull = false;
            size_t nameLen = 0;
            for (size_t n = 0; n < testSize - 27 && n < 64; ++n) {
                if (entry[n] == '\0') { hasNull = true; nameLen = n; break; }
            }
            if (!hasNull || nameLen == 0) return false;

            uint32_t printable = 0;
            for (size_t n = 0; n < nameLen; ++n) {
                unsigned char b = static_cast<unsigned char>(entry[n]);
                if ((b >= 32 && b <= 126) || b == '\\' || b == '/' || b == '_' || b == '.') {
                    printable++;
                }
            }
            if (printable < nameLen) return false;
        }
        entrySize = testSize;
        dirOffset = testOffset;
        return true;
        };

    bool dirValidAtHeaderOffset = false;
    if (dirOffset >= 48 && dirOffset < fileSize) {
        uint32_t dirLen = static_cast<uint32_t>(fileSize) - dirOffset;
        if (fileCount > 0 && dirLen == fileCount * 92) {
            dirValidAtHeaderOffset = true;
            entrySize = 92;
        }
    }

    if (!dirValidAtHeaderOffset) {
        bool found = false;
        if (checkCandidateSize(92)) {
            found = true;
        }
        else {
            for (uint32_t testSize = 60; testSize <= 512; ++testSize) {
                if (testSize == 92) continue;
                if (checkCandidateSize(testSize)) {
                    found = true;
                    break;
                }
            }
        }
        if (!found) return false;
    }

    // 2. Parse existing directory entries and locate the earliest file offset
    fOrig.clear();
    fOrig.seekg(dirOffset, std::ios::beg);
    std::vector<PackEntry> originalEntries;
    uint32_t minFileOffset = 0xFFFFFFFF;

    for (uint32_t i = 0; i < fileCount; ++i) {
        std::vector<char> entryData(entrySize);
        fOrig.read(entryData.data(), entrySize);

        PackEntry pEntry;
        pEntry.fnameBytes.assign(entryData.begin(), entryData.end() - 27);
        pEntry.filetime.assign(entryData.end() - 27, entryData.end() - 19);
        pEntry.spacer.assign(entryData.end() - 19, entryData.end() - 16);

        pEntry.origOffset = *reinterpret_cast<uint32_t*>(&entryData[entrySize - 16]);
        pEntry.origCompSize = *reinterpret_cast<uint32_t*>(&entryData[entrySize - 12]);
        pEntry.origUncompSize = *reinterpret_cast<uint32_t*>(&entryData[entrySize - 8]);
        pEntry.origCrc = *reinterpret_cast<uint32_t*>(&entryData[entrySize - 4]);

        size_t nullPos = 0;
        while (nullPos < pEntry.fnameBytes.size() && pEntry.fnameBytes[nullPos] != '\0') nullPos++;
        pEntry.cleanName = CleanFilename(std::string(pEntry.fnameBytes.begin(), pEntry.fnameBytes.begin() + nullPos));

        if (pEntry.origOffset >= 48 && pEntry.origOffset < minFileOffset) {
            minFileOffset = pEntry.origOffset;
        }
        originalEntries.push_back(pEntry);
    }

    // 3. Preserve any hidden global bytes between header (48) and minFileOffset (e.g. V17 bytes 48..51)
    if (minFileOffset == 0xFFFFFFFF || minFileOffset < 48) minFileOffset = 48;
    std::vector<char> preData(minFileOffset - 48);
    if (!preData.empty()) {
        fOrig.clear();
        fOrig.seekg(48, std::ios::beg);
        fOrig.read(preData.data(), preData.size());
    }

    // 4. Write output header and pre-data
    std::ofstream fOut(outputResPath, std::ios::binary | std::ios::trunc);
    if (!fOut.is_open()) return false;

    fOut.write(header.data(), 48);
    if (!preData.empty()) fOut.write(preData.data(), preData.size());

    // 5. Copy untouched entries verbatim and inject modified files from editedFolder
    std::vector<std::vector<char>> newDirectory;
    std::set<std::string> packedLowerPaths;
    int currentFileIndex = 0;

    auto toLower = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
        };

    for (auto& entry : originalEntries) {
        currentFileIndex++;

        if (progressCb) {
            if (!progressCb(currentFileIndex, fileCount, entry.cleanName)) {
                fOut.close(); fOrig.close(); fs::remove(outputResPath); return false;
            }
        }

        std::string normName = entry.cleanName;
        std::replace(normName.begin(), normName.end(), '\\', '/');
        packedLowerPaths.insert(toLower(normName));

        fs::path modPath = editedFolder / normName;
        if (!fs::exists(modPath)) {
            modPath = editedFolder / entry.cleanName;
        }

        uint32_t newOffset = static_cast<uint32_t>(fOut.tellp());
        uint32_t compSize, uncompSize, crcVal;

        if (fs::exists(modPath) && fs::is_regular_file(modPath)) {
            std::ifstream fMod(modPath, std::ios::binary | std::ios::ate);
            std::streamsize modSize = fMod.tellg();
            fMod.seekg(0, std::ios::beg);

            std::vector<char> modData(static_cast<size_t>(modSize));
            if (modSize > 0) fMod.read(modData.data(), modSize);

            uLong standard_crc = crc32(0L, Z_NULL, 0);
            if (modSize > 0) {
                standard_crc = crc32(standard_crc, reinterpret_cast<const Bytef*>(modData.data()), static_cast<uInt>(modSize));
                fOut.write(modData.data(), modSize);
            }

            compSize = static_cast<uint32_t>(modSize);
            uncompSize = static_cast<uint32_t>(modSize);
            crcVal = (~standard_crc) & 0xFFFFFFFF;
        }
        else {
            uint32_t sizeToRead = (entry.origCompSize > 0) ? entry.origCompSize : entry.origUncompSize;
            if (sizeToRead > fileSize) sizeToRead = 0;

            fOrig.clear();
            fOrig.seekg(entry.origOffset, std::ios::beg);
            std::vector<char> origData(sizeToRead);
            if (sizeToRead > 0) {
                fOrig.read(origData.data(), sizeToRead);
                fOut.write(origData.data(), sizeToRead);
            }

            compSize = entry.origCompSize;
            uncompSize = entry.origUncompSize;
            crcVal = entry.origCrc;
        }

        std::vector<char> newEntry;
        newEntry.insert(newEntry.end(), entry.fnameBytes.begin(), entry.fnameBytes.end());
        newEntry.insert(newEntry.end(), entry.filetime.begin(), entry.filetime.end());
        newEntry.insert(newEntry.end(), entry.spacer.begin(), entry.spacer.end());

        char intsField[16];
        *reinterpret_cast<uint32_t*>(&intsField[0]) = newOffset;
        *reinterpret_cast<uint32_t*>(&intsField[4]) = compSize;
        *reinterpret_cast<uint32_t*>(&intsField[8]) = uncompSize;
        *reinterpret_cast<uint32_t*>(&intsField[12]) = crcVal;

        newEntry.insert(newEntry.end(), intsField, intsField + 16);
        newDirectory.push_back(newEntry);
    }

    // 5B. Append brand-new files from editedFolder (skipping patch archives)
    std::string archiveName = toLower(origResPath.filename().string());
    bool isPatchArchive = (archiveName.rfind("patch", 0) == 0);
    if (!isPatchArchive && fs::exists(editedFolder) && fs::is_directory(editedFolder)) {
        bool isSpeechArchive = (archiveName == "speech.res");

        for (const auto& dirEntry : fs::recursive_directory_iterator(editedFolder)) {
            if (!dirEntry.is_regular_file()) continue;

            std::string relSlash = fs::relative(dirEntry.path(), editedFolder).generic_string();
            std::string lowerRel = toLower(relSlash);

            if (packedLowerPaths.count(lowerRel)) continue;

            // Route music/ and dabing/ to speech.res; everything else (including sounds/) to cdromek.res
            bool belongsToSpeech = (lowerRel.rfind("music/", 0) == 0 || lowerRel.rfind("dabing/", 0) == 0);
            if (isSpeechArchive != belongsToSpeech) continue;

            std::ifstream fNew(dirEntry.path(), std::ios::binary | std::ios::ate);
            if (!fNew.is_open()) continue;

            std::streamsize newSize = fNew.tellg();
            fNew.seekg(0, std::ios::beg);

            std::vector<char> newData(static_cast<size_t>(newSize));
            if (newSize > 0) fNew.read(newData.data(), newSize);

            uint32_t newOffset = static_cast<uint32_t>(fOut.tellp());
            if (newSize > 0) fOut.write(newData.data(), newSize);

            uLong standard_crc = crc32(0L, Z_NULL, 0);
            if (newSize > 0) {
                standard_crc = crc32(standard_crc, reinterpret_cast<const Bytef*>(newData.data()), static_cast<uInt>(newSize));
            }
            uint32_t compSize = static_cast<uint32_t>(newSize);
            uint32_t uncompSize = static_cast<uint32_t>(newSize);
            uint32_t crcVal = (~standard_crc) & 0xFFFFFFFF;

            std::string resPathName = relSlash;
            std::replace(resPathName.begin(), resPathName.end(), '/', '\\');

            std::vector<char> fnameBytes(entrySize - 27, '\0');
            size_t copyLen = std::min(resPathName.size(), fnameBytes.size() - 1);
            std::memcpy(fnameBytes.data(), resPathName.data(), copyLen);

            std::vector<char> filetime = !originalEntries.empty() ? originalEntries[0].filetime : std::vector<char>(8, 0);
            std::vector<char> spacer = !originalEntries.empty() ? originalEntries[0].spacer : std::vector<char>(3, 0);

            std::vector<char> newEntry;
            newEntry.insert(newEntry.end(), fnameBytes.begin(), fnameBytes.end());
            newEntry.insert(newEntry.end(), filetime.begin(), filetime.end());
            newEntry.insert(newEntry.end(), spacer.begin(), spacer.end());

            char intsField[16];
            *reinterpret_cast<uint32_t*>(&intsField[0]) = newOffset;
            *reinterpret_cast<uint32_t*>(&intsField[4]) = compSize;
            *reinterpret_cast<uint32_t*>(&intsField[8]) = uncompSize;
            *reinterpret_cast<uint32_t*>(&intsField[12]) = crcVal;

            newEntry.insert(newEntry.end(), intsField, intsField + 16);
            newDirectory.push_back(newEntry);
        }
    }

    // 6. Write rebuilt directory table and patch header counts/offsets
    uint32_t newDirOffset = static_cast<uint32_t>(fOut.tellp());
    for (const auto& d : newDirectory) {
        fOut.write(d.data(), d.size());
    }

    uint32_t newFileCount = static_cast<uint32_t>(newDirectory.size());
    fOut.seekp(44, std::ios::beg);
    fOut.write(reinterpret_cast<const char*>(&newFileCount), sizeof(uint32_t));

    if (dirValidAtHeaderOffset) {
        fOut.seekp(40, std::ios::beg);
        fOut.write(reinterpret_cast<const char*>(&newDirOffset), sizeof(uint32_t));
    }

    fOut.close();
    fOrig.close();
    return true;
}