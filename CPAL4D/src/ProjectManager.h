#pragma once

#include <string>
#include <filesystem>
#include <vector>
#include <sqlite3.h>
#include <wx/wx.h>

/// Active project metadata stored in the .cp4db SQLite database.
struct ProjectConfig {
    std::string projectName;
    std::filesystem::path projectRoot;
    std::filesystem::path gameDirectory;
    std::string cdrIssue;
    bool isRomanian = false;
    std::string primaryGameRes = "cdromek.res"; // cdromek.res or mini4l.res
    std::string gameExeName = "cdromek.exe";    // cdromek.exe or mini4l.exe
};

/// Central SQLite persistence and asset path resolver for CPal4D projects.
class ProjectManager {
private:
    ProjectConfig m_currentProject;
    sqlite3* m_db = nullptr;

    bool InitializeDatabase(const std::filesystem::path& dbPath);

public:
    ProjectManager() = default;
    ~ProjectManager();

    // Project lifecycle
    bool CreateNewProject(
        const std::string& name,
        const std::string& savePath,
        const std::string& gamePath,
        const std::string& cdrIssue,
        bool isRomanian = false
    );
    bool LoadProject(const std::string& dbFilePath);
    bool RegisterExtractedFiles(const std::string& resFileName, const std::filesystem::path& exportFolder);
    int VerifyProjectIntegrity();
    /// Mirrors gameDirectory/videos/ into BackUp/videos and Edit/Videos and registers them in DB.
    bool SyncVideosFromGameDirectory();
    std::vector<std::string> GetPatchResFiles() const;

    /// Resolves a game-relative path in engine priority order:
    /// 1. Edit/Edited/ -> 2. Edit/Exported-patch*.res/ (highest first) -> 3. Edit/Exported-<primaryGameRes>/ -> 4. Edit/Exported-speech.res/
    std::filesystem::path ResolveGameFile(const std::string& innerRelPath) const;
    std::filesystem::path GetEditedFilePath(const std::string& relativePath);
    std::filesystem::path GetOriginalFilePath(const std::string& relativePath);

    // State & global user settings
    const ProjectConfig& GetCurrentProject() const { return m_currentProject; }
    bool IsProjectLoaded() const { return m_db != nullptr; }
    bool SetLastOpenedFile(const std::string& filePath);
    std::string GetLastOpenedFile();

    // Custom sprite naming & ROM background preference
    bool SaveSpriteName(const std::string& sprFile, int spriteIndex, const std::string& customName);
    std::string GetSpriteName(const std::string& sprFile, int spriteIndex);
    void SaveRomBackground(const std::string& romPath, int bgIndex);
    int GetRomBackground(const std::string& romPath);

    // TXF translations
    struct DbTxfRow {
        int id;
        int partIndex = 0;
        std::string text;
        int paByte;
        std::string audioPath;
        bool isInjected;
    };
    bool SaveTxfTranslation(const std::string& txfFile, int textId, int partIndex, const std::string& translatedText, int paByte, const std::string& audioPath, bool isInjected);
    std::vector<DbTxfRow> GetAllTxfTranslations(const std::string& txfFile);
    void ClearTxfTranslations(const std::string& txfFile);

    // GID modifications
    struct DbGidRow {
        int id;
        int partIndex;
        int type;
        int flag;
    };
    bool SaveGidModification(const std::string& gidFile, int id, int partIndex, int type, int flag);
    std::vector<DbGidRow> GetAllGidModifications(const std::string& gidFile);
    void ClearGidModifications(const std::string& gidFile);

    // FTI font modifications
    struct DbFtiRow {
        int id;
        int height;
        int width;
        int weight;
        bool italic;
        bool underline;
        bool strikeOut;
        int charSet;
        std::string faceName;
    };
    std::vector<DbFtiRow> GetAllFtiModifications(const std::string& relativePath);
    void ClearFtiModifications(const std::string& ftiFile);
    void SaveFtiModification(const std::string& relativePath, int id, int height, int width, int weight, bool italic, bool underline, bool strikeOut, int charSet, const std::string& faceName);

    // PID character profile modifications
    struct DbPidRow {
        int characterId;
        unsigned char r;
        unsigned char g;
        unsigned char b;
        int fontId;
    };
    std::vector<DbPidRow> GetAllPidModifications(const std::string& relativePath);
    void ClearPidModifications(const std::string& pidFile);
    void SavePidModification(const std::string& relativePath, int characterId, unsigned char r, unsigned char g, unsigned char b, int fontId);

    // TLK dialogue modifications & graph layout
    struct DbTlkRow {
        int questionId;
        int isTypeA;
        int stateBitmask;
        std::string choiceData;
    };
    struct DbTlkLayoutRow {
        int nodeId;
        double x;
        double y;
    };
    bool SaveTlkModification(const std::string& tlkFile, int questionId, int isTypeA, int stateBitmask, const std::string& choiceData);
    std::vector<DbTlkRow> GetAllTlkModifications(const std::string& tlkFile);
    void ClearTlkModifications(const std::string& tlkFile);
    void SaveTlkLayout(const std::string& tlkFile, int nodeId, double x, double y);
    std::vector<DbTlkLayoutRow> GetAllTlkLayouts(const std::string& tlkFile);

    // PA animation modifications
    struct DbPaActionRow {
        int seqIndex;
        int frameIndex;
        int gfxIndex;
        int delay;
        int stateId;
        int moveY;
        int eventId;
        int param;
    };
    bool SavePaModifications(const std::string& paFile, const std::vector<DbPaActionRow>& actions);
    std::vector<DbPaActionRow> GetAllPaModifications(const std::string& paFile);
    void ClearPaModifications(const std::string& paFile);

