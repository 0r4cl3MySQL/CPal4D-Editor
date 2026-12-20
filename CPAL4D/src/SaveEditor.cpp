#include "SaveEditor.h"
#include <wx/msgdlg.h>
#include <wx/filedlg.h>
#include <wx/utils.h>
#include <wx/combobox.h>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <fstream>
#include <set>

#ifdef __WXMSW__
#include <windows.h>
#endif

// Computes the Centauri CPal2D save CRC32 (standard IEEE polynomial, intentionally without final XOR).
uint32_t SaveEditorDialog::CalculateCpalSaveCrc32(const uint8_t* data, size_t length) {
    static uint32_t table[256];
    static bool initialized = false;
    if (!initialized) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) {
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            }
            table[i] = c;
        }
        initialized = true;
    }

    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < length; ++i) {
        crc = (crc >> 8) ^ table[(data[i] ^ crc) & 0xFFu];
    }
    return crc;
}

ProfileInfoFormat SaveEditorDialog::DetectInfoFormat(size_t byteSize) {
    if (byteSize == 396) return ProfileInfoFormat::Ansi396;
    if (byteSize == 912) return ProfileInfoFormat::Unicode912;
    return ProfileInfoFormat::Unknown;
}

#ifdef __WXMSW__
namespace {
    // Reads a null-terminated ANSI (CP-1250) fixed-width field into std::wstring.
    std::wstring ReadFixedAnsi1250(const uint8_t* buf, size_t maxBytes) {
        size_t len = 0;
        while (len < maxBytes && buf[len] != 0) ++len;
        if (len == 0) return L"";
        int wLen = MultiByteToWideChar(1250, 0, reinterpret_cast<LPCCH>(buf), static_cast<int>(len), nullptr, 0);
        if (wLen <= 0) return L"";
        std::wstring out(static_cast<size_t>(wLen), L'\0');
        MultiByteToWideChar(1250, 0, reinterpret_cast<LPCCH>(buf), static_cast<int>(len), out.data(), wLen);
        return out;
    }

    // Writes a std::wstring into a zero-padded ANSI (CP-1250) fixed-width buffer.
    void WriteFixedAnsi1250(uint8_t* buf, size_t maxBytes, const std::wstring& value) {
        std::memset(buf, 0, maxBytes);
        if (value.empty() || maxBytes <= 1) return;
        int nBytes = WideCharToMultiByte(1250, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
        if (nBytes <= 1) return;
        std::string encoded(static_cast<size_t>(nBytes), '\0');
        WideCharToMultiByte(1250, 0, value.c_str(), -1, encoded.data(), nBytes, nullptr, nullptr);
        size_t copyLen = std::min(maxBytes - 1, encoded.size() - 1);
        std::memcpy(buf, encoded.data(), copyLen);
    }

    // Reads a null-terminated UTF-16LE fixed-width field (measured in wchar_t slots) into std::wstring.
    std::wstring ReadFixedWide(const uint8_t* buf, size_t maxWChars) {
        const wchar_t* wbuf = reinterpret_cast<const wchar_t*>(buf);
        size_t len = 0;
        while (len < maxWChars && wbuf[len] != L'\0') ++len;
        return std::wstring(wbuf, len);
    }

    // Writes a std::wstring into a zero-padded UTF-16LE fixed-width buffer (measured in wchar_t slots).
    void WriteFixedWide(uint8_t* buf, size_t maxWChars, const std::wstring& value) {
        std::memset(buf, 0, maxWChars * sizeof(wchar_t));
        if (value.empty() || maxWChars <= 1) return;
        wchar_t* dst = reinterpret_cast<wchar_t*>(buf);
        size_t copyLen = std::min(maxWChars - 1, value.size());
        std::memcpy(dst, value.c_str(), copyLen * sizeof(wchar_t));
    }
}
#endif

bool SaveEditorDialog::ConvertAnsi396ToUnicode912(
    const std::vector<uint8_t>& src,
    const std::wstring& fallbackNick,
    std::vector<uint8_t>& outDst)
{
#ifndef __WXMSW__
    (void)src; (void)fallbackNick; (void)outDst;
    return false;
#else
    if (src.size() != 396) return false;

    // Extract legacy ANSI fields (CP-1250)
    uint32_t userId = 0;
    std::memcpy(&userId, &src[0x000], sizeof(uint32_t));
    std::wstring name = ReadFixedAnsi1250(&src[0x004], 64);
    std::wstring surname = ReadFixedAnsi1250(&src[0x044], 64);
    std::wstring address = ReadFixedAnsi1250(&src[0x084], 128);
    std::wstring town = ReadFixedAnsi1250(&src[0x104], 64);
    std::wstring zip = ReadFixedAnsi1250(&src[0x144], 6);
    std::wstring email = ReadFixedAnsi1250(&src[0x14A], 64);

    // Build 912-byte Unicode UTF-16LE layout
    outDst.assign(912, 0);
    std::memcpy(&outDst[0x000], &userId, sizeof(uint32_t));
    WriteFixedWide(&outDst[0x004], 64, fallbackNick);
    WriteFixedWide(&outDst[0x084], 64, name);
    WriteFixedWide(&outDst[0x104], 64, surname);
    WriteFixedWide(&outDst[0x184], 128, address);
    WriteFixedWide(&outDst[0x284], 64, town);
    WriteFixedWide(&outDst[0x304], 6, zip);
    WriteFixedWide(&outDst[0x310], 64, email);
    return true;
#endif
}

bool SaveEditorDialog::ConvertUnicode912ToAnsi396(
    const std::vector<uint8_t>& src,
    std::vector<uint8_t>& outDst)
{
#ifndef __WXMSW__
    (void)src; (void)outDst;
    return false;
#else
    if (src.size() != 912) return false;

    // Extract Unicode UTF-16LE fields (skipping embedded nick, which lives in the registry key name)
    uint32_t userId = 0;
    std::memcpy(&userId, &src[0x000], sizeof(uint32_t));
    std::wstring name = ReadFixedWide(&src[0x084], 64);
    std::wstring surname = ReadFixedWide(&src[0x104], 64);
    std::wstring address = ReadFixedWide(&src[0x184], 128);
    std::wstring town = ReadFixedWide(&src[0x284], 64);
    std::wstring zip = ReadFixedWide(&src[0x304], 6);
    std::wstring email = ReadFixedWide(&src[0x310], 64);

    // Build 396-byte legacy ANSI CP-1250 layout
    outDst.assign(396, 0);
    std::memcpy(&outDst[0x000], &userId, sizeof(uint32_t));
    WriteFixedAnsi1250(&outDst[0x004], 64, name);
    WriteFixedAnsi1250(&outDst[0x044], 64, surname);
    WriteFixedAnsi1250(&outDst[0x084], 128, address);
    WriteFixedAnsi1250(&outDst[0x104], 64, town);
    WriteFixedAnsi1250(&outDst[0x144], 6, zip);
    WriteFixedAnsi1250(&outDst[0x14A], 64, email);
    return true;
#endif
}

SaveEditorDialog::SaveEditorDialog(wxWindow* parent)
    : DG_SaveEditor(parent)
{
    SetSize(wxSize(960, 660));
    CentreOnParent();

    if (TxtCtrl_RawHex) {
        TxtCtrl_RawHex->SetFont(wxFont(9, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    }

    // Attach the ANSI <-> Unicode profile converter button next to Btn_SaveReg
    if (Btn_ConvertFormat) {
        Btn_ConvertFormat->Disable();
        Btn_ConvertFormat->Bind(wxEVT_BUTTON, &SaveEditorDialog::OnConvertInfoFormat, this);
    }

    ChC_GameType->Bind(wxEVT_CHOICE, &SaveEditorDialog::OnGameTypeChanged, this);
    ChC_Profile->Bind(wxEVT_CHOICE, &SaveEditorDialog::OnProfileChanged, this);
    LstB_RegTree->Bind(wxEVT_LISTBOX, &SaveEditorDialog::OnTreeSelectionChanged, this);
    PG_Keys->Bind(wxEVT_PG_CHANGED, &SaveEditorDialog::OnPropertyChanged, this);
    TxtCtrl_RawHex->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { OnRawHexCommit(); });
    TxtCtrl_RawHex->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& e) { OnRawHexCommit(); e.Skip(); });
    Btn_BackUp->Bind(wxEVT_BUTTON, &SaveEditorDialog::OnBackupRegistry, this);
    Btn_Reload->Bind(wxEVT_BUTTON, &SaveEditorDialog::OnReload, this);
    if (Btn_AddKey) Btn_AddKey->Bind(wxEVT_BUTTON, &SaveEditorDialog::OnAddKey, this);
    Btn_SaveReg->Bind(wxEVT_BUTTON, &SaveEditorDialog::OnSaveToRegistry, this);

