#include "DG_SearchTxf.h"

///////////////////////////////////////////////////////////////////////////

DG_SearchTxf::DG_SearchTxf(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(400, 450), wxSize(400, 450));

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_SearchSizer;
	HB_SearchSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_Search = new wxStaticText(WP_MainPanel, wxID_TXTSEARCH, _("Vyhledat:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Search->Wrap(-1);
	HB_SearchSizer->Add(Txt_Search, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SearchBox = new wxTextCtrl(WP_MainPanel, wxID_TXTCTRLSEARCHBOX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_SearchSizer->Add(TxtCtrl_SearchBox, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HB_SearchSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_SearchDir;
	HSB_SearchDir = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBSEARCHDIR, _("Směr vyhledávání")), wxHORIZONTAL);

	wxBoxSizer* VB_UPSearch;
	VB_UPSearch = new wxBoxSizer(wxVERTICAL);

	RdBtn_UP = new wxRadioButton(HSB_SearchDir->GetStaticBox(), wxID_RDBTNUP, _("Nahoru"), wxDefaultPosition, wxDefaultSize, 0);
	VB_UPSearch->Add(RdBtn_UP, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	HSB_SearchDir->Add(VB_UPSearch, 1, wxEXPAND, 5);

	wxBoxSizer* VB_DownSearch;
	VB_DownSearch = new wxBoxSizer(wxVERTICAL);

	RdBtn_Down = new wxRadioButton(HSB_SearchDir->GetStaticBox(), wxID_RDBTNDOWN, _("Dolů"), wxDefaultPosition, wxDefaultSize, 0);
	RdBtn_Down->SetValue(true);
	VB_DownSearch->Add(RdBtn_Down, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	HSB_SearchDir->Add(VB_DownSearch, 1, wxEXPAND, 5);

	wxBoxSizer* VB_BothWaysSearch;
	VB_BothWaysSearch = new wxBoxSizer(wxVERTICAL);

	RdBtn_Both = new wxRadioButton(HSB_SearchDir->GetStaticBox(), wxID_RDBTNBOTH, _("Oba"), wxDefaultPosition, wxDefaultSize, 0);
	VB_BothWaysSearch->Add(RdBtn_Both, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	HSB_SearchDir->Add(VB_BothWaysSearch, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HSB_SearchDir, 0, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);

	Btn_FindNext = new wxButton(WP_MainPanel, wxID_BTNFINDNEXT, _("Najít další"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_FindNext, 1, wxALL, 5);

	SplitterFindNextAll = new wxStaticLine(WP_MainPanel, wxID_SPLITTERFINDNEXTALL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterFindNextAll, 0, wxEXPAND | wxALL, 5);

	Btn_FindAll = new wxButton(WP_MainPanel, wxID_BTNFINDALL, _("Najít vše"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_FindAll, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VB_Results;
	VB_Results = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VBRESULTS, _("Výsledky")), wxVERTICAL);

	Txt_SearchResultsTitle = new wxStaticText(VB_Results->GetStaticBox(), wxID_TXTSEARCHRESULTSTITLE, _("Výsledky vyhledávání (klikem přejít na text):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SearchResultsTitle->Wrap(-1);
	VB_Results->Add(Txt_SearchResultsTitle, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	LstBx_Results = new wxListBox(VB_Results->GetStaticBox(), wxID_LSTBXRESULTS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VB_Results->Add(LstBx_Results, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_Results, 1, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_SearchTxf::~DG_SearchTxf()
{}