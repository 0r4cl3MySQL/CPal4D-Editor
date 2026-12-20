#include "RawAnalyzers.h"
#include <fstream>
#include <algorithm>
#include <cstring>
#include <cstdio>

// Readers implement
static uint16_t ReadU16(const std::vector<uint8_t>& b, size_t off) {
    if (off + 2 > b.size()) return 0;
    uint16_t v = 0; std::memcpy(&v, &b[off], 2); return v;
}

static uint32_t ReadU32(const std::vector<uint8_t>& b, size_t off) {
    if (off + 4 > b.size()) return 0;
    uint32_t v = 0; std::memcpy(&v, &b[off], 4); return v;
}

static int32_t ReadI32(const std::vector<uint8_t>& b, size_t off) {
    if (off + 4 > b.size()) return 0;
    int32_t v = 0; std::memcpy(&v, &b[off], 4); return v;
}

static float ReadF32(const std::vector<uint8_t>& b, size_t off) {
    if (off + 4 > b.size()) return 0.0f;
    float v = 0.0f; std::memcpy(&v, &b[off], 4); return v;
}

static std::string ReadCString(const std::vector<uint8_t>& b, size_t off, size_t maxLen, size_t& outStrLen) {
    outStrLen = 0;
    if (off >= b.size()) return "";
    size_t limit = std::min(maxLen, b.size() - off);
    std::string s;
    for (size_t i = 0; i < limit; ++i) {
        if (b[off + i] == 0 || b[off + i] == 0xCD) {
            outStrLen = i + 1;
            return s;
        }
        s.push_back(static_cast<char>(b[off + i]));
    }
    outStrLen = limit;
    return s;
}

static std::string SanitizePrintable(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c >= 32 && c <= 126) out.push_back(static_cast<char>(c));
        else if (c == '\n' || c == '\r') out.push_back(' ');
    }
    return out;
}

static std::string Cp1250ToUtf8(const std::string& raw, size_t maxChars = 60) {
    std::string cleaned;
    for (unsigned char c : raw) {
        if (c == '\n' || c == '\r' || c == '\t') cleaned.push_back(' ');
        else if (c >= 32) cleaned.push_back(static_cast<char>(c));
    }
    wxString ws(cleaned.data(), wxCSConv(wxFONTENCODING_CP1250), cleaned.size());
    if (ws.length() > maxChars) ws = ws.Left(maxChars) + "...";
    return std::string(ws.ToUTF8());
}

static std::string Utf16LeToUtf8(const std::vector<uint8_t>& b, size_t start, size_t& outEnd, size_t maxChars = 60) {
    std::string utf8;
    size_t sPtr = start;
    size_t chars = 0;
    bool truncated = false;

    while (sPtr + 1 < b.size()) {
        uint16_t c = static_cast<uint16_t>(b[sPtr] | (b[sPtr + 1] << 8));
        sPtr += 2;
        if (c == 0) break;

        if (chars >= maxChars) { truncated = true; continue; }
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
        else if (c < 32) continue;

        if (c < 0x80) {
            utf8.push_back(static_cast<char>(c));
        }
        else if (c < 0x800) {
            utf8.push_back(static_cast<char>(0xC0 | (c >> 6)));
            utf8.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
        else {
            utf8.push_back(static_cast<char>(0xE0 | (c >> 12)));
            utf8.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            utf8.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
        chars++;
    }
    outEnd = sPtr;
    if (truncated) utf8 += "...";
    return utf8;
}

static void AddFixedStringField(RawDocument& doc, const std::string& cat, const std::string& name,
    size_t off, size_t fixedLen, const wxColour& col)
{
    if (off >= doc.bytes.size()) return;
    size_t blockLen = std::min(fixedLen, doc.bytes.size() - off);
    size_t strLen = 0;
    std::string val = ReadCString(doc.bytes, off, blockLen, strLen);
    std::string clean = SanitizePrintable(val);
    size_t activeBytes = clean.empty() ? 0 : std::min(strLen, blockLen);

    if (activeBytes > 0) {
        doc.fields.push_back({ cat, name, off, activeBytes, "char[" + std::to_string(fixedLen) + "]", clean, col, false });
    }
    if (activeBytes < blockLen) {
        doc.fields.push_back({ cat, name + " (Padding)", off + activeBytes, blockLen - activeBytes, "padding",
            clean.empty() ? ("<prázdné> (" + std::to_string(blockLen) + "B)") : ("0x00 x" + std::to_string(blockLen - activeBytes)),
            wxColour(70, 70, 75), true });
    }
}

static size_t FindAlignedCpHeaderEnd(const std::vector<uint8_t>& b) {
    for (size_t i = 0; i + 1 < b.size(); ++i) {
        if (b[i] == '\n' && b[i + 1] == '\n') {
            size_t end = i + 2;
            while (end < b.size() && (b[end] == ' ' || b[end] == '\r' || b[end] == '\n' || b[end] == '\t')) end++;
            while (end % 4 != 0 && end < b.size()) end++;
            return end;
        }
    }
    return std::min<size_t>(20, b.size());
}

RawDocument RawAnalyzers::AnalyzeFile(const std::filesystem::path& filePath) {
    RawDocument doc;
    doc.fileName = filePath.filename().string();

    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) return doc;
    doc.bytes.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    std::string ext = filePath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == ".rom") { doc.formatName = "CPal2D Room Composition (.rom)"; AnalyzeRom(doc); }
    else if (ext == ".gfx") { doc.formatName = "CPal2D Graphics Archive (.gfx)"; AnalyzeGfx(doc); }
    else if (ext == ".ani") { doc.formatName = "CPal2D Animation Sequence (.ani)"; AnalyzeAni(doc); }
    else if (ext == ".ans") { doc.formatName = "CPal2D Answer Channels (.ans)"; AnalyzeAns(doc); }
    else if (ext == ".cbx") { doc.formatName = "CPal2D Collision Polygons (.cbx)"; AnalyzeCbx(doc); }
    else if (ext == ".cin") { doc.formatName = "CPal2D Game Config (.cin)"; AnalyzeCin(doc); }
    else if (ext == ".crs") { doc.formatName = "CPal2D Cursors Table (.crs)"; AnalyzeCrs(doc); }
    else if (ext == ".def") { doc.formatName = "CPal2D Lip-Sync Definitions (.def)"; AnalyzeDef(doc); }
    else if (ext == ".dsk") { doc.formatName = "CPal2D Desktop / UI Layout (.dsk)"; AnalyzeDsk(doc); }
    else if (ext == ".flt") { doc.formatName = "CPal2D Color Filters (.flt)"; AnalyzeFlt(doc); }
    else if (ext == ".fti") { doc.formatName = "CPal2D Font Info (.fti)"; AnalyzeFti(doc); }
    else if (ext == ".gid") { doc.formatName = "CPal2D Global IDs (.gid)"; AnalyzeGid(doc); }
    else if (ext == ".itm") { doc.formatName = "CPal2D Inventory Items (.itm)"; AnalyzeItm(doc); }
    else if (ext == ".lay") { doc.formatName = "CPal2D Parallax Layers (.lay)"; AnalyzeLay(doc); }
    else if (ext == ".lev") { doc.formatName = "CPal2D Flappy Level (.lev)"; AnalyzeLev(doc); }
    else if (ext == ".mnu") { doc.formatName = "CPal2D Menu Layout (.mnu)"; AnalyzeMnu(doc); }
    else if (ext == ".pa") { doc.formatName = "CPal2D Person Animation (.pa)"; AnalyzePa(doc); }
    else if (ext == ".pid") { doc.formatName = "CPal2D Person IDs (.pid)"; AnalyzePid(doc); }
    else if (ext == ".pth") { doc.formatName = "CPal2D Navigation Paths (.pth)"; AnalyzePth(doc); }
    else if (ext == ".spr") { doc.formatName = "CPal2D Scene Sprites (.spr)"; AnalyzeSpr(doc); }
    else if (ext == ".tlk") { doc.formatName = "CPal2D Dialogue Graph (.tlk)"; AnalyzeTlk(doc); }
    else if (ext == ".txf") { doc.formatName = "CPal2D Text Archive (.txf)"; AnalyzeTxf(doc); }
    else {
        doc.formatName = "Binary File (" + ext + ")";
        if (!doc.bytes.empty()) {
            doc.fields.push_back({ "Raw Data", "Payload", 0, doc.bytes.size(), "bytes",
                std::to_string(doc.bytes.size()) + " B", wxColour(110, 140, 180), false });
        }
    }

    doc.RebuildLookup();
    return doc;
}

