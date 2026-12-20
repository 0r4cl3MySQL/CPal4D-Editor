#include "GratulaceEncoder.h"
#include <fstream>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

static std::string TrimGr(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

static void WriteGratulaceBlock(
    std::ostream& out,
    const GratulaceConfig& config,
    const std::vector<std::string>& preservedComments)
{
    out << "[gratulace]\n";
    for (const auto& c : preservedComments) out << c << "\n";
    if (!preservedComments.empty()) out << "\n";

    for (const auto& [k, v] : config.extraParams) {
        out << k << "=" << v << "\n";
    }
    if (!config.extraParams.empty() && !config.cols.empty()) out << "\n";

    for (const auto& [id, col] : config.cols) {
        std::string pfx = "col" + std::to_string(id) + "_";
        out << pfx << "gfxframe=" << col.gfxFrame << "\n";
        out << pfx << "typ=" << col.typ << "\n";
        out << pfx << "area=" << col.area << "\n\n";
    }
}

// Replaces (or appends) the [gratulace] section in destIniPath while preserving original comments and other sections.
bool GratulaceEncoder::Save(
    const GratulaceConfig& config,
    const fs::path& sourceIniPath,
    const fs::path& destIniPath)
{
    std::vector<std::string> lines;
    std::vector<std::string> comments;

    if (fs::exists(sourceIniPath)) {
        std::ifstream in(sourceIniPath);
        if (!in.is_open()) return false;
        std::string line;
        bool inGr = false;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);

            std::string tr = TrimGr(line);
            if (!tr.empty() && tr.front() == '[' && tr.back() == ']') {
                std::string sec = tr.substr(1, tr.size() - 2);
                std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
                inGr = (sec == "gratulace");
            }
            else if (inGr && (tr.rfind("//", 0) == 0 || tr.rfind(";", 0) == 0)) {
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

    bool inGr = false, wroteGr = false;
    for (const auto& raw : lines) {
        std::string tr = TrimGr(raw);
        if (!tr.empty() && tr.front() == '[' && tr.back() == ']') {
            std::string sec = tr.substr(1, tr.size() - 2);
            std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
            if (sec == "gratulace") {
                inGr = true;
                if (!wroteGr) {
                    WriteGratulaceBlock(out, config, comments);
                    wroteGr = true;
                }
                continue;
            }
            else if (inGr) {
                inGr = false;
            }
        }
        if (!inGr) out << raw << "\n";
    }

    if (!wroteGr) {
        if (!lines.empty()) out << "\n";
        WriteGratulaceBlock(out, config, comments);
    }

    return out.good();
}