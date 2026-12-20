#pragma once
#include "XQuestDecoder.h"
#include <filesystem>
#include <string>

/// Serializes an XQuestConfig back into its game INI format.
class XQuestEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited XQuest data.
    static std::string ResolveValidatedRelativePath(
        const XQuestConfig& cfg,
        const std::filesystem::path& editRoot);

    /// Writes the XQuestConfig to outPath; returns true on success.
    static bool Encode(const XQuestConfig& cfg, const std::filesystem::path& outPath);
};
