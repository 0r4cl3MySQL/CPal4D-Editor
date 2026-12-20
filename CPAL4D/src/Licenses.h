#pragma once

#include "DG_LicensesDialog.h"
#include <vector>
#include <filesystem>

/// Modal dialog listing and displaying third-party open-source license files bundled with CPal4D.
class LicensesDialog : public DG_Licenses {
private:
    struct LicenseEntry {
        wxString displayName;
        std::filesystem::path filePath;
        wxString content;
    };

    std::vector<LicenseEntry> m_entries;

    void LoadLicenseFiles();
    void ShowLicense(int index);

    void OnLicenseSelected(wxCommandEvent& event);
    void OnTextUrl(wxTextUrlEvent& event);

public:
    LicensesDialog(wxWindow* parent);
};