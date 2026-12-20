#include "QuickmaniaDecoder.h"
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

static std::vector<std::string> ParseStrList(const std::string& line) {
	std::vector<std::string> res;
	std::stringstream ss(line);
	std::string item;
	while (std::getline(ss, item, ',')) {
		res.push_back(TrimString(item));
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

// Parses Quickmania / Banditi minigame configuration ([global], [bonus], [points], and [levelN]) plus master INI medals.
QuickmaniaConfig QuickmaniaDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	QuickmaniaConfig config;
	std::string romName = romFile.stem().string();
	std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

	bool isQuick = (romName.find("banditi") == 0 || romName.find("quickmania") == 0 ||
		romName == "inter" || (romName.size() >= 2 && romName[0] == 'q' && isdigit(romName[1])));

	if (!isQuick) return config;

	config.isQuickmania = true;
	config.name = romName;

	// Intermission room has no INI data
	if (romName == "inter") {
		config.isInter = true;
		return config;
	}

	// 1. Parse master INI for medals and high-score
	std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
	std::filesystem::path masterPaths[] = {
		editRoot / "Edited" / expectedName,
		editRoot / "Edited" / "cdromek.ini",
		editRoot / expectedName,
		editRoot / "Exported-cdromek.res" / expectedName,
		editRoot / "cdromek.ini",
		editRoot / "Exported-cdromek.res" / "cdromek.ini"
	};

	for (const auto& p : masterPaths) {
		if (std::filesystem::exists(p)) {
			auto masterData = ParseIni(p);
			std::string targetSection;
			for (const auto& pair : masterData) {
				if (pair.first.find("banditi") == 0 || pair.first.find("banditti") == 0 || pair.first.find("quickmania") == 0) {
					targetSection = pair.first;
					break;
				}
			}
			if (!targetSection.empty()) {
				if (masterData[targetSection].count("medalsafter")) config.medalsAfter = ParseIntList(masterData[targetSection]["medalsafter"]);
				if (masterData[targetSection].count("hiscore")) config.hiScore = std::stoi(masterData[targetSection]["hiscore"]);
				break;
			}
		}
	}

	// 2. Locate minigame-specific INI (Edited/ takes priority)
	std::filesystem::path specificIniPath;
	std::vector<std::filesystem::path> searchDirs = {
		editRoot / "Edited" / "banditti",
		editRoot / "Edited" / "banditi",
		editRoot / "Edited" / "quickmania",
		editRoot / "banditti",
		editRoot / "banditi",
		editRoot / "quickmania",
		editRoot / "Exported-cdromek.res" / "banditti",
		editRoot / "Exported-cdromek.res" / "banditi",
		editRoot / "Exported-cdromek.res" / "quickmania",
		romFile.parent_path(),
		romFile.parent_path().parent_path()
	};

	for (const auto& dir : searchDirs) {
		if (std::filesystem::exists(dir) && std::filesystem::is_directory(dir)) {
			for (const auto& entry : std::filesystem::directory_iterator(dir)) {
				if (entry.is_regular_file()) {
					std::string fname = entry.path().filename().string();
					std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
					if ((fname.find("banditi") == 0 || fname.find("quickmania") == 0) && fname.find(".ini") != std::string::npos) {
						specificIniPath = entry.path();
						break;
					}
				}
			}
		}
		if (!specificIniPath.empty()) break;
	}

	if (specificIniPath.empty()) return config;

	std::string parentFolder = specificIniPath.parent_path().filename().string();
	config.levelIniPath = parentFolder + "/" + specificIniPath.filename().string();

	auto qData = ParseIni(specificIniPath);
	if (qData.empty()) return config;

	auto getInt = [](const std::map<std::string, std::string>& m, const std::string& k, int def = 0) {
		return m.count(k) ? std::stoi(m.at(k)) : def;
		};

	// 3. Parse [global], [bonus], [points]
	if (qData.count("global")) config.numLevels = getInt(qData["global"], "levels", 0);

	if (qData.count("bonus")) {
		auto& b = qData["bonus"];
		config.bonus.showMin = getInt(b, "showmin", 0);
		config.bonus.showRnd = getInt(b, "showrnd", 0);
		config.bonus.extratime = getInt(b, "extratime", 0);
		if (b.count("anims")) config.bonus.anims = ParseStrList(b["anims"]);
		if (b.count("weigh")) config.bonus.weigh = ParseIntList(b["weigh"]);
		if (b.count("pts")) config.bonus.pts = ParseIntList(b["pts"]);
	}

	if (qData.count("points")) {
		auto& p = qData["points"];
		config.points.qbonus = getInt(p, "qbonus", 0);
		config.points.level = getInt(p, "level", 0);
		config.points.time = getInt(p, "time", 0);
	}

	// 4. Parse [level1]..[levelN]
	for (int i = 1; i <= config.numLevels + 5; ++i) {
		std::string sec = "level" + std::to_string(i);
		if (qData.count(sec)) {
			auto& s = qData[sec];
			QuickmaniaLevel lvl;

			lvl.showMin = getInt(s, "showmin", 0);
			lvl.showRnd = getInt(s, "showrnd", 0);
			lvl.maxSneks = getInt(s, "maxsneks", 0);
			lvl.time = getInt(s, "time", 0);
			lvl.snails = getInt(s, "snails", 0);

			if (s.count("snekanis")) lvl.snekAnis = ParseStrList(s["snekanis"]);
			if (s.count("snekdeaths")) lvl.snekDeaths = ParseStrList(s["snekdeaths"]);
			if (s.count("snekweigh")) lvl.snekWeigh = ParseIntList(s["snekweigh"]);
			if (s.count("snekkilled")) lvl.snekKilled = ParseIntList(s["snekkilled"]);
			if (s.count("snekpts")) lvl.snekPts = ParseIntList(s["snekpts"]);

			config.levels[i] = lvl;
		}
	}

	return config;
}