// ============================================================================
// 1. ROM
// ============================================================================
void RawAnalyzers::AnalyzeRom(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 28) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 20, wxColour(220, 130, 60));

    uint32_t w = ReadU32(b, 20), h = ReadU32(b, 24);
    doc.fields.push_back({ "Rozměry scény", "Šířka (width)", 20, 4, "uint32", std::to_string(w) + " px", wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Rozměry scény", "Výška (height)", 24, 4, "uint32", std::to_string(h) + " px", wxColour(70, 185, 120), false });

    struct LayerMeta { const char* cat; const char* pathLabel; const char* arcLabel; wxColour col; };
    const LayerMeta layers[6] = {
        { "Vrstva 0: SPR", "SPR Cesta", "SPR Archiv", wxColour(80, 160, 240) },
        { "Vrstva 1: LAY", "LAY Cesta", "LAY Archiv", wxColour(170, 110, 230) },
        { "Vrstva 2: CBX", "CBX Cesta", "CBX Archiv", wxColour(230, 95, 95) },
        { "Vrstva 3: PTH", "PTH Cesta", "PTH Archiv", wxColour(230, 195, 70) },
        { "Vrstva 4: ANS", "ANS Cesta", "ANS Archiv", wxColour(70, 205, 205) },
        { "Vrstva 5: FLT", "FLT Cesta", "FLT Archiv", wxColour(225, 120, 185) }
    };

    size_t cursor = 28;
    for (int i = 0; i < 6 && cursor < b.size(); ++i) {
        AddFixedStringField(doc, layers[i].cat, layers[i].pathLabel, cursor, 64, layers[i].col);
        cursor += std::min<size_t>(64, b.size() - cursor);
        if (cursor >= b.size()) break;

        wxColour arcCol(std::max(0, layers[i].col.Red() - 25), std::max(0, layers[i].col.Green() - 25), std::max(0, layers[i].col.Blue() - 25));
        AddFixedStringField(doc, layers[i].cat, layers[i].arcLabel, cursor, 64, arcCol);
        cursor += std::min<size_t>(64, b.size() - cursor);
    }

    if (cursor < b.size()) {
        doc.fields.push_back({ "Patička / Padding", "Trailing Bytes", cursor, b.size() - cursor, "padding",
            "0x00 x" + std::to_string(b.size() - cursor), wxColour(75, 75, 80), true });
    }
}

// ============================================================================
// 2. GFX
// ============================================================================
void RawAnalyzers::AnalyzeGfx(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 28) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 20, wxColour(220, 130, 60));
    uint32_t numFrames = ReadU32(b, 20);
    uint32_t flags = ReadU32(b, 24);
    doc.fields.push_back({ "Hlavička", "Počet snímků (numFrames)", 20, 4, "uint32", std::to_string(numFrames), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Hlavička", "Archive Flags", 24, 4, "uint32", std::to_string(flags), wxColour(70, 185, 120), false });

    struct GfxSpan { uint32_t ptr, pxSize, maskSize; };
    std::vector<GfxSpan> spans;

    size_t off = 28;
    for (uint32_t i = 0; i < numFrames && off + 80 <= b.size(); ++i) {
        std::string cat = "Snímek #" + std::to_string(i) + " (Meta 80B)";
        uint16_t comp = ReadU16(b, off + 0);
        uint32_t pxSz = ReadU32(b, off + 2);
        uint32_t mskSz = ReadU32(b, off + 6);
        uint32_t ptr = ReadU32(b, off + 10);
        uint32_t w = ReadU32(b, off + 20);
        uint32_t h = ReadU32(b, off + 24);
        uint16_t bpp = ReadU16(b, off + 30);
        int32_t cKey = ReadI32(b, off + 64);
        int32_t ox = ReadI32(b, off + 68);
        int32_t oy = ReadI32(b, off + 72);
        uint32_t hasMsk = ReadU32(b, off + 76);

        doc.fields.push_back({ cat, "compMethod", off + 0, 2, "uint16", std::to_string(comp), wxColour(90, 160, 235), false });
        doc.fields.push_back({ cat, "px_size (compressed)", off + 2, 4, "uint32", std::to_string(pxSz) + " B", wxColour(90, 160, 235), false });
        doc.fields.push_back({ cat, "mask_size (compressed)", off + 6, 4, "uint32", std::to_string(mskSz) + " B", wxColour(170, 110, 230), false });
        doc.fields.push_back({ cat, "dataPtr", off + 10, 4, "uint32", "0x" + wxString::Format("%X", ptr).ToStdString(), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "biHeader (w/h/bpp)", off + 14, 50, "BITMAPINFO",
            std::to_string(w) + "x" + std::to_string(h) + " @ " + std::to_string(bpp) + " bpp", wxColour(70, 200, 195), false });
        doc.fields.push_back({ cat, "colorKey", off + 64, 4, "int32", std::to_string(cKey), wxColour(225, 120, 185), false });
        doc.fields.push_back({ cat, "offsetX / offsetY", off + 68, 8, "int32[2]", std::to_string(ox) + ", " + std::to_string(oy), wxColour(225, 120, 185), false });
        doc.fields.push_back({ cat, "hasMaskFlag", off + 76, 4, "uint32", std::to_string(hasMsk), wxColour(170, 110, 230), false });

        spans.push_back({ ptr, pxSz, mskSz });
        off += 80;
    }

    for (size_t i = 0; i < spans.size(); ++i) {
        const auto& s = spans[i];
        std::string cat = "Data snímků (Zlib)";
        if (s.ptr < b.size() && s.pxSize > 0) {
            size_t len = std::min<size_t>(s.pxSize, b.size() - s.ptr);
            doc.fields.push_back({ cat, "Snímek #" + std::to_string(i) + " Pixely", s.ptr, len, "zlib", std::to_string(len) + " B", wxColour(80, 145, 220), false });
        }
        size_t mPtr = static_cast<size_t>(s.ptr) + s.pxSize;
        if (s.maskSize > 0 && mPtr < b.size()) {
            size_t len = std::min<size_t>(s.maskSize, b.size() - mPtr);
            doc.fields.push_back({ cat, "Snímek #" + std::to_string(i) + " Maska", mPtr, len, "zlib", std::to_string(len) + " B", wxColour(150, 95, 210), false });
        }
    }
}

// ============================================================================
// 3. ANI
// ============================================================================
void RawAnalyzers::AnalyzeAni(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 0x18) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 16, wxColour(220, 130, 60));
    doc.fields.push_back({ "Hlavička", "totalChunks", 16, 4, "int32", std::to_string(ReadI32(b, 16)), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Hlavička", "headerFlags", 20, 4, "int32", std::to_string(ReadI32(b, 20)), wxColour(70, 185, 120), false });

    size_t pos = 0x18;
    int chunkIdx = 0;
    while (pos + 8 <= b.size()) {
        if (std::memcmp(&b[pos], "CHNK", 4) != 0) { pos++; continue; }
        int32_t cType = ReadI32(b, pos + 4);
        size_t dataStart = pos + 8;

        size_t nextChnk = dataStart;
        while (nextChnk + 4 <= b.size() && std::memcmp(&b[nextChnk], "CHNK", 4) != 0) nextChnk++;
        if (nextChnk + 4 > b.size()) nextChnk = b.size();

        std::string cat = "Chunk #" + std::to_string(chunkIdx++) + " (Typ " + std::to_string(cType) + ")";
        doc.fields.push_back({ cat, "CHNK + Typ", pos, 8, "char[4]+int32", "CHNK | Typ " + std::to_string(cType), wxColour(230, 195, 70), false });

        if (cType == 0 && dataStart + 0x84 <= b.size()) {
            AddFixedStringField(doc, cat, "gfxPath", dataStart, 64, wxColour(80, 160, 240));
            AddFixedStringField(doc, cat, "gfxArchive", dataStart + 64, 64, wxColour(65, 135, 210));
            doc.fields.push_back({ cat, "gfxFlags", dataStart + 128, 4, "int32", std::to_string(ReadI32(b, dataStart + 128)), wxColour(70, 185, 120), false });
            pos = dataStart + 0x84;
        }
        else if ((cType == 1 || cType == 7) && dataStart + 4 <= b.size()) {
            doc.fields.push_back({ cat, "durationMs", dataStart, 4, "int32", std::to_string(ReadI32(b, dataStart)) + " ms", wxColour(70, 205, 205), false });
            pos = dataStart + 4;
        }
        else if (cType == 2 && dataStart + 16 <= b.size()) {
            int32_t fi = ReadI32(b, dataStart), fx = ReadI32(b, dataStart + 4), fy = ReadI32(b, dataStart + 8), fz = ReadI32(b, dataStart + 12);
            doc.fields.push_back({ cat, "Frame (idx, x, y, z)", dataStart, 16, "int32[4]",
                "Fr:" + std::to_string(fi) + " | X:" + std::to_string(fx) + " Y:" + std::to_string(fy) + " Z:" + std::to_string(fz), wxColour(170, 110, 230), false });
            pos = dataStart + 16;
        }
        else if (cType == 4 && dataStart + 0x94 <= b.size()) {
            AddFixedStringField(doc, cat, "soundPath", dataStart, 64, wxColour(225, 120, 185));
            AddFixedStringField(doc, cat, "soundArchive", dataStart + 64, 64, wxColour(195, 95, 160));
            doc.fields.push_back({ cat, "soundParams", dataStart + 128, 20, "bytes", "20 B", wxColour(120, 120, 135), false });
            pos = dataStart + 0x94;
        }
        else {
            if (nextChnk > dataStart) {
                doc.fields.push_back({ cat, "Payload", dataStart, nextChnk - dataStart, "bytes", std::to_string(nextChnk - dataStart) + " B", wxColour(130, 130, 145), false });
            }
            pos = nextChnk;
        }
    }
}

// ============================================================================
// 4. ANS
// ============================================================================
void RawAnalyzers::AnalyzeAns(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 0x18) return;

    size_t strLen = 0;
    std::string magic = ReadCString(b, 0, 17, strLen);
    doc.fields.push_back({ "Hlavička", "Magic / Verze", 0, 17, "char[17]", SanitizePrintable(magic), wxColour(220, 130, 60), false });
    doc.fields.push_back({ "Hlavička", "Header Padding", 17, 3, "padding", "3 B", wxColour(75, 75, 80), true });

    int32_t count = ReadI32(b, 20);
    doc.fields.push_back({ "Hlavička", "Počet kanálů (masterCount)", 20, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t stride = 36;
    if (magic.find("2.4") != std::string::npos) stride = 32;
    else if (magic.find("2.3") != std::string::npos) stride = 28;

    size_t off = 24;
    for (int32_t i = 0; i < count && off + stride <= b.size(); ++i) {
        std::string cat = "Kanál #" + std::to_string(i);
        doc.fields.push_back({ cat, "channelId", off + 0, 4, "int32", std::to_string(ReadI32(b, off + 0)), wxColour(80, 160, 240), false });
        doc.fields.push_back({ cat, "Pozice (X, Y)", off + 4, 8, "int32[2]",
            std::to_string(ReadI32(b, off + 4)) + ", " + std::to_string(ReadI32(b, off + 8)), wxColour(70, 185, 120), false });
        doc.fields.push_back({ cat, "legacyFontId", off + 12, 4, "int32", std::to_string(ReadI32(b, off + 12)), wxColour(170, 110, 230), false });
        doc.fields.push_back({ cat, "legacyTextColor / BackColor", off + 16, 8, "uint32[2]",
            wxString::Format("0x%06X / 0x%06X", ReadU32(b, off + 16), ReadU32(b, off + 20)).ToStdString(), wxColour(225, 120, 185), false });
        doc.fields.push_back({ cat, "legacyTimer", off + 24, 4, "int32", std::to_string(ReadI32(b, off + 24)), wxColour(230, 195, 70), false });
        if (stride >= 32) doc.fields.push_back({ cat, "personId", off + 28, 4, "int32", std::to_string(ReadI32(b, off + 28)), wxColour(70, 205, 205), false });
        if (stride >= 36) doc.fields.push_back({ cat, "isDefault", off + 32, 4, "int32", std::to_string(ReadI32(b, off + 32)), wxColour(230, 95, 95), false });
        off += stride;
    }
}

// ============================================================================
// 5. CBX
// ============================================================================
void RawAnalyzers::AnalyzeCbx(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 36) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 20, wxColour(220, 130, 60));
    int32_t polyCount = ReadI32(b, 20);
    doc.fields.push_back({ "Hlavička", "Počet polygonů (polyCount)", 20, 4, "int32", std::to_string(polyCount), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Hlavička", "Reserved / Header Data", 24, 12, "int32[3]", "12 B", wxColour(95, 95, 110), false });

    std::vector<int32_t> vCounts;
    size_t off = 36;
    for (int32_t i = 0; i < polyCount && off + 60 <= b.size(); ++i) {
        std::string cat = "Polygon #" + std::to_string(i) + " (Hlavička 60B)";
        int32_t trueId = ReadI32(b, off + 0);
        int32_t flag = ReadI32(b, off + 20);
        int32_t vCnt = ReadI32(b, off + 56);
        vCounts.push_back(vCnt);

        doc.fields.push_back({ cat, "cbxId (trueId)", off + 0, 4, "int32", std::to_string(trueId), wxColour(230, 95, 95), false });
        doc.fields.push_back({ cat, "BBox / Unk1", off + 4, 16, "int32[4]", "16 B", wxColour(100, 100, 115), false });
        doc.fields.push_back({ cat, "flag", off + 20, 4, "int32", std::to_string(flag), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "Unk2", off + 24, 32, "int32[8]", "32 B", wxColour(100, 100, 115), false });
        doc.fields.push_back({ cat, "vertexCount", off + 56, 4, "int32", std::to_string(vCnt) + " bodů", wxColour(70, 185, 120), false });
        off += 60;
    }

    for (size_t i = 0; i < vCounts.size(); ++i) {
        std::string cat = "Polygon #" + std::to_string(i) + " (Vrcholy)";
        for (int32_t v = 0; v < vCounts[i] && off + 24 <= b.size(); ++v) {
            int32_t vx = ReadI32(b, off + 0), vy = ReadI32(b, off + 4);
            doc.fields.push_back({ cat, "Bod #" + std::to_string(v) + " (X, Y)", off, 8, "int32[2]",
                std::to_string(vx) + ", " + std::to_string(vy), wxColour(80, 160, 240), false });
            doc.fields.push_back({ cat, "Bod #" + std::to_string(v) + " (Extra/Pad)", off + 8, 16, "int32[4]", "16 B", wxColour(75, 75, 85), true });
            off += 24;
        }
    }
}

// ============================================================================
// 6. CIN
// ============================================================================
void RawAnalyzers::AnalyzeCin(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 300) return;

    AddFixedStringField(doc, "Hlavička", "Header", 0, 14, wxColour(220, 130, 60));
    AddFixedStringField(doc, "Konfigurace hry", "Registry Key", 14, 64, wxColour(80, 160, 240));
    AddFixedStringField(doc, "Konfigurace hry", "Game Name", 78, 64, wxColour(70, 205, 205));
    AddFixedStringField(doc, "Konfigurace hry", "Window Title", 142, 64, wxColour(170, 110, 230));
    AddFixedStringField(doc, "Konfigurace hry", "Magic String", 206, 64, wxColour(225, 120, 185));
    doc.fields.push_back({ "Parametry", "Align Padding", 270, 2, "padding", "2 B", wxColour(75, 75, 80), true });

    doc.fields.push_back({ "Parametry", "memoryLimit", 272, 4, "int32", std::to_string(ReadI32(b, 272)), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Parametry", "width", 276, 4, "int32", std::to_string(ReadI32(b, 276)) + " px", wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Parametry", "height", 280, 4, "int32", std::to_string(ReadI32(b, 280)) + " px", wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Parametry", "bpp", 284, 4, "int32", std::to_string(ReadI32(b, 284)) + " bit", wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Parametry", "audioChannels", 288, 4, "int32", std::to_string(ReadI32(b, 288)), wxColour(230, 195, 70), false });
    doc.fields.push_back({ "Parametry", "audioSampleRate", 292, 4, "int32", std::to_string(ReadI32(b, 292)) + " Hz", wxColour(230, 195, 70), false });
    doc.fields.push_back({ "Parametry", "audioBits", 296, 4, "int32", std::to_string(ReadI32(b, 296)) + " bit", wxColour(230, 195, 70), false });

    if (b.size() > 300) {
        doc.fields.push_back({ "Navázané soubory", "File Array Payload", 300, b.size() - 300, "bytes",
            std::to_string(b.size() - 300) + " B", wxColour(110, 150, 210), false });
    }
}

// ============================================================================
// 7. CRS
// ============================================================================
void RawAnalyzers::AnalyzeCrs(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 160) return;

    AddFixedStringField(doc, "Hlavička", "Header", 0, 16, wxColour(220, 130, 60));
    doc.fields.push_back({ "Hlavička", "unk16", 16, 4, "int32", std::to_string(ReadI32(b, 16)), wxColour(110, 110, 125), false });
    doc.fields.push_back({ "Hlavička", "maxCursors", 20, 4, "int32", std::to_string(ReadI32(b, 20)), wxColour(70, 185, 120), false });
    AddFixedStringField(doc, "Hlavička", "mainGfxPath", 24, 64, wxColour(80, 160, 240));
    AddFixedStringField(doc, "Hlavička", "mainResPath", 88, 64, wxColour(65, 135, 210));
    doc.fields.push_back({ "Hlavička", "unk152", 152, 4, "int32", std::to_string(ReadI32(b, 152)), wxColour(110, 110, 125), false });
    doc.fields.push_back({ "Hlavička", "unk156", 156, 4, "int32", std::to_string(ReadI32(b, 156)), wxColour(110, 110, 125), false });

    size_t off = 160;
    int idx = 0;
    while (off + 136 <= b.size()) {
        int32_t id = ReadI32(b, off);
        int32_t fr = ReadI32(b, off + 4);
        std::string cat = "Kurzor #" + std::to_string(idx++) + " (ID:" + std::to_string(id) + ")";

        doc.fields.push_back({ cat, "id", off, 4, "int32", std::to_string(id), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "frameIndex", off + 4, 4, "int32", fr == -1 ? "-1 (Animovaný .ani)" : std::to_string(fr), wxColour(70, 185, 120), false });
        if (fr == -1) {
            AddFixedStringField(doc, cat, "aniPath", off + 8, 64, wxColour(170, 110, 230));
            AddFixedStringField(doc, cat, "resPath", off + 72, 64, wxColour(140, 85, 200));
        }
        else {
            doc.fields.push_back({ cat, "staticData (Unused)", off + 8, 128, "padding", "128 B", wxColour(75, 75, 80), true });
        }
        off += 136;
    }
}

