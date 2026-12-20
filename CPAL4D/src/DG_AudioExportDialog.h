#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/stattext.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AudioExport
///////////////////////////////////////////////////////////////////////////////
class DG_AudioExport : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGAUDIOEXPORT = 9450,
		wxID_WPMAINPANEL,
		wxID_HSBEXPORTFORMAT,
		wxID_TXTEXPORTFORMAT,
		wxID_CHCEXPORTFORMAT,
		wxID_HSBEXPORTQUALITY,
		wxID_TXTEXPORTQUALITY,
		wxID_CHCEXPORTQUALITY,
		wxID_BTNEXPORT,
		wxID_SPLITTEREXPORTCANCEL,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_ExportFormat;
	wxChoice* ChC_ExportFormat;
	wxStaticText* Txt_ExportQuality;
	wxChoice* ChC_ExportQuality;
	wxButton* Btn_Export;
	wxStaticLine* SplitterExportCancel;
	wxButton* Btn_Cancel;

public:

	DG_AudioExport(wxWindow* parent, wxWindowID id = wxID_DGAUDIOEXPORT, const wxString& title = _("Export zvuku"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(300, 200), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AudioExport();

};