    // DEF lip-sync modifications
    struct DbDefRow {
        int entryIndex;
        int fileType;
        std::string filename;
        uint32_t frames[5][7];
    };
    bool SaveDefModifications(const std::string& defFile, const std::vector<DbDefRow>& entries);
    std::vector<DbDefRow> GetAllDefModifications(const std::string& defFile);
    void ClearDefModifications(const std::string& defFile);

    // MNU menu hitbox modifications
    struct DbMnuRow {
        int id;
        std::string name;
        int x1, y1, x2, y2;
        bool isVisible;
    };
    bool SaveMnuModification(const std::string& mnuFile, int id, const std::string& name, int x1, int y1, int x2, int y2, bool isVisible);
    std::vector<DbMnuRow> GetAllMnuModifications(const std::string& mnuFile);
    void ClearMnuModifications(const std::string& mnuFile);

    // ITM inventory item modifications
    struct DbItmRow {
        int id;
        int unk1;
        int frame1;
        int frame2;
        int actionId1;
        int actionId2;
    };
    bool SaveItmModification(const std::string& itmFile, int id, int unk1, int frame1, int frame2, int actionId1, int actionId2);
    std::vector<DbItmRow> GetAllItmModifications(const std::string& itmFile);
    void ClearItmModifications(const std::string& itmFile);

    // CRS cursor modifications
    struct DbCrsRow {
        int id;
        int frameIndex;
        std::string aniPath;
        std::string resPath;
    };
    bool SaveCrsModification(const std::string& crsFile, int id, int frameIndex, const std::string& aniPath, const std::string& resPath);
    std::vector<DbCrsRow> GetAllCrsModifications(const std::string& crsFile);
    void ClearCrsModifications(const std::string& crsFile);

    // CIN boot config modifications
    struct DbCinRow {
        std::string regKey, gameName, windowTitle, linkedFilesStr;
        int width, height, bpp, audioChannels, audioSampleRate, audioBits;
        bool exists = false;
    };
    bool SaveCinModification(const std::string& cinFile, const DbCinRow& data);
    DbCinRow GetCinModification(const std::string& cinFile);
    void ClearCinModifications(const std::string& cinFile);

    // INI modifications
    struct DbIniRow {
        bool exists = false;
        std::string content;
    };
    bool SaveIniModification(const std::string& relativePath, const std::string& content);
    DbIniRow GetIniModification(const std::string& relativePath);
    void ClearIniModifications(const std::string& relativePath);

    // DSK modifications
    struct DbDskRow {
        bool exists = false;
        std::string serializedData;
    };
    void ClearDskModifications(const std::string& relativePath);
    bool SaveDskModification(const std::string& relativePath, const std::string& serializedData);
    DbDskRow GetDskModification(const std::string& relativePath);

    // PTH modifications
    struct DbPthRow {
        bool exists = false;
        std::string serializedData;
    };
    void ClearPthModifications(const std::string& relativePath);
    bool SavePthModification(const std::string& relativePath, const std::string& serializedData = "");
    DbPthRow GetPthModification(const std::string& relativePath);

    // CBX modifications
    struct DbCbxRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveCbxModification(const std::string& relativePath, const std::string& serializedData);
    DbCbxRow GetCbxModification(const std::string& relativePath);
    void ClearCbxModifications(const std::string& relativePath);

    // FLT modifications
    struct DbFltRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveFltModification(const std::string& relativePath, const std::string& serializedData);
    DbFltRow GetFltModification(const std::string& relativePath);
    void ClearFltModifications(const std::string& relativePath);

    // SPR modifications
    struct DbSprRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveSprModification(const std::string& relativePath, const std::string& serializedData);
    DbSprRow GetSprModification(const std::string& relativePath);
    void ClearSprModifications(const std::string& relativePath);

    // ANS modifications
    struct DbAnsRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveAnsModification(const std::string& relativePath, const std::string& serializedData);
    DbAnsRow GetAnsModification(const std::string& relativePath);
    void ClearAnsModifications(const std::string& relativePath);

    // LAY modifications
    struct DbLayRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveLayModification(const std::string& relativePath, const std::string& serializedData);
    DbLayRow GetLayModification(const std::string& relativePath);
    void ClearLayModifications(const std::string& relativePath);

    // ANI modifications
    struct DbAniRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveAniModification(const std::string& relativePath, const std::string& serializedData);
    DbAniRow GetAniModification(const std::string& relativePath);
    void ClearAniModifications(const std::string& relativePath);

    // GFX modifications
    struct DbGfxRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveGfxModification(const std::string& relativePath, const std::string& serializedData);
    DbGfxRow GetGfxModification(const std::string& relativePath);
    void ClearGfxModifications(const std::string& relativePath);

    // ROM modifications
    struct DbRomRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveRomModification(const std::string& relativePath, const std::string& serializedData);
    DbRomRow GetRomModification(const std::string& relativePath);
    void ClearRomModifications(const std::string& relativePath);

    // Imported audio backups (SQLite BLOB)
    bool SaveImportedAudioBackup(const std::string& relativePath, const std::filesystem::path& srcFilePath);
    bool RestoreImportedAudioBackup(const std::string& relativePath, const std::filesystem::path& destFilePath);
    bool HasImportedAudioBackup(const std::string& relativePath);

    // Video NLE timeline modifications
    struct DbVideoRow {
        bool exists = false;
        std::string serializedData;
    };
    bool SaveVideoModification(const std::string& relativePath, const std::string& serializedData);
    DbVideoRow GetVideoModification(const std::string& relativePath);
    void ClearVideoModifications(const std::string& relativePath);
};