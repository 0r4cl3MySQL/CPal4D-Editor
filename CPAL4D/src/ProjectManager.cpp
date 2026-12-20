#include "ProjectManager.h"
#include <iostream>
#include <algorithm>
#include <wx/textdlg.h>
#include <wx/dirdlg.h>
#include <fstream>

namespace fs = std::filesystem;

ProjectManager::~ProjectManager() {
    if (m_db) sqlite3_close(m_db);
}

// Creates a new project workspace (BackUp/, Edit/, Final/), copies original game archives
// and patch*.res files, initializes the .cp4db SQLite database, and mirrors game videos.
bool ProjectManager::CreateNewProject(const std::string& name, const std::string& savePath, const std::string& gamePath, const std::string& cdrIssue, bool isRomanian) {
    try {
        if (m_db) {
            sqlite3_close(m_db);
            m_db = nullptr;
        }

        fs::path root(savePath);
        root /= name;
        fs::path gameDir(gamePath);

        // Detect primary archive and executable (standard CD-Romek vs. mini4l variant)
        std::string primaryRes = "cdromek.res";
        std::string exeName = "cdromek.exe";
        if (!fs::exists(gameDir / "cdromek.res") && fs::exists(gameDir / "mini4l.res")) {
            primaryRes = "mini4l.res";
            exeName = "mini4l.exe";
        }

        fs::create_directories(root / "BackUp");
        fs::create_directories(root / ("Edit/Exported-" + primaryRes));
        fs::create_directories(root / "Edit/Exported-speech.res");
        fs::create_directories(root / "Edit/Edited");
        fs::create_directories(root / "Final");

        fs::path primarySrc = gameDir / primaryRes;
        fs::path speechSrc = gameDir / "speech.res";

        if (fs::exists(primarySrc)) {
            fs::copy_file(primarySrc, root / "BackUp" / primaryRes, fs::copy_options::overwrite_existing);
            fs::copy_file(primarySrc, root / "Edit" / primaryRes, fs::copy_options::overwrite_existing);
        }
        else {
            wxMessageBox(wxString::Format("Varování: soubor %s nebyl ve složce nalezen!", primaryRes), "Soubor nebyl nalezen", wxICON_WARNING);
        }

        if (fs::exists(speechSrc)) {
            fs::copy_file(speechSrc, root / "BackUp/speech.res", fs::copy_options::overwrite_existing);
            fs::copy_file(speechSrc, root / "Edit/speech.res", fs::copy_options::overwrite_existing);
        }
        else {
            wxMessageBox("Varování: soubor speech.res nebyl ve složce nalezen!", "Soubor nebyl nalezen", wxICON_WARNING);
        }

        // Copy all patch*.res archives (e.g. patch01.res) and prepare their export directories
        if (fs::exists(gameDir) && fs::is_directory(gameDir)) {
            for (const auto& entry : fs::directory_iterator(gameDir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::string lower = fname;
                std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
                if (lower.rfind("patch", 0) == 0 && entry.path().extension() == ".res") {
                    fs::copy_file(entry.path(), root / "BackUp" / fname, fs::copy_options::overwrite_existing);
                    fs::copy_file(entry.path(), root / "Edit" / fname, fs::copy_options::overwrite_existing);
                    fs::create_directories(root / ("Edit/Exported-" + fname));
                }
            }
        }

        fs::path dbPath = root / (name + ".cp4db");
        if (!InitializeDatabase(dbPath)) return false;

        auto saveSetting = [&](const char* key, const std::string& val) {
            const char* sql = "INSERT OR REPLACE INTO ProjectSettings (SettingKey, SettingValue) VALUES (?, ?);";
            sqlite3_stmt* stmt = nullptr;
            if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 2, val.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_step(stmt);
            }
            if (stmt) sqlite3_finalize(stmt);
            };

        saveSetting("CDRIssue", cdrIssue);
        saveSetting("IsRomanian", isRomanian ? "1" : "0");
        saveSetting("GameDirectory", gamePath);
        saveSetting("PrimaryGameRes", primaryRes);
        saveSetting("GameExeName", exeName);

        m_currentProject.projectName = name;
        m_currentProject.projectRoot = root;
        m_currentProject.gameDirectory = gameDir;
        m_currentProject.cdrIssue = cdrIssue;
        m_currentProject.isRomanian = isRomanian;
        m_currentProject.primaryGameRes = primaryRes;
        m_currentProject.gameExeName = exeName;

        SyncVideosFromGameDirectory();

        return true;
    }
    catch (const fs::filesystem_error& e) {
        wxMessageBox(wxString::Format("Filesystem Error: %s", e.what()), "Error", wxICON_ERROR);
        return false;
    }
}

// Returns a sorted list of patch*.res filenames found in Edit/.
std::vector<std::string> ProjectManager::GetPatchResFiles() const {
    std::vector<std::string> patches;
    fs::path editDir = m_currentProject.projectRoot / "Edit";
    if (!fs::exists(editDir)) return patches;

    for (const auto& entry : fs::directory_iterator(editDir)) {
        if (!entry.is_regular_file()) continue;
        std::string name = entry.path().filename().string();
        std::string lower = name;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower.rfind("patch", 0) == 0 && entry.path().extension() == ".res") {
            patches.push_back(name);
        }
    }
    std::sort(patches.begin(), patches.end());
    return patches;
}

// Mirrors the game's videos/ directory into BackUp/videos and Edit/Videos and registers them in DB.
bool ProjectManager::SyncVideosFromGameDirectory() {
    if (!m_db || m_currentProject.gameDirectory.empty() || !fs::exists(m_currentProject.gameDirectory)) {
        return false;
    }

    // Case-insensitive search for "videos" folder next to the game executable
    fs::path gameVideosDir;
    for (const auto& entry : fs::directory_iterator(m_currentProject.gameDirectory)) {
        if (!entry.is_directory()) continue;
        std::string name = entry.path().filename().string();
        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        if (name == "videos") {
            gameVideosDir = entry.path();
            break;
        }
    }
    if (gameVideosDir.empty()) return false;

    fs::path backupVideosDir = m_currentProject.projectRoot / "BackUp" / "videos";
    fs::path editVideosDir = m_currentProject.projectRoot / "Edit" / "Videos";
    fs::create_directories(backupVideosDir);
    fs::create_directories(editVideosDir);

    for (const auto& entry : fs::recursive_directory_iterator(gameVideosDir)) {
        if (!entry.is_regular_file()) continue;
        fs::path rel = fs::relative(entry.path(), gameVideosDir);
        fs::path backupDest = backupVideosDir / rel;
        fs::path editDest = editVideosDir / rel;

        fs::create_directories(backupDest.parent_path());
        fs::create_directories(editDest.parent_path());

        if (!fs::exists(backupDest)) fs::copy_file(entry.path(), backupDest, fs::copy_options::overwrite_existing);
        if (!fs::exists(editDest)) fs::copy_file(entry.path(), editDest, fs::copy_options::overwrite_existing);
    }

    // Re-register "videos" entries in ExportedFiles without duplicates
    sqlite3_exec(m_db, "DELETE FROM ExportedFiles WHERE ResFile = 'videos';", nullptr, nullptr, nullptr);
    return RegisterExtractedFiles("videos", editVideosDir);
}