// ============================================================================
// 8. DEF
// ============================================================================
void RawAnalyzers::AnalyzeDef(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 52) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 19, wxColour(220, 130, 60));
    AddFixedStringField(doc, "Hlavička", "Phonemes", 19, 8, wxColour(70, 205, 205));
    doc.fields.push_back({ "Hlavička", "Header Padding", 27, 21, "padding", "21 B", wxColour(75, 75, 80), true });

    uint32_t count = ReadU32(b, 48);
    doc.fields.push_back({ "Hlavička", "entryCount", 48, 4, "uint32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t off = 52;
    for (uint32_t i = 0; i < count && off + 208 <= b.size(); ++i) {
        std::string cat = "Záznam #" + std::to_string(i);
        doc.fields.push_back({ cat, "fileType", off, 4, "uint32", std::to_string(ReadU32(b, off)), wxColour(230, 195, 70), false });
        AddFixedStringField(doc, cat, "filename", off + 4, 64, wxColour(80, 160, 240));
        for (int e = 0; e < 5; ++e) {
            size_t eo = off + 68 + e * 28;
            std::string vals;
            for (int p = 0; p < 7; ++p) {
                if (p > 0) vals += ", ";
                vals += (b[eo + p] == 0xFF) ? "-" : std::to_string(b[eo + p]);
            }
            doc.fields.push_back({ cat, "Emoce " + std::to_string(e) + " (PMBAEIO)", eo, 7, "uint8[7]", vals, wxColour(170, 110, 230), false });
            doc.fields.push_back({ cat, "Emoce " + std::to_string(e) + " (Padding 0xFF)", eo + 7, 21, "padding", "0xFF x21", wxColour(75, 75, 80), true });
        }
        off += 208;
    }
}

// ============================================================================
// 9. DSK
// ============================================================================
void RawAnalyzers::AnalyzeDsk(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 404) return;

    auto fmtRect = [&](size_t off) {
        return "L:" + std::to_string(ReadI32(b, off)) + " T:" + std::to_string(ReadI32(b, off + 4)) +
            " R:" + std::to_string(ReadI32(b, off + 8)) + " B:" + std::to_string(ReadI32(b, off + 12));
        };
    auto fmtColor = [&](size_t off) {
        int32_t raw = ReadI32(b, off);
        return wxString::Format("RGB(%d, %d, %d)", (raw >> 16) & 0xFF, (raw >> 8) & 0xFF, raw & 0xFF).ToStdString();
        };

    AddFixedStringField(doc, "Hlavička", "Header", 0, 16, wxColour(220, 130, 60));
    doc.fields.push_back({ "Interní data", "Block 0x10..0xAF", 16, 160, "bytes", "160 B", wxColour(90, 90, 105), false });
    doc.fields.push_back({ "UI Zóny", "topBar (Rect)", 176, 16, "int32[4]", fmtRect(176), wxColour(80, 160, 240), false });
    doc.fields.push_back({ "UI Zóny", "extendedBar (Rect)", 192, 16, "int32[4]", fmtRect(192), wxColour(80, 160, 240), false });
    doc.fields.push_back({ "Interní data", "Block 0xD0..0xDF", 208, 16, "bytes", "16 B", wxColour(90, 90, 105), false });
    doc.fields.push_back({ "UI Zóny", "leftZone (Rect)", 224, 16, "int32[4]", fmtRect(224), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "UI Zóny", "rightZone (Rect)", 240, 16, "int32[4]", fmtRect(240), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Interní data", "Block 0x100..0x10F", 256, 16, "bytes", "16 B", wxColour(90, 90, 105), false });
    doc.fields.push_back({ "Barvy", "bgColor", 272, 4, "RGB32", fmtColor(272), wxColour(225, 120, 185), false });
    doc.fields.push_back({ "Interní data", "Block 0x114..0x16B", 276, 88, "bytes", "88 B", wxColour(90, 90, 105), false });
    doc.fields.push_back({ "Barvy", "textColor", 364, 4, "RGB32", fmtColor(364), wxColour(225, 120, 185), false });
    doc.fields.push_back({ "Interní data", "Block 0x170..0x183", 368, 20, "bytes", "20 B", wxColour(90, 90, 105), false });
    doc.fields.push_back({ "UI Zóny", "bottomZone (Rect)", 388, 16, "int32[4]", fmtRect(388), wxColour(170, 110, 230), false });
    if (b.size() > 404) {
        doc.fields.push_back({ "Interní data", "Trailing Data", 404, b.size() - 404, "bytes", std::to_string(b.size() - 404) + " B", wxColour(90, 90, 105), false });
    }
}

// ============================================================================
// 10. FLT
// ============================================================================
void RawAnalyzers::AnalyzeFlt(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 24) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));
    if (startOff + 4 > b.size()) return;

    int32_t polyCount = ReadI32(b, startOff);
    doc.fields.push_back({ "Hlavička", "polyCount", startOff, 4, "int32", std::to_string(polyCount), wxColour(70, 185, 120), false });

    size_t off = startOff + 4;
    size_t firstGeomOff = b.size();
    int matIdx = 0, polyIdx = 0;

    while (off + 12 <= b.size() && off < firstGeomOff) {
        int32_t tag = ReadI32(b, off);
        if (tag == 40 && off + 40 <= b.size()) {
            std::string cat = "Materiál #" + std::to_string(matIdx++);
            int32_t flag = ReadI32(b, off + 4);
            std::string rgba = wxString::Format("RGBA(%u,%u,%u,%u) | Flag:%d", b[off + 8], b[off + 9], b[off + 10], b[off + 11], flag).ToStdString();
            doc.fields.push_back({ cat, "Material Block (40B)", off, 40, "FltMat", rgba, wxColour(225, 120, 185), false });
            off += 40;
        }
        else if (tag >= 1 && tag <= 999 && off + 36 <= b.size()) {
            std::string cat = "Filtr #" + std::to_string(polyIdx++);
            int32_t fid = ReadI32(b, off + 12);
            int32_t pts = ReadI32(b, off + 16);
            uint32_t gOff = ReadU32(b, off + 20);
            if (gOff > off && gOff < firstGeomOff) firstGeomOff = gOff;

            doc.fields.push_back({ cat, "Header (ID:" + std::to_string(fid) + ")", off, 36, "int32[9]",
                "Typ:" + std::to_string(tag) + " | Body:" + std::to_string(pts) + " | Off:0x" + wxString::Format("%X", gOff).ToStdString(),
                wxColour(80, 160, 240), false });
            off += 36;
        }
        else {
            break;
        }
    }

    if (firstGeomOff < b.size()) {
        doc.fields.push_back({ "Geometrie", "Vrcholy polygonů", firstGeomOff, b.size() - firstGeomOff, "int32[6][]",
            std::to_string((b.size() - firstGeomOff) / 24) + " vrcholů (" + std::to_string(b.size() - firstGeomOff) + " B)",
            wxColour(70, 205, 205), false });
    }
}

