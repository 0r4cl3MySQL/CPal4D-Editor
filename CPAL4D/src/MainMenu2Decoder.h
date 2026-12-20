#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single selectable icon entry within a MainMenu2 sub-menu group.
struct MainMenu2Icon {
    int id = -1;
    int gfxFrame = 0;
    int titleId = -1;
    int textId = -1;
    int type = -1;
    int choose = 0;
    std::string area;
};

/// Named group of menu icons corresponding to a MainMenu2 room/category (e.g. kn, ku, la, sk).
struct MainMenu2Group {
    std::string displayName;
    std::map<int, MainMenu2Icon> icons;
};

/// Full MainMenu2 hub/sub-menu configuration decoded from INI.
struct MainMenu2Config {
    bool isMainMenu2 = false;
    std::map<std::string, MainMenu2Group> groups;
    std::map<std::string, std::string> extraParams;
};

/// Parser for MainMenu2 INI configuration files.
class MainMenu2Decoder {
public:
    /// Decodes MainMenu2 room groups, icon definitions, and TXF references from the project workspace.
    static MainMenu2Config Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};
