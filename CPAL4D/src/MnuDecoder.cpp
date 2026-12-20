#include "MnuDecoder.h"
#include <fstream>
#include <cstdio>
#include <vector>
#include <cstring>

// Reads a null-terminated fixed-width string from the binary stream.
std::string MnuDecoder::ReadFixedString(std::ifstream& file, size_t length) {
    std::vector<char> buffer(length);
    file.read(buffer.data(), length);
    return std::string(buffer.data());
}

// Parses a Centauri CPal2D .mnu menu file:
//   - 14B header + 64B gfxFilename + 64B resFilename
//   - 40 fixed 16-byte hitbox slots from 0x268 to 0x4E8 (4 int32s: x1, y1, x2, y2)
//     * 0x268..0x308: Known Options menu controls (group 1)
//     * 0x318..0x4E8: Custom hitboxes (group 2) or filtered garbage-memory/empty slots (group 0)
MnuScene MnuDecoder::Decode(const std::string& filepath) {
    MnuScene scene;
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    scene.header = ReadFixedString(file, 14);
    scene.gfxFilename = ReadFixedString(file, 64);
    scene.resFilename = ReadFixedString(file, 64);

    int validBoxCounter = 1;

    for (size_t currentPos = 0x268; currentPos < 0x4E8; currentPos += 16) {
        if (currentPos + 16 > fileSize) break;

        file.seekg(currentPos, std::ios::beg);

        int32_t x1, y1, x2, y2;
        file.read(reinterpret_cast<char*>(&x1), 4);
        file.read(reinterpret_cast<char*>(&y1), 4);
        file.read(reinterpret_cast<char*>(&x2), 4);
        file.read(reinterpret_cast<char*>(&y2), 4);

        int w = x2 - x1;
        int h = y2 - y1;

        bool isKnown = (currentPos >= 0x268 && currentPos <= 0x308);

        // Guard against uninitialized garbage memory in unused slots
        bool isInsideScreen = (x1 >= 0 && x1 <= 800 && x2 >= 0 && x2 <= 800 && y1 >= 0 && y1 <= 600 && y2 >= 0 && y2 <= 600);
        bool isReasonableSize = (w >= 4 && h >= 4);
        bool isValidCustom = (!isKnown && isInsideScreen && isReasonableSize);

        MnuButton btn;
        btn.id = static_cast<int>(currentPos);

        char hexBuf[32];
        snprintf(hexBuf, sizeof(hexBuf), "%X", static_cast<int>(currentPos));
        std::string hexOffset = std::string(hexBuf);

        if (isKnown) {
            btn.group = 1;
            if (currentPos == 0x268) btn.name = "Hudba [-]";
            else if (currentPos == 0x278) btn.name = "Hudba [+]";
            else if (currentPos == 0x288) btn.name = "Hudba (Posuvník)";
            else if (currentPos == 0x298) btn.name = "Zvuk [-]";
            else if (currentPos == 0x2A8) btn.name = "Zvuk [+]";
            else if (currentPos == 0x2B8) btn.name = "Zvuk (Posuvník)";
            else if (currentPos == 0x2C8) btn.name = "Dabing [-]";
            else if (currentPos == 0x2D8) btn.name = "Dabing [+]";
            else if (currentPos == 0x2E8) btn.name = "Dabing (Posuvník)";
            else if (currentPos == 0x2F8) btn.name = "Potvrdit (Y)";
            else if (currentPos == 0x308) btn.name = "Zavřít (X)";

            btn.isActive = true;
            btn.isVisible = true;
            btn.rectX1 = x1; btn.rectY1 = y1;
            btn.rectX2 = x2; btn.rectY2 = y2;
        }
        else if (isValidCustom) {
            btn.group = 2;
            btn.name = "Hitbox " + std::to_string(validBoxCounter) + " (0x" + hexOffset + ")";
            validBoxCounter++;

            btn.isActive = true;
            btn.isVisible = false;
            btn.rectX1 = x1; btn.rectY1 = y1;
            btn.rectX2 = x2; btn.rectY2 = y2;
        }
        else {
            // Zero out garbage-memory / empty slots
            btn.group = 0;
            btn.name = "Prázdný slot";
            btn.isActive = false;
            btn.isVisible = false;
            btn.rectX1 = 0; btn.rectY1 = 0;
            btn.rectX2 = 0; btn.rectY2 = 0;
        }

        std::memcpy(&btn.rawBytes[0], &btn.rectX1, 4);
        std::memcpy(&btn.rawBytes[4], &btn.rectY1, 4);
        std::memcpy(&btn.rawBytes[8], &btn.rectX2, 4);
        std::memcpy(&btn.rawBytes[12], &btn.rectY2, 4);

        scene.buttons.push_back(btn);
    }

    return scene;
}