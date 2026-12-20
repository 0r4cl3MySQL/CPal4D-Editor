#include "ResExtractor.h"
#include <fstream>
#include <vector>
#include <iostream>
#include <zlib.h>
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

// Internal directory record parsed from a .res archive.
struct ResFileEntry {
    std::string cleanFilename;
    uint32_t offset;
    uint32_t compSize;
    uint32_t uncompSize;
    uint32_t deltaSize;
};

// Strips non-printable/illegal characters and leading path separators to keep extracted paths safe.
std::string ResExtractor::CleanFilename(const std::string& input) {
    std::string clean;
    const std::string illegalChars = "<>:\"|?*";

    for (unsigned char c : input) {
        if (c >= 32 && c <= 126 && illegalChars.find(c) == std::string::npos) {
            clean += c;
        }
    }

    while (!clean.empty() && (clean[0] == '/' || clean[0] == '\\' || clean[0] == ' ' || clean[0] == '+')) {
        clean.erase(0, 1);
    }
    return clean;
}

// Heuristic check that validates whether a candidate byte offset points to a valid 92-byte .res directory table.
bool ValidateDirectory(std::ifstream& file, uint32_t candidate, uint32_t fileSize, uint32_t fileCount) {
    const uint32_t entrySize = 92;
    if (candidate < 48 || candidate >= fileSize) return false;

    file.seekg(candidate, std::ios::beg);
    uint32_t checks = std::min(fileCount, 5U);
    uint32_t valid = 0;

    for (uint32_t i = 0; i < checks; ++i) {
        std::vector<char> entry(entrySize);
        file.read(entry.data(), entrySize);
        if (file.gcount() < entrySize) return false;

        bool hasNull = false;
        size_t nameLen = 0;
        for (size_t n = 0; n < 64; ++n) {
            if (entry[n] == '\0') {
                hasNull = true;
                nameLen = n;
                break;
            }
        }
        if (!hasNull || nameLen == 0) continue;

        uint32_t printable = 0;
        for (size_t n = 0; n < nameLen; ++n) {
            unsigned char b = entry[n];
            if ((b >= 32 && b <= 126) || b == '\\' || b == '/' || b == '_' || b == '.') {
                printable++;
            }
        }

        if (printable < (nameLen * 0.7f)) continue;
        valid++;
    }

    return valid >= std::min(checks, 3U);
}

