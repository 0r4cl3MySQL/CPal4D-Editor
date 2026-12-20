#include "RomToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_RomToolsPanel::P_RomToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_ANSSizer;
	HSB_ANSSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBANSSIZER, _("ANS Soubor")), wxHORIZONTAL);

	wxArrayString ChC_ANSFileChoices;
	ChC_ANSFile = new wxChoice(HSB_ANSSizer->GetStaticBox(), wxID_CHCANSFILE, wxDefaultPosition, wxDefaultSize, ChC_ANSFileChoices, 0);
	ChC_ANSFile->SetSelection(0);
	HSB_ANSSizer->Add(ChC_ANSFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ANSSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_CBXSizer;
	HSB_CBXSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBCBXSIZER, _("CBX Soubor")), wxHORIZONTAL);

	wxArrayString ChC_CbxFileChoices;
	ChC_CbxFile = new wxChoice(HSB_CBXSizer->GetStaticBox(), wxID_CHCCBXFILE, wxDefaultPosition, wxDefaultSize, ChC_CbxFileChoices, 0);
	ChC_CbxFile->SetSelection(0);
	HSB_CBXSizer->Add(ChC_CbxFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_CBXSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_FLTSizer;
	HSB_FLTSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBFLTSIZER, _("FLT Soubor")), wxHORIZONTAL);

	wxArrayString ChC_FltFileChoices;
	ChC_FltFile = new wxChoice(HSB_FLTSizer->GetStaticBox(), wxID_CHCFLTFILE, wxDefaultPosition, wxDefaultSize, ChC_FltFileChoices, 0);
	ChC_FltFile->SetSelection(0);
	HSB_FLTSizer->Add(ChC_FltFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_FLTSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_LAYSizer;
	HSB_LAYSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBLAYSIZER, _("LAY Soubor")), wxHORIZONTAL);

	wxArrayString ChC_LayFileChoices;
	ChC_LayFile = new wxChoice(HSB_LAYSizer->GetStaticBox(), wxID_CHCLAYFILE, wxDefaultPosition, wxDefaultSize, ChC_LayFileChoices, 0);
	ChC_LayFile->SetSelection(0);
	HSB_LAYSizer->Add(ChC_LayFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_LAYSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_PTHSizer;
	HSB_PTHSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBPTHSIZER, _("PTH Soubor")), wxHORIZONTAL);

	wxArrayString ChC_PthFileChoices;
	ChC_PthFile = new wxChoice(HSB_PTHSizer->GetStaticBox(), wxID_CHCPTHFILE, wxDefaultPosition, wxDefaultSize, ChC_PthFileChoices, 0);
	ChC_PthFile->SetSelection(0);
	HSB_PTHSizer->Add(ChC_PthFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_PTHSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_SPRSizer;
	HSB_SPRSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBSPRSIZER, _("SPR Soubor")), wxHORIZONTAL);

	wxArrayString ChC_SprFileChoices;
	ChC_SprFile = new wxChoice(HSB_SPRSizer->GetStaticBox(), wxID_CHCSPRFILE, wxDefaultPosition, wxDefaultSize, ChC_SprFileChoices, 0);
	ChC_SprFile->SetSelection(0);
	HSB_SPRSizer->Add(ChC_SprFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_SPRSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_GFXSizer;
	HSB_GFXSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBGFXSIZER, _("GFX Soubor")), wxHORIZONTAL);

	wxArrayString ChC_GfxFileChoices;
	ChC_GfxFile = new wxChoice(HSB_GFXSizer->GetStaticBox(), wxID_CHCGFXFILE, wxDefaultPosition, wxDefaultSize, ChC_GfxFileChoices, 0);
	ChC_GfxFile->SetSelection(0);
	HSB_GFXSizer->Add(ChC_GfxFile, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_GFXSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_MiniGameEdit;
	VSB_MiniGameEdit = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBMINIGAMEEDIT, _("Editor minihry")), wxVERTICAL);

	Btn_MiniGameEdit = new wxButton(VSB_MiniGameEdit->GetStaticBox(), wxID_BTNMINIGAMEEDIT, _("Spustit"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_MiniGameEdit->Add(Btn_MiniGameEdit, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_MainPanelSizer->Add(VSB_MiniGameEdit, 0, wxEXPAND, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_RomToolsPanel::~P_RomToolsPanel()
{}