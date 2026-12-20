#include "DG_AudioExportDialog.h"

///////////////////////////////////////////////////////////////////////////

DG_AudioExport::DG_AudioExport(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_ExportFormat;
	HSB_ExportFormat = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBEXPORTFORMAT, _("Exportovaný formát")), wxHORIZONTAL);

	Txt_ExportFormat = new wxStaticText(HSB_ExportFormat->GetStaticBox(), wxID_TXTEXPORTFORMAT, _("Formát:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExportFormat->Wrap(-1);
	HSB_ExportFormat->Add(Txt_ExportFormat, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_ExportFormatChoices[] = { _("WAV"), _("FLAC"), _("OGG"), _("MP3") };
	int ChC_ExportFormatNChoices = sizeof(ChC_ExportFormatChoices) / sizeof(wxString);
	ChC_ExportFormat = new wxChoice(HSB_ExportFormat->GetStaticBox(), wxID_CHCEXPORTFORMAT, wxDefaultPosition, wxDefaultSize, ChC_ExportFormatNChoices, ChC_ExportFormatChoices, 0);
	ChC_ExportFormat->SetSelection(0);
	HSB_ExportFormat->Add(ChC_ExportFormat, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ExportFormat, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_ExportQuality;
	HSB_ExportQuality = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBEXPORTQUALITY, _("Kvalita exportu")), wxHORIZONTAL);

	Txt_ExportQuality = new wxStaticText(HSB_ExportQuality->GetStaticBox(), wxID_TXTEXPORTQUALITY, _("Kvalita:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExportQuality->Wrap(-1);
	HSB_ExportQuality->Add(Txt_ExportQuality, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ExportQualityChoices;
	ChC_ExportQuality = new wxChoice(HSB_ExportQuality->GetStaticBox(), wxID_CHCEXPORTQUALITY, wxDefaultPosition, wxDefaultSize, ChC_ExportQualityChoices, 0);
	ChC_ExportQuality->SetSelection(0);
	HSB_ExportQuality->Add(ChC_ExportQuality, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ExportQuality, 0, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Export = new wxButton(WP_MainPanel, wxID_BTNEXPORT, _("Exportovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Export, 0, wxALL, 5);

	SplitterExportCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTEREXPORTCANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterExportCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Cancel, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AudioExport::~DG_AudioExport()
{}