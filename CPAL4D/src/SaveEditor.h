#pragma once

#include "DG_SaveEditor.h"
#include <vector>
#include <string>
#include <cstdint>
#include <map>

/// Identifies the binary layout of a Centauri user profile's `info` registry blob.
enum class ProfileInfoFormat {
    Unknown,
    Ansi396,     // Legacy ANSI (CP-1250), 396 bytes (CDR 14–36 era)
    Unicode912   // Unicode UTF-16LE with embedded nick, 912 bytes (CDR 38–42+ era)
};

/// Single Windows Registry save entry under HKCU\Software\Centauri\...
struct RegSaveItem {
    std::wstring subKeyPath;   // Relative to HKCU (e.g., Software\Centauri\CDROMEK\users\User\21\sokoban)
    std::wstring valueName;    // e.g., L"save", L"whole", L"info", or L"" for global hiscores
    std::wstring checksumName; // Companion CRC32 value name (e.g., L"save_", L"whole_", L"info_")
    bool isHiscoreGroup = false;
    wxString displayLabel;
};

/// Registry save-game and high-score editor with CRC32 recalculation, backup support, and ANSI/Unicode conversion.
class SaveEditorDialog : public DG_SaveEditor {
private:
    std::vector<RegSaveItem> m_items;
    int m_selectedIndex = -1;
    std::vector<uint8_t> m_currentBytes;
    bool m_hasChecksum = false;
    uint32_t m_storedChecksum = 0;
    bool m_isUpdatingUI = false;

    std::map<std::string, std::map<int, std::vector<std::string>>> m_gameCatalog;

    static uint32_t CalculateCpalSaveCrc32(const uint8_t* data, size_t length);
    static size_t GetDefaultSaveByteSize(const std::string& gameKey);
    static ProfileInfoFormat DetectInfoFormat(size_t byteSize);

    // Converts a 396-byte ANSI (CP-1250) profile blob to a 912-byte UTF-16LE blob (preserving nick).
    static bool ConvertAnsi396ToUnicode912(const std::vector<uint8_t>& src, const std::wstring& fallbackNick, std::vector<uint8_t>& outDst);
    // Converts a 912-byte UTF-16LE profile blob to a 396-byte ANSI (CP-1250) blob.
    static bool ConvertUnicode912ToAnsi396(const std::vector<uint8_t>& src, std::vector<uint8_t>& outDst);

    std::wstring GetGameBaseKey() const;
    bool IsInfoEntrySelected() const;

    void LoadGameCatalog();
    void LoadProfiles();
    void LoadSaveTree();
    void LoadSelectedEntry(int index);
    void RebuildPropertyGrid();
    void UpdateHexAndChecksumUI();
    bool ParseHexFromTextCtrl();

    void OnAddKey(wxCommandEvent& event);
    void OnGameTypeChanged(wxCommandEvent& event);
    void OnProfileChanged(wxCommandEvent& event);
    void OnTreeSelectionChanged(wxCommandEvent& event);
    void OnPropertyChanged(wxPropertyGridEvent& event);
    void OnRawHexCommit();
    void OnBackupRegistry(wxCommandEvent& event);
    void OnReload(wxCommandEvent& event);
    void OnSaveToRegistry(wxCommandEvent& event);
    void OnConvertInfoFormat(wxCommandEvent& event);

public:
    SaveEditorDialog(wxWindow* parent);
};