// ============================================================================
// 11. FTI
// ============================================================================
void RawAnalyzers::AnalyzeFti(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 20) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));
    if (startOff + 4 > b.size()) return;

    int32_t count = ReadI32(b, startOff);
    doc.fields.push_back({ "Hlavička", "Počet fontů (totalCount)", startOff, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t off = startOff + 4;
    for (int32_t i = 0; i < count && off + 64 <= b.size(); ++i) {
        std::string cat = "Font #" + std::to_string(i);
        doc.fields.push_back({ cat, "id", off + 0, 4, "int32", std::to_string(ReadI32(b, off + 0)), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "height / width", off + 4, 8, "int32[2]",
            std::to_string(ReadI32(b, off + 4)) + " / " + std::to_string(ReadI32(b, off + 8)), wxColour(80, 160, 240), false });
        doc.fields.push_back({ cat, "escapement / orientation", off + 12, 8, "int32[2]",
            std::to_string(ReadI32(b, off + 12)) + " / " + std::to_string(ReadI32(b, off + 16)), wxColour(110, 110, 125), false });
        doc.fields.push_back({ cat, "weight", off + 20, 4, "int32", std::to_string(ReadI32(b, off + 20)), wxColour(170, 110, 230), false });
        doc.fields.push_back({ cat, "flags (I/U/S/CharSet)", off + 24, 4, "uint8[4]",
            wxString::Format("I:%u U:%u S:%u CS:%u", b[off + 24], b[off + 25], b[off + 26], b[off + 27]).ToStdString(), wxColour(225, 120, 185), false });
        doc.fields.push_back({ cat, "Padding", off + 28, 4, "padding", "4 B", wxColour(75, 75, 80), true });
        AddFixedStringField(doc, cat, "faceName", off + 32, 32, wxColour(70, 205, 205));
        off += 64;
    }
}

// ============================================================================
// 12. GID
// ============================================================================
void RawAnalyzers::AnalyzeGid(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 20) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));
    if (startOff + 4 > b.size()) return;

    int32_t count = ReadI32(b, startOff);
    doc.fields.push_back({ "Hlavička", "totalCount", startOff, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t off = startOff + 4;
    for (int32_t i = 0; i < count && off + 16 <= b.size(); ++i) {
        int32_t id = ReadI32(b, off), part = ReadI32(b, off + 4), type = ReadI32(b, off + 8), flag = ReadI32(b, off + 12);
        bool isTailZero = (id == 0 && part == 0 && type == 0 && flag == 0 && i == count - 1);
        std::string cat = isTailZero ? "Patička / Padding" : ("Záznam #" + std::to_string(i));
        doc.fields.push_back({ cat, isTailZero ? "Terminator (0)" : ("ID:" + std::to_string(id)), off, 16, "int32[4]",
            "ID:" + std::to_string(id) + " | Part:" + std::to_string(part) + " | Typ:" + std::to_string(type) + " | Flag:" + std::to_string(flag),
            isTailZero ? wxColour(75, 75, 80) : wxColour(80, 160, 240), isTailZero });
        off += 16;
    }
}

// ============================================================================
// 13. ITM
// ============================================================================
void RawAnalyzers::AnalyzeItm(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 148) return;

    AddFixedStringField(doc, "Hlavička", "Header", 0, 16, wxColour(220, 130, 60));
    int32_t count = ReadI32(b, 16);
    doc.fields.push_back({ "Hlavička", "itemCount", 16, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });
    AddFixedStringField(doc, "Hlavička", "gfxFilename", 20, 64, wxColour(80, 160, 240));
    AddFixedStringField(doc, "Hlavička", "resFilename", 84, 64, wxColour(65, 135, 210));

    size_t off = 148;
    for (int32_t i = 0; i < count && off + 40 <= b.size(); ++i) {
        int32_t id = ReadI32(b, off), f1 = ReadI32(b, off + 8), f2 = ReadI32(b, off + 12), a1 = ReadI32(b, off + 16), a2 = ReadI32(b, off + 20);
        std::string cat = "Předmět #" + std::to_string(i) + " (ID:" + std::to_string(id) + ")";
        doc.fields.push_back({ cat, "id / unk1", off, 8, "int32[2]", std::to_string(id) + " / " + std::to_string(ReadI32(b, off + 4)), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "frame1 / frame2", off + 8, 8, "int32[2]", std::to_string(f1) + " / " + std::to_string(f2), wxColour(70, 205, 205), false });
        doc.fields.push_back({ cat, "actionId1 / actionId2", off + 16, 8, "int32[2]", std::to_string(a1) + " / " + std::to_string(a2), wxColour(170, 110, 230), false });
        doc.fields.push_back({ cat, "unk3..unk6", off + 24, 16, "int32[4]", "16 B", wxColour(100, 100, 115), false });
        off += 40;
    }
}

