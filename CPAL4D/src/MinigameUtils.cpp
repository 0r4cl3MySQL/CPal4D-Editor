#include "MinigameUtils.h"
#include <vector>

// Resolves an internal game asset path using engine priority: Edited/ -> Exported-patch*.res (highest first) -> primary/speech archives.
std::filesystem::path ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot) {
    if (internalPath.empty()) return std::filesystem::path();
    std::string normalized = internalPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');

    // 1. Highest priority: modified files in Edit/Edited/
    std::filesystem::path editedDir = editRoot / "Edited";
    if (std::filesystem::exists(editedDir)) {
        std::filesystem::path directEdited = editedDir / normalized;
        if (std::filesystem::exists(directEdited) && std::filesystem::is_regular_file(directEdited)) {
            return directEdited;
        }
        // Fallback recursive filename match inside Edited/ (excluded for root cdromek.ini)
        std::string targetName = std::filesystem::path(normalized).filename().string();
        std::transform(targetName.begin(), targetName.end(), targetName.begin(), ::tolower);
        if (targetName != "cdromek.ini") {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(editedDir)) {
                if (entry.is_regular_file()) {
                    std::string fname = entry.path().filename().string();
                    std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                    if (fname == targetName) return entry.path();
                }
            }
        }
    }

    // 2. Extracted patch archives (Exported-patch*.res, highest version first)
    if (std::filesystem::exists(editRoot) && std::filesystem::is_directory(editRoot)) {
        std::vector<std::filesystem::path> patchDirs;
        for (const auto& entry : std::filesystem::directory_iterator(editRoot)) {
            if (!entry.is_directory()) continue;
            std::string lower = entry.path().filename().string();
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower.rfind("exported-patch", 0) == 0) {
                patchDirs.push_back(entry.path());
            }
        }
        std::sort(patchDirs.rbegin(), patchDirs.rend());
        for (const auto& pDir : patchDirs) {
            std::filesystem::path tryPatch = pDir / normalized;
            if (std::filesystem::exists(tryPatch)) return tryPatch;
        }
    }

    // 3. Base game and speech archives
    std::filesystem::path tryCdromek = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(tryCdromek)) return tryCdromek;

    std::filesystem::path tryMini4l = editRoot / "Exported-mini4l.res" / normalized;
    if (std::filesystem::exists(tryMini4l)) return tryMini4l;

    std::filesystem::path trySpeech = editRoot / "Exported-speech.res" / normalized;
    if (std::filesystem::exists(trySpeech)) return trySpeech;

    std::filesystem::path tryDirect = editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;

    return std::filesystem::path();
}