#include "GfxDecoder.h"
#include <fstream>
#include <iostream>
#include <zlib.h>
#include <algorithm>

// Decompresses a CPal2D stream (skipping the 1-byte prefix), trying raw deflate (-15)
// then standard zlib (15), with a raw-copy fallback if the stream is uncompressed.
std::vector<unsigned char> GfxDecoder::SafeDecompress(const unsigned char* data, size_t compSize, size_t uncompHint) {
    std::vector<unsigned char> outData;
    if (compSize <= 1) return outData;

    const unsigned char* zlibData = data + 1;
    size_t zlibSize = compSize - 1;

    outData.resize(uncompHint > 0 ? uncompHint * 2 : zlibSize * 20);

    int windowBitsToTry[] = { -15, 15 };

    for (int wbits : windowBitsToTry) {
        z_stream strm = {};
        strm.avail_in = static_cast<uInt>(zlibSize);
        strm.next_in = const_cast<Bytef*>(zlibData);
        strm.avail_out = static_cast<uInt>(outData.size());
        strm.next_out = outData.data();

        if (inflateInit2(&strm, wbits) != Z_OK) continue;

        int ret = inflate(&strm, Z_SYNC_FLUSH);
        inflateEnd(&strm);

        if (strm.total_out > 0) {
            outData.resize(strm.total_out);
            return outData;
        }
    }

    if (compSize >= uncompHint && uncompHint > 0) {
        outData.assign(data + 1, data + 1 + uncompHint);
        return outData;
    }

    return {};
}

