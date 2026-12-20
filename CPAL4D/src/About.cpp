#include "About.h"
#include "Licenses.h"
#include <wx/caret.h>

AboutDialog::AboutDialog(wxWindow* parent)
    : DG_About(parent)
{
    if (Bmp_Icon) {
        wxIcon appIcon("IDI_APP_ICON", wxBITMAP_TYPE_ICO_RESOURCE, 96, 96);
        if (appIcon.IsOk()) {
            wxBitmap iconBmp;
            iconBmp.CopyFromIcon(appIcon);
            if (iconBmp.IsOk()) Bmp_Icon->SetBitmap(iconBmp);
        }
    }

    PopulateAboutContent();

    if (Btn_Licenses) {
        Btn_Licenses->Bind(wxEVT_BUTTON, &AboutDialog::OnOpenLicenses, this);
    }

    Layout();
    CentreOnParent();
}

void AboutDialog::PopulateAboutContent() {
    if (!RchTxt_About || !WP_MainPanel) return;

    wxColour bg = WP_MainPanel->GetBackgroundColour();
    RchTxt_About->SetBackgroundColour(bg);
    if (wxCaret* caret = RchTxt_About->GetCaret()) caret->Hide();

    bool isDark = (bg.Red() + bg.Green() + bg.Blue()) < 384;
    wxColour colTitle = isDark ? wxColour(245, 245, 248) : wxColour(25, 25, 28);
    wxColour colAccent = wxColour(65, 160, 255);
    wxColour colLabel = isDark ? wxColour(145, 145, 155) : wxColour(110, 110, 120);
    wxColour colText = isDark ? wxColour(225, 225, 230) : wxColour(40, 40, 45);

    auto writeSection = [&](const wxString& header, const wxString& body) {
        RchTxt_About->BeginFontSize(9);
        RchTxt_About->BeginTextColour(colLabel);
        RchTxt_About->BeginBold();
        RchTxt_About->WriteText(header);
        RchTxt_About->EndBold();
        RchTxt_About->EndTextColour();
        RchTxt_About->EndFontSize();
        RchTxt_About->Newline();

        RchTxt_About->BeginFontSize(10);
        RchTxt_About->BeginTextColour(colText);
        RchTxt_About->WriteText(body);
        RchTxt_About->EndTextColour();
        RchTxt_About->EndFontSize();
        RchTxt_About->Newline();
        RchTxt_About->Newline();
        };

    RchTxt_About->Freeze();
    RchTxt_About->Clear();
    RchTxt_About->BeginAlignment(wxTEXT_ALIGNMENT_CENTRE);

    RchTxt_About->BeginFontSize(16);
    RchTxt_About->BeginBold();
    RchTxt_About->BeginTextColour(colTitle);
    RchTxt_About->WriteText(L"CPal4D Editor");
    RchTxt_About->EndTextColour();
    RchTxt_About->EndBold();
    RchTxt_About->EndFontSize();
    RchTxt_About->Newline();

    RchTxt_About->BeginFontSize(9);
    RchTxt_About->BeginItalic();
    RchTxt_About->BeginTextColour(colAccent);
    RchTxt_About->WriteText(L"Centauri Production Adventure Language");
    RchTxt_About->EndTextColour();
    RchTxt_About->EndItalic();
    RchTxt_About->EndFontSize();
    RchTxt_About->Newline();
    RchTxt_About->Newline();

    writeSection(L"VYTVOŘIL", L"Martin \"Marty\" Chvátal");
    writeSection(L"OTESTOVAL", L"Bc. Max Chvátal");
    writeSection(L"SESTAVENÍ", L"12/26-V1.0");
    writeSection(L"VYTVOŘENO POMOCÍ",
        L"Visual Studio Community 2026\n"
        L"wxFormBuilder\n"
        L"C++\n"
        L"wxWidgets\n"
        L"SQLite");

    RchTxt_About->EndAlignment();
    RchTxt_About->Thaw();
}

void AboutDialog::OnOpenLicenses(wxCommandEvent&) {
    LicensesDialog dlg(this);
    dlg.ShowModal();
}