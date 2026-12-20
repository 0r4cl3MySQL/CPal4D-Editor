#include "Licenses.h"
#include <wx/font.h>
#include <wx/utils.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <map>

namespace fs = std::filesystem;

static wxString PrettyLibraryName(const std::string& stem) {
    static const std::map<std::string, wxString> kPrettyNames = {
        { "wxwidgets",     L"wxWidgets" },
        { "sqlite3",       L"SQLite 3" },
        { "zlib",          L"zlib" },
        { "libsndfile",    L"libsndfile" },
        { "mp3lame",       L"LAME (mp3lame)" },
        { "ffmpeg",        L"FFmpeg" },
        { "openh264",      L"Cisco OpenH264" },
        { "kissfft",       L"KissFFT" },
        { "miniaudio",     L"miniaudio" },
        { "libogg",        L"libogg" },
        { "libvorbis",     L"libvorbis" },
        { "libflac",       L"FLAC (libFLAC)" },
        { "opus",          L"Opus" },
        { "mpg123",        L"mpg123" },
        { "libpng",        L"libpng" },
        { "libjpeg-turbo", L"libjpeg-turbo" },
        { "tiff",          L"libtiff" },
        { "expat",         L"Expat" },
        { "webview2",      L"Microsoft Edge WebView2" },
        { "nanosvg",       L"NanoSVG" }
    };

    std::string low = stem;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);
    auto it = kPrettyNames.find(low);
    return (it != kPrettyNames.end()) ? it->second : wxString::FromUTF8(stem);
}

LicensesDialog::LicensesDialog(wxWindow* parent)
    : DG_Licenses(parent)
{
    if (Txt_LicenseTitle) {
        wxFont f = Txt_LicenseTitle->GetFont();
        f.MakeBold();
        f.SetPointSize(f.GetPointSize() + 2);
        Txt_LicenseTitle->SetFont(f);
    }

    if (TxtCtrl_LicenseText) {
        TxtCtrl_LicenseText->SetFont(wxFont(9, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
        TxtCtrl_LicenseText->Bind(wxEVT_TEXT_URL, &LicensesDialog::OnTextUrl, this);
    }

    if (LstB_Licenses) {
        LstB_Licenses->Bind(wxEVT_LISTBOX, &LicensesDialog::OnLicenseSelected, this);
    }

    if (Btn_Close) {
        Btn_Close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
    }

    LoadLicenseFiles();
    CentreOnParent();
}

void LicensesDialog::LoadLicenseFiles() {
    m_entries.clear();
    if (LstB_Licenses) LstB_Licenses->Clear();

    fs::path licDir = fs::path("resource") / "licenses";
    if (fs::exists(licDir) && fs::is_directory(licDir)) {
        for (const auto& entry : fs::directory_iterator(licDir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext != ".cp4lic" && ext != ".txt") continue;

            std::ifstream in(entry.path(), std::ios::binary);
            if (!in.is_open()) continue;
            std::ostringstream ss;
            ss << in.rdbuf();
            std::string raw = ss.str();

            if (raw.size() >= 3 &&
                static_cast<unsigned char>(raw[0]) == 0xEF &&
                static_cast<unsigned char>(raw[1]) == 0xBB &&
                static_cast<unsigned char>(raw[2]) == 0xBF) {
                raw.erase(0, 3);
            }

            wxString text = wxString::FromUTF8(raw.c_str(), raw.size());
            if (text.IsEmpty() && !raw.empty()) {
                text = wxString::From8BitData(raw.c_str(), raw.size());
            }

            LicenseEntry le;
            le.filePath = entry.path();
            le.displayName = PrettyLibraryName(entry.path().stem().string());

            if (text.StartsWith("#NAME:")) {
                int nl = text.Find('\n');
                if (nl != wxNOT_FOUND) {
                    le.displayName = text.Mid(6, nl - 6).Trim(true).Trim(false);
                    text = text.Mid(nl + 1);
                }
            }

            le.content = text;
            m_entries.push_back(std::move(le));
        }
    }

    std::sort(m_entries.begin(), m_entries.end(), [](const LicenseEntry& a, const LicenseEntry& b) {
        return a.displayName.CmpNoCase(b.displayName) < 0;
        });

    if (LstB_Licenses) {
        for (const auto& e : m_entries) LstB_Licenses->Append(e.displayName);
    }

    if (!m_entries.empty()) {
        if (LstB_Licenses) LstB_Licenses->SetSelection(0);
        ShowLicense(0);
    }
    else {
        if (Txt_LicenseTitle) Txt_LicenseTitle->SetLabel(L"Žádné licence nenalezeny");
        if (TxtCtrl_LicenseText) {
            TxtCtrl_LicenseText->SetValue(L"Složka resource/licenses/ neobsahuje žádné soubory *.cp4lic.");
        }
    }
}

void LicensesDialog::ShowLicense(int index) {
    if (index < 0 || index >= static_cast<int>(m_entries.size())) return;
    if (Txt_LicenseTitle) Txt_LicenseTitle->SetLabel(m_entries[index].displayName);
    if (TxtCtrl_LicenseText) {
        TxtCtrl_LicenseText->SetValue(m_entries[index].content);
        TxtCtrl_LicenseText->SetInsertionPoint(0);
    }
}

void LicensesDialog::OnLicenseSelected(wxCommandEvent& event) {
    ShowLicense(event.GetSelection());
}

void LicensesDialog::OnTextUrl(wxTextUrlEvent& event) {
    if (event.GetMouseEvent().LeftUp() && TxtCtrl_LicenseText) {
        wxString url = TxtCtrl_LicenseText->GetRange(event.GetURLStart(), event.GetURLEnd());
        if (url.StartsWith("http://") || url.StartsWith("https://")) {
            wxLaunchDefaultBrowser(url);
        }
    }
    event.Skip();
}