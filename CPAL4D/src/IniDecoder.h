#pragma once

#include <string>
#include <vector>

/// Single key=value configuration pair parsed from an .ini section.
struct IniKeyValue {
    std::string key;
    std::string value;
};

/// Named configuration section (e.g. [boulder_ed]) containing its key/value entries.
struct IniSection {
    std::string name;
    std::vector<IniKeyValue> items;
};

/// In-memory representation of a Centauri .ini configuration file.
struct IniScene {
    std::string content;                    // Raw text content for the text editor
    std::vector<IniSection> parsedSections; // Structured sections for minigame editors and Node Graph
};

/// Plain-text parser for .ini configuration files.
class IniDecoder {
public:
    /// Reads an .ini file from disk and parses its [Section] blocks and key=value pairs.
    static IniScene Decode(const std::string& filepath);
};