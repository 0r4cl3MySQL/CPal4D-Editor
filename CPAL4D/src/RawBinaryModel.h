#pragma once

#include <wx/colour.h>
#include <string>
#include <vector>
#include <cstdint>

/// Single annotated byte range inside a binary file for the RAW Viewer.
struct RawField {
    std::string category;     // Grouping category (e.g., "Hlavička", "Vrstva: SPR")
    std::string name;         // Field identifier (e.g., "width", "sprPath")
    size_t offset = 0;        // Byte offset from file start
    size_t length = 0;        // Byte length
    std::string dataType;     // Type label (e.g., "uint32", "char[64]", "padding")
    std::string decodedValue; // Human-readable decoded value
    wxColour color = wxColour(100, 160, 220);
    bool isPadding = false;
};

/// Analyzed binary file buffer paired with field annotations and an O(1) byte-to-field lookup table.
struct RawDocument {
    std::string fileName;
    std::string formatName;
    std::vector<uint8_t> bytes;
    std::vector<RawField> fields;

    // Lookup table mapping byte offset -> field index (-1 if unmapped)
    std::vector<int> byteToField;

    /// Rebuilds byteToField from the current bytes and fields vectors.
    void RebuildLookup() {
        byteToField.assign(bytes.size(), -1);
        for (int i = 0; i < static_cast<int>(fields.size()); ++i) {
            size_t end = std::min(bytes.size(), fields[i].offset + fields[i].length);
            for (size_t b = fields[i].offset; b < end; ++b) {
                byteToField[b] = i;
            }
        }
    }
};