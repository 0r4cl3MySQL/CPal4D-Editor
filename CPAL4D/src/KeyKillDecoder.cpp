#include "KeyKillDecoder.h"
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

// Parses KeyKill / Pisar minigame settings from the master INI, flagging unused leftover ROMs.
KeyKillConfig KeyKillDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	KeyKillConfig config;
	std::string romName = romFile.stem().string();
	std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

	if (romName.find("pisar") != 0 && romName.find("keykill") != 0) return config;

	config.isKeyKill = true;
	config.name = romName;

	// 1. Parse master INI to verify the active ROM and load medals/hiscore
	std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
	std::filesystem::path masterPaths[] = {
		editRoot / "Edited" / expectedName,
		editRoot / "Edited" / "cdromek.ini",
		editRoot / expectedName,
		editRoot / "Exported-cdromek.res" / expectedName,
		editRoot / "cdromek.ini",
		editRoot / "Exported-cdromek.res" / "cdromek.ini"
	};

	bool foundInMaster = false;
	bool hasExplicitRoom = false;
	std::string expectedRomName;

	for (const auto& p : masterPaths) {
		if (std::filesystem::exists(p)) {
			auto masterData = ParseIni(p);
			for (const auto& pair : masterData) {
				if (pair.first.find("pisar") == 0 || pair.first.find("keykill") == 0) {
					foundInMaster = true;
					config.name = pair.first;

					if (pair.second.count("room")) {
						hasExplicitRoom = true;
						std::string roomPath = pair.second.at("room");
						std::replace(roomPath.begin(), roomPath.end(), '\\', '/');
						size_t slashPos = roomPath.find_last_of('/');
						expectedRomName = (slashPos != std::string::npos) ? roomPath.substr(slashPos + 1) : roomPath;
						std::transform(expectedRomName.begin(), expectedRomName.end(), expectedRomName.begin(), ::tolower);
					}

					if (!hasExplicitRoom || romName == expectedRomName) {
						if (pair.second.count("medalsafter")) config.medalsAfter = ParseIntList(pair.second.at("medalsafter"));
						if (pair.second.count("hiscore")) config.hiScore = std::stoi(pair.second.at("hiscore"));
						if (pair.second.count("numanims")) config.numAnims = std::stoi(pair.second.at("numanims"));
					}
					break;
				}
			}
			if (foundInMaster) break;
		}
	}

	// Mark as leftover if not referenced by the active master INI
	if (!foundInMaster || (hasExplicitRoom && romName != expectedRomName)) {
		config.isLeftover = true;
		return config;
	}

	// 2. Load optional minigame-specific INI [general] parameters if present
	std::filesystem::path specificIniPath;
	std::vector<std::filesystem::path> searchDirs = {
		editRoot / "pisar",
		editRoot / "keykill",
		editRoot / "Exported-cdromek.res" / "pisar",
		editRoot / "Exported-cdromek.res" / "keykill",
		romFile.parent_path()
	};

	for (const auto& dir : searchDirs) {
		if (std::filesystem::exists(dir) && std::filesystem::is_directory(dir)) {
			for (const auto& entry : std::filesystem::directory_iterator(dir)) {
				if (entry.is_regular_file()) {
					std::string fname = entry.path().filename().string();
					std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
					if ((fname.find("pisar") == 0 || fname.find("keykill") == 0) && fname.find(".ini") != std::string::npos) {
						specificIniPath = entry.path();
						break;
					}
				}
			}
		}
		if (!specificIniPath.empty()) break;
	}

	if (!specificIniPath.empty()) {
		auto xData = ParseIni(specificIniPath);
		if (xData.count("general")) {
			config.extraParams = xData["general"];
		}
	}

	return config;
}