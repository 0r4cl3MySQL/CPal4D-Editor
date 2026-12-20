#include "EnglishDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>

static std::vector<int> ParseIntList(const std::string& s) {
    std::vector<int> res;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        size_t f = item.find_first_not_of(" \t\r\n\v");
        if (f == std::string::npos) continue;
        item = item.substr(f, item.find_last_not_of(" \t\r\n\v") - f + 1);
        try { res.push_back(std::stoi(item)); }
        catch (...) { res.push_back(-1); }
    }
    return res;
}

static int SafeStoi(const std::string& s, int defVal = -1) {
    try { return std::stoi(s); }
    catch (...) { return defVal; }
}

// Parses English minigame lesson and linked exam sections (types 1–4) from the master cdromek INI.
EnglishConfig EnglishDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    EnglishConfig cfg;
    std::filesystem::path cdromekPath;

    // Priority: Edited -> Exported-cdromek.res -> editRoot
    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited" / "Exported-cdromek.res",
        editRoot / "Edited",
        editRoot / "Exported-cdromek.res",
        editRoot
    };

    for (const auto& searchDir : searchDirs) {
        if (std::filesystem::exists(searchDir)) {
            for (const auto& entry : std::filesystem::directory_iterator(searchDir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);

                if (fname.find("cdromek") == 0 && fname.find(".ini") != std::string::npos) {
                    cdromekPath = entry.path();
                    if (fname == "cdromek.ini") break;
                }
            }
        }
        if (!cdromekPath.empty()) break;
    }

    if (cdromekPath.empty() || !std::filesystem::exists(cdromekPath)) return cfg;
    cfg.masterIniPath = cdromekPath;

    std::ifstream cdr(cdromekPath);
    std::string line, currentSection;

    std::string targetLesson = minigameName;
    std::transform(targetLesson.begin(), targetLesson.end(), targetLesson.begin(), ::tolower);
    std::string targetExam;

    std::vector<int> l_cbx, l_etext, l_ctext, l_ans;
    std::vector<int> e_cbx, e_text, e_ans, e_ds, e_frames, e_ok, e_bad, e_icontexts;

    while (std::getline(cdr, line)) {
        size_t first = line.find_first_not_of(" \t\r\n\v");
        if (first == std::string::npos) continue;
        line = line.substr(first, line.find_last_not_of(" \t\r\n\v") - first + 1);
        if (line.front() == ';' || line.find("//") == 0) continue;
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
            size_t last = line.find_last_not_of(" \t\r\n\v");
            if (last == std::string::npos) continue;
            line = line.substr(0, last + 1);
        }
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            continue;
        }

        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        key.erase(key.find_last_not_of(" \t\r\n\v") + 1);
        size_t vf = val.find_first_not_of(" \t\r\n\v");
        val = (vf == std::string::npos) ? "" : val.substr(vf, val.find_last_not_of(" \t\r\n\v") - vf + 1);
        std::transform(key.begin(), key.end(), key.begin(), ::tolower);

        bool inLesson = (currentSection == targetLesson);
        bool inExam = (!targetExam.empty() && currentSection == targetExam);
        if (!inLesson && !inExam) continue;

        if (inLesson) cfg.lessonName = targetLesson;
        if (inExam) cfg.examName = targetExam;

        if (key == "exam") {
            targetExam = val;
            std::transform(targetExam.begin(), targetExam.end(), targetExam.begin(), ::tolower);
            cfg.examName = targetExam;
            continue;
        }

        if (key == "exitcbx") {
            if (inExam && !inLesson) cfg.examExitCbx = SafeStoi(val);
            else cfg.exitCbx = SafeStoi(val);
        }
        else if (key == "examcbx") cfg.examCbx = SafeStoi(val);
        else if (key == "titlescbx") cfg.titlesCbx = SafeStoi(val);
        else if (key == "learncbx") cfg.learnCbx = SafeStoi(val);
        else if (key == "learn") cfg.learnParam = val;
        else if (key == "medalsafter") cfg.medalsAfter = ParseIntList(val);
        else if (key == "globans") {
            if (inExam && !inLesson) cfg.eGlobAns = SafeStoi(val);
            else cfg.globAns = SafeStoi(val);
        }
        else if (key == "e_globans") cfg.eGlobAns = SafeStoi(val);
        else if (key == "exam_typ") { cfg.examType = SafeStoi(val, 1); cfg.isEnglish = true; }

        // Lesson arrays
        else if (key == "cbxids") l_cbx = ParseIntList(val);
        else if (key == "etextids") { l_etext = ParseIntList(val); cfg.isEnglish = true; }
        else if (key == "ctextids") l_ctext = ParseIntList(val);
        else if (key == "eansids") l_ans = ParseIntList(val);

        // Exam arrays (types 1, 2, 4)
        else if (key == "e_cbxids") e_cbx = ParseIntList(val);
        else if (key == "e_textids" || key == "words") { e_text = ParseIntList(val); cfg.isEnglish = true; }
        else if (key == "e_ansids") e_ans = ParseIntList(val);
        else if (key == "e_dsids") e_ds = ParseIntList(val);
        else if (key == "e_iconframes") e_frames = ParseIntList(val);
        else if (key == "e_icontexts") e_icontexts = ParseIntList(val);
        else if (key == "e_anstextids_ok") { e_ok = ParseIntList(val); if (!e_ok.empty()) cfg.goodTextId = e_ok[0]; }
        else if (key == "e_anstextids_bad") { e_bad = ParseIntList(val); if (!e_bad.empty()) cfg.badTextId = e_bad[0]; }
        else if (key == "e_goodtextid" || key == "word_ok") cfg.goodTextId = SafeStoi(val);
        else if (key == "e_badtextid" || key == "word_bad") cfg.badTextId = SafeStoi(val);
        else if (key == "e_icongfxdata" || key == "icons" || key == "gfxdata") cfg.iconGfxData = val;
        else {
            cfg.extraParams[key] = val;
            if (inExam && !inLesson) cfg.examExtraParams[key] = val;
            else cfg.lessonExtraParams[key] = val;
        }
    }

    size_t count = std::max({ l_cbx.size(), l_etext.size(), l_ctext.size(), l_ans.size() });
    for (size_t i = 0; i < count; ++i) {
        EnglishLessonItem item;
        if (i < l_cbx.size()) item.cbxId = l_cbx[i];
        if (i < l_etext.size()) item.eTextId = l_etext[i];
        if (i < l_ctext.size()) item.cTextId = l_ctext[i];
        if (i < l_ans.size()) item.ansId = l_ans[i];
        cfg.lessonItems.push_back(item);
    }

    size_t eCount = std::max({ e_cbx.size(), e_text.size(), e_ans.size(), e_ds.size(), e_frames.size() });
    for (size_t i = 0; i < eCount; ++i) {
        EnglishExamItem item;
        if (i < e_cbx.size()) item.cbxId = e_cbx[i];
        if (i < e_text.size()) item.textId = e_text[i];
        if (i < e_ans.size()) item.ansId = e_ans[i];
        if (i < e_ds.size()) item.dsId = e_ds[i];
        if (i < e_frames.size()) item.iconFrame = e_frames[i];
        if (i < e_ok.size()) item.okTextId = e_ok[i];
        if (i < e_bad.size()) item.badTextId = e_bad[i];
        if (i < e_icontexts.size()) item.iconTextId = e_icontexts[i];
        cfg.examItems.push_back(item);
    }

    return cfg;
}