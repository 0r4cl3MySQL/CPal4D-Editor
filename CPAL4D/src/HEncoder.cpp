#include "HEncoder.h"
#include <fstream>

// Writes raw text content directly to filepath in binary mode to preserve original line endings.
bool HEncoder::Encode(const std::string& filepath, const std::string& rawContent) {
    std::ofstream file(filepath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;
    file.write(rawContent.c_str(), rawContent.size());
    return file.good();
}