#include "PexesoEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <algorithm>

static std::string TrimPexEnc(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerPexEnc(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string JoinIntsPex(const std::vector<int>& vals) {
    std::ostringstream oss;
    for (size_t i = 0; i < vals.size(); ++i) {
        if (i > 0) oss << ",";
        oss << vals[i];
    }
    return oss.str();
}

static std::vector<std::string> BuildVariantBlock(const PexesoVariant& var) {
    std::vector<std::string> out;
    if (var.hasPexSize || var.pexsize != 0) out.push_back("pexsize=" + std::to_string(var.pexsize));
    if (var.pexsound != 0) out.push_back("pexsound=" + std::to_string(var.pexsound));
    if (!var.soundPath.empty()) out.push_back("soundpath=" + var.soundPath);
    if (!var.backGfx.empty()) out.push_back("back=" + var.backGfx);
    out.push_back("back_frame=" + std::to_string(var.backFrame));
    if (!var.cardGfx.empty()) out.push_back("gfx=" + var.cardGfx);
    out.push_back("gfx_back=" + std::to_string(var.cardBackFrame));
    if (var.gfxSound >= 0) out.push_back("gfx_sound=" + std::to_string(var.gfxSound));
    if (!var.gfxOdd.empty()) out.push_back("gfx_odd=" + JoinIntsPex(var.gfxOdd));
    if (!var.gfxEven.empty()) out.push_back("gfx_even=" + JoinIntsPex(var.gfxEven));
    for (const auto& [k, v] : var.extraParams) {
        out.push_back(k + "=" + v);
    }
    if (var.medalsAfter.size() >= 3) {
        out.push_back("");
        out.push_back("medalsafter=" + JoinIntsPex({ var.medalsAfter[0], var.medalsAfter[1], var.medalsAfter[2] }));
    }
    out.push_back("");
    return out;
}

// Rewrites all [pex*] variant sections in the master cdromek INI while preserving all other sections.
bool PexesoEncoder::SaveMasterIni(
    const PexesoConfig& config,
    const std::filesystem::path& origMasterIni,
    const std::filesystem::path& editedMasterIni)
{
    std::filesystem::path srcPath = std::filesystem::exists(editedMasterIni) ? editedMasterIni : origMasterIni;
    if (!std::filesystem::exists(srcPath)) return false;

    std::ifstream in(srcPath);
    if (!in.is_open()) return false;

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    in.close();

    std::map<std::string, std::vector<std::string>> blocks;
    for (const auto& [name, var] : config.variants) {
        blocks[ToLowerPexEnc(name)] = BuildVariantBlock(var);
    }

    std::set<std::string> written;
    std::vector<std::string> outLines;
    bool skipping = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimPexEnc(rawLine);
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimPexEnc(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string sec = ToLowerPexEnc(noComment.substr(1, noComment.size() - 2));
            skipping = false;

            if (blocks.count(sec)) {
                outLines.push_back(rawLine);
                for (const auto& nl : blocks[sec]) outLines.push_back(nl);
                written.insert(sec);
                skipping = true;
                continue;
            }
        }

        if (!skipping) outLines.push_back(rawLine);
    }

    for (const auto& [name, var] : config.variants) {
        std::string low = ToLowerPexEnc(name);
        if (!written.count(low) && blocks.count(low)) {
            outLines.push_back("[" + name + "]");
            for (const auto& nl : blocks[low]) outLines.push_back(nl);
        }
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}