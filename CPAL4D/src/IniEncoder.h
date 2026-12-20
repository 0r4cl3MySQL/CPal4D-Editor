#pragma once

#include "IniDecoder.h"
#include <string>
#include <filesystem>

/// Text-preserving writer and value injector for .ini configuration files.
class IniEncoder {
public:
    /// Updates or inserts key=newValue inside [section] within scene.content without disturbing comments or formatting.
    static void InjectValue(IniScene& scene, const std::string& section, const std::string& key, const std::string& newValue);

    /// Writes raw .ini text directly to filepath; returns true on success.
    static bool Encode(const std::string& filepath, const std::string& rawContent);
    /// Writes scene.content directly to filepath; returns true on success.
    static bool Encode(const std::string& filepath, const IniScene& scene);
};