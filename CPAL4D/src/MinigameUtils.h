#pragma once

#include <string>
#include <filesystem>
#include <algorithm>

/// Resolves an internal Centauri asset path against Edited/, Exported-patch*.res, Exported-cdromek.res, and Exported-speech.res.
std::filesystem::path ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot);