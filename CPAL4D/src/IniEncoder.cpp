#include "IniEncoder.h"
#include <fstream>

// In-place updates key=newValue inside [section] within scene.content, appending the key or
// section if missing while preserving all surrounding comments and formatting.
void IniEncoder::InjectValue(IniScene& scene, const std::string& section, const std::string& key, const std::string& newValue) {
    std::string secTarget = "[" + section + "]";
    size_t secPos = scene.content.find(secTarget);

    // Append new section and key at EOF if the section does not exist yet
    if (secPos == std::string::npos) {
        if (!scene.content.empty() && scene.content.back() != '\n') scene.content += "\n";
        scene.content += "\n" + secTarget + "\n" + key + "=" + newValue + "\n";
        return;
    }

    size_t nextSecPos = scene.content.find("[", secPos + secTarget.length());
    size_t searchLimit = (nextSecPos == std::string::npos) ? scene.content.length() : nextSecPos;

    std::string keyTarget = key + "=";
    size_t keyPos = scene.content.find(keyTarget, secPos);

    if (keyPos != std::string::npos && keyPos < searchLimit) {
        // Replace existing value up to the end of the line
        size_t endOfLine = scene.content.find("\n", keyPos);
        if (endOfLine == std::string::npos) endOfLine = scene.content.length();

        scene.content.replace(keyPos + keyTarget.length(), endOfLine - (keyPos + keyTarget.length()), newValue);
    }
    else {
        // Insert new key=value at the end of the target section
        std::string insertion = key + "=" + newValue + "\n";
        size_t insertPos = (nextSecPos == std::string::npos) ? scene.content.length() : nextSecPos;
        scene.content.insert(insertPos, insertion);
    }
}

// Writes raw .ini text in binary mode to preserve original line endings.
bool IniEncoder::Encode(const std::string& filepath, const std::string& rawContent) {
    std::ofstream file(filepath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;
    file.write(rawContent.c_str(), rawContent.size());
    return file.good();
}

bool IniEncoder::Encode(const std::string& filepath, const IniScene& scene) {
    return Encode(filepath, scene.content);
}