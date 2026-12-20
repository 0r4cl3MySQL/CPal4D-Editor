#include "PthDecoder.h"
#include <fstream>
#include <cmath>

bool PthDecoder::IsValidPathVertex(const std::vector<int32_t>& ints, size_t i) {
    return true;
}

// Parses a Centauri CPal2D .pth navigation mesh file:
//   - Text header terminated by "\n\n" and padded to 4-byte alignment
//   - int32[0] = unknown flag, int32[1] = totalPaths
//   - totalPaths x 35-int32 path headers (index 5 = contourCount, index 6 = geometry byte offset)
//   - Per-path geometry: contourCount int32 vertex counts followed by 6-int32 vertex records (x, y, 4 flags)
PthScene PthDecoder::Decode(const std::filesystem::path& filepath) {
    PthScene scene;

    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    std::streamsize size = file.tellg();
    if (size < 32) return scene;
    file.seekg(0, std::ios::beg);

    std::vector<unsigned char> data(size);
    file.read((char*)data.data(), size);

    // 1. Locate end of text header and align to 4-byte boundary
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

    if (offset >= size) return scene;
    scene.rawHeaderBytes.assign(data.begin(), data.begin() + offset);

    std::vector<int32_t> ints;
    while (offset + 4 <= size) {
        ints.push_back(*reinterpret_cast<int32_t*>(&data[offset]));
        offset += 4;
    }
    scene.rawInts = ints;
    if (ints.size() < 2) return scene;

    int totalPaths = ints[1];
    if (totalPaths <= 0 || totalPaths > 10000 || 2 + (totalPaths * 35) > ints.size()) return scene;

    // 2. Decode each 35-int32 path header and its referenced contour geometry
    scene.isFixedPoint = false;
    bool fixedPointChecked = false;
    int maxDataIndex = 2 + (totalPaths * 35);

    wxColour pathColors[] = { wxColour(50, 255, 100), wxColour(50, 255, 255), wxColour(255, 100, 255) };

    for (int p = 0; p < totalPaths; p++) {
        PthPath path;
        path.id = p;
        path.isVisible = true;

        int base = 2 + (p * 35);
        path.pathHeader.assign(ints.begin() + base, ints.begin() + base + 35);

        int contourCount = ints[base + 5];
        int byteOffset = ints[base + 6];

        if (contourCount > 0 && byteOffset >= scene.rawHeaderBytes.size()) {
            int dataIdx = (byteOffset - scene.rawHeaderBytes.size()) / 4;

            std::vector<int> polySizes;
            for (int c = 0; c < contourCount; c++) {
                if (dataIdx + c < ints.size()) {
                    polySizes.push_back(ints[dataIdx + c]);
                }
            }

            int ptIdx = dataIdx + contourCount;

            // Detect 16.16 fixed-point coordinates on the first vertex
            if (!fixedPointChecked && !polySizes.empty() && polySizes[0] > 0 && ptIdx < ints.size()) {
                if (std::abs(ints[ptIdx]) > 100000) scene.isFixedPoint = true;
                fixedPointChecked = true;
            }

            for (int polySize : polySizes) {
                std::vector<wxPoint2DDouble> contour;
                std::vector<std::array<int32_t, 4>> contourFlags;

                for (int v = 0; v < polySize; v++) {
                    if (ptIdx + 5 >= ints.size()) break;

                    double rawX = static_cast<double>(ints[ptIdx]);
                    double rawY = static_cast<double>(ints[ptIdx + 1]);

                    double x = scene.isFixedPoint ? std::round(rawX / 65536.0) : rawX;
                    double y = scene.isFixedPoint ? std::round(rawY / 65536.0) : rawY;

                    contour.push_back(wxPoint2DDouble(x, y));
                    contourFlags.push_back({ ints[ptIdx + 2], ints[ptIdx + 3], ints[ptIdx + 4], ints[ptIdx + 5] });

                    ptIdx += 6;
                }
                path.contours.push_back(contour);
                path.flags.push_back(contourFlags);
            }
            if (ptIdx > maxDataIndex) maxDataIndex = ptIdx;
        }

        path.hasSizePrefixes = true;
        path.color = pathColors[p % 3];
        scene.paths.push_back(path);
    }

    scene.rawIntsPathsEnd = maxDataIndex;
    return scene;
}