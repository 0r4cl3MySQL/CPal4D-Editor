#include "EnglishEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <map>
#include <algorithm>

static std::string TrimEng(const std::string& s) {
    size_t f = s.find_first_not_of(" \t\r\n\v");
    if (f == std::string::npos) return "";
    return s.substr(f, s.find_last_not_of(" \t\r\n\v") - f + 1);
}

static std::string ToLowerEng(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string JoinIntsEng(const std::vector<int>& v) {
    std::ostringstream oss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) oss << ",";
        oss << v[i];
    }
    return oss.str();
}

// Rewrites the English lesson and exam sections in the master cdromek INI while preserving all other sections.
bool EnglishEncoder::SaveMasterIni(
    const EnglishConfig& config,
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

    bool sameSection = config.examName.empty() || (ToLowerEng(config.lessonName) == ToLowerEng(config.examName));
    std::map<std::string, std::vector<std::string>> blocks;

    // 1. Build lesson section keys
    std::vector<std::string> lessonBlock;
    if (config.exitCbx >= 0) lessonBlock.push_back("exitcbx=" + std::to_string(config.exitCbx));
    if (config.examCbx >= 0) lessonBlock.push_back("examcbx=" + std::to_string(config.examCbx));
    if (config.globAns != -1 || config.lessonExtraParams.count("globans")) lessonBlock.push_back("globans=" + std::to_string(config.globAns));
    if (config.titlesCbx != -1) lessonBlock.push_back("titlescbx=" + std::to_string(config.titlesCbx));

    if (!config.lessonItems.empty()) {
        std::vector<int> cbx, et, ct, ans;
        bool hasCtext = false;
        for (const auto& it : config.lessonItems) {
            cbx.push_back(it.cbxId);
            et.push_back(it.eTextId);
            ct.push_back(it.cTextId);
            ans.push_back(it.ansId);
            if (it.cTextId >= 0) hasCtext = true;
        }
        lessonBlock.push_back("cbxids=" + JoinIntsEng(cbx));
        lessonBlock.push_back("etextids=" + JoinIntsEng(et));
        if (hasCtext) lessonBlock.push_back("ctextids=" + JoinIntsEng(ct));
        lessonBlock.push_back("eansids=" + JoinIntsEng(ans));
    }
    for (const auto& [k, v] : config.lessonExtraParams) {
        lessonBlock.push_back(k + "=" + v);
    }
    if (!config.examName.empty()) lessonBlock.push_back("exam=" + config.examName);
    lessonBlock.push_back("exam_typ=" + std::to_string(config.examType));

    // 2. Build exam section keys according to examType (1–4)
    std::vector<std::string> examBlock;
    if (!sameSection && config.examExitCbx >= 0) examBlock.push_back("exitcbx=" + std::to_string(config.examExitCbx));
    if (config.learnCbx >= 0) examBlock.push_back("learncbx=" + std::to_string(config.learnCbx));
    if (!config.learnParam.empty()) examBlock.push_back("learn=" + config.learnParam);
    if (!config.medalsAfter.empty()) examBlock.push_back("medalsafter=" + JoinIntsEng(config.medalsAfter));

    if (config.examType == 1) {
        if (config.eGlobAns >= 0) examBlock.push_back("e_globans=" + std::to_string(config.eGlobAns));
        if (!config.examItems.empty()) {
            std::vector<int> et, ec, eok, ebad;
            for (const auto& it : config.examItems) {
                et.push_back(it.textId);
                ec.push_back(it.cbxId);
                eok.push_back(it.okTextId >= 0 ? it.okTextId : config.goodTextId);
                ebad.push_back(it.badTextId >= 0 ? it.badTextId : config.badTextId);
            }
            examBlock.push_back("e_textids=" + JoinIntsEng(et));
            examBlock.push_back("e_cbxids=" + JoinIntsEng(ec));
            examBlock.push_back("e_anstextids_ok=" + JoinIntsEng(eok));
            examBlock.push_back("e_anstextids_bad=" + JoinIntsEng(ebad));
        }
    }
    else if (config.examType == 2) {
        if (config.eGlobAns >= 0) examBlock.push_back("e_globans=" + std::to_string(config.eGlobAns));
        if (config.badTextId >= 0) examBlock.push_back("e_badtextid=" + std::to_string(config.badTextId));
        if (config.goodTextId >= 0) examBlock.push_back("e_goodtextid=" + std::to_string(config.goodTextId));
        if (!config.iconGfxData.empty()) {
            std::string g = config.iconGfxData;
            std::replace(g.begin(), g.end(), '/', '\\');
            examBlock.push_back("e_icongfxdata=" + g);
        }
        if (!config.examItems.empty()) {
            std::vector<int> fr, ds, cb, tx, an, itx;
            bool hasIconTx = false;
            for (const auto& it : config.examItems) {
                fr.push_back(it.iconFrame);
                ds.push_back(it.dsId);
                cb.push_back(it.cbxId);
                tx.push_back(it.textId);
                an.push_back(it.ansId);
                itx.push_back(it.iconTextId);
                if (it.iconTextId >= 0) hasIconTx = true;
            }
            examBlock.push_back("e_iconframes=" + JoinIntsEng(fr));
            examBlock.push_back("e_dsids=" + JoinIntsEng(ds));
            examBlock.push_back("e_cbxids=" + JoinIntsEng(cb));
            examBlock.push_back("e_textids=" + JoinIntsEng(tx));
            examBlock.push_back("e_ansids=" + JoinIntsEng(an));
            if (hasIconTx) examBlock.push_back("e_icontexts=" + JoinIntsEng(itx));
        }
    }
    else if (config.examType == 3) {
        if (!config.iconGfxData.empty()) {
            std::string g = config.iconGfxData;
            std::replace(g.begin(), g.end(), '/', '\\');
            examBlock.push_back("gfxdata=" + g);
        }
    }
    else if (config.examType == 4) {
        if (config.eGlobAns >= 0) examBlock.push_back("globans=" + std::to_string(config.eGlobAns));
        if (!config.iconGfxData.empty()) {
            std::string g = config.iconGfxData;
            std::replace(g.begin(), g.end(), '/', '\\');
            examBlock.push_back("icons=" + g);
        }
        if (!config.examItems.empty()) {
            std::vector<int> w;
            for (const auto& it : config.examItems) w.push_back(it.textId);
            examBlock.push_back("words=" + JoinIntsEng(w));
        }
        if (config.goodTextId >= 0) examBlock.push_back("word_ok=" + std::to_string(config.goodTextId));
        if (config.badTextId >= 0) examBlock.push_back("word_bad=" + std::to_string(config.badTextId));
    }

    for (const auto& [k, v] : config.examExtraParams) {
        examBlock.push_back(k + "=" + v);
    }

    if (sameSection) {
        lessonBlock.push_back("");
        lessonBlock.insert(lessonBlock.end(), examBlock.begin(), examBlock.end());
        lessonBlock.push_back("");
        blocks[ToLowerEng(config.lessonName)] = std::move(lessonBlock);
    }
    else {
        lessonBlock.push_back("");
        examBlock.push_back("");
        blocks[ToLowerEng(config.lessonName)] = std::move(lessonBlock);
        blocks[ToLowerEng(config.examName)] = std::move(examBlock);
    }

    // 3. Splice updated section(s) into the master INI
    std::vector<std::string> outLines;
    bool skipping = false;
    for (const auto& rawLine : lines) {
        std::string trimmed = TrimEng(rawLine);
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimEng(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string curSec = ToLowerEng(noComment.substr(1, noComment.size() - 2));
            skipping = false;
            if (blocks.count(curSec)) {
                outLines.push_back(rawLine);
                for (const auto& nl : blocks[curSec]) outLines.push_back(nl);
                skipping = true;
                continue;
            }
        }
        if (!skipping) outLines.push_back(rawLine);
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}