// Parses a Centauri CPal2D .gfx sprite-sheet archive into wxImage frames:
//   [0x00..0x1B] 28-byte file header ("CP gfxdata 2.3\n\n\0...", numFrames at +0x14, flags at +0x18)
//   [0x1C..    ] numFrames x 80-byte frame metadata records (BITMAPINFOHEADER + offsets + stream pointers)
//   [data..EOF ] Compressed bottom-up pixel streams (16/24/32-bit) and optional top-down alpha masks
std::vector< wxImage > GfxDecoder::DecodeInRAM(const std::filesystem::path& filePath) {
    std::vector< wxImage > frames;

    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return frames;

    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector< unsigned char > data(fileSize);
    file.read(reinterpret_cast<char*>(data.data()), fileSize);

    if (fileSize < 28) return frames;

    // 1. Read 28-byte archive header
    std::string headerSig;
    for (size_t k = 0; k < 20; ++k) {
        unsigned char c = data[k];
        if (c == '\0' || c == '\r' || c == '\n') break;
        if (c >= 32 && c <= 126) headerSig += static_cast<char>(c);
    }

    uint32_t numFrames = *reinterpret_cast<uint32_t*>(&data[20]);
    uint32_t archiveFlags = *reinterpret_cast<uint32_t*>(&data[24]);
    size_t offset = 28;

    struct FrameMeta {
        uint16_t compMethod;
        uint32_t w, h, px_size, mask_size, ptr, biSize, biCompression, biSizeImage;
        int32_t xPels, yPels, colorKey, offsetX, offsetY;
        uint16_t bpp;
        uint32_t hasMaskFlag;
    };
    std::vector< FrameMeta > metaList;

    // 2. Read 80-byte metadata records for each frame
    for (uint32_t i = 0; i < numFrames; ++i) {
        if (offset + 80 > static_cast<size_t>(fileSize)) break;
        FrameMeta m{};
        m.compMethod = *reinterpret_cast<uint16_t*>(&data[offset + 0]);
        m.px_size = *reinterpret_cast<uint32_t*>(&data[offset + 2]);
        m.mask_size = *reinterpret_cast<uint32_t*>(&data[offset + 6]);
        m.ptr = *reinterpret_cast<uint32_t*>(&data[offset + 10]);
        m.biSize = *reinterpret_cast<uint32_t*>(&data[offset + 16]);
        m.w = *reinterpret_cast<uint32_t*>(&data[offset + 20]);
        m.h = *reinterpret_cast<uint32_t*>(&data[offset + 24]);
        m.bpp = *reinterpret_cast<uint16_t*>(&data[offset + 30]);
        m.biCompression = *reinterpret_cast<uint32_t*>(&data[offset + 32]);
        m.biSizeImage = *reinterpret_cast<uint32_t*>(&data[offset + 36]);
        m.xPels = *reinterpret_cast<int32_t*>(&data[offset + 40]);
        m.yPels = *reinterpret_cast<int32_t*>(&data[offset + 44]);
        m.colorKey = *reinterpret_cast<int32_t*>(&data[offset + 64]);
        m.offsetX = *reinterpret_cast<int32_t*>(&data[offset + 68]);
        m.offsetY = *reinterpret_cast<int32_t*>(&data[offset + 72]);
        m.hasMaskFlag = *reinterpret_cast<uint32_t*>(&data[offset + 76]);

        metaList.push_back(m);
        offset += 80;
    }

    // 3. Decompress pixel & alpha streams and convert to top-down RGB + Alpha wxImages
    for (size_t i = 0; i < metaList.size(); ++i) {
        const auto& m = metaList[i];

        if (m.w == 0 || m.h == 0 || m.px_size == 0 || m.ptr >= static_cast<uint32_t>(fileSize)) continue;

        uint32_t safePxSize = m.px_size;
        if (m.ptr + safePxSize > static_cast<uint32_t>(fileSize)) {
            safePxSize = static_cast<uint32_t>(fileSize) - m.ptr;
        }

        int bytesPerPixel = m.bpp / 8;
        if (bytesPerPixel == 0) bytesPerPixel = 1;

        auto pixels = SafeDecompress(&data[m.ptr], safePxSize, m.w * m.h * bytesPerPixel);
        if (pixels.empty()) continue;

        std::vector< unsigned char > maskPixels;
        uint32_t next_ptr = (i + 1 < metaList.size()) ? metaList[i + 1].ptr : static_cast<uint32_t>(fileSize);

        if (m.mask_size > 0 && (m.ptr + m.px_size) < next_ptr) {
            uint32_t mask_ptr = m.ptr + m.px_size;
            uint32_t safeMaskSize = std::min(m.mask_size, next_ptr - mask_ptr);
            maskPixels = SafeDecompress(&data[mask_ptr], safeMaskSize, m.w * m.h);
        }

        wxImage img(m.w, m.h, false);
        if (!img.IsOk()) continue;

        // Preserve binary header metadata in wxImage options for inspection and re-encoding
        img.SetOption("GfxHeaderSig", wxString(headerSig));
        img.SetOption("ArchiveFlags", static_cast<int>(archiveFlags));
        img.SetOption("OffsetX", m.offsetX);
        img.SetOption("OffsetY", m.offsetY);
        img.SetOption("BPP", static_cast<int>(m.bpp));
        img.SetOption("CompMethod", static_cast<int>(m.compMethod));
        img.SetOption("PxCompSize", static_cast<int>(m.px_size));
        img.SetOption("MaskCompSize", static_cast<int>(m.mask_size));
        img.SetOption("DataPtr", static_cast<int>(m.ptr));
        img.SetOption("UncompSize", static_cast<int>(m.biSizeImage));
        img.SetOption("ColorKey", m.colorKey);
        img.SetOption("HasMaskFlag", static_cast<int>(m.hasMaskFlag));

        img.InitAlpha();
        unsigned char* imgData = img.GetData();
        unsigned char* imgAlpha = img.GetAlpha();
        if (!imgData || !imgAlpha) continue;

        // Detect whether rows are 4-byte DWORD-aligned (BMP stride) or tightly packed
        int tightStride = m.w * bytesPerPixel;
        int windowsStride = (tightStride + 3) & ~3;
        int stride = (pixels.size() == static_cast<size_t>(windowsStride * m.h)) ? windowsStride : tightStride;

        bool hasMask = !maskPixels.empty();
        bool is16BitMask = hasMask && (maskPixels.size() >= (m.w * m.h * 2));
        int maskStride = 0;

        if (hasMask) {
            if (is16BitMask) {
                int tightMaskStride = m.w * 2;
                int winMaskStride = (tightMaskStride + 3) & ~3;
                maskStride = (maskPixels.size() == static_cast<size_t>(winMaskStride * m.h)) ? winMaskStride : tightMaskStride;
            }
            else {
                int tightMaskStride = m.w;
                int winMaskStride = (tightMaskStride + 3) & ~3;
                maskStride = (maskPixels.size() == static_cast<size_t>(winMaskStride * m.h)) ? winMaskStride : tightMaskStride;
            }
        }

        // Flip bottom-up pixel rows into top-down wxImage layout and apply alpha mask or magenta color-key
        for (uint32_t y = 0; y < m.h; ++y) {
            for (uint32_t x = 0; x < m.w; ++x) {
                int srcIdx = (y * stride) + (x * bytesPerPixel);

                uint32_t invertedY = m.h - 1 - y;
                int dstIdx = (invertedY * m.w + x) * 3;
                int alphaIdx = (invertedY * m.w + x);

                if (static_cast<size_t>(srcIdx + bytesPerPixel) <= pixels.size()) {
                    unsigned char r = 0, g = 0, b = 0, native_a = 255;
                    bool hasNativeAlpha = false;

                    if (m.bpp == 32) {
                        b = pixels[srcIdx];
                        g = pixels[srcIdx + 1];
                        r = pixels[srcIdx + 2];
                        native_a = pixels[srcIdx + 3];
                        hasNativeAlpha = true;
                    }
                    else if (m.bpp == 24) {
                        b = pixels[srcIdx];
                        g = pixels[srcIdx + 1];
                        r = pixels[srcIdx + 2];
                    }
                    else if (m.bpp == 16) {
                        uint16_t p16 = pixels[srcIdx] | (pixels[srcIdx + 1] << 8);
                        r = (p16 & 0x7C00) >> 7;
                        g = (p16 & 0x03E0) >> 2;
                        b = (p16 & 0x001F) << 3;
                    }
                    else {
                        r = g = b = pixels[srcIdx];
                    }

                    imgData[dstIdx] = r;
                    imgData[dstIdx + 1] = g;
                    imgData[dstIdx + 2] = b;

                    unsigned char final_alpha = 255;

                    if (hasMask) {
                        if (is16BitMask) {
                            int maskIdx = (invertedY * maskStride) + (x * 2);
                            if (static_cast<size_t>(maskIdx + 1) < maskPixels.size()) {
                                uint16_t val16 = maskPixels[maskIdx] | (maskPixels[maskIdx + 1] << 8);
                                final_alpha = (val16 == 0) ? 0 : 255;
                            }
                        }
                        else {
                            int maskIdx = (invertedY * maskStride) + x;
                            if (static_cast<size_t>(maskIdx) < maskPixels.size()) {
                                final_alpha = maskPixels[maskIdx];
                            }
                        }
                    }
                    else if (hasNativeAlpha) {
                        final_alpha = native_a;
                    }
                    else {
                        // Magenta color-key transparency fallback for unmasked sprites
                        if (r > 240 && g < 15 && b > 240) {
                            final_alpha = 0;
                        }
                    }

                    imgAlpha[alphaIdx] = final_alpha;
                }
            }
        }
        frames.push_back(img);
    }
    return frames;
}