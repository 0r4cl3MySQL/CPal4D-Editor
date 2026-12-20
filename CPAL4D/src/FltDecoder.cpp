#include "FltDecoder.h"
#include <fstream>
#include <cstdint>

// Parses a Centauri CPal2D .flt lighting/filter area file:
//   - Text header terminated by "\n\n", padded to a 4-byte boundary, followed by PolyCount (int32)
//   - Interleaved 9-int32 polygon headers and 10-int32 material blocks (tag == 40)
//   - Contiguous vertex table: 6 int32s (24 bytes) per vertex (X, Y, plus 4 engine flag ints)
FltScene FltDecoder::Decode(const std::filesystem::path& filepath) {
    FltScene scene;
    if (!std::filesystem::exists(filepath)) return scene;

    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    std::streamsize size = file.tellg();
    if (size < 24) return scene;
    file.seekg(0, std::ios::beg);

    std::vector<unsigned char> data(size);
    file.read((char*)data.data(), size);

    int32_t* ints = reinterpret_cast<int32_t*>(data.data());
    std::streamsize totalInts = size / 4;

    std::vector<wxColour> fileColors;
    std::vector<int> colorFlags;
    std::vector<FltPolygon> parsedPolys;

    // 1. Locate the "\n\n" header terminator and align to a 4-byte boundary (without skipping null bytes of PolyCount)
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

    size_t idx = (offset / 4);
    if (idx < totalInts) idx++; // Skip PolyCount

    int firstGeomOffset = -1;

    // 2. Parse polygon headers (9 ints) and material blocks (10 ints, tag == 40) up to the geometry table
    while (idx < totalInts - 2) {
        if (firstGeomOffset != -1 && (idx * 4) >= firstGeomOffset) break;

        bool isMaterial = (ints[idx] == 40);
        bool isPolygon = (!isMaterial && ints[idx] >= 1 && ints[idx] <= 999 && idx + 8 < totalInts);

        if (isMaterial) {
            int blockLength = ints[idx + 1];
            unsigned char* c = (unsigned char*)&ints[idx + 2];

            fileColors.push_back(wxColour(c[0], c[1], c[2], c[3]));
            colorFlags.push_back(blockLength);
            idx += 10;
        }
        else if (isPolygon) {
            if (firstGeomOffset == -1) firstGeomOffset = ints[idx + 5];

            FltPolygon flt;
            flt.type = ints[idx];
            flt.unk1 = ints[idx + 1];
            flt.blendMode = ints[idx + 2];
            flt.filterId = ints[idx + 3];
            int pts = ints[idx + 4];
            int offsetIdx = ints[idx + 5] / 4;
            flt.flag = ints[idx + 6];
            flt.unk2 = ints[idx + 7];
            flt.unk3 = ints[idx + 8];

            if (offsetIdx > 0 && offsetIdx + (pts * 6) <= totalInts) {
                for (int p = 0; p < pts; p++) {
                    flt.points.push_back(wxPoint2DDouble(ints[offsetIdx + p * 6], ints[offsetIdx + p * 6 + 1]));
                }
            }
            parsedPolys.push_back(flt);
            idx += 9;
        }
        else {
            break;
        }
    }

    // 3. Pair each polygon with its two material blocks (Block 1 = primary/center, Block 2 = edge)
    for (size_t i = 0; i < parsedPolys.size(); i++) {
        parsedPolys[i].id = i;
        if (i * 2 + 1 < fileColors.size()) {
            parsedPolys[i].colorFlag = colorFlags[i * 2];
            parsedPolys[i].color = fileColors[i * 2];

            parsedPolys[i].colorEdgeFlag = colorFlags[i * 2 + 1];
            parsedPolys[i].colorEdge = fileColors[i * 2 + 1];

            bool hasEdgeColor = (parsedPolys[i].colorEdge.Red() > 0 || parsedPolys[i].colorEdge.Green() > 0 || parsedPolys[i].colorEdge.Blue() > 0);
            parsedPolys[i].isGradient = (parsedPolys[i].colorEdgeFlag == 0 && hasEdgeColor);
        }
        else {
            parsedPolys[i].colorFlag = 16;
            parsedPolys[i].color = wxColour(16, 16, 16, 0);
            parsedPolys[i].colorEdgeFlag = 0;
            parsedPolys[i].colorEdge = wxColour(16, 16, 16, 0);
            parsedPolys[i].isGradient = false;
        }
    }

    scene.polygons = parsedPolys;
    return scene;
}