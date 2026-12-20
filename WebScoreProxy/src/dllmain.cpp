#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wininet.h>
#include <bcrypt.h>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cctype>
#include <string>
#include <vector>
#include <fstream>

#pragma comment(lib, "bcrypt.lib")

// Forward standard version.dll exports to the real 32-bit system DLL
#pragma comment(linker, "/export:GetFileVersionInfoA=C:\\Windows\\SysWOW64\\version.GetFileVersionInfoA")
#pragma comment(linker, "/export:GetFileVersionInfoSizeA=C:\\Windows\\SysWOW64\\version.GetFileVersionInfoSizeA")
#pragma comment(linker, "/export:GetFileVersionInfoW=C:\\Windows\\SysWOW64\\version.GetFileVersionInfoW")
#pragma comment(linker, "/export:GetFileVersionInfoSizeW=C:\\Windows\\SysWOW64\\version.GetFileVersionInfoSizeW")
#pragma comment(linker, "/export:VerQueryValueA=C:\\Windows\\SysWOW64\\version.VerQueryValueA")
#pragma comment(linker, "/export:VerQueryValueW=C:\\Windows\\SysWOW64\\version.VerQueryValueW")

// ============================================================================
// Secret Key & Runtime Configuration
// ============================================================================

#if __has_include("secret.h")
#include "secret.h"
static std::string GetHmacSecret() {
    std::string key(sizeof(SECRET_ENC), '\0');
    for (size_t i = 0; i < sizeof(SECRET_ENC); ++i) {
        key[i] = static_cast<char>(SECRET_ENC[i] ^ SECRET_MASK[i % sizeof(SECRET_MASK)]);
    }
    return key;
}
#else
static std::string GetHmacSecret() {
    return "DEV_UNVERIFIED_BUILD";
}
#endif

static char          g_host[256] = "127.0.0.1";
static INTERNET_PORT g_port = 8080;
static bool          g_useHttps = false;
static char          g_basePath[256] = "";

static std::string   g_exeSha256;
static std::string   g_resSha256;
static std::string   g_lastRegion = "cz";

using fnGetProcAddress = FARPROC(WINAPI*)(HMODULE, LPCSTR);
using fnInternetGetConnectedState = BOOL(WINAPI*)(LPDWORD, DWORD);
using fnInternetCheckConnectionA = BOOL(WINAPI*)(LPCSTR, DWORD, DWORD);
using fnInternetCheckConnectionW = BOOL(WINAPI*)(LPCWSTR, DWORD, DWORD);
using fnInternetConnectA = HINTERNET(WINAPI*)(HINTERNET, LPCSTR, INTERNET_PORT, LPCSTR, LPCSTR, DWORD, DWORD, DWORD_PTR);
using fnInternetConnectW = HINTERNET(WINAPI*)(HINTERNET, LPCWSTR, INTERNET_PORT, LPCWSTR, LPCWSTR, DWORD, DWORD, DWORD_PTR);
using fnHttpOpenRequestA = HINTERNET(WINAPI*)(HINTERNET, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR*, DWORD, DWORD_PTR);
using fnHttpOpenRequestW = HINTERNET(WINAPI*)(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR*, DWORD, DWORD_PTR);
using fnHttpSendRequestA = BOOL(WINAPI*)(HINTERNET, LPCSTR, DWORD, LPVOID, DWORD);
using fnHttpSendRequestW = BOOL(WINAPI*)(HINTERNET, LPCWSTR, DWORD, LPVOID, DWORD);

static fnGetProcAddress            origGetProcAddress = nullptr;
static fnInternetGetConnectedState origInternetGetConnectedState = nullptr;
static fnInternetCheckConnectionA  origInternetCheckConnectionA = nullptr;
static fnInternetCheckConnectionW  origInternetCheckConnectionW = nullptr;
static fnInternetConnectA          origInternetConnectA = nullptr;
static fnInternetConnectW          origInternetConnectW = nullptr;
static fnHttpOpenRequestA          origHttpOpenRequestA = nullptr;
static fnHttpOpenRequestW          origHttpOpenRequestW = nullptr;
static fnHttpSendRequestA          origHttpSendRequestA = nullptr;
static fnHttpSendRequestW          origHttpSendRequestW = nullptr;

