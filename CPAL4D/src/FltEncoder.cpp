#include "FltEncoder.h"
#include <fstream>
#include <cmath>
#include <map>
#include <array>
#include <algorithm>

// Serializes an FltScene back to disk while preserving the original file header and per-vertex trailing flags.
bool FltEncoder::Encode(const std::string& originalPath, const std::string& savePath, const FltScene& scene) {
    // Sort polygons by type, placing type == 1 last to match engine evaluation order
    FltScene outScene = scene;
    std::sort(outScene.polygons.begin(), outScene.polygons.end(), [](const FltPolygon& a, const FltPolygon& b) {
        if (a.type == 1 && b.type != 1) return false;
        if (b.type == 1 && a.type != 1) return true;
        return a.type < b.type;
        });

    std::ifstream inFile(originalPath, std::ios::binary | std::ios::ate);
    if (!inFile.is_open()) return false;

    std::streamsize size = inFile.tellg();
    if (size < 24) return false;
    inFile.seekg(0, std::ios::beg);

    std::vector< unsigned char > data(size);
    inFile.read((char*)data.data(), size);
    inFile.close();

    int32_t* ints = reinterpret_cast<int32_t*>(data.data());
    std::streamsize totalInts = size / 4;

    std::map<int, std::vector<std::array<int32_t, 4> > > originalGeomFlags;

    // 1. Locate the 4-byte-aligned PolyCount offset right after the "\n\n" header terminator
    size_t offset = 0;
    while (offset < size - 2) {
        if (data[offset] == '\n' && data[offset + 1] == '\n') {
            offset += 2;
            while (offset < size && (data[offset] == ' ' || data[offset] == '\r' || data[offset] == '\n' || data[offset] == '\t')) offset++;
            while (offset % 4 != 0) offset++;
            break;
        }
        offset++;
    }

    size_t headerBytesCount = offset + 4;

    // Handle empty filter scene by writing only the header with PolyCount = 0
    if (outScene.polygons.empty()) {
        std::vector<unsigned char> globalHeader(data.begin(), data.begin() + headerBytesCount);
        int32_t* globals = reinterpret_cast<int32_t*>(globalHeader.data() + offset);
        globals[0] = 0;

        std::ofstream outFile(savePath, std::ios::binary);
        if (!outFile.is_open()) return false;
        outFile.write((char*)globalHeader.data(), globalHeader.size());
        outFile.close();
        return true;
    }

    // 2. Extract original per-vertex trailing flags from the source file
    size_t idx = headerBytesCount / 4;
    int originalPolyCount = 0;
    int firstGeomOffset = -1;

    while (idx < totalInts - 2) {
        if (firstGeomOffset != -1 && (idx * 4) >= firstGeomOffset) break;

        bool isMaterial = (ints[idx] == 40 && (ints[idx + 1] == 16 || ints[idx + 1] == 0));
        bool isPolygon = (!isMaterial && ints[idx] >= 1 && ints[idx] <= 999 && idx + 8 < totalInts);

        if (isPolygon) {
            if (firstGeomOffset == -1) firstGeomOffset = ints[idx + 5];

            int pts = ints[idx + 4];
            int offsetIdx = ints[idx + 5] / 4;

            if (offsetIdx > 0 && offsetIdx + (pts * 6) <= totalInts) {
                std::vector<std::array<int32_t, 4> > geomFlags;
                for (int p = 0; p < pts; p++) {
                    geomFlags.push_back({ ints[offsetIdx + p * 6 + 2], ints[offsetIdx + p * 6 + 3], ints[offsetIdx + p * 6 + 4], ints[offsetIdx + p * 6 + 5] });
                }
                originalGeomFlags[originalPolyCount] = geomFlags;
            }
            idx += 9;
            originalPolyCount++;
        }
        else if (isMaterial) {
            idx += 10;
        }
        else { break; }
    }

    std::vector<unsigned char> globalHeader(data.begin(), data.begin() + headerBytesCount);
    int32_t* globals = reinterpret_cast<int32_t*>(globalHeader.data() + offset);
    globals[0] = static_cast<int32_t>(outScene.polygons.size());

    std::vector<int32_t> outStream;
    std::vector<size_t> polyIndices;
    std::vector<size_t> colorIndices;

    // 3. Emit 9-int32 polygon headers (geometry byte offsets patched in step 5)
    for (size_t i = 0; i < outScene.polygons.size(); i++) {
        const auto& flt = outScene.polygons[i];
        int safeType = flt.type > 0 ? flt.type : 1;

        polyIndices.push_back(outStream.size());
        outStream.push_back(safeType);
        outStream.push_back(flt.unk1 > 0 ? flt.unk1 : 1);
        outStream.push_back(flt.blendMode);
        outStream.push_back(flt.filterId);
        outStream.push_back(static_cast<int32_t>(flt.points.size()));
        outStream.push_back(0); // Placeholder for geometry byte offset
        outStream.push_back(flt.flag);
        outStream.push_back(flt.unk2);
        outStream.push_back(flt.unk3);
    }

    // 4. Emit paired 10-int32 material blocks (Block 1 = primary/center, Block 2 = edge)
    for (size_t i = 0; i < outScene.polygons.size(); i++) {
        const auto& flt = outScene.polygons[i];

        int32_t cData1 = 0, cData2 = 0;
        unsigned char* cPtr1 = (unsigned char*)&cData1;
        cPtr1[0] = flt.color.Red(); cPtr1[1] = flt.color.Green(); cPtr1[2] = flt.color.Blue(); cPtr1[3] = 0;

        unsigned char* cPtr2 = (unsigned char*)&cData2;
        cPtr2[0] = flt.colorEdge.Red(); cPtr2[1] = flt.colorEdge.Green(); cPtr2[2] = flt.colorEdge.Blue(); cPtr2[3] = 0;

        int block1Flag = flt.colorFlag > 0 ? flt.colorFlag : 16;
        int block2Flag = flt.isGradient ? 0 : 16;

        colorIndices.push_back(outStream.size());
        outStream.push_back(40); outStream.push_back(block1Flag); outStream.push_back(cData1);
        for (int j = 0; j < 7; j++) outStream.push_back(0);

        colorIndices.push_back(outStream.size());
        outStream.push_back(40); outStream.push_back(block2Flag); outStream.push_back(cData2);
        for (int j = 0; j < 7; j++) outStream.push_back(0);
    }

    // 5. Patch geometry byte offsets and build the 24-byte-per-vertex geometry buffer
    std::vector<int32_t> outGeom;
    int currentGeomOffset = headerBytesCount + outStream.size() * 4;

    for (size_t i = 0; i < outScene.polygons.size(); i++) {
        const auto& flt = outScene.polygons[i];
        outStream[polyIndices[i] + 5] = currentGeomOffset;
        currentGeomOffset += flt.points.size() * 24;

        auto& flags = originalGeomFlags[flt.id];
        for (size_t p = 0; p < flt.points.size(); p++) {
            outGeom.push_back(static_cast<int32_t>(std::round(flt.points[p].m_x)));
            outGeom.push_back(static_cast<int32_t>(std::round(flt.points[p].m_y)));
            if (p < flags.size()) {
                outGeom.push_back(flags[p][0]); outGeom.push_back(flags[p][1]);
                outGeom.push_back(flags[p][2]); outGeom.push_back(flags[p][3]);
            }
            else {
                outGeom.push_back(0); outGeom.push_back(0); outGeom.push_back(0); outGeom.push_back(0);
            }
        }
    }

    // 6. Write header, headers/materials stream, and vertex geometry to disk
    std::ofstream outFile(savePath, std::ios::binary);
    if (!outFile.is_open()) return false;
    outFile.write((char*)globalHeader.data(), globalHeader.size());
    if (!outStream.empty()) outFile.write((char*)outStream.data(), outStream.size() * 4);
    if (!outGeom.empty()) outFile.write((char*)outGeom.data(), outGeom.size() * 4);
    outFile.close();

    return true;
}