// ============================================================================
// 14. LAY
// ============================================================================
void RawAnalyzers::AnalyzeLay(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 24) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 17, wxColour(220, 130, 60));
    doc.fields.push_back({ "Hlavička", "Header Padding", 17, 3, "padding", "3 B", wxColour(75, 75, 80), true });
    int32_t count = ReadI32(b, 20);
    doc.fields.push_back({ "Hlavička", "layerCount", 20, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t off = 24;
    for (int32_t i = 0; i < count && off + 16 <= b.size(); ++i) {
        std::string cat = "Vrstva #" + std::to_string(i);
        doc.fields.push_back({ cat, "layerId", off, 4, "int32", std::to_string(ReadI32(b, off)), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "scaleX / scaleY", off + 4, 8, "float[2]",
            wxString::Format("%.3f / %.3f", ReadF32(b, off + 4), ReadF32(b, off + 8)).ToStdString(), wxColour(80, 160, 240), false });
        doc.fields.push_back({ cat, "thresholdId (Z)", off + 12, 4, "int32", std::to_string(ReadI32(b, off + 12)), wxColour(170, 110, 230), false });
        off += 16;
    }
}

// ============================================================================
// 15. LEV
// ============================================================================
void RawAnalyzers::AnalyzeLev(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 6) return;

    int printable = 0;
    size_t chk = std::min<size_t>(b.size(), 50);
    for (size_t i = 0; i < chk; ++i) {
        if ((b[i] >= 32 && b[i] <= 126) || b[i] == '\n' || b[i] == '\r' || b[i] == '\t') printable++;
    }
    if (printable > chk * 0.8) {
        doc.fields.push_back({ "Textový formát", "Text Payload", 0, b.size(), "text", std::to_string(b.size()) + " B", wxColour(70, 205, 205), false });
        return;
    }

    doc.fields.push_back({ "Hlavička", "Header (6B)", 0, 6, "uint8[6]",
        wxString::Format("%02X %02X %02X %02X %02X %02X", b[0], b[1], b[2], b[3], b[4], b[5]).ToStdString(), wxColour(220, 130, 60), false });

    size_t gridLen = std::min<size_t>(760, b.size() - 6);
    doc.fields.push_back({ "Mapa (40x19)", "Tile Grid", 6, gridLen, "uint8[760]", std::to_string(gridLen) + " buněk", wxColour(80, 160, 240), false });

    size_t off = 6 + gridLen;
    int eIdx = 0;
    while (off + 3 <= b.size()) {
        doc.fields.push_back({ "Entity", "Entita #" + std::to_string(eIdx++), off, 3, "uint8[3]",
            "Typ:" + std::to_string(b[off]) + " | X:" + std::to_string(b[off + 1]) + " Y:" + std::to_string(b[off + 2]),
            wxColour(230, 195, 70), false });
        off += 3;
    }
}