// Resolves an engine-relative path in priority order:
// 1. Edit/Edited/ -> 2. Exported-patch*.res/ (highest first) -> 3. Exported-<primaryGameRes>/ -> 4. Exported-speech.res/
std::filesystem::path ProjectManager::ResolveGameFile(const std::string& innerRelPath) const {
    if (innerRelPath.empty()) return {};

    std::string clean = innerRelPath;
    std::replace(clean.begin(), clean.end(), '\\', '/');
    while (!clean.empty() && clean.front() == '/') clean.erase(0, 1);

    // Strip any accidental "Exported-*.res/" or "Edited/" prefix
    if (clean.rfind("Exported-", 0) == 0) {
        size_t slash = clean.find('/');
        if (slash != std::string::npos) clean = clean.substr(slash + 1);
    }
    else if (clean.rfind("Edited/", 0) == 0) {
        clean = clean.substr(7);
    }

    fs::path editDir = m_currentProject.projectRoot / "Edit";

    // 1. User's Edited folder (highest priority)
    fs::path editedCandidate = editDir / "Edited" / clean;
    if (fs::exists(editedCandidate)) return editedCandidate;

    // 2. Patch archives in reverse alphabetical order (e.g. patch02.res > patch01.res)
    auto patches = GetPatchResFiles();
    for (auto it = patches.rbegin(); it != patches.rend(); ++it) {
        fs::path patchCandidate = editDir / ("Exported-" + *it) / clean;
        if (fs::exists(patchCandidate)) return patchCandidate;
    }

    // 3. Primary game archive (cdromek.res or mini4l.res)
    fs::path primaryCandidate = editDir / ("Exported-" + m_currentProject.primaryGameRes) / clean;
    if (fs::exists(primaryCandidate)) return primaryCandidate;

    // 4. Speech archive fallback
    fs::path speechCandidate = editDir / "Exported-speech.res" / clean;
    if (fs::exists(speechCandidate)) return speechCandidate;

    return primaryCandidate;
}

// Opens an existing .cp4db project, ensures schema tables exist, and migrates missing
// settings or video directories for older project versions.
bool ProjectManager::LoadProject(const std::string& dbFilePath) {
    fs::path dbPath(dbFilePath);

    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }

    if (!fs::exists(dbPath)) {
        wxMessageBox(_("Soubor projektu neexistuje!"), _("Chyba"), wxICON_ERROR);
        return false;
    }

    if (sqlite3_open(dbPath.string().c_str(), &m_db) != SQLITE_OK) {
        wxMessageBox(_("Nepodařilo se načíst databázi projektu! Zkontrolujte, zda není soubor poškozen."), _("Chyba DB"), wxICON_ERROR);
        return false;
    }

    m_currentProject.projectRoot = dbPath.parent_path();
    m_currentProject.projectName = dbPath.stem().string();

    InitializeDatabase(dbPath);

    auto loadSetting = [&](const char* key) -> std::string {
        const char* sql = "SELECT SettingValue FROM ProjectSettings WHERE SettingKey = ?;";
        sqlite3_stmt* stmt = nullptr;
        std::string val;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
                if (txt) val = txt;
            }
        }
        if (stmt) sqlite3_finalize(stmt);
        return val;
        };

    auto saveSetting = [&](const char* key, const std::string& val) {
        const char* sql = "INSERT OR REPLACE INTO ProjectSettings (SettingKey, SettingValue) VALUES (?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, val.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
        }
        if (stmt) sqlite3_finalize(stmt);
        };

    m_currentProject.cdrIssue = loadSetting("CDRIssue");
    m_currentProject.isRomanian = (loadSetting("IsRomanian") == "1");
    m_currentProject.gameDirectory = loadSetting("GameDirectory");

    // Auto-detect primary .res and .exe for legacy projects missing these keys
    m_currentProject.primaryGameRes = loadSetting("PrimaryGameRes");
    if (m_currentProject.primaryGameRes.empty()) {
        if (!fs::exists(m_currentProject.projectRoot / "Edit/cdromek.res") &&
            fs::exists(m_currentProject.projectRoot / "Edit/mini4l.res")) {
            m_currentProject.primaryGameRes = "mini4l.res";
        }
        else {
            m_currentProject.primaryGameRes = "cdromek.res";
        }
    }

    m_currentProject.gameExeName = loadSetting("GameExeName");
    if (m_currentProject.gameExeName.empty()) {
        m_currentProject.gameExeName = (m_currentProject.primaryGameRes == "mini4l.res") ? "mini4l.exe" : "cdromek.exe";
    }

    // Prompt to recover missing GameDirectory in legacy projects
    if (m_currentProject.gameDirectory.empty()) {
        wxDirDialog dirDialog(nullptr, _("Tento projekt pochází ze starší verze a chybí mu cesta k původní hře.\n\nVyberte prosím složku, kde je hra nainstalována:"), "", wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);

        if (dirDialog.ShowModal() == wxID_OK) {
            m_currentProject.gameDirectory = dirDialog.GetPath().ToStdString();
            saveSetting("GameDirectory", m_currentProject.gameDirectory.string());
        }
    }

    // Prompt to recover missing CDRIssue in legacy projects
    if (m_currentProject.cdrIssue.empty()) {
        wxString input = wxGetTextFromUser(
            _("Tento projekt pochází ze starší verze a chybí mu identifikátor CD-Romku.\n\nZadejte prosím číslo CD-Romku (např. 22):"),
            _("Aktualizace starého projektu")
        );

        m_currentProject.cdrIssue = input.ToStdString();
        saveSetting("CDRIssue", m_currentProject.cdrIssue);
    }

    // Auto-migrate videos folder for older projects
    fs::path editVideosDir = m_currentProject.projectRoot / "Edit" / "Videos";
    if (!fs::exists(editVideosDir) || fs::is_empty(editVideosDir)) {
        SyncVideosFromGameDirectory();
    }

    return true;
}

