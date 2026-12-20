#include "CbxDecoder.h"
#include <fstream>
#include <vector>

// Parses a Centauri CPal2D .cbx collision file:
//   [0x00..0x13] 20-byte file magic ("CP cboxesfile 2.3\n\n\0")
//   [0x14..0x23] 4 global int32s (ints[0] = polygon count)
//   [0x24..    ] polyCount x 15-int32 polygon headers (60 bytes each: trueId at +0, flag at +5, vCount at +14)
//   [geom..EOF ] Contiguous vertex table: 6 int32s (24 bytes) per vertex (x, y, plus 4 engine flag ints)
CbxScene CbxDecoder::Decode(const std::filesystem::path& filepath) {
    CbxScene scene;
    if (!std::filesystem::exists(filepath)) return scene;

    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    std::streamsize size = file.tellg();
    if (size < 36) return scene;
    file.seekg(0, std::ios::beg);

    std::vector<unsigned char> data(size);
    file.read((char*)data.data(), size);

    // Read all 32-bit integers following the 20-byte header magic
    size_t offset = 20;
    std::vector< int32_t > ints;
    while (offset + 4 <= size) {
        ints.push_back(*reinterpret_cast<int32_t*>(&data[offset]));
        offset += 4;
    }

    if (ints.empty()) return scene;
    int polyCount = ints[0];

    if (polyCount > 0 && polyCount < 5000) {
        size_t headerIdx = 4;

        struct PolyHeader { int trueId; int vCount; int flag; };
        std::vector<PolyHeader> polyHeaders;

        // 1. Read 15-int32 header blocks for each collision polygon
        for (int i = 0; i < polyCount; i++) {
            if (headerIdx + 14 >= ints.size()) break;

            PolyHeader header;
            header.trueId = ints[headerIdx];
            header.flag = ints[headerIdx + 5];
            header.vCount = ints[headerIdx + 14];

            polyHeaders.push_back(header);
            headerIdx += 15;
        }

        // 2. Read sequential vertex geometry (6 int32s per vertex; first two are X and Y)
        size_t vertexIdx = headerIdx;
        wxColour palette[] = {
            wxColour(255, 50, 50), wxColour(50, 255, 50), wxColour(50, 150, 255),
            wxColour(255, 255, 50), wxColour(255, 50, 255), wxColour(50, 255, 255), wxColour(255, 150, 50)
        };

        int polyId = 0;
        int colorIndex = 0;
        for (const auto& header : polyHeaders) {
            CbxPolygon poly;
            poly.id = polyId++;
            poly.cbxId = header.trueId;
            poly.flag = header.flag;
            poly.color = palette[colorIndex % 7];
            colorIndex++;

            for (int j = 0; j < header.vCount; j++) {
                if (vertexIdx + 1 >= ints.size()) break;

                double x = ints[vertexIdx];
                double y = ints[vertexIdx + 1];
                poly.points.push_back(wxPoint2DDouble(x, y));
                vertexIdx += 6;
            }

            if (poly.points.size() >= 3) scene.polygons.push_back(poly);
        }
    }
    return scene;
}