// ============================================================================
// 16. MNU
// ============================================================================
void RawAnalyzers::AnalyzeMnu(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 142) return;

    AddFixedStringField(doc, "Hlavička", "Header", 0, 14, wxColour(220, 130, 60));
    AddFixedStringField(doc, "Hlavička", "gfxFilename", 14, 64, wxColour(80, 160, 240));
    AddFixedStringField(doc, "Hlavička", "resFilename", 78, 64, wxColour(65, 135, 210));

    if (b.size() > 142) {
        size_t midEnd = std::min<size_t>(0x268, b.size());
        doc.fields.push_back({ "Interní data", "Block 0x8E..0x267", 142, midEnd - 142, "bytes", std::to_string(midEnd - 142) + " B", wxColour(95, 95, 110), false });
    }

    const char* knownNames[11] = {
        "Hudba [-]", "Hudba [+]", "Hudba (Posuvník)",
        "Zvuk [-]", "Zvuk [+]", "Zvuk (Posuvník)",
        "Dabing [-]", "Dabing [+]", "Dabing (Posuvník)",
        "Potvrdit (Y)", "Zavřít (X)"
    };

    for (size_t pos = 0x268, idx = 0; pos + 16 <= b.size() && pos < 0x4E8; pos += 16, ++idx) {
        int32_t x1 = ReadI32(b, pos), y1 = ReadI32(b, pos + 4), x2 = ReadI32(b, pos + 8), y2 = ReadI32(b, pos + 12);
        bool isKnown = (idx < 11);
        bool isValid = !isKnown && (x1 >= 0 && x1 <= 800 && x2 >= 0 && x2 <= 800 && y1 >= 0 && y1 <= 600 && y2 >= 0 && y2 <= 600 && (x2 - x1) >= 4 && (y2 - y1) >= 4);

        std::string cat = isKnown ? "Systémové prvky" : (isValid ? "Vlastní Hitboxy" : "Prázdné sloty");
        std::string name = isKnown ? knownNames[idx] : (isValid ? ("Hitbox 0x" + wxString::Format("%zX", pos).ToStdString()) : ("Slot #" + std::to_string(idx)));
        wxColour col = isKnown ? wxColour(70, 185, 120) : (isValid ? wxColour(230, 195, 70) : wxColour(75, 75, 80));

        doc.fields.push_back({ cat, name, pos, 16, "int32[4]",
            wxString::Format("[%d, %d] -> [%d, %d]", x1, y1, x2, y2).ToStdString(), col, !isKnown && !isValid });
    }
}

