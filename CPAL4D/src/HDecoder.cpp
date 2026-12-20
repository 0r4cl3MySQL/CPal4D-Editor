#include "HDecoder.h"
#include <fstream>
#include <sstream>

// Reads the entire .h file into memory and counts total lines and leading #define directives.
HScene HDecoder::Decode(const std::string& filepath) {
    HScene scene;
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) return scene;

    std::stringstream buffer;
    buffer << file.rdbuf();
    scene.content = buffer.str();

    std::istringstream stream(scene.content);
    std::string line;
    while (std::getline(stream, line)) {
        scene.lineCount++;
        size_t first = line.find_first_not_of(" \t\r\n");
        if (first != std::string::npos && line.compare(first, 7, "#define") == 0) {
            scene.defineCount++;
        }
    }
    return scene;
}