    LoadGameCatalog();
    LoadProfiles();
}

std::wstring SaveEditorDialog::GetGameBaseKey() const {
    if (ChC_GameType && ChC_GameType->GetSelection() == 1) {
        return L"Software\\Centauri\\MINI4L";
    }
    return L"Software\\Centauri\\CDROMEK";
}

bool SaveEditorDialog::IsInfoEntrySelected() const {
    if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_items.size())) return false;
    const auto& item = m_items[m_selectedIndex];
    return !item.isHiscoreGroup && item.valueName == L"info";
}

#ifdef __WXMSW__
static std::vector<std::wstring> EnumSubKeys(const std::wstring& subKey) {
    std::vector<std::wstring> result;
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return result;

    wchar_t nameBuf[256];
    DWORD idx = 0;
    while (true) {
        DWORD nameLen = 256;
        if (RegEnumKeyExW(hKey, idx++, nameBuf, &nameLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        result.emplace_back(nameBuf, nameLen);
    }
    RegCloseKey(hKey);
    return result;
}

static bool ReadRegBinary(const std::wstring& subKey, const std::wstring& valName, std::vector<uint8_t>& outBytes) {
    outBytes.clear();
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;
    DWORD type = 0, size = 0;
    bool ok = false;
    if (RegQueryValueExW(hKey, valName.c_str(), nullptr, &type, nullptr, &size) == ERROR_SUCCESS && type == REG_BINARY && size > 0) {
        outBytes.resize(size);
        if (RegQueryValueExW(hKey, valName.c_str(), nullptr, &type, outBytes.data(), &size) == ERROR_SUCCESS) {
            ok = true;
        }
    }
    RegCloseKey(hKey);
    return ok;
}

static bool ReadRegDword(const std::wstring& subKey, const std::wstring& valName, uint32_t& outVal) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;
    DWORD type = 0, data = 0, size = sizeof(DWORD);
    bool ok = (RegQueryValueExW(hKey, valName.c_str(), nullptr, &type, reinterpret_cast<LPBYTE>(&data), &size) == ERROR_SUCCESS && type == REG_DWORD);
    if (ok) outVal = static_cast<uint32_t>(data);
    RegCloseKey(hKey);
    return ok;
}

static std::vector<std::wstring> EnumBinaryValues(const std::wstring& subKey) {
    std::vector<std::wstring> result;
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return result;
    wchar_t nameBuf[256];
    DWORD idx = 0;
    while (true) {
        DWORD nameLen = 256, type = 0;
        if (RegEnumValueW(hKey, idx++, nameBuf, &nameLen, nullptr, &type, nullptr, nullptr) != ERROR_SUCCESS) break;
        if (type == REG_BINARY) result.emplace_back(nameBuf, nameLen);
    }
    RegCloseKey(hKey);
    return result;
}

// Flags the modified user profile with Modified=1 so online leaderboard patches exclude edited saves.
static void MarkProfileTampered(const std::wstring& subKeyPath) {
    size_t usersPos = subKeyPath.find(L"\\users\\");
    if (usersPos == std::wstring::npos) return;

    size_t nameStart = usersPos + 7;
    size_t nextSlash = subKeyPath.find(L'\\', nameStart);
    std::wstring profileRoot = (nextSlash == std::wstring::npos)
        ? subKeyPath
        : subKeyPath.substr(0, nextSlash);

    HKEY hProf = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, profileRoot.c_str(), 0, KEY_WRITE, &hProf) == ERROR_SUCCESS) {
        DWORD modified = 1;
        RegSetValueExW(hProf, L"Modified", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&modified), sizeof(DWORD));
        RegCloseKey(hProf);
    }
}
#endif

