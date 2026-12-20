#include "CbxEncoder.h"
#include <fstream>
#include <cmath>
#include <map>
#include <array>

// Serializes a CbxScene back to disk while preserving untouched engine header parameters
// and per-vertex trailing flags from originalPath (keyed by cbxId).
bool CbxEncoder::Encode(const std::string& originalPath, const std::string& savePath, const CbxScene& scene) {
    if (scene.polygons.empty()) return false;

    std::vector<unsigned char> globalHeader;
    std::map<int, std::vector<int32_t> > originalHeaders;
    std::map<int, std::vector<std::array<int32_t, 4> > > originalFlags;

    // 1. Extract original 36-byte global header, 15-int polygon headers, and per-vertex flags
    std::ifstream inFile(originalPath, std::ios::binary | std::ios::ate);
    if (inFile.is_open()) {
        std::streamsize size = inFile.tellg();
        if (size >= 36) {
            inFile.seekg(0, std::ios::beg);
            std::vector<unsigned char> data(size);
            inFile.read((char*)data.data(), size);

            globalHeader.assign(data.begin(), data.begin() + 36);
            int32_t* ints = reinterpret_cast<int32_t*>(data.data() + 20);
            int origPolyCount = ints[0];

            size_t hdrIdx = 4;
            for (int i = 0; i < origPolyCount; i++) {
                if ((hdrIdx + 15) * 4 + 20 > size) break;
                int cbxId = ints[hdrIdx];
                std::vector<int32_t> header(ints + hdrIdx, ints + hdrIdx + 15);
                originalHeaders[cbxId] = header;
                hdrIdx += 15;
            }

            size_t vIdx = hdrIdx;
            for (int i = 0; i < origPolyCount; i++) {
                int cbxId = reinterpret_cast<int32_t*>(data.data() + 20)[4 + i * 15];
                int vCount = reinterpret_cast<int32_t*>(data.data() + 20)[4 + i * 15 + 14];
                std::vector< std::array< int32_t, 4 > > flags;
                for (int v = 0; v < vCount; v++) {
                    if ((vIdx + 6) * 4 + 20 > size) break;
                    flags.push_back({ ints[vIdx + 2], ints[vIdx + 3], ints[vIdx + 4], ints[vIdx + 5] });
                    vIdx += 6;
                }
                originalFlags[cbxId] = flags;
            }
        }
        inFile.close();
    }

    // 2. Synthesize a default 36-byte global header if no original file was available, or update polyCount
    if (globalHeader.empty()) {
        const char* magic = "CP cboxesfile 2.3\n\n\0";
        globalHeader.assign(magic, magic + 20);
        int32_t defaultGlobals[4] = { static_cast<int32_t>(scene.polygons.size()), 1, 0x00FFFFFF, 0 };
        unsigned char* bytes = reinterpret_cast<unsigned char*>(defaultGlobals);
        globalHeader.insert(globalHeader.end(), bytes, bytes + 16);
    }
    else {
        int32_t* globals = reinterpret_cast<int32_t*>(globalHeader.data() + 20);
        globals[0] = static_cast<int32_t>(scene.polygons.size());
    }

    std::vector<int32_t> outHeaders;
    std::vector<int32_t> outGeom;

    // Geometry starts immediately after the 36-byte global header and all 60-byte polygon headers
    int currentGeomOffset = 36 + (scene.polygons.size() * 60);

    // 3. Rebuild polygon headers (updating byte offset and vertex count) and vertex geometry
    for (const auto& poly : scene.polygons) {
        std::vector<int32_t> header;

        if (originalHeaders.count(poly.cbxId)) {
            header = originalHeaders[poly.cbxId];
            header[5] = poly.flag;
        }
        else {
            // Initialize newly drawn polygons with safe engine defaults
            header.assign(15, 0);
            header[0] = poly.cbxId;
            header[5] = poly.flag;
            for (int i = 6; i <= 11; i++) header[i] = -1;
            header[12] = 0x02;
        }

        header[13] = currentGeomOffset;
        header[14] = static_cast<int32_t>(poly.points.size());

        // Each vertex occupies 24 bytes (6 int32s)
        currentGeomOffset += poly.points.size() * 24;

        outHeaders.insert(outHeaders.end(), header.begin(), header.end());

        auto& flags = originalFlags[poly.cbxId];
        for (size_t i = 0; i < poly.points.size(); i++) {
            outGeom.push_back(static_cast<int32_t>(std::round(poly.points[i].m_x)));
            outGeom.push_back(static_cast<int32_t>(std::round(poly.points[i].m_y)));

            if (i < flags.size()) {
                outGeom.push_back(flags[i][0]);
                outGeom.push_back(flags[i][1]);
                outGeom.push_back(flags[i][2]);
                outGeom.push_back(flags[i][3]);
            }
            else {
                outGeom.push_back(0); outGeom.push_back(0); outGeom.push_back(0); outGeom.push_back(0);
            }
        }
    }

    // 4. Write global header, polygon headers, and vertex buffer to disk
    std::ofstream outFile(savePath, std::ios::binary);
    if (!outFile.is_open()) return false;
    outFile.write((char*)globalHeader.data(), globalHeader.size());
    if (!outHeaders.empty()) outFile.write((char*)outHeaders.data(), outHeaders.size() * 4);
    if (!outGeom.empty()) outFile.write((char*)outGeom.data(), outGeom.size() * 4);
    outFile.close();

    return true;
}