// Opens the SQLite database (if not already open) and creates all required tables if missing.
bool ProjectManager::InitializeDatabase(const fs::path& dbPath) {
    if (!m_db && sqlite3_open(dbPath.string().c_str(), &m_db) != SQLITE_OK) {
        wxMessageBox("Failed to create SQLite Database!", "DB Error", wxICON_ERROR);
        return false;
    }

    const char* sqlCreateTables =
        "CREATE TABLE IF NOT EXISTS ExportedFiles ("
        "ID INTEGER PRIMARY KEY AUTOINCREMENT, "
        "ResFile TEXT NOT NULL, "
        "FilePath TEXT NOT NULL, "
        "IsEdited INTEGER DEFAULT 0);";

    const char* sqlCreateConfigTable =
        "CREATE TABLE IF NOT EXISTS ProjectSettings ("
        "SettingKey TEXT PRIMARY KEY, "
        "SettingValue TEXT NOT NULL);";

    // Txf Editor
    const char* sqlCreateTxfTable =
        "CREATE TABLE IF NOT EXISTS TxfTranslations ("
        "TxfFile TEXT NOT NULL, "
        "TextID INTEGER NOT NULL, "
        "PartIndex INTEGER NOT NULL DEFAULT 0, "
        "TranslatedText TEXT, "
        "PaByte INTEGER, "
        "AudioPath TEXT, "
        "IsInjected INTEGER DEFAULT 0, "
        "PRIMARY KEY(TxfFile, TextID, PartIndex));";

    // Gid Editor
    const char* sqlCreateGidTable =
        "CREATE TABLE IF NOT EXISTS GidModifications ("
        "GidFile TEXT NOT NULL, "
        "EntryID INTEGER NOT NULL, "
        "PartIndex INTEGER NOT NULL, "
        "Type INTEGER NOT NULL, "
        "Flag INTEGER NOT NULL, "
        "PRIMARY KEY(GidFile, EntryID, PartIndex));";

    // Fti Editor
    const char* sqlCreateFtiTable =
        "CREATE TABLE IF NOT EXISTS FtiModifications ("
        "FtiFile TEXT NOT NULL, "
        "EntryID INTEGER NOT NULL, "
        "Height INTEGER NOT NULL, "
        "Width INTEGER NOT NULL, "
        "Weight INTEGER NOT NULL, "
        "Italic INTEGER NOT NULL, "
        "Underline INTEGER NOT NULL, "
        "StrikeOut INTEGER NOT NULL, "
        "CharSet INTEGER NOT NULL, "
        "FaceName TEXT NOT NULL, "
        "PRIMARY KEY(FtiFile, EntryID));";

    // Pid Editor
    const char* sqlCreatePidTable =
        "CREATE TABLE IF NOT EXISTS PidModifications ("
        "PidFile TEXT NOT NULL, "
        "CharacterID INTEGER NOT NULL, "
        "R INTEGER NOT NULL, "
        "G INTEGER NOT NULL, "
        "B INTEGER NOT NULL, "
        "FontID INTEGER NOT NULL, "
        "PRIMARY KEY(PidFile, CharacterID));";

    // TLK Editor & Graph Layout
    const char* sqlCreateTlkTable =
        "CREATE TABLE IF NOT EXISTS TlkModifications ("
        "TlkFile TEXT NOT NULL, "
        "QuestionID INTEGER NOT NULL, "
        "IsTypeA INTEGER NOT NULL, "
        "StateBitmask INTEGER NOT NULL, "
        "ChoiceData TEXT NOT NULL, "
        "PRIMARY KEY(TlkFile, QuestionID));";

    const char* sqlCreateTlkLayoutTable =
        "CREATE TABLE IF NOT EXISTS TlkLayout ("
        "TlkFile TEXT NOT NULL, "
        "NodeID INTEGER NOT NULL, "
        "PosX REAL NOT NULL, "
        "PosY REAL NOT NULL, "
        "PRIMARY KEY(TlkFile, NodeID));";

    // PA Editor
    const char* sqlCreatePaTable =
        "CREATE TABLE IF NOT EXISTS PaActions ("
        "PaFile TEXT NOT NULL, "
        "SeqIndex INTEGER NOT NULL, "
        "FrameIndex INTEGER NOT NULL, "
        "GfxIndex INTEGER NOT NULL, "
        "Delay INTEGER NOT NULL, "
        "StateID INTEGER NOT NULL, "
        "MoveY INTEGER NOT NULL, "
        "EventID INTEGER NOT NULL, "
        "Param INTEGER NOT NULL, "
        "PRIMARY KEY(PaFile, SeqIndex, FrameIndex));";

    // Def Editor
    const char* sqlCreateDefTable =
        "CREATE TABLE IF NOT EXISTS DefModifications ("
        "DefFile TEXT NOT NULL, "
        "EntryIndex INTEGER NOT NULL, "
        "FileType INTEGER NOT NULL, "
        "TargetFilename TEXT NOT NULL, "
        "FramesData BLOB NOT NULL, "
        "PRIMARY KEY(DefFile, EntryIndex));";

    // Mnu Editor
    const char* sqlCreateMnuTable =
        "CREATE TABLE IF NOT EXISTS MnuModifications ("
        "MnuFile TEXT NOT NULL, "
        "BtnID INTEGER NOT NULL, "
        "Name TEXT NOT NULL, "
        "X1 INTEGER NOT NULL, "
        "Y1 INTEGER NOT NULL, "
        "X2 INTEGER NOT NULL, "
        "Y2 INTEGER NOT NULL, "
        "IsVisible INTEGER NOT NULL, "
        "PRIMARY KEY(MnuFile, BtnID));";

    // Itm Editor
    const char* sqlCreateItmTable =
        "CREATE TABLE IF NOT EXISTS ItmModifications ("
        "ItmFile TEXT NOT NULL, "
        "ItemID INTEGER NOT NULL, "
        "Unk1 INTEGER NOT NULL, "
        "Frame1 INTEGER NOT NULL, "
        "Frame2 INTEGER NOT NULL, "
        "ActionId1 INTEGER NOT NULL, "
        "ActionId2 INTEGER NOT NULL, "
        "PRIMARY KEY(ItmFile, ItemID));";

    // Crs Editor
    const char* sqlCreateCrsTable =
        "CREATE TABLE IF NOT EXISTS CrsModifications ("
        "CrsFile TEXT NOT NULL, "
        "CursorID INTEGER NOT NULL, "
        "FrameIndex INTEGER NOT NULL, "
        "AniPath TEXT, "
        "ResPath TEXT, "
        "PRIMARY KEY(CrsFile, CursorID));";

    // Cin Editor
    const char* sqlCreateCinTable =
        "CREATE TABLE IF NOT EXISTS CinModifications ("
        "CinFile TEXT PRIMARY KEY, RegKey TEXT, GameName TEXT, WindowTitle TEXT, LinkedFiles TEXT, "
        "Width INTEGER, Height INTEGER, Bpp INTEGER, AudioChannels INTEGER, AudioSampleRate INTEGER, AudioBits INTEGER);";

    // INI Editor
    const char* sqlCreateIniTable =
        "CREATE TABLE IF NOT EXISTS IniModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "Content TEXT);";

    // DSK Editor
    const char* sqlCreateDskTable =
        "CREATE TABLE IF NOT EXISTS DskModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // PTH Editor
    const char* sqlCreatePthTable =
        "CREATE TABLE IF NOT EXISTS PthModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // CBX Editor
    const char* sqlCreateCbxTable =
        "CREATE TABLE IF NOT EXISTS CbxModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // FLT Editor
    const char* sqlCreateFltTable =
        "CREATE TABLE IF NOT EXISTS FltModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // SPR Editor
    const char* sqlCreateSprTable =
        "CREATE TABLE IF NOT EXISTS SpriteNames ("
        "SprFile TEXT NOT NULL, "
        "SpriteIndex INTEGER NOT NULL, "
        "CustomName TEXT NOT NULL, "
        "PRIMARY KEY(SprFile, SpriteIndex));"
        "CREATE TABLE IF NOT EXISTS SprModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // ANS Editor
    const char* sqlCreateAnsTable =
        "CREATE TABLE IF NOT EXISTS AnsModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // LAY Editor
    const char* sqlCreateLayTable =
        "CREATE TABLE IF NOT EXISTS LayModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // ANI Editor
    const char* sqlCreateAniTable =
        "CREATE TABLE IF NOT EXISTS AniModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // GFX Editor
    const char* sqlCreateGfxTable =
        "CREATE TABLE IF NOT EXISTS GfxModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // ROM Editor
    const char* sqlCreateRomTable =
        "CREATE TABLE IF NOT EXISTS RomModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    // Imported audio backup
    const char* sqlCreateAudioBackupTable =
        "CREATE TABLE IF NOT EXISTS ImportedAudioBackups ("
        "FilePath TEXT PRIMARY KEY, "
        "OriginalData BLOB NOT NULL);";

    // Video Editor
    const char* sqlCreateVideoTable =
        "CREATE TABLE IF NOT EXISTS VideoModifications ("
        "FilePath TEXT PRIMARY KEY, "
        "SerializedData TEXT);";

    char* errMsg = nullptr;
    sqlite3_exec(m_db, sqlCreateTables, nullptr, nullptr, &errMsg);             // Create default tables
    sqlite3_exec(m_db, sqlCreateSprTable, nullptr, nullptr, &errMsg);           // SPR Editor
    sqlite3_exec(m_db, sqlCreateConfigTable, nullptr, nullptr, &errMsg);        // Main Config table
    sqlite3_exec(m_db, sqlCreateTxfTable, nullptr, nullptr, &errMsg);           // TXF Editor
    sqlite3_exec(m_db, sqlCreateGidTable, nullptr, nullptr, &errMsg);           // GID Editor
    sqlite3_exec(m_db, sqlCreateFtiTable, nullptr, nullptr, &errMsg);           // FTI Editor
    sqlite3_exec(m_db, sqlCreatePidTable, nullptr, nullptr, &errMsg);           // Pid Editor
    sqlite3_exec(m_db, sqlCreateTlkTable, nullptr, nullptr, &errMsg);           // TLK Editor
    sqlite3_exec(m_db, sqlCreateTlkLayoutTable, nullptr, nullptr, &errMsg);     // TLK Editor
    sqlite3_exec(m_db, sqlCreatePaTable, nullptr, nullptr, &errMsg);            // PA Editor
    sqlite3_exec(m_db, sqlCreateDefTable, nullptr, nullptr, &errMsg);           // DEF Editor
    sqlite3_exec(m_db, sqlCreateMnuTable, nullptr, nullptr, &errMsg);           // MNU Editor
    sqlite3_exec(m_db, sqlCreateItmTable, nullptr, nullptr, &errMsg);           // ITM Editor
    sqlite3_exec(m_db, sqlCreateCrsTable, nullptr, nullptr, &errMsg);           // CRS Editor
    sqlite3_exec(m_db, sqlCreateCinTable, nullptr, nullptr, &errMsg);           // CIN Editor
    sqlite3_exec(m_db, sqlCreateIniTable, nullptr, nullptr, &errMsg);           // INI Editor
    sqlite3_exec(m_db, sqlCreateDskTable, nullptr, nullptr, &errMsg);           // DSK Editor
    sqlite3_exec(m_db, sqlCreatePthTable, nullptr, nullptr, &errMsg);           // PTH Editor
    sqlite3_exec(m_db, sqlCreateCbxTable, nullptr, nullptr, &errMsg);           // CBX Editor
    sqlite3_exec(m_db, sqlCreateFltTable, nullptr, nullptr, &errMsg);           // FLT Editor
    sqlite3_exec(m_db, sqlCreateSprTable, nullptr, nullptr, &errMsg);           // SPR Editor
    sqlite3_exec(m_db, sqlCreateAnsTable, nullptr, nullptr, &errMsg);           // ANS Editor
    sqlite3_exec(m_db, sqlCreateLayTable, nullptr, nullptr, &errMsg);           // LAY Editor
    sqlite3_exec(m_db, sqlCreateAniTable, nullptr, nullptr, &errMsg);           // ANI Editor
    sqlite3_exec(m_db, sqlCreateGfxTable, nullptr, nullptr, &errMsg);           // GFX Editor
    sqlite3_exec(m_db, sqlCreateRomTable, nullptr, nullptr, &errMsg);           // ROM Editor
    sqlite3_exec(m_db, sqlCreateVideoTable, nullptr, nullptr, &errMsg);         // Video Editor
    sqlite3_exec(m_db, sqlCreateAudioBackupTable, nullptr, nullptr, &errMsg);   // IMported audio Backup
    if (errMsg) sqlite3_free(errMsg);

    return true;
}

