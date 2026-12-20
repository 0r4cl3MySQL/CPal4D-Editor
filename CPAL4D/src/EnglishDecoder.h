#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single interactive vocabulary item in an English lesson screen.
struct EnglishLessonItem {
    int cbxId = -1;
    int eTextId = -1;
    int cTextId = -1;
    int ansId = -1;
};

/// Single question/target entry in an English exam screen.
struct EnglishExamItem {
    int cbxId = -1;
    int textId = -1;
    int ansId = -1;
    int dsId = -1;
    int iconFrame = -1;
    int okTextId = -1;
    int badTextId = -1;
    int iconTextId = -1;
};

/// Full English minigame configuration covering both Lesson and Exam INI sections.
struct EnglishConfig {
    bool isEnglish = false;
    std::filesystem::path masterIniPath;

    // Lesson section
    std::string lessonName;
    int exitCbx = -1;
    int examCbx = -1;
    int titlesCbx = -1;
    int globAns = -1;

    std::string learnParam;
    std::vector<int> medalsAfter;
    std::vector<EnglishLessonItem> lessonItems;

    // Exam section
    std::string examName;
    int examType = 1; // 1: find, 2: place, 3: drops, 4: typing
    int examExitCbx = -1;
    int learnCbx = -1;
    int eGlobAns = -1;
    int goodTextId = -1;
    int badTextId = -1;
    std::string iconGfxData;
    std::vector<EnglishExamItem> examItems;

    // Preserved extra parameters per section for lossless INI re-encoding
    std::map<std::string, std::string> extraParams; // Compatibility alias for RomEditor PropertyGrid
    std::map<std::string, std::string> lessonExtraParams;
    std::map<std::string, std::string> examExtraParams;
};

/// Parser for English vocabulary/exam minigame INI configuration files.
class EnglishDecoder {
public:
    /// Decodes English lesson and exam definitions from the project workspace.
    static EnglishConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};
