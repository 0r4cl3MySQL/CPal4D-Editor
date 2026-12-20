#include "DG_NewProject.h"

///////////////////////////////////////////////////////////////////////////

DG_NewProject::DG_NewProject(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(300, 400), wxSize(300, 400));

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	VP_MainPanel = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_ProjectNameSizer;
	VSB_ProjectNameSizer = new wxStaticBoxSizer(new wxStaticBox(VP_MainPanel, wxID_ANY, _("Název projektu")), wxVERTICAL);

	SrcCtrl_ProjectName = new wxSearchCtrl(VSB_ProjectNameSizer->GetStaticBox(), wxID_ANY, _("Nový projekt"), wxDefaultPosition, wxDefaultSize, 0);
#ifndef __WXMAC__
	SrcCtrl_ProjectName->ShowSearchButton(false);
#endif
	SrcCtrl_ProjectName->ShowCancelButton(false);
	VSB_ProjectNameSizer->Add(SrcCtrl_ProjectName, 0, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ProjectNameSizer, 1, wxEXPAND | wxALL, 5);

	wxStaticBoxSizer* VSB_ProjectFolderSizer;
	VSB_ProjectFolderSizer = new wxStaticBoxSizer(new wxStaticBox(VP_MainPanel, wxID_ANY, _("Složka projektu")), wxVERTICAL);

	DrP_ProjectFolder = new wxDirPickerCtrl(VSB_ProjectFolderSizer->GetStaticBox(), wxID_ANY, wxEmptyString, _("Složka uložení projektu"), wxDefaultPosition, wxDefaultSize, wxDIRP_DEFAULT_STYLE | wxDIRP_DIR_MUST_EXIST);
	VSB_ProjectFolderSizer->Add(DrP_ProjectFolder, 0, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ProjectFolderSizer, 1, wxEXPAND | wxALL, 5);

	wxStaticBoxSizer* VSB_GameFolderSizer;
	VSB_GameFolderSizer = new wxStaticBoxSizer(new wxStaticBox(VP_MainPanel, wxID_ANY, _("Složka hry")), wxVERTICAL);

	DrP_GameFolder = new wxDirPickerCtrl(VSB_GameFolderSizer->GetStaticBox(), wxID_ANY, wxEmptyString, _("Složka s daty hry"), wxDefaultPosition, wxDefaultSize, wxDIRP_DEFAULT_STYLE | wxDIRP_DIR_MUST_EXIST);
	VSB_GameFolderSizer->Add(DrP_GameFolder, 0, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_GameFolderSizer, 1, wxEXPAND | wxALL, 5);

	wxStaticBoxSizer* VSB_CDRIssue;
	VSB_CDRIssue = new wxStaticBoxSizer(new wxStaticBox(VP_MainPanel, wxID_ANY, _("Číslo CD-Romku")), wxVERTICAL);

	SrcCtrl_CDRIssue = new wxSearchCtrl(VSB_CDRIssue->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
#ifndef __WXMAC__
	SrcCtrl_CDRIssue->ShowSearchButton(false);
#endif
	SrcCtrl_CDRIssue->ShowCancelButton(false);
	VSB_CDRIssue->Add(SrcCtrl_CDRIssue, 0, wxALL | wxEXPAND, 5);

	ChcB_RomanianDistCheck = new wxCheckBox(VSB_CDRIssue->GetStaticBox(), wxID_ANY, _("Rumunská distribuce"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CDRIssue->Add(ChcB_RomanianDistCheck, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_CDRIssue, 1, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CreateCloseSizer;
	HB_CreateCloseSizer = new wxBoxSizer(wxHORIZONTAL);

	Btn_CreateNewProject = new wxButton(VP_MainPanel, wxID_ANY, _("Vytvořit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_CreateCloseSizer->Add(Btn_CreateNewProject, 1, wxALL, 5);

	SplitterCreateClose = new wxStaticLine(VP_MainPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_CreateCloseSizer->Add(SplitterCreateClose, 0, wxEXPAND | wxALL, 5);

	Btn_CloseNewProject = new wxButton(VP_MainPanel, wxID_CANCEL, _("Zavřít"), wxDefaultPosition, wxDefaultSize, 0);
	HB_CreateCloseSizer->Add(Btn_CloseNewProject, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HB_CreateCloseSizer, 0, wxEXPAND | wxALL, 5);


	VP_MainPanel->SetSizer(VB_MainPanelSizer);
	VP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(VP_MainPanel);
	VB_MainSizer->Add(VP_MainPanel, 1, wxEXPAND, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_NewProject::~DG_NewProject()
{}