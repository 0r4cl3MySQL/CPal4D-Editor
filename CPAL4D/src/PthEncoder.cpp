#include "PthEncoder.h"
#include "PthDecoder.h"
#include <fstream>
#include <cmath>
#include <vector>

// Rebuilds the binary .pth file by updating each path's 35-int32 header (contour count, extra-data offset,
// geometry offset, and type copy at index 34), appending extra blocks and vertex arrays, and preserving
// any trailing data past rawIntsPathsEnd from originalPath.
bool PthEncoder::Encode(const std::string& originalPath, const std::string& savePath, const PthScene& scene) {
    if (scene.rawHeaderBytes.empty() || scene.paths.empty()) return false;

    PthScene oldScene = PthDecoder::Decode(originalPath);
    if (oldScene.rawInts.empty() || oldScene.paths.empty()) return false;

    int totalPaths = static_cast<int>(scene.paths.size());
    std::vector<int32_t> outHeaders;
    std::vector<int32_t> outGeom;

    int currentByteOffset = scene.rawHeaderBytes.size() + 8 + (totalPaths * 35 * 4);

    for (int p = 0; p < totalPaths; p++) {
        const auto& path = scene.paths[p];
        std::vector<int32_t> hdrChunk = path.pathHeader;

        // Preserve any extra 20-byte data blocks referenced by header indices 32 (count) and 33 (offset)
        int extraCount = (hdrChunk.size() > 32) ? hdrChunk[32] : 0;
        int extraOldOffset = (hdrChunk.size() > 33) ? hdrChunk[33] : 0;
        std::vector<int32_t> extraBlock;

        if (extraCount > 0 && extraOldOffset > 0) {
            int intOffset = (extraOldOffset - scene.rawHeaderBytes.size()) / 4;
            int intLength = (extraCount * 20) / 4;
            if (intOffset >= 0 && intOffset + intLength <= oldScene.rawInts.size()) {
                extraBlock.assign(oldScene.rawInts.begin() + intOffset, oldScene.rawInts.begin() + intOffset + intLength);
            }
        }

        if (hdrChunk.size() >= 7) {
            hdrChunk[5] = path.contours.size();

            if (hdrChunk.size() > 33) {
                hdrChunk[33] = currentByteOffset;
                if (extraCount > 0) {
                    currentByteOffset += extraBlock.size() * 4;
                }
            }

            hdrChunk[6] = currentByteOffset;

            if (hdrChunk.size() > 34) {
                hdrChunk[34] = hdrChunk[1];
            }
        }

        outHeaders.insert(outHeaders.end(), hdrChunk.begin(), hdrChunk.end());

        // 1. Append extra data block
        outGeom.insert(outGeom.end(), extraBlock.begin(), extraBlock.end());

        // 2. Append contour vertex counts
        int geomInts = 0;
        for (size_t c = 0; c < path.contours.size(); c++) {
            outGeom.push_back(static_cast<int32_t>(path.contours[c].size()));
            geomInts++;
        }

        // 3. Append 6-int32 vertex records (x, y, 4 flags)
        for (size_t c = 0; c < path.contours.size(); c++) {
            for (size_t v = 0; v < path.contours[c].size(); v++) {
                const auto& pt = path.contours[c][v];

                outGeom.push_back(scene.isFixedPoint ? static_cast<int32_t>(std::round(pt.m_x * 65536.0)) : static_cast<int32_t>(std::round(pt.m_x)));
                outGeom.push_back(scene.isFixedPoint ? static_cast<int32_t>(std::round(pt.m_y * 65536.0)) : static_cast<int32_t>(std::round(pt.m_y)));

                if (c < path.flags.size() && v < path.flags[c].size()) {
                    outGeom.push_back(path.flags[c][v][0]); outGeom.push_back(path.flags[c][v][1]);
                    outGeom.push_back(path.flags[c][v][2]); outGeom.push_back(path.flags[c][v][3]);
                }
                else {
                    outGeom.push_back(0); outGeom.push_back(0); outGeom.push_back(0); outGeom.push_back(0);
                }
                geomInts += 6;
            }
        }
        currentByteOffset += geomInts * 4;
    }

    std::vector<int32_t> finalInts;
    finalInts.push_back(oldScene.rawInts[0]);
    finalInts.push_back(totalPaths);
    finalInts.insert(finalInts.end(), outHeaders.begin(), outHeaders.end());
    finalInts.insert(finalInts.end(), outGeom.begin(), outGeom.end());

    if (oldScene.rawIntsPathsEnd > 0 && oldScene.rawIntsPathsEnd < oldScene.rawInts.size()) {
        finalInts.insert(finalInts.end(), oldScene.rawInts.begin() + oldScene.rawIntsPathsEnd, oldScene.rawInts.end());
    }

    std::ofstream outFile(savePath, std::ios::binary);
    if (!outFile.is_open()) return false;
    outFile.write((char*)scene.rawHeaderBytes.data(), scene.rawHeaderBytes.size());
    outFile.write((char*)finalInts.data(), finalInts.size() * 4);
    outFile.close();

    return true;
}