void SaveEditorDialog::LoadProfiles() {
    ChC_Profile->Clear();
#ifdef __WXMSW__
    std::wstring usersKey = GetGameBaseKey() + L"\\users";
    auto profiles = EnumSubKeys(usersKey);
    std::sort(profiles.begin(), profiles.end());
    for (const auto& p : profiles) ChC_Profile->Append(wxString(p));
    if (!profiles.empty()) ChC_Profile->SetSelection(0);
#endif
    LoadSaveTree();
}

void SaveEditorDialog::LoadSaveTree() {
    LstB_RegTree->Clear();
    m_items.clear();
    m_selectedIndex = -1;
    m_currentBytes.clear();
    PG_Keys->Clear();
    TxtCtrl_RegPath->Clear();
    TxtCtrl_CheckSum->Clear();
    TxtCtrl_RawHex->Clear();

#ifdef __WXMSW__
    std::wstring baseKey = GetGameBaseKey();

    m_items.push_back({ baseKey, L"", L"", true, L"[Globální] High-Scores" });

    if (ChC_Profile->GetSelection() != wxNOT_FOUND) {
        std::wstring profile = ChC_Profile->GetStringSelection().ToStdWstring();
        std::wstring profKey = baseKey + L"\\users\\" + profile;

        std::vector<uint8_t> tmp;
        if (ReadRegBinary(profKey, L"info", tmp)) {
            wxString fmtTag = (tmp.size() == 396) ? wxString(L"ANSI 396B | CDR 14–21")
                : (tmp.size() == 912) ? wxString(L"Unicode 912B | CDR 22–42")
                : wxString::Format(L"RAW %zuB", tmp.size());
            m_items.push_back({
                profKey, L"info", L"info_", false,
                L"★ [PROFIL] info  (" + fmtTag + L")"
                });
        }

        auto subKeys = EnumSubKeys(profKey);
        std::sort(subKeys.begin(), subKeys.end(), [](const std::wstring& a, const std::wstring& b) {
            bool aNum = !a.empty() && std::all_of(a.begin(), a.end(), ::iswdigit);
            bool bNum = !b.empty() && std::all_of(b.begin(), b.end(), ::iswdigit);
            if (aNum && bNum) return std::stoi(a) < std::stoi(b);
            if (aNum != bNum) return aNum > bNum;
            return a < b;
            });

        for (const auto& sub : subKeys) {
            std::wstring subPath = profKey + L"\\" + sub;
            bool isIssue = !sub.empty() && std::all_of(sub.begin(), sub.end(), ::iswdigit);

            auto binVals = EnumBinaryValues(subPath);
            for (const auto& valName : binVals) {
                wxString label;
                if (isIssue && valName == L"whole") {
                    uint32_t medals = 0;
                    if (ReadRegBinary(subPath, valName, tmp) && tmp.size() >= 8) {
                        std::memcpy(&medals, &tmp[4], 4);
                    }
                    label = wxString::Format(L"CDR #%s  [whole | Medaile: %u]", sub, medals);
                }
                else if (isIssue) {
                    label = wxString::Format(L"   ├─ %s", valName);
                }
                else {
                    label = wxString::Format(L"[%s] %s", sub, valName);
                }
                m_items.push_back({ subPath, valName, valName + L"_", false, label });
            }

            auto miniKeys = EnumSubKeys(subPath);
            std::sort(miniKeys.begin(), miniKeys.end());
            for (const auto& mg : miniKeys) {
                std::wstring mgPath = subPath + L"\\" + mg;
                auto mgVals = EnumBinaryValues(mgPath);
                for (const auto& v : mgVals) {
                    m_items.push_back({ mgPath, v, v + L"_", false, wxString::Format(L"   └─ %s (%s)", mg, v) });
                }
            }
        }
    }
#endif

    for (const auto& item : m_items) LstB_RegTree->Append(item.displayLabel);
    if (!m_items.empty()) {
        LstB_RegTree->SetSelection(0);
        LoadSelectedEntry(0);
    }
}

void SaveEditorDialog::LoadSelectedEntry(int index) {
    if (index < 0 || index >= static_cast<int>(m_items.size())) return;
    m_selectedIndex = index;
    const auto& item = m_items[index];

    TxtCtrl_RegPath->SetValue(wxString(L"HKCU\\" + item.subKeyPath + (item.valueName.empty() ? L"" : (L"\\" + item.valueName))));
    m_currentBytes.clear();
    m_hasChecksum = false;
    m_storedChecksum = 0;

#ifdef __WXMSW__
    if (!item.isHiscoreGroup) {
        ReadRegBinary(item.subKeyPath, item.valueName, m_currentBytes);
        m_hasChecksum = ReadRegDword(item.subKeyPath, item.checksumName, m_storedChecksum);
    }
#endif

    RebuildPropertyGrid();
    UpdateHexAndChecksumUI();
}

