#include "DskEncoder.h"
#include <fstream>

// Writes a 32-bit signed integer into buffer at the given byte offset if within bounds.
void DskEncoder::WriteInt(std::vector<char>& buffer, size_t offset, int32_t value) {
    if (offset + 4 <= buffer.size()) {
        std::memcpy(buffer.data() + offset, &value, 4);
    }
}

// Writes a wxRect2DDouble as 4 int32s (left, top, right, bottom) at the given byte offset.
void DskEncoder::WriteRect(std::vector<char>& buffer, size_t offset, const wxRect2DDouble& rect) {
    WriteInt(buffer, offset, static_cast<int32_t>(rect.m_x));
    WriteInt(buffer, offset + 4, static_cast<int32_t>(rect.m_y));
    WriteInt(buffer, offset + 8, static_cast<int32_t>(rect.m_x + rect.m_width));
    WriteInt(buffer, offset + 12, static_cast<int32_t>(rect.m_y + rect.m_height));
}

// Patches modified DSK zone rectangles and colors into a copy of the original binary file
// to preserve all untouched engine fields and padding.
bool DskEncoder::Encode(const std::string& originalFilePath, const std::string& savePath, const DskScene& scene) {
    // 1. Read the entire original .dsk file into memory
    std::ifstream inFile(originalFilePath, std::ios::binary | std::ios::ate);
    if (!inFile.is_open()) return false;

    std::streamsize size = inFile.tellg();
    inFile.seekg(0, std::ios::beg);

    std::vector<char> buffer(size);
    if (!inFile.read(buffer.data(), size)) return false;
    inFile.close();

    // 2. Patch modified UI zone rectangles and RGB color values at their fixed offsets
    WriteRect(buffer, 176, scene.topBar);
    WriteRect(buffer, 192, scene.extendedBar);
    WriteRect(buffer, 224, scene.leftZone);
    WriteRect(buffer, 240, scene.rightZone);
    WriteRect(buffer, 388, scene.bottomZone);

    int32_t bgRaw = (scene.bgColor.Red() << 16) | (scene.bgColor.Green() << 8) | scene.bgColor.Blue();
    WriteInt(buffer, 272, bgRaw);

    int32_t textRaw = (scene.textColor.Red() << 16) | (scene.textColor.Green() << 8) | scene.textColor.Blue();
    WriteInt(buffer, 364, textRaw);

    // 3. Write patched buffer to destination
    std::ofstream outFile(savePath, std::ios::binary | std::ios::trunc);
    if (!outFile.is_open()) return false;

    outFile.write(buffer.data(), buffer.size());
    return outFile.good();
}