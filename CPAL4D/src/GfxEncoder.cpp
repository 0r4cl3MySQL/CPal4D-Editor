#include "GfxEncoder.h"
#include <fstream>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <zlib.h>

// Compresses raw pixel or mask bytes using raw deflate (-15, no zlib header)
// wrapped with a 1-byte engine prefix and an 8-byte footer (CRC32 + uncompressed size).
std::vector<unsigned char> GfxEncoder::CompressWithPrefix(
    const unsigned char* rawData,
    size_t rawSize,
    unsigned char prefixByte
) {
    std::vector<unsigned char> out;
    if (!rawData || rawSize == 0) return out;

    uLongf bound = compressBound(static_cast<uLong>(rawSize));
    out.resize(1 + bound + 8);
    out[0] = prefixByte;

    z_stream strm{};
    strm.next_in = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(rawData));
    strm.avail_in = static_cast<uInt>(rawSize);
    strm.next_out = reinterpret_cast<Bytef*>(out.data() + 1);
    strm.avail_out = static_cast<uInt>(bound);

    // CPal2D expects raw deflate (-15) without a zlib wrapper header
    if (deflateInit2(&strm, Z_BEST_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        return {};
    }

    int ret = deflate(&strm, Z_FINISH);
    deflateEnd(&strm);

    if (ret != Z_STREAM_END && strm.total_out == 0) {
        return {};
    }

    size_t compLen = strm.total_out;

    // Append 8-byte trailer: CRC32 + uncompressed byte length
    uLong crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, rawData, static_cast<uInt>(rawSize));

    uint32_t crc32Footer = static_cast<uint32_t>(crc);
    uint32_t uncompSizeFooter = static_cast<uint32_t>(rawSize);

    std::memcpy(out.data() + 1 + compLen, &crc32Footer, sizeof(uint32_t));
    std::memcpy(out.data() + 1 + compLen + 4, &uncompSizeFooter, sizeof(uint32_t));
    out.resize(1 + compLen + 8);

    return out;
}

bool GfxEncoder::Encode(
    const std::vector<wxImage>& frames,
    const std::filesystem::path& outPath
) {
    return RebuildWithAppendedFrames(std::filesystem::path(), frames, outPath);
}