void SaveEditorDialog::RebuildPropertyGrid() {
    m_isUpdatingUI = true;
    PG_Keys->Freeze();
    PG_Keys->Clear();

    if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_items.size())) {
        const auto& item = m_items[m_selectedIndex];

        if (item.isHiscoreGroup) {
#ifdef __WXMSW__
            wxPGProperty* cat = PG_Keys->Append(new wxPropertyCategory(L"Globální High-Scores", "cat_hi"));
            HKEY hKey = nullptr;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, item.subKeyPath.c_str(), 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
                wchar_t nameBuf[256];
                DWORD idx = 0;
                while (true) {
                    DWORD nameLen = 256, type = 0, data = 0, dataSize = sizeof(DWORD);
                    if (RegEnumValueW(hKey, idx++, nameBuf, &nameLen, nullptr, &type, reinterpret_cast<LPBYTE>(&data), &dataSize) != ERROR_SUCCESS) break;
                    std::wstring wn(nameBuf, nameLen);
                    if (type == REG_DWORD && wn.find(L"_hiscore") != std::wstring::npos && wn.back() != L'2') {
                        PG_Keys->AppendIn(cat, new wxIntProperty(wxString(wn), wxString(L"hi_" + wn), static_cast<int>(data)));
                    }
                }
                RegCloseKey(hKey);
            }
#endif
        }
        else if (IsInfoEntrySelected() && (m_currentBytes.size() == 396 || m_currentBytes.size() == 912)) {
#ifdef __WXMSW__
            ProfileInfoFormat fmt = DetectInfoFormat(m_currentBytes.size());
            wxString fmtLabel = (fmt == ProfileInfoFormat::Unicode912)
                ? L"Profil info — Unicode UTF-16LE (912 B, CDR 22–42)"
                : L"Profil info — ANSI CP-1250 (396 B, CDR 14–21)";

            wxPGProperty* cat = PG_Keys->Append(new wxPropertyCategory(fmtLabel, "cat_info"));

            uint32_t uid = 0;
            std::memcpy(&uid, &m_currentBytes[0], sizeof(uint32_t));
            PG_Keys->SetPropertyReadOnly(
                PG_Keys->AppendIn(cat, new wxIntProperty(L"ID hráče (info)", "info_id", static_cast<int>(uid))), true);

            std::wstring nick, name, surname, address, town, zip, email;
            if (fmt == ProfileInfoFormat::Unicode912) {
                nick = ReadFixedWide(&m_currentBytes[0x004], 64);
                name = ReadFixedWide(&m_currentBytes[0x084], 64);
                surname = ReadFixedWide(&m_currentBytes[0x104], 64);
                address = ReadFixedWide(&m_currentBytes[0x184], 128);
                town = ReadFixedWide(&m_currentBytes[0x284], 64);
                zip = ReadFixedWide(&m_currentBytes[0x304], 6);
                email = ReadFixedWide(&m_currentBytes[0x310], 64);

                PG_Keys->SetPropertyReadOnly(
                    PG_Keys->AppendIn(cat, new wxStringProperty(L"Přezdívka (nick)", "info_nick", wxString(nick))), true);
            }
            else {
                nick = ChC_Profile ? ChC_Profile->GetStringSelection().ToStdWstring() : L"";
                name = ReadFixedAnsi1250(&m_currentBytes[0x004], 64);
                surname = ReadFixedAnsi1250(&m_currentBytes[0x044], 64);
                address = ReadFixedAnsi1250(&m_currentBytes[0x084], 128);
                town = ReadFixedAnsi1250(&m_currentBytes[0x104], 64);
                zip = ReadFixedAnsi1250(&m_currentBytes[0x144], 6);
                email = ReadFixedAnsi1250(&m_currentBytes[0x14A], 64);
            }

            PG_Keys->SetPropertyReadOnly(PG_Keys->AppendIn(cat, new wxStringProperty(L"Jméno", "info_name", wxString(name))), true);
            PG_Keys->SetPropertyReadOnly(PG_Keys->AppendIn(cat, new wxStringProperty(L"Příjmení", "info_surname", wxString(surname))), true);
            PG_Keys->SetPropertyReadOnly(PG_Keys->AppendIn(cat, new wxStringProperty(L"Adresa", "info_address", wxString(address))), true);
            PG_Keys->SetPropertyReadOnly(PG_Keys->AppendIn(cat, new wxStringProperty(L"Město", "info_town", wxString(town))), true);
            PG_Keys->SetPropertyReadOnly(PG_Keys->AppendIn(cat, new wxStringProperty(L"PSČ", "info_zip", wxString(zip))), true);
            PG_Keys->SetPropertyReadOnly(PG_Keys->AppendIn(cat, new wxStringProperty(L"E-mail", "info_email", wxString(email))), true);
#endif
        }
        else if (!m_currentBytes.empty()) {
            wxPGProperty* cat = PG_Keys->Append(new wxPropertyCategory(L"Dekódovaná data (" + wxString::Format("%zu B", m_currentBytes.size()) + L")", "cat_data"));

            size_t intCount = m_currentBytes.size() / 4;
            for (size_t i = 0; i < intCount; ++i) {
                int32_t val = 0;
                std::memcpy(&val, &m_currentBytes[i * 4], 4);

                wxString label = wxString::Format("Int32[%zu] (+0x%02zX)", i, i * 4);
                if (item.valueName == L"whole" && intCount == 3) {
                    if (i == 0) label = L"Číslo CD-Romku (int32[0])";
                    else if (i == 1) label = L"Celkem medailí (int32[1])";
                    else if (i == 2) label = L"Extra / Čas (int32[2])";
                }
                else if (item.valueName == L"save" && intCount == 1) {
                    label = L"Medaile / Stav (0-3)";
                }

                PG_Keys->AppendIn(cat, new wxIntProperty(label, wxString::Format("i32_%zu", i), val));
            }
        }
    }

    PG_Keys->Thaw();
    m_isUpdatingUI = false;
}

