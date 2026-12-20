#pragma once

#include <vector>
#include <filesystem>
#include "TxfCanvas.h"

/// Patches and re-encodes Centauri CPal2D .txf files (V22 CP1250 and V42 UTF-16) in-place or by appending expanded chunks.
class TxfEncoder {
public:
    /// Reads txfFile, applies modified/injected UiEntry records, updates the offset dictionary, and writes back to disk.
    static bool Save(const std::filesystem::path& txfFile, const std::vector<UiEntry>& entries);

private:
    static std::vector<unsigned char> EncodeUTF16(const wxString& text);
    static std::vector<unsigned char> EncodeCP1250(const wxString& text);
};