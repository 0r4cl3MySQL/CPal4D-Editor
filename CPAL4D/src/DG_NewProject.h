#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/srchctrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/filepicker.h>
#include <wx/checkbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_NewProject
///////////////////////////////////////////////////////////////////////////////
class DG_NewProject : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGNEWPROJECT = 7150,
	};

	wxPanel* VP_MainPanel;
	wxSearchCtrl* SrcCtrl_ProjectName;
	wxDirPickerCtrl* DrP_ProjectFolder;
	wxDirPickerCtrl* DrP_GameFolder;
	wxSearchCtrl* SrcCtrl_CDRIssue;
	wxCheckBox* ChcB_RomanianDistCheck;
	wxButton* Btn_CreateNewProject;
	wxStaticLine* SplitterCreateClose;
	wxButton* Btn_CloseNewProject;

public:

	DG_NewProject(wxWindow* parent, wxWindowID id = wxID_DGNEWPROJECT, const wxString& title = _("Nový projekt"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(300, 400), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_NewProject();

};