void SaveEditorDialog::UpdateHexAndChecksumUI() {
    m_isUpdatingUI = true;

    if (Btn_ConvertFormat) {
        ProfileInfoFormat fmt = IsInfoEntrySelected() ? DetectInfoFormat(m_currentBytes.size()) : ProfileInfoFormat::Unknown;
        if (fmt == ProfileInfoFormat::Ansi396) {
            Btn_ConvertFormat->SetLabel(L"Převést -> Unicode (912 B)");
            Btn_ConvertFormat->Enable(true);
        }
        else if (fmt == ProfileInfoFormat::Unicode912) {
            Btn_ConvertFormat->SetLabel(L"Převést -> ANSI (396 B)");
            Btn_ConvertFormat->Enable(true);
        }
        else {
            Btn_ConvertFormat->SetLabel(L"Převést formát");
            Btn_ConvertFormat->Enable(false);
        }
    }

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    if (m_selectedIndex < 0 || m_items[m_selectedIndex].isHiscoreGroup) {
        TxtCtrl_RawHex->SetValue(L"<Globální DWORD hodnoty>");
        TxtCtrl_RawHex->SetEditable(false);
        TxtCtrl_CheckSum->SetValue(L"N/A (Hiscores)");
        TxtCtrl_CheckSum->SetForegroundColour(isDark ? *wxWHITE : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
        m_isUpdatingUI = false;
        return;
    }

    TxtCtrl_RawHex->SetEditable(true);
    std::ostringstream oss;
    oss << std::hex << std::uppercase << std::setfill('0');
    for (size_t i = 0; i < m_currentBytes.size(); ++i) {
        if (i > 0) oss << ' ';
        oss << std::setw(2) << static_cast<int>(m_currentBytes[i]);
    }
    TxtCtrl_RawHex->SetValue(oss.str());

    uint32_t calc = CalculateCpalSaveCrc32(m_currentBytes.data(), m_currentBytes.size());
    if (!m_hasChecksum) {
        TxtCtrl_CheckSum->SetValue(wxString::Format(L"Bez podpisu | Nový CRC32: 0x%08X", calc));
        TxtCtrl_CheckSum->SetForegroundColour(isDark ? wxColour(220, 190, 80) : wxColour(160, 110, 0));
    }
    else if (calc == m_storedChecksum) {
        TxtCtrl_CheckSum->SetValue(wxString::Format(L"OK  (0x%08X)", calc));
        TxtCtrl_CheckSum->SetForegroundColour(isDark ? wxColour(80, 220, 120) : wxColour(20, 130, 55));
    }
    else {
        TxtCtrl_CheckSum->SetValue(wxString::Format(L"ZMĚNĚNO!  Uloženo: 0x%08X  ->  Nový: 0x%08X", m_storedChecksum, calc));
        TxtCtrl_CheckSum->SetForegroundColour(isDark ? wxColour(255, 160, 60) : wxColour(200, 90, 0));
    }

    m_isUpdatingUI = false;
}

void SaveEditorDialog::OnConvertInfoFormat(wxCommandEvent&) {
    if (!IsInfoEntrySelected()) return;
    const auto& item = m_items[m_selectedIndex];
    ProfileInfoFormat fmt = DetectInfoFormat(m_currentBytes.size());
    if (fmt == ProfileInfoFormat::Unknown) return;

    std::vector<uint8_t> converted;
    wxString targetDesc;

    if (fmt == ProfileInfoFormat::Ansi396) {
        std::wstring nick = ChC_Profile ? ChC_Profile->GetStringSelection().ToStdWstring() : L"";
        if (!ConvertAnsi396ToUnicode912(m_currentBytes, nick, converted)) return;
        targetDesc = L"Unicode UTF-16LE (912 B, pro CDR 22–42)";
    }
    else {
        if (!ConvertUnicode912ToAnsi396(m_currentBytes, converted)) return;
        targetDesc = L"ANSI CP-1250 (396 B, pro CDR 14–21)";
    }

    int confirm = wxMessageBox(
        wxString::Format(
            L"Převést záznam info tohoto profilu na %s?\n\n"
            L"Poznámka: Všechna vydání (whole), postupy miniher a globální high-scores zůstanou zachovány. "
            L"Doporučujeme mít předem vytvořenou zálohu (ZÁLOHOVAT).",
            targetDesc),
        L"Konverze formátu profilu",
        wxYES_NO | wxICON_QUESTION,
        this
    );
    if (confirm != wxYES) return;

#ifdef __WXMSW__
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, item.subKeyPath.c_str(), 0, KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        wxMessageBox(L"Nepodařilo se otevřít klíč profilu v registru pro zápis!", L"Chyba", wxOK | wxICON_ERROR, this);
        return;
    }

    DWORD newCrc = static_cast<DWORD>(CalculateCpalSaveCrc32(converted.data(), converted.size()));
    LONG r1 = RegSetValueExW(hKey, item.valueName.c_str(), 0, REG_BINARY, converted.data(), static_cast<DWORD>(converted.size()));
    LONG r2 = item.checksumName.empty()
        ? ERROR_SUCCESS
        : RegSetValueExW(hKey, item.checksumName.c_str(), 0, REG_DWORD, reinterpret_cast<const BYTE*>(&newCrc), sizeof(DWORD));
    RegCloseKey(hKey);

    if (r1 != ERROR_SUCCESS || r2 != ERROR_SUCCESS) {
        wxMessageBox(L"Při zápisu převedeného profilu do registru došlo k chybě!", L"Chyba", wxOK | wxICON_ERROR, this);
        return;
    }

    m_currentBytes = std::move(converted);
    m_storedChecksum = newCrc;
    m_hasChecksum = !item.checksumName.empty();

    LoadSaveTree();
    for (int i = 0; i < static_cast<int>(m_items.size()); ++i) {
        if (m_items[i].subKeyPath == item.subKeyPath && m_items[i].valueName == L"info") {
            LstB_RegTree->SetSelection(i);
            LoadSelectedEntry(i);
            break;
        }
    }

    wxMessageBox(
        wxString::Format(L"Profil byl úspěšně převeden na %s a CRC32 podpis byl aktualizován.", targetDesc),
        L"Konverze dokončena",
        wxOK | wxICON_INFORMATION,
        this
    );
#endif
}