// ============================================================================
// 17. PA
// ============================================================================
void RawAnalyzers::AnalyzePa(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 340) return;

    AddFixedStringField(doc, "Hlavička", "Header", 0, 16, wxColour(220, 130, 60));
    AddFixedStringField(doc, "Hlavička", "gfxPath", 16, 64, wxColour(80, 160, 240));
    AddFixedStringField(doc, "Hlavička", "resPath", 80, 64, wxColour(65, 135, 210));

    doc.fields.push_back({ "Metadata", "unk1 / seqCount / unk3 / unk4", 144, 16, "int32[4]",
        "SeqCount: " + std::to_string(ReadI32(b, 148)), wxColour(70, 185, 120), false });
    doc.fields.push_back({ "Metadata", "angles (8 směrů)", 160, 64, "double[8]", "64 B", wxColour(70, 205, 205), false });

    int32_t frameCounts[8] = {};
    std::string fcStr;
    for (int i = 0; i < 8; ++i) {
        frameCounts[i] = ReadI32(b, 224 + i * 4);
        if (i > 0) fcStr += ", ";
        fcStr += std::to_string(frameCounts[i]);
    }
    doc.fields.push_back({ "Metadata", "frameCounts[8]", 224, 32, "int32[8]", fcStr, wxColour(230, 195, 70), false });
    doc.fields.push_back({ "Metadata", "collision[8]", 256, 32, "int32[8]", "32 B", wxColour(230, 95, 95), false });
    doc.fields.push_back({ "Metadata", "padding[13]", 288, 52, "padding", "52 B", wxColour(75, 75, 80), true });

    size_t off = 340;
    for (int s = 0; s < 8; ++s) {
        std::string cat = "Sekvence #" + std::to_string(s) + " (" + std::to_string(frameCounts[s]) + " snímků)";
        for (int i = 0; i < frameCounts[s] && off + 24 <= b.size(); ++i) {
            doc.fields.push_back({ cat, "Akce #" + std::to_string(i), off, 24, "int32[6]",
                "Fr:" + std::to_string(ReadI32(b, off)) + " | Delay:" + std::to_string(ReadI32(b, off + 4)) +
                " | MoveY:" + std::to_string(ReadI32(b, off + 12)) + " | Ev:" + std::to_string(ReadI32(b, off + 16)),
                wxColour(170, 110, 230), false });
            off += 24;
        }
    }
}

// ============================================================================
// 18. PID
// ============================================================================
void RawAnalyzers::AnalyzePid(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 20) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    size_t strLen = 0;
    std::string magic = ReadCString(b, 0, startOff, strLen);
    bool isV11 = (magic.find("1.1") != std::string::npos);
    size_t step = isV11 ? 20 : 16;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));
    if (startOff + 4 > b.size()) return;

    int32_t count = ReadI32(b, startOff);
    doc.fields.push_back({ "Hlavička", "totalCount", startOff, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t off = startOff + 4;
    for (int32_t i = 0; i < count && off + step <= b.size(); ++i) {
        int32_t cid = ReadI32(b, off);
        std::string cat = "Postava #" + std::to_string(i) + " (ID:" + std::to_string(cid) + ")";
        wxColour col(b[off + 8], b[off + 9], b[off + 10]);
        doc.fields.push_back({ cat, "characterId / unk1", off, 8, "int32[2]", std::to_string(cid) + " / " + std::to_string(ReadI32(b, off + 4)), wxColour(80, 160, 240), false });
        doc.fields.push_back({ cat, "Barva (RGBA)", off + 8, 4, "uint8[4]", wxString::Format("RGB(%u, %u, %u)", b[off + 8], b[off + 9], b[off + 10]).ToStdString(), col, false });
        doc.fields.push_back({ cat, "shad", off + 12, 4, "int32", std::to_string(ReadI32(b, off + 12)), wxColour(170, 110, 230), false });
        if (isV11) doc.fields.push_back({ cat, "fontId", off + 16, 4, "int32", std::to_string(ReadI32(b, off + 16)), wxColour(230, 195, 70), false });
        off += step;
    }
}

// ============================================================================
// 19. PTH
// ============================================================================
void RawAnalyzers::AnalyzePth(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 32) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));
    if (startOff + 8 > b.size()) return;

    doc.fields.push_back({ "Hlavička", "unkFlag", startOff, 4, "int32", std::to_string(ReadI32(b, startOff)), wxColour(110, 110, 125), false });
    int32_t totalPaths = ReadI32(b, startOff + 4);
    doc.fields.push_back({ "Hlavička", "totalPaths", startOff + 4, 4, "int32", std::to_string(totalPaths), wxColour(70, 185, 120), false });

    size_t off = startOff + 8;
    for (int32_t p = 0; p < totalPaths && off + 140 <= b.size(); ++p) {
        int32_t contours = ReadI32(b, off + 20);
        int32_t byteOff = ReadI32(b, off + 24);
        doc.fields.push_back({ "Cesty (Hlavičky 140B)", "Cesta #" + std::to_string(p), off, 140, "int32[35]",
            "Kontur:" + std::to_string(contours) + " | DataOff:0x" + wxString::Format("%X", byteOff).ToStdString(),
            wxColour(80, 160, 240), false });
        off += 140;
    }

    if (off < b.size()) {
        doc.fields.push_back({ "Geometrie", "Kontury a Vrcholy", off, b.size() - off, "int32[]",
            std::to_string(b.size() - off) + " B", wxColour(70, 205, 205), false });
    }
}

// ============================================================================
// 20. SPR
// ============================================================================
void RawAnalyzers::AnalyzeSpr(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 24) return;

    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, 20, wxColour(220, 130, 60));
    uint32_t count = ReadU32(b, 20);
    doc.fields.push_back({ "Hlavička", "Počet spritů (count)", 20, 4, "uint32", std::to_string(count), wxColour(70, 185, 120), false });

    size_t off = 24;
    for (uint32_t i = 0; i < count && off + 160 <= b.size(); ++i) {
        int32_t id = ReadI32(b, off), vis = ReadI32(b, off + 4);
        int32_t x = ReadI32(b, off + 8), y = ReadI32(b, off + 12), z = ReadI32(b, off + 16);
        int32_t fr = ReadI32(b, off + 20), flg = ReadI32(b, off + 24);
        if (x > 32767) x -= 65536;
        if (y > 32767) y -= 65536;

        std::string cat = "Sprite #" + std::to_string(i) + " (ID:" + std::to_string(id) + ")";
        doc.fields.push_back({ cat, "id / vis", off, 8, "int32[2]", std::to_string(id) + " / " + (vis ? "VID" : "SKR"), wxColour(230, 195, 70), false });
        doc.fields.push_back({ cat, "Pozice (X, Y, Z)", off + 8, 12, "int32[3]",
            std::to_string(x) + ", " + std::to_string(y) + " (Z:" + std::to_string(z) + ")", wxColour(70, 185, 120), false });
        doc.fields.push_back({ cat, "frameIndex / flag", off + 20, 8, "int32[2]", std::to_string(fr) + " / " + std::to_string(flg), wxColour(170, 110, 230), false });
        AddFixedStringField(doc, cat, "gfxPath", off + 28, 132, wxColour(80, 160, 240));
        off += 160;
    }
}

