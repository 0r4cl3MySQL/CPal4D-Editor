#include "MainMenu2Encoder.h"
#include <fstream>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

static std::string TrimMM2(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

static void WriteMainMenu2Block(
    std::ostream& out,
    const MainMenu2Config& config,
    const std::vector<std::string>& preservedComments)
{
    out << "[mainmenu]\n";
    for (const auto& c : preservedComments) out << c << "\n";
    out << "type=1\n\n";

    const std::vector<std::string> groupOrder = { "la", "sk", "kn", "ku" };
    for (const auto& grpKey : groupOrder) {
        auto it = config.groups.find(grpKey);
        if (it == config.groups.end() || it->second.icons.empty()) continue;

        for (const auto& [id, ic] : it->second.icons) {
            std::string pfx = grpKey + std::to_string(id) + "_";
            out << pfx << "gfxframe=" << ic.gfxFrame << "\n";
            out << pfx << "titleid=" << ic.titleId << "\n";
            out << pfx << "textid=" << ic.textId << "\n";
            out << pfx << "typ=" << ic.type << "\n";
            if (ic.choose != 0) out << pfx << "choose=" << ic.choose << "\n";
            out << pfx << "area=" << ic.area << "\n\n";
        }
    }

    if (!config.extraParams.empty()) {
        for (const auto& [k, v] : config.extraParams) {
            out << k << "=" << v << "\n";
        }
        out << "\n";
    }
}

// Replaces (or appends) the MainMenu 2 [mainmenu] section in destIniPath while preserving comments and other sections.
bool MainMenu2Encoder::Save(
    const MainMenu2Config& config,
    const fs::path& sourceIniPath,
    const fs::path& destIniPath)
{
    std::vector<std::string> lines;
    std::vector<std::string> comments;

    if (fs::exists(sourceIniPath)) {
        std::ifstream in(sourceIniPath);
        if (!in.is_open()) return false;
        std::string line;
        bool inMM = false;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);

            std::string tr = TrimMM2(line);
            if (!tr.empty() && tr.front() == '[' && tr.back() == ']') {
                std::string sec = tr.substr(1, tr.size() - 2);
                std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
                inMM = (sec == "mainmenu");
            }
            else if (inMM && (tr.rfind("//", 0) == 0 || tr.rfind(";", 0) == 0)) {
                comments.push_back(line);
            }
        }
    }

    if (destIniPath.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(destIniPath.parent_path(), ec);
    }

    std::ofstream out(destIniPath, std::ios::trunc);
    if (!out.is_open()) return false;

    bool inMM = false, wroteMM = false;
    for (const auto& raw : lines) {
        std::string tr = TrimMM2(raw);
        if (!tr.empty() && tr.front() == '[' && tr.back() == ']') {
            std::string sec = tr.substr(1, tr.size() - 2);
            std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
            if (sec == "mainmenu") {
                inMM = true;
                if (!wroteMM) {
                    WriteMainMenu2Block(out, config, comments);
                    wroteMM = true;
                }
                continue;
            }
            else if (inMM) {
                inMM = false;
            }
        }
        if (!inMM) out << raw << "\n";
    }

    if (!wroteMM) {
        if (!lines.empty()) out << "\n";
        WriteMainMenu2Block(out, config, comments);
    }

    return out.good();
}