bool SaveEditorDialog::ParseHexFromTextCtrl() {
    std::string text = TxtCtrl_RawHex->GetValue().ToStdString();
    std::istringstream iss(text);
    std::string tok;
    std::vector<uint8_t> parsed;
    while (iss >> tok) {
        try {
            unsigned long v = std::stoul(tok, nullptr, 16);
            if (v > 0xFF) return false;
            parsed.push_back(static_cast<uint8_t>(v));
        }
        catch (...) {
            return false;
        }
    }
    if (parsed.empty()) return false;
    m_currentBytes = std::move(parsed);
    return true;
}

void SaveEditorDialog::OnGameTypeChanged(wxCommandEvent&) { LoadProfiles(); }
void SaveEditorDialog::OnProfileChanged(wxCommandEvent&) { LoadSaveTree(); }
void SaveEditorDialog::OnReload(wxCommandEvent&) { LoadProfiles(); }

void SaveEditorDialog::OnTreeSelectionChanged(wxCommandEvent&) {
    int sel = LstB_RegTree->GetSelection();
    if (sel != wxNOT_FOUND) LoadSelectedEntry(sel);
}

void SaveEditorDialog::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (m_isUpdatingUI || m_selectedIndex < 0) return;
    wxPGProperty* p = event.GetProperty();
    if (!p) return;

    wxString name = p->GetName();
    if (name.StartsWith("i32_")) {
        long idx = -1;
        if (name.Mid(4).ToLong(&idx) && idx >= 0 && static_cast<size_t>(idx * 4 + 4) <= m_currentBytes.size()) {
            int32_t val = static_cast<int32_t>(p->GetValue().GetLong());
            std::memcpy(&m_currentBytes[idx * 4], &val, 4);
            UpdateHexAndChecksumUI();
        }
    }
}

void SaveEditorDialog::OnRawHexCommit() {
    if (m_isUpdatingUI || m_selectedIndex < 0 || m_items[m_selectedIndex].isHiscoreGroup) return;
    if (ParseHexFromTextCtrl()) {
        RebuildPropertyGrid();
        UpdateHexAndChecksumUI();
    }
}

void SaveEditorDialog::OnBackupRegistry(wxCommandEvent&) {
    wxFileDialog dlg(this, L"Zálohovat registr Centauri", "", "centauri_saves_backup.reg",
        L"Soubor registru (*.reg)|*.reg", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dlg.ShowModal() == wxID_CANCEL) return;

    wxString cmd = wxString::Format("reg.exe export \"HKCU\\Software\\Centauri\" \"%s\" /y", dlg.GetPath());
    long res = wxExecute(cmd, wxEXEC_SYNC | wxEXEC_HIDE_CONSOLE);
    if (res == 0) {
        wxMessageBox(L"Záloha registrů byla úspěšně uložena!", L"Záloha OK", wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(L"Zálohování registrů selhalo!", L"Chyba", wxOK | wxICON_ERROR, this);
    }
}

void SaveEditorDialog::OnSaveToRegistry(wxCommandEvent&) {
    if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_items.size())) return;
    const auto& item = m_items[m_selectedIndex];

#ifdef __WXMSW__
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, item.subKeyPath.c_str(), 0, KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        wxMessageBox(L"Nepodařilo se otevřít klíč v registru pro zápis!", L"Chyba", wxOK | wxICON_ERROR, this);
        return;
    }

    bool ok = true;
    if (item.isHiscoreGroup) {
        for (wxPropertyGridIterator it = PG_Keys->GetIterator(); !it.AtEnd(); ++it) {
            wxPGProperty* p = *it;
            if (p->GetName().StartsWith("hi_")) {
                std::wstring valName = p->GetName().Mid(3).ToStdWstring();
                DWORD val = static_cast<DWORD>(p->GetValue().GetLong());
                if (RegSetValueExW(hKey, valName.c_str(), 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(DWORD)) != ERROR_SUCCESS) {
                    ok = false;
                }
            }
        }
    }
    else {
        if (!m_currentBytes.empty()) {
            if (RegSetValueExW(hKey, item.valueName.c_str(), 0, REG_BINARY,
                m_currentBytes.data(), static_cast<DWORD>(m_currentBytes.size())) != ERROR_SUCCESS) {
                ok = false;
            }
            if (ok && !item.checksumName.empty()) {
                DWORD newCrc = static_cast<DWORD>(CalculateCpalSaveCrc32(m_currentBytes.data(), m_currentBytes.size()));
                if (RegSetValueExW(hKey, item.checksumName.c_str(), 0, REG_DWORD,
                    reinterpret_cast<const BYTE*>(&newCrc), sizeof(DWORD)) != ERROR_SUCCESS) {
                    ok = false;
                }
                else {
                    m_storedChecksum = newCrc;
                    m_hasChecksum = true;
                }
            }
        }
    }

    if (ok && !item.isHiscoreGroup) MarkProfileTampered(item.subKeyPath);
    RegCloseKey(hKey);

    if (ok) {
        UpdateHexAndChecksumUI();
        wxMessageBox(
            L"Změny a nový CRC32 podpis byly úspěšně zapsány do registru!\n\n"
            L"Upozornění: Upravený profil byl označen jako modifikovaný a jeho skóre se nezapočítá do oficiálního online žebříčku.",
            L"Uloženo", wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(L"Při zápisu do registru došlo k chybě!", L"Chyba", wxOK | wxICON_ERROR, this);
    }
#endif
}

void SaveEditorDialog::LoadGameCatalog() {
    m_gameCatalog.clear();
    std::ifstream in("resource/games.cp4gl");
    if (!in.is_open()) return;

    auto trim = [](std::string s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return std::string();
        return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
        };

    std::string currentRoot = "CDROMEK";
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            currentRoot = trim(line.substr(1, line.size() - 2));
            continue;
        }

        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        try {
            int issue = std::stoi(trim(line.substr(0, eq)));
            std::stringstream ss(line.substr(eq + 1));
            std::string item;
            while (std::getline(ss, item, ',')) {
                item = trim(item);
                if (!item.empty()) m_gameCatalog[currentRoot][issue].push_back(item);
            }
        }
        catch (...) {}
    }
}

