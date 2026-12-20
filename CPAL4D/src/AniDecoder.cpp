#include "AniDecoder.h"
#include <fstream>
#include <cstring>
#include <algorithm>

// Extracts a printable ASCII string from a fixed-width buffer, stopping at null,
// line breaks, or debug-heap fill bytes (0xCD) present in original Centauri files.
std::string AniDecoder::ExtractFixedString(const unsigned char* data, size_t maxLen) {
    std::string str;
    for (size_t i = 0; i < maxLen; ++i) {
        unsigned char c = data[i];
        if (c == '\0' || c == 0xCD || c == '\r' || c == '\n') {
            break;
        }
        if (c >= 32 && c <= 126) {
            str += static_cast<char>(c);
        }
    }
    return str;
}

// Parses a Centauri CPal2D .ani file:
//   [0x00..0x0F] Header string ("CP anim 2.1")
//   [0x10..0x13] Total CHNK block count (int32)
//   [0x14..0x17] Header flags (int32)
//   [0x18..EOF ] Sequence of "CHNK" + int32 chunkType + variable payload
AniSequence AniDecoder::Decode(const std::filesystem::path& aniFile) {
    AniSequence seq;
    if (!std::filesystem::exists(aniFile)) return seq;

    std::ifstream file(aniFile, std::ios::binary);
    if (!file.is_open()) return seq;

    std::vector<unsigned char> buffer(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    if (buffer.size() < 0x18) return seq;

    // Read 24-byte file header
    seq.header = ExtractFixedString(buffer.data(), 16);
    std::memcpy(&seq.totalChunks, &buffer[0x10], sizeof(int32_t));
    std::memcpy(&seq.headerFlags, &buffer[0x14], sizeof(int32_t));

    // CHNK 1 / CHNK 7 update this running state, which applies to all subsequent CHNK 2 frames
    int currentDurationMs = 40;
    bool foundDurationChunk = false;

    size_t pos = 0x18;
    while (pos + 8 <= buffer.size()) {
        // Scan forward until the next "CHNK" signature
        if (std::memcmp(&buffer[pos], "CHNK", 4) != 0) {
            pos++;
            continue;
        }

        int32_t chunkType = 0;
        std::memcpy(&chunkType, &buffer[pos + 4], sizeof(int32_t));
        size_t dataStart = pos + 8;

        // Locate the following "CHNK" tag to bound unknown or truncated payloads
        size_t nextChnk = dataStart;
        while (nextChnk + 4 <= buffer.size()) {
            if (std::memcmp(&buffer[nextChnk], "CHNK", 4) == 0) break;
            nextChnk++;
        }
        if (nextChnk + 4 > buffer.size()) nextChnk = buffer.size();

        switch (chunkType) {
        case 0: {
            // CHNK 0 (0x84 bytes): GFX asset reference (64B path + 64B archive + 4B flags)
            size_t len = (dataStart + 0x84 <= buffer.size()) ? 0x84 : (nextChnk - dataStart);
            if (len >= 0x84) {
                seq.gfxPath = ExtractFixedString(&buffer[dataStart], 64);
                seq.gfxArchive = ExtractFixedString(&buffer[dataStart + 64], 64);
                std::memcpy(&seq.gfxFlags, &buffer[dataStart + 128], sizeof(int32_t));
            }
            AniRawChunk rc;
            rc.chunkType = 0;
            rc.payload.assign(&buffer[dataStart], &buffer[dataStart + len]);
            seq.headerChunks.push_back(rc);
            pos = dataStart + len;
            break;
        }

        case 1:
        case 7: {
            // CHNK 1 / CHNK 7 (4 bytes): Frame duration in milliseconds
            if (dataStart + 4 <= buffer.size()) {
                int32_t dur = 0;
                std::memcpy(&dur, &buffer[dataStart], sizeof(int32_t));
                if (dur > 0 && dur < 60000) {
                    currentDurationMs = dur;
                    if (!foundDurationChunk) {
                        seq.defaultDurationMs = dur;
                        foundDurationChunk = true;
                    }
                }
                pos = dataStart + 4;
            }
            else {
                pos = nextChnk;
            }
            break;
        }

        case 2: {
            // CHNK 2 (0x10 bytes): Single timeline frame (frameIndex, x, y, zOrder)
            if (dataStart + 0x10 <= buffer.size()) {
                AniFrameDef frame;
                std::memcpy(&frame.frameIndex, &buffer[dataStart + 0x00], sizeof(int32_t));
                std::memcpy(&frame.x, &buffer[dataStart + 0x04], sizeof(int32_t));
                std::memcpy(&frame.y, &buffer[dataStart + 0x08], sizeof(int32_t));
                std::memcpy(&frame.zOrder, &buffer[dataStart + 0x0C], sizeof(int32_t));
                frame.durationMs = currentDurationMs;
                frame.isEdited = false;

                if (frame.frameIndex >= 0 && frame.frameIndex < 5000) {
                    seq.frames.push_back(frame);
                }
                pos = dataStart + 0x10;
            }
            else {
                pos = nextChnk;
            }
            break;
        }

        case 4: {
            // CHNK 4 (0x94 bytes): Optional sound effect reference (64B path + 64B archive + 20B tail)
            size_t len = (dataStart + 0x94 <= buffer.size()) ? 0x94 : (nextChnk - dataStart);
            if (len >= 0x94) {
                std::string snd = ExtractFixedString(&buffer[dataStart], 64);
                if (!snd.empty()) seq.soundPath = snd;
                std::string sndArc = ExtractFixedString(&buffer[dataStart + 64], 64);
                if (!sndArc.empty()) seq.soundArchive = sndArc;
            }
            AniRawChunk rc;
            rc.chunkType = 4;
            rc.payload.assign(&buffer[dataStart], &buffer[dataStart + len]);
            seq.headerChunks.push_back(rc);
            pos = dataStart + len;
            break;
        }

        default: {
            // Preserve unknown chunk types verbatim so re-encoding remains 1:1 compatible
            size_t len = nextChnk - dataStart;
            AniRawChunk rc;
            rc.chunkType = chunkType;
            rc.payload.assign(&buffer[dataStart], &buffer[dataStart + len]);
            seq.headerChunks.push_back(rc);
            pos = nextChnk;
            break;
        }
        }
    }

    return seq;
}