// ============================================================================
// PROJECT STATE, SPRITE LABELS & ARCHIVE INTEGRITY
// ============================================================================

bool ProjectManager::SetLastOpenedFile(const std::string& filePath) {
    if (!m_db) return false;
    std::string sql = "INSERT OR REPLACE INTO ProjectSettings (SettingKey, SettingValue) VALUES ('LastOpenedFile', ?);";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, filePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::string ProjectManager::GetLastOpenedFile() {
    if (!m_db) return "";
    std::string sql = "SELECT SettingValue FROM ProjectSettings WHERE SettingKey = 'LastOpenedFile';";
    sqlite3_stmt* stmt;
    std::string result = "";
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            result = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

std::string ProjectManager::GetSpriteName(const std::string& sprFile, int spriteIndex) {
    if (!m_db) return "";
    std::string sql = "SELECT CustomName FROM SpriteNames WHERE SprFile = ? AND SpriteIndex = ?;";
    sqlite3_stmt* stmt;
    std::string result = "";
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, sprFile.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, spriteIndex);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            result = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

bool ProjectManager::SaveSpriteName(const std::string& sprFile, int spriteIndex, const std::string& customName) {
    if (!m_db) return false;
    std::string sql = "INSERT OR REPLACE INTO SpriteNames (SprFile, SpriteIndex, CustomName) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, sprFile.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, spriteIndex);
        sqlite3_bind_text(stmt, 3, customName.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

// Bulk-inserts all extracted files from an unpacked archive folder into ExportedFiles.
bool ProjectManager::RegisterExtractedFiles(const std::string& resFileName, const fs::path& exportFolder) {
    if (!m_db) return false;

    sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

    std::string sql = "INSERT INTO ExportedFiles (ResFile, FilePath) VALUES (?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_exec(m_db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }

    for (const auto& entry : fs::recursive_directory_iterator(exportFolder)) {
        if (entry.is_regular_file()) {
            std::string relativePath = fs::relative(entry.path(), exportFolder).string();
            std::replace(relativePath.begin(), relativePath.end(), '\\', '/');

            sqlite3_bind_text(stmt, 1, resFileName.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, relativePath.c_str(), -1, SQLITE_TRANSIENT);

            sqlite3_step(stmt);
            sqlite3_reset(stmt);
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
    return true;
}

// Verifies that every registered file in ExportedFiles still exists on disk; returns the missing count.
int ProjectManager::VerifyProjectIntegrity() {
    if (!m_db) return -1;

    int missingFilesCount = 0;
    std::string sql = "SELECT ResFile, FilePath FROM ExportedFiles;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string resFile = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            std::string filePath = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            fs::path expectedPath = (resFile == "videos")
                ? (m_currentProject.projectRoot / "Edit" / "Videos" / filePath)
                : (m_currentProject.projectRoot / "Edit" / ("Exported-" + resFile) / filePath);

            if (!fs::exists(expectedPath)) {
                missingFilesCount++;
            }
        }
    }
    sqlite3_finalize(stmt);
    return missingFilesCount;
}

void ProjectManager::SaveRomBackground(const std::string& romPath, int bgIndex) {
    if (!m_db) return;

    std::string safeKey = "RomBg_" + romPath;
    std::replace(safeKey.begin(), safeKey.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO ProjectSettings (SettingKey, SettingValue) VALUES (?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safeKey.c_str(), -1, SQLITE_TRANSIENT);

        std::string valStr = std::to_string(bgIndex);
        sqlite3_bind_text(stmt, 2, valStr.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

int ProjectManager::GetRomBackground(const std::string& romPath) {
    if (!m_db) return -1;

    std::string safeKey = "RomBg_" + romPath;
    std::replace(safeKey.begin(), safeKey.end(), '\\', '/');

    std::string sql = "SELECT SettingValue FROM ProjectSettings WHERE SettingKey = ?;";
    sqlite3_stmt* stmt;
    int result = -1;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safeKey.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string valStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            try {
                result = std::stoi(valStr);
            }
            catch (...) {
                result = -1;
            }
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

// ============================================================================
// NON-DESTRUCTIVE FILE PATH ROUTING
// ============================================================================

// Returns the untouched original file path under Edit/.
std::filesystem::path ProjectManager::GetOriginalFilePath(const std::string& relativePath) {
    return m_currentProject.projectRoot / "Edit" / relativePath;
}

// Maps an archive-relative path (e.g. Exported-cdromek.res/data/...) to its override path
// under Edit/Edited/ and creates parent directories on demand.
std::filesystem::path ProjectManager::GetEditedFilePath(const std::string& relativePath) {
    fs::path relPath(relativePath);
    fs::path strippedPath;

    auto it = relPath.begin();
    if (it != relPath.end()) {
        std::string firstFolder = it->string();

        if (firstFolder.find("Exported-") == 0) {
            ++it;
        }
        else if (firstFolder == "Videos") {
            strippedPath /= "videos";
            ++it;
        }

        for (; it != relPath.end(); ++it) {
            strippedPath /= *it;
        }
    }

    fs::path editedBase = m_currentProject.projectRoot / "Edit" / "Edited";
    fs::path targetPath = editedBase / strippedPath;

    if (!fs::exists(targetPath.parent_path())) {
        fs::create_directories(targetPath.parent_path());
    }

    return targetPath;
}

// ============================================================================
// CLEAR / REVERT HELPERS
// ============================================================================

// TXF Clear
void ProjectManager::ClearTxfTranslations(const std::string& txfFile) {
    if (!m_db) return;
    std::string safePath = txfFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM TxfTranslations WHERE TxfFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// GID Clear
void ProjectManager::ClearGidModifications(const std::string& gidFile) {
    if (!m_db) return;
    std::string safePath = gidFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM GidModifications WHERE GidFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// FTI Clear
void ProjectManager::ClearFtiModifications(const std::string& ftiFile) {
    if (!m_db) return;
    std::string safePath = ftiFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM FtiModifications WHERE FtiFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// PID Clear
void ProjectManager::ClearPidModifications(const std::string& pidFile) {
    if (!m_db) return;
    std::string safePath = pidFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM PidModifications WHERE PidFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// Tlk Clear
void ProjectManager::ClearTlkModifications(const std::string& tlkFile) {
    if (!m_db) return;
    std::string safePath = tlkFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    const char* queries[] = {
        "DELETE FROM TlkModifications WHERE TlkFile = ?;",
        "DELETE FROM TlkLayout WHERE TlkFile = ?;"
    };

    sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);
    for (const char* sql : queries) {
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
    }
    sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
}

// PA Clear
void ProjectManager::ClearPaModifications(const std::string& paFile) {
    if (!m_db) return;
    std::string safePath = paFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM PaActions WHERE PaFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// DEF Clear
void ProjectManager::ClearDefModifications(const std::string& defFile) {
    if (!m_db) return;
    std::string safePath = defFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM DefModifications WHERE DefFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// MNU Clear
void ProjectManager::ClearMnuModifications(const std::string& mnuFile) {
    if (!m_db) return;
    std::string safePath = mnuFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM MnuModifications WHERE MnuFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// Itm Clear
void ProjectManager::ClearItmModifications(const std::string& itmFile) {
    if (!m_db) return;
    std::string safePath = itmFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM ItmModifications WHERE ItmFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// Crs Clear
void ProjectManager::ClearCrsModifications(const std::string& crsFile) {
    if (!m_db) return;
    std::string safePath = crsFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');
    std::string sql = "DELETE FROM CrsModifications WHERE CrsFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

// Cin Clear
void ProjectManager::ClearCinModifications(const std::string& cinFile) {
    if (!m_db) return;
    std::string safePath = cinFile; std::replace(safePath.begin(), safePath.end(), '\\', '/');
    std::string sql = "DELETE FROM CinModifications WHERE CinFile = ?;";
    sqlite3_stmt* stmt = nullptr; // <--- BEZPEČNOSTNÍ NULA
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Ini Clear
void ProjectManager::ClearIniModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath; std::replace(safePath.begin(), safePath.end(), '\\', '/');
    std::string sql = "DELETE FROM IniModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Dsk Clear
void ProjectManager::ClearDskModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM DskModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Pth Clear
void ProjectManager::ClearPthModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM PthModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Cbx Clear
void ProjectManager::ClearCbxModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM CbxModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Flt Clear
void ProjectManager::ClearFltModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM FltModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Spr Clear
void ProjectManager::ClearSprModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string strippedPath = safePath;
    if (strippedPath.find("Exported-cdromek.res/") == 0) strippedPath = strippedPath.substr(21);
    else if (strippedPath.find("Exported-speech.res/") == 0) strippedPath = strippedPath.substr(20);

    sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, "DELETE FROM SprModifications WHERE FilePath = ?;", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);

    stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, "DELETE FROM SpriteNames WHERE SprFile = ? OR SprFile = ?;", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, strippedPath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);

    sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
}

// Ans Clear
void ProjectManager::ClearAnsModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM AnsModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Lay Clear
void ProjectManager::ClearLayModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM LayModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// Ani Clear
void ProjectManager::ClearAniModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM AniModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// GFX Clear
void ProjectManager::ClearGfxModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM GfxModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// ROM Clear
void ProjectManager::ClearRomModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM RomModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}

// ============================================================================
// TXF TRANSLATIONS (DB)
// ============================================================================

bool ProjectManager::SaveTxfTranslation(const std::string& txfFile, int textId, int partIndex, const std::string& translatedText, int paByte, const std::string& audioPath, bool isInjected) {
    if (!m_db) return false;

    std::string safePath = txfFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO TxfTranslations (TxfFile, TextID, PartIndex, TranslatedText, PaByte, AudioPath, IsInjected) VALUES (?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, textId);
        sqlite3_bind_int(stmt, 3, partIndex); // <--- BIND PART INDEX
        sqlite3_bind_text(stmt, 4, translatedText.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 5, paByte);
        sqlite3_bind_text(stmt, 6, audioPath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 7, isInjected ? 1 : 0);

        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::vector<ProjectManager::DbTxfRow> ProjectManager::GetAllTxfTranslations(const std::string& txfFile) {
    std::vector<DbTxfRow> results;
    if (!m_db) return results;

    std::string safePath = txfFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT TextID, PartIndex, TranslatedText, PaByte, AudioPath, IsInjected FROM TxfTranslations WHERE TxfFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbTxfRow row;
            row.id = sqlite3_column_int(stmt, 0);
            row.partIndex = sqlite3_column_int(stmt, 1);

            const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            row.text = txt ? txt : "";

            row.paByte = sqlite3_column_int(stmt, 3);

            const char* audio = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            row.audioPath = audio ? audio : "";

            row.isInjected = sqlite3_column_int(stmt, 5) > 0;
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// GID MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SaveGidModification(const std::string& gidFile, int id, int partIndex, int type, int flag) {
    if (!m_db) return false;

    std::string safePath = gidFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO GidModifications (GidFile, EntryID, PartIndex, Type, Flag) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_bind_int(stmt, 3, partIndex);
        sqlite3_bind_int(stmt, 4, type);
        sqlite3_bind_int(stmt, 5, flag);

        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::vector<ProjectManager::DbGidRow> ProjectManager::GetAllGidModifications(const std::string& gidFile) {
    std::vector<DbGidRow> results;
    if (!m_db) return results;

    std::string safePath = gidFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT EntryID, PartIndex, Type, Flag FROM GidModifications WHERE GidFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbGidRow row;
            row.id = sqlite3_column_int(stmt, 0);
            row.partIndex = sqlite3_column_int(stmt, 1);
            row.type = sqlite3_column_int(stmt, 2);
            row.flag = sqlite3_column_int(stmt, 3);
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// FTI MODIFICATIONS (DB)
// ============================================================================

void ProjectManager::SaveFtiModification(const std::string& relativePath, int id, int height, int width, int weight, bool italic, bool underline, bool strikeOut, int charSet, const std::string& faceName) {
    if (!m_db) return;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO FtiModifications (FtiFile, EntryID, Height, Width, Weight, Italic, Underline, StrikeOut, CharSet, FaceName) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_bind_int(stmt, 3, height);
        sqlite3_bind_int(stmt, 4, width);
        sqlite3_bind_int(stmt, 5, weight);
        sqlite3_bind_int(stmt, 6, italic ? 1 : 0);
        sqlite3_bind_int(stmt, 7, underline ? 1 : 0);
        sqlite3_bind_int(stmt, 8, strikeOut ? 1 : 0);
        sqlite3_bind_int(stmt, 9, charSet);
        sqlite3_bind_text(stmt, 10, faceName.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

std::vector<ProjectManager::DbFtiRow> ProjectManager::GetAllFtiModifications(const std::string& relativePath) {
    std::vector<ProjectManager::DbFtiRow> results;
    if (!m_db) return results;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT EntryID, Height, Width, Weight, Italic, Underline, StrikeOut, CharSet, FaceName FROM FtiModifications WHERE FtiFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbFtiRow row;
            row.id = sqlite3_column_int(stmt, 0);
            row.height = sqlite3_column_int(stmt, 1);
            row.width = sqlite3_column_int(stmt, 2);
            row.weight = sqlite3_column_int(stmt, 3);
            row.italic = sqlite3_column_int(stmt, 4) > 0;
            row.underline = sqlite3_column_int(stmt, 5) > 0;
            row.strikeOut = sqlite3_column_int(stmt, 6) > 0;
            row.charSet = sqlite3_column_int(stmt, 7);

            const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
            row.faceName = txt ? txt : "";

            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// PID MODIFICATIONS (DB)
// ============================================================================

void ProjectManager::SavePidModification(const std::string& relativePath, int characterId, unsigned char r, unsigned char g, unsigned char b, int fontId) {
    if (!m_db) return;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO PidModifications (PidFile, CharacterID, R, G, B, FontID) VALUES (?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, characterId);
        sqlite3_bind_int(stmt, 3, r);
        sqlite3_bind_int(stmt, 4, g);
        sqlite3_bind_int(stmt, 5, b);
        sqlite3_bind_int(stmt, 6, fontId);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

std::vector<ProjectManager::DbPidRow> ProjectManager::GetAllPidModifications(const std::string& relativePath) {
    std::vector<ProjectManager::DbPidRow> results;
    if (!m_db) return results;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT CharacterID, R, G, B, FontID FROM PidModifications WHERE PidFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbPidRow row;
            row.characterId = sqlite3_column_int(stmt, 0);
            row.r = sqlite3_column_int(stmt, 1);
            row.g = sqlite3_column_int(stmt, 2);
            row.b = sqlite3_column_int(stmt, 3);
            row.fontId = sqlite3_column_int(stmt, 4);
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// TLK MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SaveTlkModification(const std::string& tlkFile, int questionId, int isTypeA, int stateBitmask, const std::string& choiceData) {
    if (!m_db) return false;

    std::string safePath = tlkFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO TlkModifications (TlkFile, QuestionID, IsTypeA, StateBitmask, ChoiceData) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, questionId);
        sqlite3_bind_int(stmt, 3, isTypeA);
        sqlite3_bind_int(stmt, 4, stateBitmask);
        sqlite3_bind_text(stmt, 5, choiceData.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::vector<ProjectManager::DbTlkRow> ProjectManager::GetAllTlkModifications(const std::string& tlkFile) {
    std::vector<DbTlkRow> results;
    if (!m_db) return results;

    std::string safePath = tlkFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT QuestionID, IsTypeA, StateBitmask, ChoiceData FROM TlkModifications WHERE TlkFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbTlkRow row;
            row.questionId = sqlite3_column_int(stmt, 0);
            row.isTypeA = sqlite3_column_int(stmt, 1);
            row.stateBitmask = sqlite3_column_int(stmt, 2);

            const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            row.choiceData = txt ? txt : "";

            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

void ProjectManager::SaveTlkLayout(const std::string& tlkFile, int nodeId, double x, double y) {
    if (!m_db) return;

    std::string safePath = tlkFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO TlkLayout (TlkFile, NodeID, PosX, PosY) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, nodeId);
        sqlite3_bind_double(stmt, 3, x);
        sqlite3_bind_double(stmt, 4, y);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
}

std::vector<ProjectManager::DbTlkLayoutRow> ProjectManager::GetAllTlkLayouts(const std::string& tlkFile) {
    std::vector<DbTlkLayoutRow> results;
    if (!m_db) return results;

    std::string safePath = tlkFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT NodeID, PosX, PosY FROM TlkLayout WHERE TlkFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbTlkLayoutRow row;
            row.nodeId = sqlite3_column_int(stmt, 0);
            row.x = sqlite3_column_double(stmt, 1);
            row.y = sqlite3_column_double(stmt, 2);
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// PA ANIMATION MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SavePaModifications(const std::string& paFile, const std::vector<DbPaActionRow>& actions) {
    if (!m_db) return false;

    std::string safePath = paFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string delSql = "DELETE FROM PaActions WHERE PaFile = ?;";
    sqlite3_stmt* delStmt;
    if (sqlite3_prepare_v2(m_db, delSql.c_str(), -1, &delStmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(delStmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(delStmt);
    }
    sqlite3_finalize(delStmt);

    sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);
    std::string sql = "INSERT INTO PaActions (PaFile, SeqIndex, FrameIndex, GfxIndex, Delay, StateID, MoveY, EventID, Param) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        for (const auto& action : actions) {
            sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, action.seqIndex);
            sqlite3_bind_int(stmt, 3, action.frameIndex);
            sqlite3_bind_int(stmt, 4, action.gfxIndex);
            sqlite3_bind_int(stmt, 5, action.delay);
            sqlite3_bind_int(stmt, 6, action.stateId);
            sqlite3_bind_int(stmt, 7, action.moveY);
            sqlite3_bind_int(stmt, 8, action.eventId);
            sqlite3_bind_int(stmt, 9, action.param);

            sqlite3_step(stmt);
            sqlite3_reset(stmt);
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
    return true;
}

std::vector<ProjectManager::DbPaActionRow> ProjectManager::GetAllPaModifications(const std::string& paFile) {
    std::vector<DbPaActionRow> results;
    if (!m_db) return results;

    std::string safePath = paFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SeqIndex, FrameIndex, GfxIndex, Delay, StateID, MoveY, EventID, Param FROM PaActions WHERE PaFile = ? ORDER BY SeqIndex ASC, FrameIndex ASC;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbPaActionRow row;
            row.seqIndex = sqlite3_column_int(stmt, 0);
            row.frameIndex = sqlite3_column_int(stmt, 1);
            row.gfxIndex = sqlite3_column_int(stmt, 2);
            row.delay = sqlite3_column_int(stmt, 3);
            row.stateId = sqlite3_column_int(stmt, 4);
            row.moveY = sqlite3_column_int(stmt, 5);
            row.eventId = sqlite3_column_int(stmt, 6);
            row.param = sqlite3_column_int(stmt, 7);
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// DEF MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SaveDefModifications(const std::string& defFile, const std::vector<DbDefRow>& entries) {
    if (!m_db) return false;

    std::string safePath = defFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string delSql = "DELETE FROM DefModifications WHERE DefFile = ?;";
    sqlite3_stmt* delStmt;
    if (sqlite3_prepare_v2(m_db, delSql.c_str(), -1, &delStmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(delStmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(delStmt);
    }
    sqlite3_finalize(delStmt);

    sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);
    std::string sql = "INSERT INTO DefModifications (DefFile, EntryIndex, FileType, TargetFilename, FramesData) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        for (const auto& row : entries) {
            sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, row.entryIndex);
            sqlite3_bind_int(stmt, 3, row.fileType);
            sqlite3_bind_text(stmt, 4, row.filename.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_blob(stmt, 5, row.frames, sizeof(row.frames), SQLITE_TRANSIENT); // BLOB!

            sqlite3_step(stmt);
            sqlite3_reset(stmt);
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
    return true;
}

std::vector<ProjectManager::DbDefRow> ProjectManager::GetAllDefModifications(const std::string& defFile) {
    std::vector<DbDefRow> results;
    if (!m_db) return results;

    std::string safePath = defFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT EntryIndex, FileType, TargetFilename, FramesData FROM DefModifications WHERE DefFile = ? ORDER BY EntryIndex ASC;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbDefRow row;
            row.entryIndex = sqlite3_column_int(stmt, 0);
            row.fileType = sqlite3_column_int(stmt, 1);

            const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            row.filename = txt ? txt : "";

            const void* blobData = sqlite3_column_blob(stmt, 3);
            int blobSize = sqlite3_column_bytes(stmt, 3);

            if (blobData && blobSize == sizeof(row.frames)) {
                std::memcpy(row.frames, blobData, blobSize);
            }
            else {
                std::memset(row.frames, 255, sizeof(row.frames));
            }

            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// MNU MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SaveMnuModification(const std::string& mnuFile, int id, const std::string& name, int x1, int y1, int x2, int y2, bool isVisible) {
    if (!m_db) return false;

    std::string safePath = mnuFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO MnuModifications (MnuFile, BtnID, Name, X1, Y1, X2, Y2, IsVisible) VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_bind_text(stmt, 3, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 4, x1);
        sqlite3_bind_int(stmt, 5, y1);
        sqlite3_bind_int(stmt, 6, x2);
        sqlite3_bind_int(stmt, 7, y2);
        sqlite3_bind_int(stmt, 8, isVisible ? 1 : 0);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::vector<ProjectManager::DbMnuRow> ProjectManager::GetAllMnuModifications(const std::string& mnuFile) {
    std::vector<DbMnuRow> results;
    if (!m_db) return results;

    std::string safePath = mnuFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT BtnID, Name, X1, Y1, X2, Y2, IsVisible FROM MnuModifications WHERE MnuFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbMnuRow row;
            row.id = sqlite3_column_int(stmt, 0);
            const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            row.name = txt ? txt : "";
            row.x1 = sqlite3_column_int(stmt, 2);
            row.y1 = sqlite3_column_int(stmt, 3);
            row.x2 = sqlite3_column_int(stmt, 4);
            row.y2 = sqlite3_column_int(stmt, 5);
            row.isVisible = sqlite3_column_int(stmt, 6) > 0;
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// ITM MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SaveItmModification(const std::string& itmFile, int id, int unk1, int frame1, int frame2, int actionId1, int actionId2) {
    if (!m_db) return false;
    std::string safePath = itmFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO ItmModifications (ItmFile, ItemID, Unk1, Frame1, Frame2, ActionId1, ActionId2) VALUES (?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_bind_int(stmt, 3, unk1);
        sqlite3_bind_int(stmt, 4, frame1);
        sqlite3_bind_int(stmt, 5, frame2);
        sqlite3_bind_int(stmt, 6, actionId1);
        sqlite3_bind_int(stmt, 7, actionId2);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::vector<ProjectManager::DbItmRow> ProjectManager::GetAllItmModifications(const std::string& itmFile) {
    std::vector<DbItmRow> results;
    if (!m_db) return results;

    std::string safePath = itmFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT ItemID, Unk1, Frame1, Frame2, ActionId1, ActionId2 FROM ItmModifications WHERE ItmFile = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbItmRow row;
            row.id = sqlite3_column_int(stmt, 0);
            row.unk1 = sqlite3_column_int(stmt, 1);
            row.frame1 = sqlite3_column_int(stmt, 2);
            row.frame2 = sqlite3_column_int(stmt, 3);
            row.actionId1 = sqlite3_column_int(stmt, 4);
            row.actionId2 = sqlite3_column_int(stmt, 5);
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// CRS MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveCrsModification(const std::string& crsFile, int id, int frameIndex, const std::string& aniPath, const std::string& resPath) {
    if (!m_db) return false;
    std::string safePath = crsFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO CrsModifications (CrsFile, CursorID, FrameIndex, AniPath, ResPath) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_bind_int(stmt, 3, frameIndex);
        sqlite3_bind_text(stmt, 4, aniPath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 5, resPath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);
    return true;
}

std::vector<ProjectManager::DbCrsRow> ProjectManager::GetAllCrsModifications(const std::string& crsFile) {
    std::vector<DbCrsRow> results;
    if (!m_db) return results;

    std::string safePath = crsFile;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT CursorID, FrameIndex, AniPath, ResPath FROM CrsModifications WHERE CrsFile = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DbCrsRow row;
            row.id = sqlite3_column_int(stmt, 0);
            row.frameIndex = sqlite3_column_int(stmt, 1);
            const char* ani = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            row.aniPath = ani ? ani : "";
            const char* res = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            row.resPath = res ? res : "";
            results.push_back(row);
        }
    }
    sqlite3_finalize(stmt);
    return results;
}

// ============================================================================
// CIN MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveCinModification(const std::string& cinFile, const DbCinRow& data) {
    if (!m_db) return false;
    std::string safePath = cinFile; std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO CinModifications (CinFile, RegKey, GameName, WindowTitle, LinkedFiles, Width, Height, Bpp, AudioChannels, AudioSampleRate, AudioBits) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, data.regKey.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, data.gameName.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, data.windowTitle.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 5, data.linkedFilesStr.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 6, data.width);
        sqlite3_bind_int(stmt, 7, data.height);
        sqlite3_bind_int(stmt, 8, data.bpp);
        sqlite3_bind_int(stmt, 9, data.audioChannels);
        sqlite3_bind_int(stmt, 10, data.audioSampleRate);
        sqlite3_bind_int(stmt, 11, data.audioBits);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbCinRow ProjectManager::GetCinModification(const std::string& cinFile) {
    DbCinRow data;
    if (!m_db) return data;
    std::string safePath = cinFile; std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT RegKey, GameName, WindowTitle, LinkedFiles, Width, Height, Bpp, AudioChannels, AudioSampleRate, AudioBits FROM CinModifications WHERE CinFile = ?;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;

            auto safeGetText = [](sqlite3_stmt* s, int col) -> std::string {
                const char* text = reinterpret_cast<const char*>(sqlite3_column_text(s, col));
                return text ? std::string(text) : "";
                };

            data.regKey = safeGetText(stmt, 0);
            data.gameName = safeGetText(stmt, 1);
            data.windowTitle = safeGetText(stmt, 2);
            data.linkedFilesStr = safeGetText(stmt, 3);

            data.width = sqlite3_column_int(stmt, 4);
            data.height = sqlite3_column_int(stmt, 5);
            data.bpp = sqlite3_column_int(stmt, 6);
            data.audioChannels = sqlite3_column_int(stmt, 7);
            data.audioSampleRate = sqlite3_column_int(stmt, 8);
            data.audioBits = sqlite3_column_int(stmt, 9);
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// INI MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveIniModification(const std::string& relativePath, const std::string& content) {
    if (!m_db) return false;
    std::string safePath = relativePath; std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO IniModifications (FilePath, Content) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, content.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbIniRow ProjectManager::GetIniModification(const std::string& relativePath) {
    DbIniRow data;
    if (!m_db) return data;
    std::string safePath = relativePath; std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT Content FROM IniModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            auto safeGetText = [](sqlite3_stmt* s, int col) -> std::string {
                const char* text = reinterpret_cast<const char*>(sqlite3_column_text(s, col));
                return text ? std::string(text) : "";
                };
            data.content = safeGetText(stmt, 0);
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// DSK MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SaveDskModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO DskModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbDskRow ProjectManager::GetDskModification(const std::string& relativePath) {
    DbDskRow data;
    if (!m_db) return data;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM DskModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// PTH MODIFICATIONS (DB)
// ============================================================================

bool ProjectManager::SavePthModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO PthModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbPthRow ProjectManager::GetPthModification(const std::string& relativePath) {
    DbPthRow data;
    if (!m_db) return data;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM PthModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// CBX MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveCbxModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO CbxModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbCbxRow ProjectManager::GetCbxModification(const std::string& relativePath) {
    DbCbxRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM CbxModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// FLT MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveFltModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO FltModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbFltRow ProjectManager::GetFltModification(const std::string& relativePath) {
    DbFltRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM FltModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// SPR MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveSprModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO SprModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbSprRow ProjectManager::GetSprModification(const std::string& relativePath) {
    DbSprRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM SprModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// ANS MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveAnsModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO AnsModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbAnsRow ProjectManager::GetAnsModification(const std::string& relativePath) {
    DbAnsRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM AnsModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// LAY MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveLayModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO LayModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbLayRow ProjectManager::GetLayModification(const std::string& relativePath) {
    DbLayRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM LayModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// ANI MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveAniModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO AniModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbAniRow ProjectManager::GetAniModification(const std::string& relativePath) {
    DbAniRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM AniModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// GFX MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveGfxModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO GfxModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbGfxRow ProjectManager::GetGfxModification(const std::string& relativePath) {
    DbGfxRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM GfxModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// ROM MODIFICATIONS (DB)
// ============================================================================
bool ProjectManager::SaveRomModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO RomModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbRomRow ProjectManager::GetRomModification(const std::string& relativePath) {
    DbRomRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM RomModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

// ============================================================================
// IMPORTED AUDIO BACKUP (DB)
// ============================================================================
bool ProjectManager::SaveImportedAudioBackup(const std::string& relativePath, const std::filesystem::path& srcFilePath) {
    if (!m_db || !fs::exists(srcFilePath)) return false;

    std::ifstream in(srcFilePath, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return false;
    std::streamsize sz = in.tellg();
    in.seekg(0, std::ios::beg);

    std::vector<char> bytes(static_cast<size_t>(sz));
    if (sz > 0 && !in.read(bytes.data(), sz)) return false;

    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    const char* sql = "INSERT OR REPLACE INTO ImportedAudioBackups (FilePath, OriginalData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    bool ok = false;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_blob(stmt, 2, bytes.data(), static_cast<int>(bytes.size()), SQLITE_TRANSIENT);
        ok = (sqlite3_step(stmt) == SQLITE_DONE);
    }
    if (stmt) sqlite3_finalize(stmt);
    return ok;
}

bool ProjectManager::HasImportedAudioBackup(const std::string& relativePath) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    const char* sql = "SELECT 1 FROM ImportedAudioBackups WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    bool exists = false;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        exists = (sqlite3_step(stmt) == SQLITE_ROW);
    }
    if (stmt) sqlite3_finalize(stmt);
    return exists;
}

bool ProjectManager::RestoreImportedAudioBackup(const std::string& relativePath, const std::filesystem::path& destFilePath) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    const char* sql = "SELECT OriginalData FROM ImportedAudioBackups WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    bool ok = false;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const void* blob = sqlite3_column_blob(stmt, 0);
            int blobSize = sqlite3_column_bytes(stmt, 0);
            if (blob && blobSize > 0) {
                fs::create_directories(destFilePath.parent_path());
                std::ofstream out(destFilePath, std::ios::binary | std::ios::trunc);
                if (out.is_open()) {
                    out.write(reinterpret_cast<const char*>(blob), blobSize);
                    ok = out.good();
                }
            }
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return ok;
}

// ============================================================================
// VIDEO EDITOR (DB)
// ============================================================================
bool ProjectManager::SaveVideoModification(const std::string& relativePath, const std::string& serializedData) {
    if (!m_db) return false;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "INSERT OR REPLACE INTO VideoModifications (FilePath, SerializedData) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, serializedData.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
    return true;
}

ProjectManager::DbVideoRow ProjectManager::GetVideoModification(const std::string& relativePath) {
    DbVideoRow data;
    if (!m_db) return data;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "SELECT SerializedData FROM VideoModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            data.exists = true;
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            data.serializedData = text ? std::string(text) : "";
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    return data;
}

void ProjectManager::ClearVideoModifications(const std::string& relativePath) {
    if (!m_db) return;
    std::string safePath = relativePath;
    std::replace(safePath.begin(), safePath.end(), '\\', '/');

    std::string sql = "DELETE FROM VideoModifications WHERE FilePath = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, safePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
    }
    if (stmt) sqlite3_finalize(stmt);
}