size_t SaveEditorDialog::GetDefaultSaveByteSize(const std::string& gameKey) {
    std::string k = gameKey;
    std::transform(k.begin(), k.end(), k.begin(), ::tolower);

    if (k == "adventure" || k == "math" || k == "math2" || k == "body" || k == "school_ex" ||
        k == "do1" || k == "do2" || k == "poems" || k == "poems2" || k == "poems3" || k == "sail2_ex")
        return 4;

    if (k == "loco" || k == "loco3" || k == "omal" || k == "ksichty2" || k == "ksichty3" ||
        k == "ksichty4" || k == "ksichty5" || k == "xichty")
        return 8;

    if (k == "whole" || k == "pisar" || k == "pisar2" || k == "pisar3" || k == "mem01" || k == "mem02")
        return 12;

    if (k == "puzzle" || k == "puzzle_3d" || k == "puzzle_3d_2" || k == "krizovka")
        return 20;

    if (k == "puzzle_2" || k == "atomix" || k == "atomix_test" || k == "atomix2" || k == "atomix3" || k == "boulder")
        return 24;

    return 16;
}

void SaveEditorDialog::OnAddKey(wxCommandEvent&) {
    if (ChC_Profile->GetSelection() == wxNOT_FOUND) {
        wxMessageBox(L"Nejprve vyberte profil!", L"Upozornění", wxOK | wxICON_WARNING, this);
        return;
    }

    std::string rootKey = (ChC_GameType->GetSelection() == 1) ? "MINI4L" : "CDROMEK";
    std::wstring profile = ChC_Profile->GetStringSelection().ToStdWstring();
    std::wstring profKey = GetGameBaseKey() + L"\\users\\" + profile;

    wxString preselectedIssue;
    if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_items.size())) {
        const std::wstring& sp = m_items[m_selectedIndex].subKeyPath;
        std::wstring prefix = profKey + L"\\";
        if (sp.rfind(prefix, 0) == 0) {
            std::wstring rest = sp.substr(prefix.size());
            size_t slash = rest.find(L'\\');
            std::wstring seg = (slash == std::wstring::npos) ? rest : rest.substr(0, slash);
            if (!seg.empty() && std::all_of(seg.begin(), seg.end(), ::iswdigit)) {
                preselectedIssue = wxString(seg);
            }
        }
    }

    wxDialog dlg(this, wxID_ANY, L"Přidat hru / klíč do registru", wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE);
    wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);
    wxPanel* panel = new wxPanel(&dlg);
    wxBoxSizer* panelSizer = new wxBoxSizer(wxVERTICAL);

    wxStaticText* lblHeader = new wxStaticText(panel, wxID_ANY,
        wxString::Format(L"Profil: %s  (%s)", ChC_Profile->GetStringSelection(), rootKey));
    wxFont hdrFont = lblHeader->GetFont();
    hdrFont.MakeBold();
    lblHeader->SetFont(hdrFont);
    panelSizer->Add(lblHeader, 0, wxLEFT | wxRIGHT | wxTOP, 14);
    panelSizer->Add(new wxStaticLine(panel), 0, wxEXPAND | wxALL, 10);

    wxFlexGridSizer* grid = new wxFlexGridSizer(0, 2, 10, 12);
    grid->AddGrowableCol(1, 1);

    grid->Add(new wxStaticText(panel, wxID_ANY, L"Číslo vydání (CDR):"), 0, wxALIGN_CENTER_VERTICAL);
    wxComboBox* cbIssue = new wxComboBox(panel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(240, -1));
    if (m_gameCatalog.count(rootKey)) {
        for (const auto& kv : m_gameCatalog[rootKey]) cbIssue->Append(wxString::Format("%d", kv.first));
    }
    if (!preselectedIssue.IsEmpty()) {
        int idx = cbIssue->FindString(preselectedIssue);
        if (idx != wxNOT_FOUND) cbIssue->SetSelection(idx);
        else cbIssue->SetValue(preselectedIssue);
    }
    else if (cbIssue->GetCount() > 0) cbIssue->SetSelection(0);
    else cbIssue->SetValue("14");
    grid->Add(cbIssue, 1, wxEXPAND);

    grid->Add(new wxStaticText(panel, wxID_ANY, L"Minihra / Klíč:"), 0, wxALIGN_CENTER_VERTICAL);
    wxComboBox* cbGame = new wxComboBox(panel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(240, -1));
    grid->Add(cbGame, 1, wxEXPAND);

    grid->Add(new wxStaticText(panel, wxID_ANY, L"Velikost dat (bytů):"), 0, wxALIGN_CENTER_VERTICAL);
    wxArrayString sizeChoices;
    sizeChoices.Add("4"); sizeChoices.Add("8"); sizeChoices.Add("12");
    sizeChoices.Add("16"); sizeChoices.Add("20"); sizeChoices.Add("24");
    wxChoice* chSize = new wxChoice(panel, wxID_ANY, wxDefaultPosition, wxSize(240, -1), sizeChoices);
    chSize->SetSelection(3);
    grid->Add(chSize, 1, wxEXPAND);

    panelSizer->Add(grid, 0, wxEXPAND | wxLEFT | wxRIGHT, 14);

    wxStaticText* lblHint = new wxStaticText(panel, wxID_ANY, L"");
    lblHint->SetForegroundColour(wxColour(130, 130, 135));
    panelSizer->Add(lblHint, 0, wxLEFT | wxRIGHT | wxTOP, 14);
    panelSizer->Add(new wxStaticLine(panel), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 14);

    wxBoxSizer* btnRow = new wxBoxSizer(wxHORIZONTAL);
    btnRow->AddStretchSpacer(1);
    wxButton* btnOk = new wxButton(panel, wxID_OK, L"Přidat");
    wxButton* btnCancel = new wxButton(panel, wxID_CANCEL, L"Zrušit");
    btnOk->SetDefault();
    btnRow->Add(btnOk, 0, wxRIGHT, 8);
    btnRow->Add(btnCancel, 0);
    panelSizer->Add(btnRow, 0, wxEXPAND | wxALL, 12);

    panel->SetSizer(panelSizer);
    rootSizer->Add(panel, 1, wxEXPAND);
    dlg.SetSizerAndFit(rootSizer);
    dlg.SetMinSize(dlg.GetSize());
    dlg.CentreOnParent();

    auto updateSizeForGame = [&](const std::string& g) {
        size_t sz = GetDefaultSaveByteSize(g);
        int idx = chSize->FindString(wxString::Format("%zu", sz));
        if (idx != wxNOT_FOUND) chSize->SetSelection(idx);
        };

    auto populateGames = [&]() {
        cbGame->Clear();
        wxString issStr = cbIssue->GetValue().Trim(true).Trim(false);
        std::set<std::string> existingGames;
        bool wholeExists = false;

#ifdef __WXMSW__
        if (!issStr.IsEmpty()) {
            std::wstring issuePath = profKey + L"\\" + issStr.ToStdWstring();
            for (const auto& v : EnumBinaryValues(issuePath)) {
                if (v == L"whole") wholeExists = true;
            }
            for (const auto& sub : EnumSubKeys(issuePath)) {
                existingGames.insert(wxString(sub).Lower().ToStdString());
            }
        }
#endif

        if (!wholeExists) cbGame->Append("[whole]");

        int hiddenCount = 0;
        long iss = 0;
        if (issStr.ToLong(&iss) && m_gameCatalog.count(rootKey) && m_gameCatalog[rootKey].count(static_cast<int>(iss))) {
            for (const auto& g : m_gameCatalog[rootKey][static_cast<int>(iss)]) {
                std::string low = g;
                std::transform(low.begin(), low.end(), low.begin(), ::tolower);
                if (existingGames.count(low)) { hiddenCount++; continue; }
                cbGame->Append(wxString(g));
            }
        }

        if (cbGame->GetCount() > 0) {
            cbGame->SetSelection(0);
            updateSizeForGame(cbGame->GetValue().ToStdString());
            lblHint->SetLabel(hiddenCount > 0
                ? wxString::Format(L"Skryto %d již existujících her. Můžete zadat i vlastní název.", hiddenCount)
                : wxString(L"Vyberte hru ze seznamu nebo zadejte vlastní název klíče."));
        }
        else {
            cbGame->SetValue("");
            lblHint->SetLabel(L"Všechny hry z katalogu již v tomto vydání existují (lze zadat vlastní).");
        }
        };

    cbIssue->Bind(wxEVT_COMBOBOX, [&](wxCommandEvent&) { populateGames(); });
    cbIssue->Bind(wxEVT_TEXT, [&](wxCommandEvent&) { populateGames(); });
    cbGame->Bind(wxEVT_COMBOBOX, [&](wxCommandEvent&) { updateSizeForGame(cbGame->GetValue().ToStdString()); });
    cbGame->Bind(wxEVT_TEXT, [&](wxCommandEvent&) { updateSizeForGame(cbGame->GetValue().ToStdString()); });
    populateGames();

    if (dlg.ShowModal() != wxID_OK) return;

    wxString issueStr = cbIssue->GetValue().Trim(true).Trim(false);
    wxString gameStr = cbGame->GetValue().Trim(true).Trim(false);
    if (issueStr.IsEmpty() || gameStr.IsEmpty()) return;

    long byteSize = 16;
    chSize->GetStringSelection().ToLong(&byteSize);