// Extracts all files from a Centauri .res archive into outFolder:
//   1. Locates the 92-byte directory table (header offset, end-of-file calculation, or backward scan)
//   2. Parses entries (supporting both standard offset-76 and V17 offset-72 metadata layouts)
//   3. Computes physical delta sizes between consecutive entries as a fallback
//   4. Reads and zlib-decompresses (0x78 header) each file to disk
bool ResExtractor::ExtractArchive(const fs::path& resFilePath, const fs::path& outFolder) {
    try {
        if (!fs::exists(resFilePath)) return false;
        fs::create_directories(outFolder);

        std::ifstream file(resFilePath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) return false;

        std::streamsize fileSize = file.tellg();
        file.seekg(0, std::ios::beg);

        if (fileSize < 48) return false;

        std::vector<char> header(48);
        file.read(header.data(), 48);

        uint32_t rawDir = *reinterpret_cast<uint32_t*>(&header[40]);
        uint32_t fileCount = *reinterpret_cast<uint32_t*>(&header[44]);
        const uint32_t entrySize = 92;

        uint32_t computedOffset = static_cast<uint32_t>(fileSize) - (fileCount * entrySize);
        uint32_t dirOffset = 0;
        bool foundDir = false;

        // 1. Locate and validate the directory table
        if (ValidateDirectory(file, rawDir, static_cast<uint32_t>(fileSize), fileCount)) {
            dirOffset = rawDir;
            foundDir = true;
        }
        else if (ValidateDirectory(file, computedOffset, static_cast<uint32_t>(fileSize), fileCount)) {
            dirOffset = computedOffset;
            foundDir = true;
        }
        else {
            for (uint32_t delta = 0; delta <= 131072; delta += 4) {
                if (computedOffset < delta) break;
                uint32_t candidate = computedOffset - delta;
                if (ValidateDirectory(file, candidate, static_cast<uint32_t>(fileSize), fileCount)) {
                    dirOffset = candidate;
                    foundDir = true;
                    break;
                }
            }
        }

        if (!foundDir) return false;

        // 2. Pass 1: Read directory entries (auto-detecting standard offset-76 vs. V17 offset-72 layout)
        std::vector<ResFileEntry> fileList;
        file.seekg(dirOffset, std::ios::beg);

        for (uint32_t i = 0; i < fileCount; ++i) {
            std::vector<char> entry(entrySize);
            file.read(entry.data(), entrySize);
            if (file.gcount() < entrySize) break;

            size_t actualLen = 0;
            while (actualLen < 64 && entry[actualLen] != '\0') actualLen++;

            std::string rawFilename(entry.data(), actualLen);
            std::string cleanFilename = CleanFilename(rawFilename);
            std::replace(cleanFilename.begin(), cleanFilename.end(), '\\', '/');

            if (cleanFilename.empty()) continue;

            uint32_t offset = 0, compSize = 0, uncompSize = 0;

            uint32_t oldOffset = *reinterpret_cast<const uint32_t*>(entry.data() + 76);
            uint32_t oldComp = *reinterpret_cast<const uint32_t*>(entry.data() + 80);
            uint32_t oldUncomp = *reinterpret_cast<const uint32_t*>(entry.data() + 84);

            if (oldOffset >= 48 && oldOffset < 0xFFFFFFFF && oldComp < 100000000 && oldUncomp < 100000000) {
                offset = oldOffset;
                compSize = oldComp;
                uncompSize = oldUncomp;
            }
            else {
                // V17 layout: metadata shifted left by 4 bytes (offset at 72)
                offset = *reinterpret_cast<const uint32_t*>(entry.data() + 72);
                compSize = *reinterpret_cast<const uint32_t*>(entry.data() + 76);
                uncompSize = *reinterpret_cast<const uint32_t*>(entry.data() + 80);
            }

            if (offset < 48 || offset >= dirOffset) continue;

            fileList.push_back({ cleanFilename, offset, compSize, uncompSize, 0 });
        }

        // 3. Pass 2: Sort by physical offset and compute inter-entry delta sizes
        std::vector<ResFileEntry*> sortedList;
        for (auto& f : fileList) sortedList.push_back(&f);

        std::sort(sortedList.begin(), sortedList.end(), [](ResFileEntry* a, ResFileEntry* b) {
            return a->offset < b->offset;
            });

        for (size_t i = 0; i < sortedList.size(); ++i) {
            uint32_t nextOffset = (i + 1 < sortedList.size()) ? sortedList[i + 1]->offset : dirOffset;
            if (nextOffset <= sortedList[i]->offset || nextOffset > fileSize) nextOffset = static_cast<uint32_t>(fileSize);
            sortedList[i]->deltaSize = nextOffset - sortedList[i]->offset;
        }

        // 4. Pass 3: Read, zlib-decompress if needed, and write each file to disk
        for (const auto& f : fileList) {
            if (f.deltaSize == 0) continue;

            uint32_t sizeToRead = 0;
            if (f.compSize > 0 && f.compSize < 50000000 && (f.offset + f.compSize) <= fileSize) {
                sizeToRead = f.compSize;
            }
            else if (f.uncompSize > 0 && f.uncompSize < 50000000 && (f.offset + f.uncompSize) <= fileSize) {
                sizeToRead = f.uncompSize;
            }
            else if (f.deltaSize > 0 && f.deltaSize < 50000000) {
                sizeToRead = f.deltaSize;
            }

            if (sizeToRead == 0) continue;

            file.seekg(f.offset, std::ios::beg);
            std::vector<unsigned char> fileData(sizeToRead);
            file.read(reinterpret_cast<char*>(fileData.data()), sizeToRead);

            bool isCompressed = (fileData.size() >= 2 && fileData[0] == 0x78 && (fileData[1] == 0x01 || fileData[1] == 0x9c || fileData[1] == 0xda));
            std::vector<unsigned char> finalData;

            if (isCompressed) {
                uint32_t targetRAM = f.uncompSize;

                if (targetRAM == 0 || targetRAM == 0xFFFFFFFF || targetRAM > 150 * 1024 * 1024) {
                    targetRAM = sizeToRead * 8;
                    if (targetRAM > 100 * 1024 * 1024) targetRAM = 100 * 1024 * 1024;
                }

                finalData.resize(targetRAM);
                uLongf destLen = targetRAM;
                int zlibResult = uncompress(finalData.data(), &destLen, fileData.data(), sizeToRead);

                if (zlibResult == Z_OK) {
                    finalData.resize(destLen);
                }
                else if (zlibResult == Z_BUF_ERROR) {
                    targetRAM *= 2;
                    finalData.resize(targetRAM);
                    destLen = targetRAM;
                    if (uncompress(finalData.data(), &destLen, fileData.data(), sizeToRead) == Z_OK) {
                        finalData.resize(destLen);
                    }
                    else {
                        finalData = std::move(fileData);
                    }
                }
                else {
                    finalData = std::move(fileData);
                }
            }
            else {
                finalData = std::move(fileData);
            }

            try {
                fs::path outPath = outFolder / f.cleanFilename;
                if (outPath.has_parent_path() && !fs::exists(outPath.parent_path())) {
                    fs::create_directories(outPath.parent_path());
                }
                std::ofstream outFile(outPath, std::ios::binary);
                if (outFile.is_open()) {
                    outFile.write(reinterpret_cast<const char*>(finalData.data()), finalData.size());
                }
            }
            catch (...) { continue; }
        }

        return true;
    }
    catch (...) {
        return false;
    }
}