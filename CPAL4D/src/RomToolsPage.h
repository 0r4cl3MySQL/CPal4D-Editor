#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/choice.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_RomToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_RomToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PROMTOOLSPANEL = 1700,
		wxID_HSBANSSIZER,
		wxID_CHCANSFILE,
		wxID_HSBCBXSIZER,
		wxID_CHCCBXFILE,
		wxID_HSBFLTSIZER,
		wxID_CHCFLTFILE,
		wxID_HSBLAYSIZER,
		wxID_CHCLAYFILE,
		wxID_HSBPTHSIZER,
		wxID_CHCPTHFILE,
		wxID_HSBSPRSIZER,
		wxID_CHCSPRFILE,
		wxID_HSBGFXSIZER,
		wxID_CHCGFXFILE,
		wxID_VSBMINIGAMEEDIT,
		wxID_BTNMINIGAMEEDIT,
	};


public:
	wxChoice* ChC_ANSFile;
	wxChoice* ChC_CbxFile;
	wxChoice* ChC_FltFile;
	wxChoice* ChC_LayFile;
	wxChoice* ChC_PthFile;
	wxChoice* ChC_SprFile;
	wxChoice* ChC_GfxFile;
	wxButton* Btn_MiniGameEdit;

	P_RomToolsPanel(wxWindow* parent, wxWindowID id = wxID_PROMTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_RomToolsPanel();

};