// Rebuilds a binary "CP gfxdata 2.3" .gfx archive from frames.
// Untouched frames reuse their original compressed streams verbatim from templatePath;
// modified or newly added frames are encoded as bottom-up 4-byte-aligned pixels + top-down alpha mask.
bool GfxEncoder::RebuildWithAppendedFrames(
    const std::filesystem::path& templatePath,
    const std::vector<wxImage>& frames,
    const std::filesystem::path& outPath
) {
    if (frames.empty()) return false;

    // 1. Read template archive into memory to preserve header and untouched frame streams
    std::vector<unsigned char> origData;
    uint32_t origNumFrames = 0;
    uint16_t archiveDefaultBpp = 16; // CPal2D default is 16-bit RGB555

    if (!templatePath.empty() && std::filesystem::exists(templatePath)) {
        std::ifstream in(templatePath, std::ios::binary | std::ios::ate);
        if (in.is_open()) {
            std::streamsize sz = in.tellg();
            in.seekg(0, std::ios::beg);
            if (sz >= 28) {
                origData.resize(static_cast<size_t>(sz));
                in.read(reinterpret_cast<char*>(origData.data()), sz);
                std::memcpy(&origNumFrames, &origData[20], sizeof(uint32_t));
                if (origData.size() >= 28 + 80) {
                    std::memcpy(&archiveDefaultBpp, &origData[28 + 30], sizeof(uint16_t));
                    if (archiveDefaultBpp != 16 && archiveDefaultBpp != 24 && archiveDefaultBpp != 32) {
                        archiveDefaultBpp = 16;
                    }
                }
            }
        }
    }

    // 2. Prepare 28-byte archive header
    unsigned char fileHeader[28] = {
        0x43, 0x50, 0x20, 0x67, 0x66, 0x78, 0x64, 0x61, // "CP gfxda"
        0x74, 0x61, 0x20, 0x32, 0x2E, 0x33, 0x0A, 0x0A, // "ta 2.3\n\n"
        0x00, 0x84, 0x5C, 0x00,                         // "\0" + 3 pad bytes
        0x00, 0x00, 0x00, 0x00,                         // numFrames (+0x14)
        0x01, 0x00, 0x00, 0x00                          // archiveFlags (+0x18)
    };

    if (origData.size() >= 28) {
        std::memcpy(fileHeader, origData.data(), 28);
    }

    uint32_t newNumFrames = static_cast<uint32_t>(frames.size());
    std::memcpy(&fileHeader[20], &newNumFrames, sizeof(uint32_t));

    // 3. Build 80-byte metadata records and compressed payload chunks for each frame
    struct EncodedFrameChunk {
        unsigned char meta[80];
        std::vector<unsigned char> pxStream;
        std::vector<unsigned char> maskStream;
    };

    std::vector<EncodedFrameChunk> encodedFrames;
    encodedFrames.reserve(frames.size());

    for (size_t i = 0; i < frames.size(); ++i) {
        const wxImage& img = frames[i];
        EncodedFrameChunk chunk{};
        std::memset(chunk.meta, 0, 80);

        int32_t ox = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
        int32_t oy = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;
        bool isPixelModified = img.HasOption("GfxPixelsModified") && (img.GetOptionInt("GfxPixelsModified") != 0);

        // Reuse original compressed streams 1:1 when pixels and dimensions are unchanged
        bool reusedOriginalStream = false;
        if (!isPixelModified && i < origNumFrames) {
            size_t metaOff = 28 + i * 80;
            if (metaOff + 80 <= origData.size()) {
                uint32_t origW = 0, origH = 0, origPxSz = 0, origMaskSz = 0, origPtr = 0;
                std::memcpy(&origPxSz, &origData[metaOff + 2], sizeof(uint32_t));
                std::memcpy(&origMaskSz, &origData[metaOff + 6], sizeof(uint32_t));
                std::memcpy(&origPtr, &origData[metaOff + 10], sizeof(uint32_t));
                std::memcpy(&origW, &origData[metaOff + 20], sizeof(uint32_t));
                std::memcpy(&origH, &origData[metaOff + 24], sizeof(uint32_t));

                if (origW == static_cast<uint32_t>(img.GetWidth()) &&
                    origH == static_cast<uint32_t>(img.GetHeight()) &&
                    origPtr + origPxSz <= origData.size())
                {
                    std::memcpy(chunk.meta, &origData[metaOff], 80);
                    chunk.pxStream.assign(&origData[origPtr], &origData[origPtr + origPxSz]);

                    if (origMaskSz > 0 && (origPtr + origPxSz + origMaskSz) <= origData.size()) {
                        chunk.maskStream.assign(
                            &origData[origPtr + origPxSz],
                            &origData[origPtr + origPxSz + origMaskSz]
                        );
                    }

                    std::memcpy(&chunk.meta[68], &ox, sizeof(int32_t));
                    std::memcpy(&chunk.meta[72], &oy, sizeof(int32_t));
                    reusedOriginalStream = true;
                }
            }
        }

        // Encode modified or newly appended frames from scratch
        if (!reusedOriginalStream) {
            uint32_t w = static_cast<uint32_t>(std::max(1, img.GetWidth()));
            uint32_t h = static_cast<uint32_t>(std::max(1, img.GetHeight()));

            uint16_t bpp = img.HasOption("BPP") ? static_cast<uint16_t>(img.GetOptionInt("BPP")) : archiveDefaultBpp;
            if (bpp != 16 && bpp != 24 && bpp != 32) bpp = 16;

            int bytesPerPixel = bpp / 8;
            int winStride = ((static_cast<int>(w) * bytesPerPixel) + 3) & ~3;
            uint32_t uncompPxSize = static_cast<uint32_t>(winStride * h);

            std::vector<unsigned char> rawPixels(uncompPxSize, 0);
            const unsigned char* rgbData = img.GetData();

            if (rgbData) {
                // Pack pixels bottom-up with 4-byte row alignment
                for (uint32_t y = 0; y < h; ++y) {
                    uint32_t srcY = h - 1 - y;
                    for (uint32_t x = 0; x < w; ++x) {
                        size_t srcIdx = (static_cast<size_t>(srcY) * w + x) * 3;
                        unsigned char r = rgbData[srcIdx + 0];
                        unsigned char g = rgbData[srcIdx + 1];
                        unsigned char b = rgbData[srcIdx + 2];

                        size_t dstIdx = (static_cast<size_t>(y) * winStride) + (x * bytesPerPixel);
                        if (bpp == 16) {
                            uint16_t p16 = static_cast<uint16_t>(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
                            rawPixels[dstIdx + 0] = static_cast<unsigned char>(p16 & 0xFF);
                            rawPixels[dstIdx + 1] = static_cast<unsigned char>((p16 >> 8) & 0xFF);
                        }
                        else {
                            rawPixels[dstIdx + 0] = b;
                            rawPixels[dstIdx + 1] = g;
                            rawPixels[dstIdx + 2] = r;
                            if (bpp == 32) {
                                rawPixels[dstIdx + 3] = img.HasAlpha() ? img.GetAlpha(x, srcY) : 255;
                            }
                        }
                    }
                }
            }

            chunk.pxStream = CompressWithPrefix(rawPixels.data(), rawPixels.size(), 0x00);

            // Pack 8-bit alpha mask strictly top-down without row padding
            uint32_t hasMaskFlag = img.HasAlpha() ? 1 : 0;
            if (hasMaskFlag && img.GetAlpha()) {
                const unsigned char* alphaData = img.GetAlpha();
                std::vector<unsigned char> rawMask(static_cast<size_t>(w) * h, 255);

                for (uint32_t y = 0; y < h; ++y) {
                    for (uint32_t x = 0; x < w; ++x) {
                        rawMask[static_cast<size_t>(y) * w + x] = alphaData[static_cast<size_t>(y) * w + x];
                    }
                }
                chunk.maskStream = CompressWithPrefix(rawMask.data(), rawMask.size(), 0x00);
            }

            // Populate 80-byte frame metadata record (BITMAPINFOHEADER + CPal2D fields)
            uint16_t compMethod = 0x006B;
            uint32_t pxCompSize = static_cast<uint32_t>(chunk.pxStream.size());
            uint32_t maskCompSize = static_cast<uint32_t>(chunk.maskStream.size());
            uint16_t padCd = 0xCDCD;
            uint32_t biSize = 40;
            uint16_t biPlanes = 1;
            uint32_t biComp = 0;
            int32_t pels = 2880;
            int32_t colorKey = -1;

            std::memcpy(&chunk.meta[0], &compMethod, sizeof(uint16_t));
            std::memcpy(&chunk.meta[2], &pxCompSize, sizeof(uint32_t));
            std::memcpy(&chunk.meta[6], &maskCompSize, sizeof(uint32_t));
            std::memcpy(&chunk.meta[14], &padCd, sizeof(uint16_t));
            std::memcpy(&chunk.meta[16], &biSize, sizeof(uint32_t));
            std::memcpy(&chunk.meta[20], &w, sizeof(uint32_t));
            std::memcpy(&chunk.meta[24], &h, sizeof(uint32_t));
            std::memcpy(&chunk.meta[28], &biPlanes, sizeof(uint16_t));
            std::memcpy(&chunk.meta[30], &bpp, sizeof(uint16_t));
            std::memcpy(&chunk.meta[32], &biComp, sizeof(uint32_t));
            std::memcpy(&chunk.meta[36], &uncompPxSize, sizeof(uint32_t));
            std::memcpy(&chunk.meta[40], &pels, sizeof(int32_t));
            std::memcpy(&chunk.meta[44], &pels, sizeof(int32_t));
            std::memcpy(&chunk.meta[64], &colorKey, sizeof(int32_t));
            std::memcpy(&chunk.meta[68], &ox, sizeof(int32_t));
            std::memcpy(&chunk.meta[72], &oy, sizeof(int32_t));
            std::memcpy(&chunk.meta[76], &hasMaskFlag, sizeof(uint32_t));
        }

        encodedFrames.push_back(std::move(chunk));
    }

    // 4. Patch sequential stream byte offsets into each frame's metadata header
    uint32_t runningPtr = 28 + static_cast<uint32_t>(encodedFrames.size()) * 80;
    for (auto& ef : encodedFrames) {
        uint32_t pxSz = static_cast<uint32_t>(ef.pxStream.size());
        uint32_t maskSz = static_cast<uint32_t>(ef.maskStream.size());
        std::memcpy(&ef.meta[2], &pxSz, sizeof(uint32_t));
        std::memcpy(&ef.meta[6], &maskSz, sizeof(uint32_t));
        std::memcpy(&ef.meta[10], &runningPtr, sizeof(uint32_t));
        runningPtr += pxSz + maskSz;
    }

    // 5. Write header, metadata table, and compressed payloads to disk
    if (outPath.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(outPath.parent_path(), ec);
    }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out.write(reinterpret_cast<const char*>(fileHeader), 28);
    for (const auto& ef : encodedFrames) {
        out.write(reinterpret_cast<const char*>(ef.meta), 80);
    }
    for (const auto& ef : encodedFrames) {
        if (!ef.pxStream.empty()) out.write(reinterpret_cast<const char*>(ef.pxStream.data()), ef.pxStream.size());
        if (!ef.maskStream.empty()) out.write(reinterpret_cast<const char*>(ef.maskStream.data()), ef.maskStream.size());
    }

    return out.good();
}