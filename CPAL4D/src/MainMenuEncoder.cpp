#include "MainMenuEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

static std::string TrimLine(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

static void WriteMainMenuBlock(
    std::ostream& out,
    const MainMenuConfig& config,
    const std::vector<std::string>& preservedComments)
{
    out << "[mainmenu]\n";

    for (const auto& c : preservedComments) out << c << "\n";
    if (!preservedComments.empty()) out << "\n";

    for (const auto& [k, v] : config.extraParams) {
        out << k << "=" << v << "\n";
    }
    if (!config.extraParams.empty() && !config.icons.empty()) out << "\n";

    for (const auto& [id, icon] : config.icons) {
        std::string prefix = "ico" + std::to_string(id) + "_";
        out << prefix << "gfxframe=" << icon.gfxFrame << "\n";
        out << prefix << "xpos=" << icon.xPos << "\n";
        out << prefix << "ypos=" << icon.yPos << "\n";
        out << prefix << "textid=" << icon.textId << "\n";
        out << prefix << "typ=" << icon.type << "\n";
        out << prefix << "area=" << icon.area << "\n\n";
    }
}

// Replaces (or appends) the legacy [mainmenu] section in destIniPath while preserving comments and other sections.
bool MainMenuEncoder::Save(
    const MainMenuConfig& config,
    const fs::path& sourceIniPath,
    const fs::path& destIniPath)
{
    std::vector<std::string> lines;
    std::vector<std::string> mainMenuComments;

    if (fs::exists(sourceIniPath)) {
        std::ifstream in(sourceIniPath);
        if (!in.is_open()) return false;
        std::string line;
        bool scanningMM = false;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);

            std::string trimmed = TrimLine(line);
            if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
                std::string sec = trimmed.substr(1, trimmed.size() - 2);
                std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
                scanningMM = (sec == "mainmenu");
            }
            else if (scanningMM && (trimmed.rfind("//", 0) == 0 || trimmed.rfind(";", 0) == 0)) {
                mainMenuComments.push_back(line);
            }
        }
    }

    if (destIniPath.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(destIniPath.parent_path(), ec);
    }

    std::ofstream out(destIniPath, std::ios::trunc);
    if (!out.is_open()) return false;

    bool inMainMenu = false;
    bool wroteMainMenu = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimLine(rawLine);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            std::string sec = trimmed.substr(1, trimmed.size() - 2);
            std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);

            if (sec == "mainmenu") {
                inMainMenu = true;
                if (!wroteMainMenu) {
                    WriteMainMenuBlock(out, config, mainMenuComments);
                    wroteMainMenu = true;
                }
                continue;
            }
            else if (inMainMenu) {
                inMainMenu = false;
            }
        }

        if (!inMainMenu) out << rawLine << "\n";
    }

    if (!wroteMainMenu) {
        if (!lines.empty()) out << "\n";
        WriteMainMenuBlock(out, config, mainMenuComments);
    }

    return out.good();
}