// ============================================================================
// Helpers (Hex, Encoding, Region Detection, SHA-256, HMAC-SHA256)
// ============================================================================

static std::string BytesToHex(const uint8_t* data, size_t len) {
    static const char hex[] = "0123456789abcdef";
    std::string out(len * 2, '\0');
    for (size_t i = 0; i < len; ++i) {
        out[i * 2] = hex[(data[i] >> 4) & 0xF];
        out[i * 2 + 1] = hex[data[i] & 0xF];
    }
    return out;
}

static std::string Win1250ToUtf8(const std::string& input) {
    if (input.empty()) return input;

    int wideLen = MultiByteToWideChar(1250, 0, input.data(), static_cast<int>(input.size()), nullptr, 0);
    if (wideLen <= 0) return input;

    std::wstring wide(wideLen, L'\0');
    MultiByteToWideChar(1250, 0, input.data(), static_cast<int>(input.size()), wide.data(), wideLen);

    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0) return input;

    std::string utf8(utf8Len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, utf8.data(), utf8Len, nullptr, nullptr);
    return utf8;
}

static std::wstring Utf8ToWide(const std::string& input) {
    if (input.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), nullptr, 0);
    if (len <= 0) return L"";
    std::wstring out(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), out.data(), len);
    return out;
}

static std::string WideToUtf8(LPCWSTR input) {
    if (!input || !*input) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, input, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return "";
    std::string out(len - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, input, -1, out.data(), len - 1, nullptr, nullptr);
    return out;
}

