#include "AniEncoder.h"
#include <fstream>
#include <cstring>
#include <algorithm>

// Serializes an AniSequence into the binary Centauri "CP anim 2.1" format.
bool AniEncoder::Encode(const AniSequence& seq, const std::filesystem::path& outPath) {
    if (outPath.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(outPath.parent_path(), ec);
    }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    // Pre-calculate exact CHNK count for the 24-byte header:
    // preserved header chunks (or 1 synthesized CHNK 0) + CHNK 7 on duration changes + CHNK 2 per frame
    int32_t totalChunks = 0;
    if (!seq.headerChunks.empty()) {
        totalChunks += static_cast<int32_t>(seq.headerChunks.size());
    }
    else {
        totalChunks += 1;
    }

    int lastDur = -1;
    for (const auto& f : seq.frames) {
        int dur = (f.durationMs > 0) ? f.durationMs : seq.defaultDurationMs;
        if (dur != lastDur) {
            totalChunks++; // CHNK 7
            lastDur = dur;
        }
        totalChunks++; // CHNK 2
    }

    // 1. Write 24-byte (0x18) file header: "CP anim 2.1\n\n\0\0\0" + totalChunks + headerFlags
    unsigned char hdr[16] = {
        0x43, 0x50, 0x20, 0x61, 0x6E, 0x69, 0x6D, 0x20,
        0x32, 0x2E, 0x31, 0x0A, 0x0A, 0x00, 0x00, 0x00
    };
    out.write(reinterpret_cast<const char*>(hdr), 16);
    out.write(reinterpret_cast<const char*>(&totalChunks), sizeof(int32_t));
    int32_t flags = seq.headerFlags;
    out.write(reinterpret_cast<const char*>(&flags), sizeof(int32_t));

    const char chnkMagic[4] = { 'C', 'H', 'N', 'K' };

    // 2. Write preserved resource chunks (CHNK 0, CHNK 4, etc.), or synthesize a default CHNK 0
    if (!seq.headerChunks.empty()) {
        for (const auto& rc : seq.headerChunks) {
            out.write(chnkMagic, 4);
            out.write(reinterpret_cast<const char*>(&rc.chunkType), sizeof(int32_t));
            if (!rc.payload.empty()) {
                out.write(reinterpret_cast<const char*>(rc.payload.data()), rc.payload.size());
            }
        }
    }
    else {
        int32_t type0 = 0;
        out.write(chnkMagic, 4);
        out.write(reinterpret_cast<const char*>(&type0), sizeof(int32_t));

        // Fill unused fixed-string bytes with 0xCD to match original Centauri binary padding
        std::vector<unsigned char> payload0(0x84, 0xCD);
        std::memset(payload0.data(), 0, 4);
        size_t gfxLen = std::min<size_t>(seq.gfxPath.size(), 63);
        std::memcpy(payload0.data(), seq.gfxPath.data(), gfxLen);
        payload0[gfxLen] = '\0';

        size_t arcLen = std::min<size_t>(seq.gfxArchive.size(), 63);
        std::memcpy(payload0.data() + 64, seq.gfxArchive.data(), arcLen);
        payload0[64 + arcLen] = '\0';

        int32_t gfxFlags = seq.gfxFlags;
        std::memcpy(payload0.data() + 128, &gfxFlags, sizeof(int32_t));
        out.write(reinterpret_cast<const char*>(payload0.data()), 0x84);
    }

    // 3. Emit CHNK 7 (duration) only when timing changes, followed by CHNK 2 (frame) blocks
    lastDur = -1;
    for (const auto& f : seq.frames) {
        int32_t dur = (f.durationMs > 0) ? f.durationMs : seq.defaultDurationMs;
        if (dur != lastDur) {
            int32_t type7 = 7;
            out.write(chnkMagic, 4);
            out.write(reinterpret_cast<const char*>(&type7), sizeof(int32_t));
            out.write(reinterpret_cast<const char*>(&dur), sizeof(int32_t));
            lastDur = dur;
        }

        int32_t type2 = 2;
        out.write(chnkMagic, 4);
        out.write(reinterpret_cast<const char*>(&type2), sizeof(int32_t));

        int32_t fIdx = f.frameIndex;
        int32_t fx = f.x;
        int32_t fy = f.y;
        int32_t fz = f.zOrder;
        out.write(reinterpret_cast<const char*>(&fIdx), sizeof(int32_t));
        out.write(reinterpret_cast<const char*>(&fx), sizeof(int32_t));
        out.write(reinterpret_cast<const char*>(&fy), sizeof(int32_t));
        out.write(reinterpret_cast<const char*>(&fz), sizeof(int32_t));
    }

    return out.good();
}