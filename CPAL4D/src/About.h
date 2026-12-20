#pragma once

#include "DG_AboutDialog.h"

/// Modal About dialog displaying application version info, credits, and third-party license links.
class AboutDialog : public DG_About {
private:
    void PopulateAboutContent();
    void OnOpenLicenses(wxCommandEvent& event);

public:
    AboutDialog(wxWindow* parent);
};