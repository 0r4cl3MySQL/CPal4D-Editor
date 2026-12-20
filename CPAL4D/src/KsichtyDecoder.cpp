#include "KsichtyDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

static std::string TrimString(const std::string& str) {
	size_t first = str.find_first_not_of(" \t\r\n\v");
	if (std::string::npos == first) return "";
	size_t last = str.find_last_not_of(" \t\r\n\v");
	return str.substr(first, (last - first + 1));
}

static std::vector<int> ParseIntList(const std::string& line) {
	std::vector<int> res;
	std::stringstream ss(line);
	std::string item;
	while (std::getline(ss, item, ',')) {
		try { res.push_back(std::stoi(TrimString(item))); }
		catch (...) { res.push_back(0); }
	}
	return res;
}

static std::map<std::string, std::map<std::string, std::string>> ParseIni(const std::filesystem::path& path) {
	std::map<std::string, std::map<std::string, std::string>> iniData;
	std::ifstream file(path);
	if (!file.is_open()) return iniData;

	std::string line, currentSection;
	while (std::getline(file, line)) {
		size_t commentPos = line.find("//");
		if (commentPos != std::string::npos) line = line.substr(0, commentPos);
		line = TrimString(line);
		if (line.empty() || line[0] == ';') continue;

		if (line.front() == '[' && line.back() == ']') {
			currentSection = line.substr(1, line.size() - 2);
			std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
		}
		else {
			size_t eqPos = line.find('=');
			if (eqPos != std::string::npos) {
				std::string key = TrimString(line.substr(0, eqPos));
				std::string val = TrimString(line.substr(eqPos + 1));
				if (!val.empty() && val.front() == '"') val.erase(0, 1);
				if (!val.empty() && val.back() == '"') val.pop_back();
				std::transform(key.begin(), key.end(), key.begin(), ::tolower);
				iniData[currentSection][key] = val;
			}
		}
	}
	return iniData;
}

// Parses Ksichty / Xichty face-part GFX ranges and defaults from the master INI, with CDR-14 fallback for leftover ROMs.
KsichtyConfig KsichtyDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	KsichtyConfig config;
	std::string romName = romFile.stem().string();
	std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

	if (romName.find("ksichty") != 0 && romName.find("xichty") != 0) return config;

	std::filesystem::path masterIni;
	std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
	std::filesystem::path pathsToTry[] = {
		editRoot / "Edited" / expectedName,
		editRoot / "Edited" / "cdromek.ini",
		editRoot / expectedName,
		editRoot / "Exported-cdromek.res" / expectedName,
		editRoot / "cdromek.ini",
		editRoot / "Exported-cdromek.res" / "cdromek.ini"
	};

	std::map<std::string, std::map<std::string, std::string>> masterData;
	for (const auto& p : pathsToTry) {
		if (std::filesystem::exists(p)) {
			masterData = ParseIni(p);
			if (masterData.count(romName) || masterData.count("xichty") || masterData.count("ksichty")) {
				masterIni = p;
				break;
			}
		}
	}

	if (masterData.empty()) return config;

	std::string targetSection;
	if (masterData.count(romName)) targetSection = romName;
	else if (masterData.count("xichty")) targetSection = "xichty";
	else if (masterData.count("ksichty")) targetSection = "ksichty";

	// Unused leftover ROM: apply hardcoded CDR-14 paths and part arrays so preview still renders
	if (targetSection.empty()) {
		config.isKsichty = true;
		config.isLeftover = true;
		config.name = "Leftover_CDR14";

		config.gfxFiles.push_back(romName + "\\main.gfx");
		config.gfxFiles.push_back(romName + "\\casti.gfx");
		config.startgfx = { 7, 3, 9, 15, 23, 29, 38, 0 };
		config.numgfx = { 7, 6, 6, 8, 6, 9, 5, 3 };
		config.defsprites = { 0, 0, 0, 0, 0, 0, 0, 0 };
		return config;
	}

	config.isKsichty = true;
	config.name = targetSection;
	config.masterIniPath = masterIni;

	auto& sec = masterData[targetSection];
	config.hasGfxFname = sec.count("gfxfname") > 0;
	config.hasDefSprites = sec.count("defsprites") > 0;

	for (const auto& [k, v] : sec) {
		if (k != "gfxfname" && k != "medalsafter" && k != "startgfx" && k != "numgfx" && k != "defsprites") {
			config.extraParams[k] = v;
		}
	}

	if (sec.count("gfxfname")) {
		config.gfxFiles.push_back(sec["gfxfname"]);
	}
	else {
		config.gfxFiles.push_back(romName + "\\main.gfx");
		config.gfxFiles.push_back(romName + "\\casti.gfx");
	}

	if (sec.count("medalsafter")) config.medalsafter = ParseIntList(sec["medalsafter"]);
	else config.medalsafter = { 10, 20, 30 };

	std::string cleanIssue = cdrIssue;
	cleanIssue.erase(std::remove_if(cleanIssue.begin(), cleanIssue.end(), ::isspace), cleanIssue.end());
	bool isIssue14 = (cleanIssue == "14" || targetSection == "Ksichty");

	if (sec.count("startgfx")) config.startgfx = ParseIntList(sec["startgfx"]);
	else if (isIssue14) config.startgfx = { 7, 3, 9, 15, 23, 29, 38, 0 };
	else config.startgfx = std::vector<int>(8, 0);

	if (sec.count("numgfx")) config.numgfx = ParseIntList(sec["numgfx"]);
	else if (isIssue14) config.numgfx = { 7, 6, 6, 8, 6, 9, 5, 3 };
	else config.numgfx = std::vector<int>(8, 0);

	if (sec.count("defsprites")) config.defsprites = ParseIntList(sec["defsprites"]);
	else if (isIssue14) config.defsprites = std::vector<int>(8, 0);
	else config.defsprites = std::vector<int>(8, -1);

	while (config.startgfx.size() < 8) config.startgfx.push_back(0);
	while (config.numgfx.size() < 8) config.numgfx.push_back(0);
	while (config.defsprites.size() < 8) config.defsprites.push_back(-1);

	return config;
}