// ============================================================================
// 21. TLK
// ============================================================================
void RawAnalyzers::AnalyzeTlk(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 24) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));

    size_t off = startOff;
    if (off + 8 <= b.size()) {
        doc.fields.push_back({ "Hlavička", "globalSceneId", off, 4, "int32", std::to_string(ReadI32(b, off)), wxColour(70, 185, 120), false });
        doc.fields.push_back({ "Hlavička", "globalState", off + 4, 4, "int32", std::to_string(ReadI32(b, off + 4)), wxColour(70, 185, 120), false });
        off += 8;
    }

    if (off < b.size()) {
        doc.fields.push_back({ "Dialogový graf", "EntryPoints & Nodes Payload", off, b.size() - off, "int32[]",
            std::to_string((b.size() - off) / 4) + " int32 hodnot (" + std::to_string(b.size() - off) + " B)",
            wxColour(80, 160, 240), false });
    }
}

// ============================================================================
// 22. TXF (V22 & V42 - Full Uncapped Mapping)
// ============================================================================
void RawAnalyzers::AnalyzeTxf(RawDocument& doc) {
    const auto& b = doc.bytes;
    if (b.size() < 24) return;

    size_t startOff = FindAlignedCpHeaderEnd(b);
    AddFixedStringField(doc, "Hlavička", "Magic / Verze", 0, startOff, wxColour(220, 130, 60));
    if (startOff + 4 > b.size()) return;

    int32_t initialRead = ReadI32(b, startOff);
    bool isV42 = (initialRead == -8142);

    if (isV42) {
        doc.fields.push_back({ "Hlavička", "V42 Marker", startOff, 4, "int32", "-8142 (V42 UTF-16)", wxColour(170, 110, 230), false });
        size_t tableStart = startOff + 4;
        if (tableStart + 16 <= b.size() && ReadI32(b, tableStart) != 0 && ReadI32(b, tableStart + 12) == 0) {
            doc.fields.push_back({ "Hlavička", "V42 Extra Header", tableStart, 12, "int32[3]", "12 B", wxColour(110, 110, 125), false });
            tableStart += 12;
        }

        struct V42Entry { int id; size_t off; int parts; };
        std::vector<V42Entry> mapping;
        size_t dataBase = 0;

        for (int i = 0; i < 15000 && tableStart + i * 8 + 8 <= b.size(); ++i) {
            size_t loc = tableStart + i * 8;
            int32_t offVal = ReadI32(b, loc), flg = ReadI32(b, loc + 4);
            if (offVal >= 0 && offVal < 256 && flg > 256) std::swap(offVal, flg);
            if (offVal < 0 || offVal > 5000000 || flg > 255) { dataBase = loc; break; }
            mapping.push_back({ i, static_cast<size_t>(offVal), flg });
        }
        if (dataBase == 0) dataBase = std::min<size_t>(0xFE80, b.size());

        doc.fields.push_back({ "Slovník (Offset Table)", "V42 Mapping Table", tableStart, dataBase - tableStart, "int32[2][]",
            std::to_string(mapping.size()) + " slotů (" + std::to_string(dataBase - tableStart) + " B)", wxColour(230, 195, 70), false });

        for (const auto& m : mapping) {
            if (m.off == 0 && m.id != 0) continue;
            size_t curTextPtr = dataBase + m.off;
            int loopParts = (m.parts <= 0) ? 1 : std::min(m.parts, 50);

            for (int p = 0; p < loopParts && curTextPtr < b.size(); ++p) {

                size_t sPtr = curTextPtr;
                std::string preview = Utf16LeToUtf8(b, curTextPtr, sPtr, 60);

                size_t blockStart = (curTextPtr >= 264) ? (curTextPtr - 264) : curTextPtr;
                size_t blockLen = sPtr - blockStart;
                int32_t partSize = (curTextPtr >= 264 && blockStart + 4 <= b.size()) ? ReadI32(b, blockStart) : 0;
                if (partSize >= 264 && blockStart + static_cast<size_t>(partSize) <= b.size()) {
                    blockLen = static_cast<size_t>(partSize);
                }

                std::string name = "ID #" + std::to_string(m.id) + (loopParts > 1 ? (" [Část " + std::to_string(p + 1) + "]") : "");
                doc.fields.push_back({ "Textové bloky (V42)", name, blockStart, blockLen, "TxfBlockV42", preview, wxColour(80, 160, 240), false });

                if (p + 1 < loopParts) {
                    if (partSize < 264 || partSize > 50000) break;
                    curTextPtr = blockStart + static_cast<size_t>(partSize) + 264;
                }
            }
        }
    }
    else {
        int32_t count = initialRead;
        doc.fields.push_back({ "Hlavička", "Počet slotů (count)", startOff, 4, "int32", std::to_string(count), wxColour(70, 185, 120), false });
        if (count <= 0 || count >= 200000) return;

        size_t tableStart = startOff + 4;
        size_t tableBytes = std::min<size_t>(static_cast<size_t>(count) * 8, b.size() - tableStart);
        size_t dataStart = tableStart + tableBytes;

        doc.fields.push_back({ "Slovník (Offset Table)", "V22 Dictionary", tableStart, tableBytes, "int32[2][]",
            std::to_string(count) + " slotů (" + std::to_string(tableBytes) + " B)", wxColour(230, 195, 70), false });

        for (int32_t i = 0; i < count; ++i) {
            size_t loc = tableStart + static_cast<size_t>(i) * 8;
            if (loc + 8 > b.size()) break;
            int32_t off = ReadI32(b, loc);
            int32_t parts = ReadI32(b, loc + 4);
            if (off == 0 && i != 0) continue;

            size_t ptr = dataStart + static_cast<size_t>(off);
            int actualParts = (parts <= 0) ? 1 : std::min(parts, 50);

            for (int p = 0; p < actualParts; ++p) {
                if (ptr + 4 > b.size()) break;
                int32_t partSize = ReadI32(b, ptr);
                if (partSize < 264 || ptr + static_cast<size_t>(partSize) > b.size()) break;

                size_t sLen = 0;
                std::string rawStr = ReadCString(b, ptr + 264, static_cast<size_t>(partSize) - 264, sLen);
                std::string preview = Cp1250ToUtf8(rawStr, 60);

                std::string name = "ID #" + std::to_string(i) + (actualParts > 1 ? (" [Část " + std::to_string(p + 1) + "]") : "");
                doc.fields.push_back({ "Textové bloky (V22)", name, ptr, static_cast<size_t>(partSize), "TxfBlock", preview, wxColour(80, 160, 240), false });
                ptr += static_cast<size_t>(partSize);
            }
        }
    }
}