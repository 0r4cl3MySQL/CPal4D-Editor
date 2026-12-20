#include "IniDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>

// Reads an .ini file into raw content and parses its [Section] headers and key=value pairs
// (ignoring blank lines and // or ; comments).
IniScene IniDecoder::Decode(const std::string& filepath) {
    IniScene scene;
    std::ifstream file(filepath, std::ios::binary);

    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        scene.content = buffer.str();
    }

    std::istringstream stream(scene.content);
    std::string line;
    IniSection currentSection;
    bool hasSection = false;

    auto trim = [](std::string& s) {
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), s.end());
        };

    while (std::getline(stream, line)) {
        trim(line);
        if (line.empty() || line.starts_with("//") || line.starts_with(";")) continue;

        if (line.front() == '[' && line.back() == ']') {
            if (hasSection) scene.parsedSections.push_back(currentSection);
            currentSection = IniSection();
            currentSection.name = line.substr(1, line.length() - 2);
            hasSection = true;
        }
        else if (hasSection) {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                IniKeyValue kv;
                kv.key = line.substr(0, eqPos);
                kv.value = line.substr(eqPos + 1);
                trim(kv.key); trim(kv.value);
                currentSection.items.push_back(kv);
            }
        }
    }
    if (hasSection) scene.parsedSections.push_back(currentSection);

    return scene;
}