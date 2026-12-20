#pragma once

#include <wx/wx.h>
#include <wx/gauge.h>
#include <wx/config.h>
#include <algorithm>

/// Borderless startup splash window displaying initialization progress and themed accent bar.
class SplashScreen : public wxFrame {
private:
    wxStaticText* m_statusLabel = nullptr;
    wxGauge* m_progressBar = nullptr;

public:
    SplashScreen(const wxString& versionStr = "v1.0")
        : wxFrame(nullptr, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(460, 220),
            wxFRAME_NO_TASKBAR | wxSTAY_ON_TOP | wxBORDER_NONE)
    {
        bool isDark = wxSystemSettings::GetAppearance().IsDark();
        SetBackgroundColour(isDark ? wxColour(26, 26, 28) : wxColour(246, 247, 250));

        auto* outerSizer = new wxBoxSizer(wxVERTICAL);

        // Top themed accent bar
        auto* accentBar = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxSize(-1, 4));
        wxColour accentCol(0, 122, 204);
        if (wxConfigBase* cfg = wxConfigBase::Get(false)) {
            wxColour parsed(cfg->Read("/Settings/IconColor", "#E3E3E3"));
            if (parsed.IsOk()) accentCol = parsed;
        }
        accentBar->SetBackgroundColour(accentCol);
        outerSizer->Add(accentBar, 0, wxEXPAND);

        auto* contentSizer = new wxBoxSizer(wxVERTICAL);

        // Header row (app icon + title)
        auto* headerSizer = new wxBoxSizer(wxHORIZONTAL);
        wxIcon appIcon("IDI_APP_ICON", wxBITMAP_TYPE_ICO_RESOURCE, 48, 48);
        if (appIcon.IsOk()) {
            wxBitmap bmp;
            bmp.CopyFromIcon(appIcon);
            headerSizer->Add(new wxStaticBitmap(this, wxID_ANY, bmp), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 14);
        }

        auto* titleCol = new wxBoxSizer(wxVERTICAL);
        auto* titleTxt = new wxStaticText(this, wxID_ANY, "CPal4D Editor");
        titleTxt->SetForegroundColour(isDark ? wxColour(240, 240, 240) : wxColour(25, 28, 35));
        titleTxt->SetFont(wxFont(20, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
        titleCol->Add(titleTxt, 0);

        auto* subTxt = new wxStaticText(this, wxID_ANY, "Komunitní editor her pro engine: CPal2D  |  " + versionStr);
        subTxt->SetForegroundColour(isDark ? wxColour(140, 140, 145) : wxColour(95, 100, 110));
        subTxt->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
        titleCol->Add(subTxt, 0, wxTOP, 2);

        headerSizer->Add(titleCol, 1, wxALIGN_CENTER_VERTICAL);
        contentSizer->Add(headerSizer, 0, wxEXPAND | wxALL, 22);

        contentSizer->AddStretchSpacer(1);

        // Status label & progress bar
        m_statusLabel = new wxStaticText(this, wxID_ANY, L"Spouštění aplikace...");
        m_statusLabel->SetForegroundColour(isDark ? wxColour(200, 200, 205) : wxColour(60, 65, 75));
        m_statusLabel->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
        contentSizer->Add(m_statusLabel, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 18);

        m_progressBar = new wxGauge(this, wxID_ANY, 101, wxDefaultPosition, wxSize(-1, 10), wxGA_HORIZONTAL | wxGA_SMOOTH);
        contentSizer->Add(m_progressBar, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 18);

        outerSizer->Add(contentSizer, 1, wxEXPAND);
        SetSizer(outerSizer);
        Layout();
        Centre();
    }

    /// Updates the gauge percentage (0-100) and status message, yielding to repaint immediately.
    void SetProgress(int percent, const wxString& status) {
        if (m_progressBar) {
            int clamped = std::clamp(percent, 0, 100);
            m_progressBar->SetValue(clamped + 1);
            m_progressBar->SetValue(clamped);
        }
        if (m_statusLabel) m_statusLabel->SetLabel(status);
        Refresh();
        Update();
        wxYieldIfNeeded();
    }
};