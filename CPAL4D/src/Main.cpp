#include <wx/wx.h>
#include <wx/fileconf.h>
#include <wx/stdpaths.h>
#include <wx/filename.h>
#include "CPAL4DFrame.h"
#include "SplashScreen.h"

// Application entry point: initializes local settings, applies the theme before UI creation,
// and boots the main editor frame behind a progress splash screen.
class CPal4DApp : public wxApp {
public:
    bool OnInit() override {
        SetAppName("CPal4D Editor");

        // Initialize local configuration file at <appDir>/cfg/cp4.set
        wxString exePath = wxStandardPaths::Get().GetExecutablePath();
        wxFileName f(exePath);
        wxString appDir = f.GetPath();

        wxString cfgDir = appDir + "\\cfg";
        if (!wxDirExists(cfgDir)) {
            wxMkdir(cfgDir);
        }

        wxString cfgFile = cfgDir + "\\cp4.set";
        wxFileConfig* pConfig = new wxFileConfig(
            "CPal4D", wxEmptyString,
            cfgFile, wxEmptyString,
            wxCONFIG_USE_LOCAL_FILE
        );
        wxConfigBase::Set(pConfig);

        // Apply appearance before creating any top-level windows so native controls match the theme
        long themeId = pConfig->ReadLong("/Settings/Theme", 0);
        if (themeId == 1) {
            wxApp::SetAppearance(wxApp::Appearance::Dark);
        }
        else if (themeId == 2) {
            wxApp::SetAppearance(wxApp::Appearance::Light);
        }
        else {
            wxApp::SetAppearance(wxApp::Appearance::System);
        }

        wxInitAllImageHandlers();

        SplashScreen* splash = new SplashScreen("v1.0");
        splash->Show();
        splash->SetProgress(10, L"Inicializace: Hlavní okno a rozhraní...");

        CPal4DFrame* frame = new CPal4DFrame(nullptr, [splash](int pct, const wxString& msg) {
            splash->SetProgress(pct, msg);
            });

        splash->Hide();
        splash->Destroy();

        frame->Maximize(true);
        frame->Show(true);
        frame->Raise();
        frame->CallAfter([frame]() { frame->AutoLoadLastProject(); });

        return true;
    }

    int OnExit() override {
        delete wxConfigBase::Set(nullptr);
        return wxApp::OnExit();
    }
};

wxIMPLEMENT_APP(CPal4DApp);