#ifdef __WXMSW__
    std::wstring issuePath = profKey + L"\\" + issueStr.ToStdWstring();
    std::wstring targetSubKey = issuePath;
    std::wstring targetValName = L"whole";

    HKEY hIssueKey = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, issuePath.c_str(), 0, nullptr, 0, KEY_READ | KEY_WRITE, nullptr, &hIssueKey, nullptr) == ERROR_SUCCESS) {
        DWORD type = 0, sz = 0;
        if (RegQueryValueExW(hIssueKey, L"whole", nullptr, &type, nullptr, &sz) != ERROR_SUCCESS) {
            std::vector<uint8_t> wholeData(12, 0);
            long issNum = 0;
            if (issueStr.ToLong(&issNum)) {
                int32_t v = static_cast<int32_t>(issNum);
                std::memcpy(&wholeData[0], &v, 4);
            }
            DWORD crc = static_cast<DWORD>(CalculateCpalSaveCrc32(wholeData.data(), wholeData.size()));
            RegSetValueExW(hIssueKey, L"whole", 0, REG_BINARY, wholeData.data(), static_cast<DWORD>(wholeData.size()));
            RegSetValueExW(hIssueKey, L"whole_", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&crc), sizeof(DWORD));
        }
        RegCloseKey(hIssueKey);
    }

    if (gameStr != "[whole]") {
        targetSubKey = issuePath + L"\\" + gameStr.ToStdWstring();
        targetValName = L"save";
        HKEY hGameKey = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, targetSubKey.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &hGameKey, nullptr) == ERROR_SUCCESS) {
            std::vector<uint8_t> saveData(static_cast<size_t>(byteSize), 0);
            DWORD crc = static_cast<DWORD>(CalculateCpalSaveCrc32(saveData.data(), saveData.size()));
            RegSetValueExW(hGameKey, L"save", 0, REG_BINARY, saveData.data(), static_cast<DWORD>(saveData.size()));
            RegSetValueExW(hGameKey, L"save_", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&crc), sizeof(DWORD));
            RegCloseKey(hGameKey);
        }
    }

    MarkProfileTampered(issuePath);
    LoadSaveTree();

    for (int i = 0; i < static_cast<int>(m_items.size()); ++i) {
        if (m_items[i].subKeyPath == targetSubKey && m_items[i].valueName == targetValName) {
            LstB_RegTree->SetSelection(i);
            LoadSelectedEntry(i);
            break;
        }
    }
#endif
}