static std::string PercentEncodeQuery(const std::string& obj) {
    size_t qPos = obj.find('?');
    if (qPos == std::string::npos) return obj;

    static const char hex[] = "0123456789ABCDEF";
    std::string utf8Query = Win1250ToUtf8(obj.substr(qPos + 1));

    std::string out = obj.substr(0, qPos + 1);
    for (unsigned char c : utf8Query) {
        if (c <= 0x20 || c >= 0x7F) {
            out.push_back('%');
            out.push_back(hex[(c >> 4) & 0xF]);
            out.push_back(hex[c & 0xF]);
        }
        else {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

static std::string PercentEncodeUtf8Query(const std::string& obj) {
    size_t qPos = obj.find('?');
    if (qPos == std::string::npos) return obj;

    static const char hex[] = "0123456789ABCDEF";
    std::string out = obj.substr(0, qPos + 1);
    for (size_t i = qPos + 1; i < obj.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(obj[i]);
        if (c <= 0x20 || c >= 0x7F) {
            out.push_back('%');
            out.push_back(hex[(c >> 4) & 0xF]);
            out.push_back(hex[c & 0xF]);
        }
        else {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

static std::string DetectRegionFromHost(const std::string& host) {
    std::string lower = host;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lower.find("romanian") != std::string::npos || lower.find("/ro") != std::string::npos) return "ro";
    if (lower.find("polish") != std::string::npos || lower.find("/pl") != std::string::npos) return "pl";
    if (lower.find("slovak") != std::string::npos || lower.find("/sk") != std::string::npos) return "sk";
    return "cz";
}

static std::string ComputeFileSha256(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file) return "missing";

    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return "err";
    if (BCryptCreateHash(hAlg, &hHash, nullptr, 0, nullptr, 0, 0) != 0) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "err";
    }

    std::vector<char> buf(65536);
    while (file) {
        file.read(buf.data(), buf.size());
        std::streamsize readBytes = file.gcount();
        if (readBytes > 0) {
            BCryptHashData(hHash, reinterpret_cast<PUCHAR>(buf.data()), static_cast<ULONG>(readBytes), 0);
        }
    }

    uint8_t digest[32] = {};
    BCryptFinishHash(hHash, digest, sizeof(digest), 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return BytesToHex(digest, sizeof(digest));
}

static std::string ComputeHmacSha256(const std::string& key, const std::string& message) {
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) return "";
    if (BCryptCreateHash(hAlg, &hHash, nullptr, 0,
        reinterpret_cast<PUCHAR>(const_cast<char*>(key.data())), static_cast<ULONG>(key.size()), 0) != 0) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "";
    }

    BCryptHashData(hHash, reinterpret_cast<PUCHAR>(const_cast<char*>(message.data())), static_cast<ULONG>(message.size()), 0);
    uint8_t digest[32] = {};
    BCryptFinishHash(hHash, digest, sizeof(digest), 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return BytesToHex(digest, sizeof(digest));
}

// ============================================================================
// Profile Integrity Check & Config Loading
// ============================================================================

static bool IsUserProfileModified(int32_t targetUserId) {
    const wchar_t* roots[] = {
        L"Software\\Centauri\\CDROMEK\\users",
        L"Software\\Centauri\\MINI4L\\users"
    };

    for (const wchar_t* root : roots) {
        HKEY hUsers = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, root, 0, KEY_READ, &hUsers) != ERROR_SUCCESS) continue;

        wchar_t profName[256];
        DWORD idx = 0;
        while (true) {
            DWORD nameLen = 256;
            if (RegEnumKeyExW(hUsers, idx++, profName, &nameLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;

            HKEY hProf = nullptr;
            if (RegOpenKeyExW(hUsers, profName, 0, KEY_READ, &hProf) == ERROR_SUCCESS) {
                DWORD modVal = 0, modType = 0, modSize = sizeof(DWORD);
                bool isMod = (RegQueryValueExW(hProf, L"Modified", nullptr, &modType,
                    reinterpret_cast<LPBYTE>(&modVal), &modSize) == ERROR_SUCCESS && modType == REG_DWORD && modVal != 0);

                if (isMod) {
                    BYTE infoBuf[16] = {};
                    DWORD infoType = 0, infoSize = sizeof(infoBuf);
                    if (targetUserId <= 0 ||
                        (RegQueryValueExW(hProf, L"info", nullptr, &infoType, infoBuf, &infoSize) == ERROR_SUCCESS &&
                            infoType == REG_BINARY && infoSize >= 4 &&
                            *reinterpret_cast<int32_t*>(infoBuf) == targetUserId)) {
                        RegCloseKey(hProf);
                        RegCloseKey(hUsers);
                        return true;
                    }
                }
                RegCloseKey(hProf);
            }
        }
        RegCloseKey(hUsers);
    }
    return false;
}

static int32_t ExtractUserIdFromQuery(const std::string& obj) {
    size_t pos = obj.find("id=");
    if (pos == std::string::npos) return -1;
    return atoi(obj.c_str() + pos + 3);
}

static void SignSendInfoQuery(std::string& obj) {
    if (obj.find("sendinfo.php3") == std::string::npos) return;

    if (g_lastRegion != "cz") {
        obj += "&region=" + g_lastRegion;
    }

    int32_t uid = ExtractUserIdFromQuery(obj);
    int modFlag = IsUserProfileModified(uid) ? 1 : 0;

    size_t qPos = obj.find('?');
    std::string queryOnly = (qPos != std::string::npos) ? obj.substr(qPos + 1) : "";

    std::string payload = queryOnly + "|" + g_exeSha256 + "|" + g_resSha256 + "|" + std::to_string(modFlag);
    std::string secretKey = GetHmacSecret();
    std::string sig = ComputeHmacSha256(secretKey, payload);
    SecureZeroMemory(secretKey.data(), secretKey.size());

    obj += "&mod=" + std::to_string(modFlag)
        + "&exe=" + g_exeSha256
        + "&res=" + g_resSha256
        + "&sig=" + sig;
}

static void LoadConfigAndHashes(HMODULE hModule) {
    char dllDir[MAX_PATH] = {};
    GetModuleFileNameA(hModule, dllDir, MAX_PATH);
    if (char* slash = strrchr(dllDir, '\\')) *(slash + 1) = '\0';

    char cfgPath[MAX_PATH] = {};
    snprintf(cfgPath, sizeof(cfgPath), "%scpprx.cp4scr", dllDir);

    GetPrivateProfileStringA("Server", "Host", g_host, g_host, sizeof(g_host), cfgPath);
    g_port = static_cast<INTERNET_PORT>(GetPrivateProfileIntA("Server", "Port", g_port, cfgPath));
    g_useHttps = GetPrivateProfileIntA("Server", "Https", g_useHttps ? 1 : 0, cfgPath) != 0;
    GetPrivateProfileStringA("Server", "BasePath", g_basePath, g_basePath, sizeof(g_basePath), cfgPath);

    size_t len = strlen(g_basePath);
    while (len > 0 && g_basePath[len - 1] == '/') g_basePath[--len] = '\0';

    char exePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    g_exeSha256 = ComputeFileSha256(exePath);

    std::string gameDir(exePath);
    size_t lastSlash = gameDir.find_last_of("\\/");
    gameDir = (lastSlash != std::string::npos) ? gameDir.substr(0, lastSlash + 1) : "";
    g_resSha256 = ComputeFileSha256(gameDir + "cdromek.res");
}

// ============================================================================
// WinINet & IAT Hooks (ANSI + Unicode)
// ============================================================================

static BOOL WINAPI Hook_InternetGetConnectedState(LPDWORD lpdwFlags, DWORD dwReserved) {
    if (origInternetGetConnectedState) {
        origInternetGetConnectedState(lpdwFlags, dwReserved);
    }
    if (lpdwFlags) *lpdwFlags |= INTERNET_CONNECTION_LAN;
    return TRUE;
}

static BOOL WINAPI Hook_InternetCheckConnectionA(LPCSTR /*lpszUrl*/, DWORD /*dwFlags*/, DWORD /*dwReserved*/) {
    return TRUE;
}

static BOOL WINAPI Hook_InternetCheckConnectionW(LPCWSTR /*lpszUrl*/, DWORD /*dwFlags*/, DWORD /*dwReserved*/) {
    return TRUE;
}

static HINTERNET WINAPI Hook_InternetConnectA(
    HINTERNET hInternet, LPCSTR lpszServerName, INTERNET_PORT /*nServerPort*/,
    LPCSTR lpszUserName, LPCSTR lpszPassword, DWORD dwService, DWORD dwFlags, DWORD_PTR dwContext)
{
    std::string origHost = lpszServerName ? lpszServerName : "";
    g_lastRegion = DetectRegionFromHost(origHost);
    return origInternetConnectA(hInternet, g_host, g_port, lpszUserName, lpszPassword, dwService, dwFlags, dwContext);
}

static HINTERNET WINAPI Hook_InternetConnectW(
    HINTERNET hInternet, LPCWSTR lpszServerName, INTERNET_PORT /*nServerPort*/,
    LPCWSTR lpszUserName, LPCWSTR lpszPassword, DWORD dwService, DWORD dwFlags, DWORD_PTR dwContext)
{
    std::string origHost = WideToUtf8(lpszServerName);
    g_lastRegion = DetectRegionFromHost(origHost);
    std::wstring wHost = Utf8ToWide(g_host);
    return origInternetConnectW(hInternet, wHost.c_str(), g_port, lpszUserName, lpszPassword, dwService, dwFlags, dwContext);
}

static HINTERNET WINAPI Hook_HttpOpenRequestA(
    HINTERNET hConnect, LPCSTR lpszVerb, LPCSTR lpszObjectName, LPCSTR /*lpszVersion*/,
    LPCSTR lpszReferrer, LPCSTR* /*lplpszAcceptTypes*/, DWORD dwFlags, DWORD_PTR dwContext)
{
    std::string obj = lpszObjectName ? lpszObjectName : "";
    if (!obj.empty() && obj[0] != '/') obj.insert(obj.begin(), '/');
    obj = PercentEncodeQuery(obj);
    SignSendInfoQuery(obj);

    if (g_basePath[0] != '\0') obj = std::string(g_basePath) + obj;

    dwFlags |= INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_PRAGMA_NOCACHE;
    if (g_useHttps) dwFlags |= INTERNET_FLAG_SECURE;

    static LPCSTR cleanAcceptTypes[] = { "text/*", "*/*", nullptr };

    return origHttpOpenRequestA(
        hConnect, lpszVerb, obj.c_str(), "HTTP/1.1",
        lpszReferrer, cleanAcceptTypes, dwFlags, dwContext
    );
}

static HINTERNET WINAPI Hook_HttpOpenRequestW(
    HINTERNET hConnect, LPCWSTR lpszVerb, LPCWSTR lpszObjectName, LPCWSTR /*lpszVersion*/,
    LPCWSTR lpszReferrer, LPCWSTR* /*lplpszAcceptTypes*/, DWORD dwFlags, DWORD_PTR dwContext)
{
    std::string obj = WideToUtf8(lpszObjectName);
    if (!obj.empty() && obj[0] != '/') obj.insert(obj.begin(), '/');
    obj = PercentEncodeUtf8Query(obj);
    SignSendInfoQuery(obj);

    if (g_basePath[0] != '\0') obj = std::string(g_basePath) + obj;

    dwFlags |= INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_PRAGMA_NOCACHE;
    if (g_useHttps) dwFlags |= INTERNET_FLAG_SECURE;

    static LPCWSTR cleanAcceptTypesW[] = { L"text/*", L"*/*", nullptr };
    std::wstring wObj = Utf8ToWide(obj);

    return origHttpOpenRequestW(
        hConnect, lpszVerb, wObj.c_str(), L"HTTP/1.1",
        lpszReferrer, cleanAcceptTypesW, dwFlags, dwContext
    );
}

static BOOL WINAPI Hook_HttpSendRequestA(
    HINTERNET hRequest, LPCSTR lpszHeaders, DWORD dwHeadersLength, LPVOID lpOptional, DWORD dwOptionalLength)
{
    return origHttpSendRequestA(hRequest, lpszHeaders, dwHeadersLength, lpOptional, dwOptionalLength);
}

static BOOL WINAPI Hook_HttpSendRequestW(
    HINTERNET hRequest, LPCWSTR lpszHeaders, DWORD dwHeadersLength, LPVOID lpOptional, DWORD dwOptionalLength)
{
    return origHttpSendRequestW(hRequest, lpszHeaders, dwHeadersLength, lpOptional, dwOptionalLength);
}

static FARPROC WINAPI Hook_GetProcAddress(HMODULE hModule, LPCSTR lpProcName) {
    FARPROC res = origGetProcAddress(hModule, lpProcName);
    if (!res || HIWORD(lpProcName) == 0) return res;

    if (strcmp(lpProcName, "InternetGetConnectedState") == 0) {
        origInternetGetConnectedState = reinterpret_cast<fnInternetGetConnectedState>(res);
        return reinterpret_cast<FARPROC>(&Hook_InternetGetConnectedState);
    }
    if (strcmp(lpProcName, "InternetCheckConnectionA") == 0) {
        origInternetCheckConnectionA = reinterpret_cast<fnInternetCheckConnectionA>(res);
        return reinterpret_cast<FARPROC>(&Hook_InternetCheckConnectionA);
    }
    if (strcmp(lpProcName, "InternetCheckConnectionW") == 0) {
        origInternetCheckConnectionW = reinterpret_cast<fnInternetCheckConnectionW>(res);
        return reinterpret_cast<FARPROC>(&Hook_InternetCheckConnectionW);
    }
    if (strcmp(lpProcName, "InternetConnectA") == 0) {
        origInternetConnectA = reinterpret_cast<fnInternetConnectA>(res);
        return reinterpret_cast<FARPROC>(&Hook_InternetConnectA);
    }
    if (strcmp(lpProcName, "InternetConnectW") == 0) {
        origInternetConnectW = reinterpret_cast<fnInternetConnectW>(res);
        return reinterpret_cast<FARPROC>(&Hook_InternetConnectW);
    }
    if (strcmp(lpProcName, "HttpOpenRequestA") == 0) {
        origHttpOpenRequestA = reinterpret_cast<fnHttpOpenRequestA>(res);
        return reinterpret_cast<FARPROC>(&Hook_HttpOpenRequestA);
    }
    if (strcmp(lpProcName, "HttpOpenRequestW") == 0) {
        origHttpOpenRequestW = reinterpret_cast<fnHttpOpenRequestW>(res);
        return reinterpret_cast<FARPROC>(&Hook_HttpOpenRequestW);
    }
    if (strcmp(lpProcName, "HttpSendRequestA") == 0) {
        origHttpSendRequestA = reinterpret_cast<fnHttpSendRequestA>(res);
        return reinterpret_cast<FARPROC>(&Hook_HttpSendRequestA);
    }
    if (strcmp(lpProcName, "HttpSendRequestW") == 0) {
        origHttpSendRequestW = reinterpret_cast<fnHttpSendRequestW>(res);
        return reinterpret_cast<FARPROC>(&Hook_HttpSendRequestW);
    }
    return res;
}

static bool PatchIAT(const char* dllName, const char* funcName, void* hookFunc, void** outOrig) {
    HMODULE base = GetModuleHandleA(nullptr);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<BYTE*>(base) + dos->e_lfanew);
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return false;

    auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(reinterpret_cast<BYTE*>(base) + dir.VirtualAddress);
    for (; imp->Name; ++imp) {
        const char* modName = reinterpret_cast<const char*>(reinterpret_cast<BYTE*>(base) + imp->Name);
        if (_stricmp(modName, dllName) != 0) continue;

        auto* origThunk = reinterpret_cast<IMAGE_THUNK_DATA*>(reinterpret_cast<BYTE*>(base) + imp->OriginalFirstThunk);
        auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(reinterpret_cast<BYTE*>(base) + imp->FirstThunk);

        for (; origThunk->u1.AddressOfData; ++origThunk, ++thunk) {
            if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal)) continue;
            auto* byName = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(reinterpret_cast<BYTE*>(base) + origThunk->u1.AddressOfData);
            if (strcmp(byName->Name, funcName) == 0) {
                DWORD oldProt;
                VirtualProtect(&thunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt);
                *outOrig = reinterpret_cast<void*>(thunk->u1.Function);
                thunk->u1.Function = reinterpret_cast<DWORD>(hookFunc);
                VirtualProtect(&thunk->u1.Function, sizeof(void*), oldProt, &oldProt);
                return true;
            }
        }
    }
    return false;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        LoadConfigAndHashes(hModule);

        PatchIAT("kernel32.dll", "GetProcAddress", &Hook_GetProcAddress, reinterpret_cast<void**>(&origGetProcAddress));
        PatchIAT("wininet.dll", "InternetConnectA", &Hook_InternetConnectA, reinterpret_cast<void**>(&origInternetConnectA));
        PatchIAT("wininet.dll", "InternetConnectW", &Hook_InternetConnectW, reinterpret_cast<void**>(&origInternetConnectW));
        PatchIAT("wininet.dll", "HttpOpenRequestA", &Hook_HttpOpenRequestA, reinterpret_cast<void**>(&origHttpOpenRequestA));
        PatchIAT("wininet.dll", "HttpOpenRequestW", &Hook_HttpOpenRequestW, reinterpret_cast<void**>(&origHttpOpenRequestW));
        PatchIAT("wininet.dll", "HttpSendRequestA", &Hook_HttpSendRequestA, reinterpret_cast<void**>(&origHttpSendRequestA));
        PatchIAT("wininet.dll", "HttpSendRequestW", &Hook_HttpSendRequestW, reinterpret_cast<void**>(&origHttpSendRequestW));
    }
    return TRUE;
}