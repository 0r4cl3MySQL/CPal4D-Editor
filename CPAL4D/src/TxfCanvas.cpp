#include "TxfCanvas.h"
#include "DG_SearchTxf.h"
#include <wx/sizer.h>
#include <wx/msgdlg.h>
#include <wx/clipbrd.h>
#include <wx/strconv.h>
#include <algorithm>
#include <wx/dialog.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/radiobox.h>
#include <wx/button.h>
#include <wx/listbox.h>
#include <wx/config.h>

#ifdef __WXMSW__
#include <windows.h>
#include <commctrl.h>
#endif

// Undo/redo command for inline TXF translation edits.
class TxfEditCommand : public ICommand {
private:
	TxfCanvas* m_canvas;
	long m_rowIndex;
	wxString m_oldText;
	wxString m_newText;

public:
	TxfEditCommand(TxfCanvas* canvas, long rowIndex, const wxString& oldText, const wxString& newText)
		: m_canvas(canvas), m_rowIndex(rowIndex), m_oldText(oldText), m_newText(newText) {}

	void Execute() override {
		if (m_canvas) m_canvas->SetTranslation(m_rowIndex, m_newText);
	}

	void Undo() override {
		if (m_canvas) m_canvas->SetTranslation(m_rowIndex, m_oldText);
	}

	std::string GetModuleName() const override { return "TXF Editor"; }
	std::string GetDescription() const override { return "Změna překladu (Řádek: " + std::to_string(m_rowIndex) + ")"; }
};

// Virtual wxListCtrl with double-buffered scrolling and custom Win32 dark/light gridlines.
class TxfListCtrl : public wxListCtrl {
private:
	TxfCanvas* m_canvas;
	wxListItemAttr m_attrEdited;
	wxListItemAttr m_attrDb;
	wxListItemAttr m_attrEven;
	wxListItemAttr m_attrOdd;
#ifdef __WXMSW__
	HPEN m_gridPen = nullptr;
#endif

public:
	TxfListCtrl(wxWindow* parent, TxfCanvas* canvas)
		: wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
			wxLC_REPORT | wxLC_VIRTUAL | wxLC_SINGLE_SEL | wxBORDER_NONE),
		m_canvas(canvas)
	{
		SetDoubleBuffered(true);
#ifdef __WXMSW__
		HWND hwnd = (HWND)GetHandle();
		ListView_SetExtendedListViewStyleEx(hwnd,
			LVS_EX_LABELTIP | LVS_EX_INFOTIP | LVS_EX_GRIDLINES | LVS_EX_TRACKSELECT | LVS_EX_ONECLICKACTIVATE | LVS_EX_TWOCLICKACTIVATE,
			0);
		ListView_SetExtendedListViewStyleEx(hwnd,
			LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT,
			LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);
#endif

		bool isDark = wxSystemSettings::GetAppearance().IsDark();

#ifdef __WXMSW__
		m_gridPen = ::CreatePen(PS_SOLID, 1, isDark ? RGB(52, 52, 52) : RGB(215, 215, 215));
#endif

		wxColour bgEven = isDark ? wxColour(28, 28, 28) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOX);
		wxColour bgOdd = isDark ? wxColour(35, 35, 35) : wxColour(245, 245, 245);
		wxColour fgText = isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOXTEXT);

		SetBackgroundColour(bgEven);
		SetTextColour(fgText);

		m_attrEven.SetBackgroundColour(bgEven);
		m_attrEven.SetTextColour(fgText);

		m_attrOdd.SetBackgroundColour(bgOdd);
		m_attrOdd.SetTextColour(fgText);

		m_attrEdited.SetBackgroundColour(isDark ? wxColour(0, 80, 0) : wxColour(180, 255, 180));
		m_attrEdited.SetTextColour(isDark ? wxColour(220, 220, 220) : *wxBLACK);

		m_attrDb.SetBackgroundColour(isDark ? wxColour(30, 50, 70) : wxColour(200, 220, 255));
		m_attrDb.SetTextColour(isDark ? wxColour(220, 220, 220) : *wxBLACK);
	}

	virtual ~TxfListCtrl() {
#ifdef __WXMSW__
		if (m_gridPen) ::DeleteObject(m_gridPen);
#endif
	}

	virtual wxString OnGetItemText(long item, long column) const override {
		if (!m_canvas || item < 0 || item >= (long)m_canvas->m_viewEntries.size()) return wxEmptyString;
		const UiEntry* entry = m_canvas->m_viewEntries[item];

		switch (column) {
		case 0: return entry->idStr;
		case 1: return entry->audioPath;
		case 2: return entry->decodedText;
		case 3: return entry->translatedText;
		default: return wxEmptyString;
		}
	}

	virtual wxListItemAttr* OnGetItemAttr(long item) const override {
		if (!m_canvas || item < 0 || item >= (long)m_canvas->m_viewEntries.size()) return nullptr;
		const UiEntry* entry = m_canvas->m_viewEntries[item];

		if (entry->isEdited) return (wxListItemAttr*)&m_attrEdited;
		if (entry->isDbLoaded) return (wxListItemAttr*)&m_attrDb;
		return (item & 1) ? (wxListItemAttr*)&m_attrOdd : (wxListItemAttr*)&m_attrEven;
	}

#ifdef __WXMSW__
	virtual bool MSWOnNotify(int idCtrl, WXLPARAM lParam, WXLPARAM* result) override {
		NMHDR* nmhdr = (NMHDR*)lParam;
		if (nmhdr && nmhdr->code == NM_CUSTOMDRAW) {
			NMLVCUSTOMDRAW* lvcd = (NMLVCUSTOMDRAW*)lParam;
			DWORD stage = lvcd->nmcd.dwDrawStage;

			if (stage == CDDS_PREPAINT) {
				bool handled = wxListCtrl::MSWOnNotify(idCtrl, lParam, result);
				*result |= CDRF_NOTIFYITEMDRAW;
				return handled;
			}
			if (stage == CDDS_ITEMPREPAINT) {
				bool handled = wxListCtrl::MSWOnNotify(idCtrl, lParam, result);
				*result |= CDRF_NOTIFYPOSTPAINT;
				return handled;
			}
			if (stage == CDDS_ITEMPOSTPAINT && m_gridPen) {
				RECT rcItem;
				if (ListView_GetItemRect((HWND)GetHandle(), (int)lvcd->nmcd.dwItemSpec, &rcItem, LVIR_BOUNDS)) {
					HDC hdc = lvcd->nmcd.hdc;
					HGDIOBJ oldPen = ::SelectObject(hdc, m_gridPen);

					::MoveToEx(hdc, rcItem.left, rcItem.bottom - 1, nullptr);
					::LineTo(hdc, rcItem.right, rcItem.bottom - 1);

					int x = rcItem.left;
					int colCount = GetColumnCount();
					for (int c = 0; c < colCount; ++c) {
						x += GetColumnWidth(c);
						::MoveToEx(hdc, x - 1, rcItem.top, nullptr);
						::LineTo(hdc, x - 1, rcItem.bottom);
					}

					::SelectObject(hdc, oldPen);
				}
				*result = CDRF_DODEFAULT;
				return true;
			}
		}
		return wxListCtrl::MSWOnNotify(idCtrl, lParam, result);
	}
#endif
};

// Modeless floating search dialog for finding single or all matching TXF rows.
class TxfSearchDialogImpl : public DG_SearchTxf {
	TxfCanvas* m_canvas;
	std::vector<int> m_resultRows;

public:
	TxfSearchDialogImpl(TxfCanvas* canvas) : DG_SearchTxf(canvas), m_canvas(canvas) {
		TxtCtrl_SearchBox->Bind(wxEVT_TEXT_ENTER, &TxfSearchDialogImpl::OnFindNext, this);
		Btn_FindNext->Bind(wxEVT_BUTTON, &TxfSearchDialogImpl::OnFindNext, this);
		Btn_FindAll->Bind(wxEVT_BUTTON, &TxfSearchDialogImpl::OnFindAll, this);
		LstBx_Results->Bind(wxEVT_LISTBOX, &TxfSearchDialogImpl::OnResultSelected, this);
		this->Bind(wxEVT_CLOSE_WINDOW, &TxfSearchDialogImpl::OnClose, this);

		this->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
			if (event.GetKeyCode() == WXK_ESCAPE) {
				this->Close();
			}
			else {
				event.Skip();
			}
			});
	}

	void OnFindNext(wxCommandEvent& event) {
		wxString query = TxtCtrl_SearchBox->GetValue();
		if (query.IsEmpty()) return;

		bool down = !RdBtn_UP->GetValue();
		if (!m_canvas->PerformSearch(query, down)) {
			wxMessageBox("Text nenalezen.", "Hledání", wxICON_INFORMATION | wxOK, this);
		}
	}

	void OnFindAll(wxCommandEvent& event) {
		wxString query = TxtCtrl_SearchBox->GetValue();
		if (query.IsEmpty()) return;

		LstBx_Results->Clear();
		m_resultRows.clear();

		std::vector<wxString> displayTexts;
		m_canvas->PerformSearchAll(query, displayTexts, m_resultRows);

		if (displayTexts.empty()) {
			wxMessageBox("Text nenalezen.", "Hledání", wxICON_INFORMATION | wxOK, this);
			return;
		}

		for (const auto& text : displayTexts) {
			LstBx_Results->Append(text);
		}
	}

	void OnResultSelected(wxCommandEvent& event) {
		int sel = LstBx_Results->GetSelection();
		if (sel != wxNOT_FOUND && sel < m_resultRows.size()) {
			m_canvas->JumpToRow(m_resultRows[sel]);
		}
	}

	void OnClose(wxCloseEvent& event) {
		m_canvas->CloseSearchDialog();
		Destroy();
	}
};

// Initializes the virtual list, split Poedit-style translation panel, and keyboard/list event bindings.
TxfCanvas::TxfCanvas(wxWindow* parent)
	: wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxCLIP_CHILDREN)
{
	// Note: Do not enable SetDoubleBuffered on this panel or wxSplitterWindow;
	// WS_EX_COMPOSITED degrades native wxListCtrl scrolling performance on Windows.
	wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

	m_splitter = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE | wxSP_3D | wxCLIP_CHILDREN);

	m_list = new TxfListCtrl(m_splitter, this);
	m_list->InsertColumn(0, "ID textu");
	m_list->InsertColumn(1, "Cesta dabingu");
	m_list->InsertColumn(2, "Původní text");
	m_list->InsertColumn(3, "Překlad");

	m_bottomPanel = new wxPanel(m_splitter, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxCLIP_CHILDREN);

	bool isDark = wxSystemSettings::GetAppearance().IsDark();
	m_bottomPanel->SetBackgroundColour(isDark ? wxColour(45, 45, 45) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));

	wxBoxSizer* bottomMainSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* headerSizer = new wxBoxSizer(wxHORIZONTAL);
	wxBoxSizer* leftHeader = new wxBoxSizer(wxHORIZONTAL);
	leftHeader->Add(new wxStaticText(m_bottomPanel, wxID_ANY, "Původní text:"), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
	headerSizer->Add(leftHeader, 1, wxEXPAND | wxRIGHT, 5);

	wxBoxSizer* rightHeader = new wxBoxSizer(wxHORIZONTAL);
	rightHeader->Add(new wxStaticText(m_bottomPanel, wxID_ANY, "Překlad:"), 1, wxALIGN_CENTER_VERTICAL | wxALL, 5);
	rightHeader->Add(new wxStaticText(m_bottomPanel, wxID_ANY, "PA Byte:"), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);

	m_spinPA = new wxSpinCtrl(m_bottomPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(60, -1), wxSP_ARROW_KEYS, 0, 255, 0);
	rightHeader->Add(m_spinPA, 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
	headerSizer->Add(rightHeader, 1, wxEXPAND | wxLEFT, 5);

	bottomMainSizer->Add(headerSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 5);

	wxBoxSizer* textSizer = new wxBoxSizer(wxHORIZONTAL);

	m_txtOriginal = new wxTextCtrl(m_bottomPanel, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxBORDER_SIMPLE);
	m_txtOriginal->SetBackgroundColour(isDark ? wxColour(40, 40, 40) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));
	m_txtOriginal->SetForegroundColour(isDark ? wxColour(200, 200, 200) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
	textSizer->Add(m_txtOriginal, 1, wxEXPAND | wxRIGHT, 5);

	m_txtTranslated = new wxTextCtrl(m_bottomPanel, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxBORDER_SIMPLE);
	m_txtTranslated->SetBackgroundColour(isDark ? wxColour(30, 45, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));
	m_txtTranslated->SetForegroundColour(isDark ? *wxWHITE : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
	textSizer->Add(m_txtTranslated, 1, wxEXPAND | wxLEFT, 5);

	bottomMainSizer->Add(textSizer, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
	m_bottomPanel->SetSizer(bottomMainSizer);

	m_splitter->SplitHorizontally(m_list, m_bottomPanel, -160);
	m_splitter->Unsplit(m_bottomPanel);
	m_splitter->SetSashGravity(1.0);

	mainSizer->Add(m_splitter, 1, wxEXPAND | wxALL, 0);
	SetSizer(mainSizer);

	Bind(wxEVT_SIZE, &TxfCanvas::OnSize, this);
	m_list->Bind(wxEVT_LIST_ITEM_SELECTED, &TxfCanvas::OnListItemSelected, this);
	m_list->Bind(wxEVT_LIST_COL_CLICK, &TxfCanvas::OnListColClick, this);
	m_list->Bind(wxEVT_KEY_DOWN, &TxfCanvas::OnListKeyDown, this);
	m_list->Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent&) { FocusTranslationBox(); });
	m_txtTranslated->Bind(wxEVT_TEXT, &TxfCanvas::OnTranslationTextChanged, this);
	m_txtTranslated->Bind(wxEVT_KEY_DOWN, &TxfCanvas::OnTranslationKeyDown, this);
	m_spinPA->Bind(wxEVT_SPINCTRL, &TxfCanvas::OnPaByteChanged, this);
}

TxfCanvas::~TxfCanvas() {}

void TxfCanvas::ClearCanvas() {
	m_list->SetItemCount(0);
	m_baseEntries.clear();
	m_viewEntries.clear();
	m_isLoaded = false;
	m_hasUnsavedChanges = false;
	m_sortCol = -1;
	m_sortState = 0;
}

static wxString DecodeWindows1250(const std::string& raw) {
	wxCSConv conv1250(wxFONTENCODING_CP1250);
	wxString result(raw.c_str(), conv1250);
	if (result.IsEmpty() && !raw.empty()) {
		result = wxString::From8BitData(raw.c_str());
	}
	result.Replace("\n", "\\n ");
	result.Replace("\r", "");
	return result;
}

void TxfCanvas::LoadTxfScene(const TxfScene& scene, const std::string& filename) {
	ClearCanvas();

	m_baseEntries.reserve(scene.entries.size());
	for (const auto& entry : scene.entries) {
		UiEntry ui;
		ui.originalId = entry.id;
		ui.partIndex = entry.partIndex;

		ui.audioPath = wxString::FromUTF8(entry.audioPath.c_str());
		if (ui.audioPath.IsEmpty()) ui.audioPath = wxString(entry.audioPath.c_str());

		if (entry.partIndex == 0) ui.idStr = wxString::Format("%d", entry.id);
		else ui.idStr = wxString::Format("%d (Část %d)", entry.id, entry.partIndex + 1);

		// For V42 files, derive display ID and part index from the audio filename's 'I<num>' suffix when available
		if (scene.isV42 && !ui.audioPath.IsEmpty()) {
			std::string path = ui.audioPath.ToStdString();
			size_t slashPos = path.find_last_of("\\/");
			std::string fileName = (slashPos != std::string::npos) ? path.substr(slashPos + 1) : path;
			size_t dotPos = fileName.find_last_of(".");
			if (dotPos != std::string::npos) fileName = fileName.substr(0, dotPos);

			size_t iPos = std::string::npos;
			for (size_t k = fileName.length(); k-- > 0; ) {
				if (fileName[k] == 'I' || fileName[k] == 'i') {
					iPos = k;
					break;
				}
			}

			if (iPos != std::string::npos && iPos < fileName.length() - 1) {
				std::string numStr = fileName.substr(iPos + 1);
				bool isNumber = true;
				for (char c : numStr) {
					if (!isdigit((unsigned char)c)) { isNumber = false; break; }
				}

				if (isNumber && numStr.length() > 1) {
					try {
						long long val = std::stoll(numStr);
						long long baseId = val / 10;
						int audioPartDigit = val % 10;

						if (audioPartDigit == 0) ui.idStr = wxString::Format("%lld", baseId);
						else ui.idStr = wxString::Format("%lld (Část %d)", baseId, audioPartDigit + 1);
					}
					catch (...) {}
				}
			}
		}

		if (scene.isV42) {
			ui.decodedText = wxString::FromUTF8(entry.rawText.c_str());
			ui.decodedText.Replace("\n", "\\n ");
			ui.decodedText.Replace("\r", "");
		}
		else {
			ui.decodedText = DecodeWindows1250(entry.rawText);
		}

		ui.animTrigger = entry.animTrigger;
		ui.translatedText = "";
		ui.isEdited = false;
		m_baseEntries.push_back(ui);
	}

	m_viewEntries.reserve(m_baseEntries.size());
	for (const auto& entry : m_baseEntries) {
		m_viewEntries.push_back(&entry);
	}

	m_isLoaded = true;
	RefreshGrid();
}

bool TxfCanvas::ToggleEditMode() {
	if (m_editMode) {
		if (m_hasUnsavedChanges) {
			int res = wxMessageBox("Máte neuložené předklady!\nSkutečně opustit režim úprav?",
				"Neuložené změny", wxYES_NO | wxICON_WARNING, this);
			if (res == wxNO) return false;
		}

		m_splitter->Unsplit(m_bottomPanel);
		m_editMode = false;
		if (m_list) m_list->SetFocus();
	}
	else {
		m_splitter->SplitHorizontally(m_list, m_bottomPanel, -250);
		m_splitter->UpdateSize();

		m_editMode = true;
		UpdateBottomPanel();

		this->Layout();
		m_splitter->Refresh();

		if (m_txtTranslated) m_txtTranslated->SetFocus();
	}
	return true;
}

void TxfCanvas::RefreshGrid() {
	if (!m_isLoaded) return;

	m_viewEntries.clear();
	m_viewEntries.reserve(m_baseEntries.size());
	for (const auto& entry : m_baseEntries) {
		m_viewEntries.push_back(&entry);
	}

	if (m_sortState != 0) {
		bool descending = (m_sortState == 1);
		int col = m_sortCol;

		std::stable_sort(m_viewEntries.begin(), m_viewEntries.end(), [col, descending](const UiEntry* a, const UiEntry* b) {
			if (col == 0) return descending ? (a->originalId > b->originalId) : (a->originalId < b->originalId);
			if (col == 1) return descending ? (a->audioPath > b->audioPath) : (a->audioPath < b->audioPath);

			if (col == 2 || col == 3) {
				const wxString& strA = (col == 2) ? a->decodedText : a->translatedText;
				const wxString& strB = (col == 2) ? b->decodedText : b->translatedText;

				size_t lenA = strA.length();
				size_t lenB = strB.length();

				if (lenA != lenB) return descending ? (lenA > lenB) : (lenA < lenB);
				return descending ? (a->originalId > b->originalId) : (a->originalId < b->originalId);
			}
			return false;
			});
	}
	else {
		std::stable_sort(m_viewEntries.begin(), m_viewEntries.end(), [](const UiEntry* a, const UiEntry* b) {
			return a->originalId < b->originalId;
			});
	}

	m_list->SetItemCount(m_viewEntries.size());
	m_list->Refresh();

	wxSizeEvent evt;
	OnSize(evt);
}

void TxfCanvas::OnSize(wxSizeEvent& event) {
	if (event.GetEventObject()) event.Skip();
	if (!m_list || m_list->GetColumnCount() != 4) return;

	int availW = m_list->GetClientSize().GetWidth();
	if (availW <= 100) {
		availW = GetClientSize().GetWidth() - wxSystemSettings::GetMetric(wxSYS_VSCROLL_X) - 4;
	}
	if (availW > 420) {
		int col0 = 100;
		int col1 = 200;
		int remaining = std::max(100, availW - col0 - col1);
		int col2 = remaining / 2;
		int col3 = remaining - col2;
		if (m_list->GetColumnWidth(0) != col0) m_list->SetColumnWidth(0, col0);
		if (m_list->GetColumnWidth(1) != col1) m_list->SetColumnWidth(1, col1);
		if (std::abs(m_list->GetColumnWidth(2) - col2) > 2 || std::abs(m_list->GetColumnWidth(3) - col3) > 2) {
			m_list->SetColumnWidth(2, col2);
			m_list->SetColumnWidth(3, col3);
		}
	}
}

void TxfCanvas::OnListColClick(wxListEvent& event) {
	CommitCurrentEditToHistory();
	int col = event.GetColumn();

	if (m_sortCol != -1 && m_sortCol != col) {
		m_sortState = 0;
	}

	m_sortCol = col;
	if (m_sortState == 0) m_sortState = 1;
	else if (m_sortState == 1) m_sortState = -1;
	else m_sortState = 0;

	// Clear existing sort arrows from all column headers
	for (int i = 0; i < m_list->GetColumnCount(); i++) {
		wxListItem item;
		item.SetMask(wxLIST_MASK_TEXT);
		m_list->GetColumn(i, item);
		wxString text = item.GetText();

		bool changed = false;
		if (text.Contains(L" \u25B2")) { text.Replace(L" \u25B2", ""); changed = true; }
		if (text.Contains(L" \u25BC")) { text.Replace(L" \u25BC", ""); changed = true; }

		if (changed) {
			item.SetText(text);
			m_list->SetColumn(i, item);
		}
	}

	if (m_sortState == 0) {
		m_viewEntries.clear();
		for (const auto& entry : m_baseEntries) {
			m_viewEntries.push_back(&entry);
		}
	}
	else {
		std::sort(m_viewEntries.begin(), m_viewEntries.end(), [col, this](const UiEntry* a, const UiEntry* b) {
			wxString strA, strB;
			if (col == 0) { strA = a->idStr; strB = b->idStr; }
			else if (col == 1) { strA = a->audioPath; strB = b->audioPath; }
			else if (col == 2) { strA = a->decodedText; strB = b->decodedText; }
			else if (col == 3) { strA = a->translatedText; strB = b->translatedText; }

			return (m_sortState == 1) ? (strA.CmpNoCase(strB) < 0) : (strA.CmpNoCase(strB) > 0);
			});

		wxListItem activeItem;
		activeItem.SetMask(wxLIST_MASK_TEXT);
		m_list->GetColumn(m_sortCol, activeItem);

		wxString newText = activeItem.GetText();
		newText += (m_sortState == 1) ? L" \u25B2" : L" \u25BC";
		activeItem.SetText(newText);
		m_list->SetColumn(m_sortCol, activeItem);
	}

	m_list->Refresh();
}

void TxfCanvas::OnListItemSelected(wxListEvent& event) {
	CommitCurrentEditToHistory();
	m_activeRowIndex = event.GetIndex();
	UpdateBottomPanel();
}

void TxfCanvas::OnListKeyDown(wxKeyEvent& event) {
	int key = event.GetKeyCode();
	bool ctrl = event.ControlDown();

	if (ctrl && (key == 'C' || key == 'c')) {
		long row = m_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (row >= 0) {
			wxString copyText = m_list->GetItemText(row, 2) + "\r\n" + m_list->GetItemText(row, 3);
			if (wxTheClipboard->Open()) {
				wxTheClipboard->SetData(new wxTextDataObject(copyText));
				wxTheClipboard->Close();
			}
		}
	}
	else if (ctrl && (key == 'F' || key == 'f')) ShowSearchDialog();
	else if (ctrl && (key == 'S' || key == 's')) { if (cb_Save) cb_Save(); }
	else if (ctrl && (key == 'E' || key == 'e')) ToggleEditMode();
	else if (ctrl && (key == 'N' || key == 'n')) { if (cb_AddString) cb_AddString(); }
	else if (key == WXK_SPACE) { if (cb_PlaySound) cb_PlaySound(); }
	else event.Skip();
}

const UiEntry* TxfCanvas::GetSelectedEntry(long listIndex) const {
	if (listIndex < 0 || listIndex >= (long)m_viewEntries.size()) return nullptr;
	return m_viewEntries[listIndex];
}

void TxfCanvas::ApplyTranslation(long listIndex, const wxString& newTranslation) {
	if (listIndex < 0 || listIndex >= (long)m_viewEntries.size()) return;
	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[listIndex]);

	if (entry->translatedText != newTranslation) {
		entry->translatedText = newTranslation;
		entry->isEdited = true;
		m_hasUnsavedChanges = true;
		m_list->RefreshItem(listIndex);
	}
}

long TxfCanvas::GetSelectedRowIndex() const {
	return m_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
}

bool TxfCanvas::InjectNewEntry(int id, int animTrigger, const wxString& audioPath, bool quiet) {
	if (!quiet) CommitCurrentEditToHistory();

	for (const auto& entry : m_baseEntries) {
		if (entry.originalId == id) return false;
	}

	UiEntry newEntry;
	newEntry.originalId = id;
	newEntry.partIndex = 0;
	newEntry.idStr = wxString::Format("%d", id);
	newEntry.audioPath = audioPath;
	newEntry.decodedText = "";
	newEntry.animTrigger = animTrigger;
	newEntry.translatedText = "";
	newEntry.isEdited = false;
	newEntry.isNewInjection = true;

	m_baseEntries.push_back(newEntry);

	if (!quiet) {
		m_hasUnsavedChanges = true;
		RefreshGrid();

		for (int i = 0; i < m_list->GetItemCount(); i++) {
			if (m_list->GetItemText(i, 0) == newEntry.idStr) {
				JumpToRow(i);
				m_activeRowIndex = i;
				UpdateBottomPanel();
				break;
			}
		}
	}
	return true;
}

void TxfCanvas::SetEntryAudio(long listIndex, const wxString& newAudio) {
	if (listIndex < 0 || listIndex >= (long)m_viewEntries.size()) return;
	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[listIndex]);

	if (entry->audioPath != newAudio) {
		entry->audioPath = newAudio;
		entry->isAudioEdited = true;
		m_hasUnsavedChanges = true;
		m_list->RefreshItem(listIndex);
	}
}

void TxfCanvas::SetEntryTrigger(long listIndex, int newTrigger) {
	if (listIndex < 0 || listIndex >= (long)m_viewEntries.size()) return;
	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[listIndex]);

	if (entry->animTrigger != newTrigger) {
		entry->animTrigger = newTrigger;
		entry->isTriggerEdited = true;
		m_hasUnsavedChanges = true;
	}
}

void TxfCanvas::ShowSearchDialog() {
	if (m_searchDialog) {
		m_searchDialog->Raise();
		return;
	}
	m_searchDialog = new TxfSearchDialogImpl(this);
	m_searchDialog->Show(true);
}

void TxfCanvas::CloseSearchDialog() {
	m_searchDialog = nullptr;
}

void TxfCanvas::JumpToRow(int row) {
	if (row >= 0 && row < m_list->GetItemCount()) {
		long old = -1;
		while ((old = m_list->GetNextItem(old, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1) {
			m_list->SetItemState(old, 0, wxLIST_STATE_SELECTED);
		}
		m_list->SetItemState(row, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
		m_list->EnsureVisible(row);
	}
}

bool TxfCanvas::PerformSearch(const wxString& query, bool searchDown) {
	if (query != m_lastSearchQuery) {
		m_lastSearchQuery = query;
		m_lastSearchRow = m_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (m_lastSearchRow < 0) m_lastSearchRow = 0;
	}

	int rows = m_list->GetItemCount();
	int cols = m_list->GetColumnCount();
	if (rows == 0) return false;

	wxString qLower = query.Lower();
	int startRow = m_lastSearchRow;

	for (int i = 1; i <= rows; i++) {
		int r = searchDown ? (startRow + i) : (startRow - i);
		if (r >= rows) r -= rows;
		if (r < 0) r += rows;

		for (int c = 0; c < cols; c++) {
			wxString cellText = m_list->GetItemText(r, c).Lower();
			if (cellText.Contains(qLower)) {
				m_lastSearchRow = r;
				JumpToRow(r);
				return true;
			}
		}
	}
	return false;
}

void TxfCanvas::PerformSearchAll(const wxString& query, std::vector<wxString>& outResults, std::vector<int>& outRows) {
	int rows = m_list->GetItemCount();
	int cols = m_list->GetColumnCount();
	wxString qLower = query.Lower();

	for (int r = 0; r < rows; r++) {
		for (int c = 0; c < cols; c++) {
			wxString cellText = m_list->GetItemText(r, c).Lower();
			if (cellText.Contains(qLower)) {
				wxString idStr = m_list->GetItemText(r, 0);
				wxString preview = m_list->GetItemText(r, c);
				if (preview.Length() > 40) {
					preview = preview.Mid(0, 37) + "...";
				}

				wxListItem colItem;
				m_list->GetColumn(c, colItem);
				wxString colName = colItem.GetText();

				outResults.push_back(wxString::Format("ID %s | %s: %s", idStr, colName, preview));
				outRows.push_back(r);
				break;
			}
		}
	}
}

void TxfCanvas::FocusTranslationBox() {
	if (m_editMode && m_txtTranslated && m_txtTranslated->IsEnabled()) {
		m_txtTranslated->SetFocus();
		m_txtTranslated->SetInsertionPointEnd();
	}
}

void TxfCanvas::UpdateBottomPanel() {
	m_isUpdatingUI = true;

	if (!m_editMode || m_activeRowIndex < 0 || m_activeRowIndex >= (long)m_viewEntries.size()) {
		m_txtOriginal->Clear();
		m_txtTranslated->Clear();
		m_spinPA->SetValue(0);
		m_txtTranslated->Disable();
		m_spinPA->Disable();

		m_isUpdatingUI = false;
		return;
	}

	const UiEntry* entry = m_viewEntries[m_activeRowIndex];

	m_txtTranslated->ChangeValue(entry->translatedText);
	m_txtOriginal->ChangeValue(entry->decodedText);
	m_spinPA->SetValue(entry->animTrigger);

	m_txtTranslated->Enable();
	m_spinPA->Enable();

	m_textBeforeEdit = entry->translatedText;
	m_isUpdatingUI = false;
}

void TxfCanvas::OnTranslationTextChanged(wxCommandEvent& event) {
	if (m_isUpdatingUI || m_activeRowIndex < 0 || m_activeRowIndex >= (long)m_viewEntries.size()) return;
	wxString newText = m_txtTranslated->GetValue();
	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[m_activeRowIndex]);

	if (entry->translatedText != newText) {
		entry->translatedText = newText;
		entry->isEdited = true;
		m_hasUnsavedChanges = true;
		m_list->RefreshItem(m_activeRowIndex);
	}
}

void TxfCanvas::OnPaByteChanged(wxSpinEvent& event) {
	if (m_isUpdatingUI) return;
	if (m_activeRowIndex < 0 || m_activeRowIndex >= (long)m_viewEntries.size()) return;

	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[m_activeRowIndex]);
	int newPA = m_spinPA->GetValue();

	if (entry->animTrigger != newPA) {
		entry->animTrigger = newPA;
		entry->isTriggerEdited = true;
		m_hasUnsavedChanges = true;
		m_list->RefreshItem(m_activeRowIndex);
	}
}

void TxfCanvas::MarkSaved() {
	m_hasUnsavedChanges = false;
	for (auto& entry : m_baseEntries) {
		if (entry.isEdited || entry.isNewInjection) {
			entry.isDbLoaded = true;
		}
		entry.isEdited = false;
		// Keep isNewInjection true for the session so subsequent saves still export newly injected IDs
		entry.isAudioEdited = false;
		entry.isTriggerEdited = false;
	}
	m_list->Refresh();
}

std::vector<UiEntry> TxfCanvas::GetModifiedEntries() const {
	std::vector<UiEntry> modified;
	for (const auto& entry : m_baseEntries) {
		if (entry.isEdited || entry.isNewInjection || entry.isAudioEdited || entry.isTriggerEdited) {
			modified.push_back(entry);
		}
	}
	return modified;
}

void TxfCanvas::ApplyDbTranslation(int id, int partIndex, const wxString& translation, int paByte, const wxString& audioPath) {
	for (size_t i = 0; i < m_baseEntries.size(); i++) {
		if (m_baseEntries[i].originalId == id && m_baseEntries[i].partIndex == partIndex) {
			wxString safeTranslation = translation;
			safeTranslation.Replace("\n", "\\n ");

			m_baseEntries[i].translatedText = safeTranslation;
			m_baseEntries[i].animTrigger = paByte;
			if (!audioPath.IsEmpty()) {
				m_baseEntries[i].audioPath = audioPath;
			}
			m_baseEntries[i].isEdited = false;
			m_baseEntries[i].isDbLoaded = true;
			break;
		}
	}
}

void TxfCanvas::SelectFirstRow() {
	if (m_list && m_list->GetItemCount() > 0) {
		m_list->SetItemState(0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
		m_list->EnsureVisible(0);
		m_activeRowIndex = 0;
		UpdateBottomPanel();
	}
}

// Collects all modified/injected entries and converts escaped "\\n" back to real 0x0A newlines for encoding.
std::vector<UiEntry> TxfCanvas::GetEntriesForExport() const {
	std::vector<UiEntry> exportList;
	for (const auto& entry : m_baseEntries) {
		if (!entry.translatedText.IsEmpty() || entry.isTriggerEdited || entry.isAudioEdited || entry.isNewInjection) {
			UiEntry exp = entry;

			if (!exp.translatedText.IsEmpty()) {
				wxString finalTxt = exp.translatedText;
				finalTxt.Replace("\\n ", "\n");
				finalTxt.Replace("\\n", "\n");
				exp.translatedText = finalTxt;
				exp.decodedText = finalTxt;
			}
			else {
				exp.decodedText.Replace("\\n ", "\n");
				exp.decodedText.Replace("\\n", "\n");
			}

			exp.isTriggerEdited = true;
			exp.isEdited = true;
			exportList.push_back(exp);
		}
	}
	return exportList;
}

void TxfCanvas::OnTranslationKeyDown(wxKeyEvent& event) {
	int key = event.GetKeyCode();
	bool ctrl = event.ControlDown();

	// Rapid-fire row navigation (Ctrl+Up / Ctrl+Down) while keeping focus in the translation box
	if (ctrl && (key == WXK_UP || key == WXK_DOWN)) {
		long currentRow = GetSelectedRowIndex();
		if (currentRow < 0) return;

		long newRow = (key == WXK_UP) ? currentRow - 1 : currentRow + 1;
		if (newRow >= 0 && newRow < m_list->GetItemCount()) {
			JumpToRow(newRow);
			CallAfter([this]() { FocusTranslationBox(); });
		}
		return;
	}

	if (ctrl && (key == 'F' || key == 'f')) {
		ShowSearchDialog();
		return;
	}

	if (ctrl && (key == 'P' || key == 'p')) {
		if (cb_PlaySound) cb_PlaySound();
		return;
	}

	event.Skip();
}

void TxfCanvas::CommitCurrentEditToHistory() {
	if (!m_editMode || m_activeRowIndex < 0 || m_activeRowIndex >= (long)m_viewEntries.size()) return;

	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[m_activeRowIndex]);
	if (entry->translatedText != m_textBeforeEdit) {
		auto cmd = std::make_shared<TxfEditCommand>(this, m_activeRowIndex, m_textBeforeEdit, entry->translatedText);
		GlobalHistory::GetInstance().AddCommand(cmd);
		m_textBeforeEdit = entry->translatedText;
	}
}

void TxfCanvas::SetTranslation(long listIndex, const wxString& text) {
	if (listIndex < 0 || listIndex >= (long)m_viewEntries.size()) return;

	UiEntry* entry = const_cast<UiEntry*>(m_viewEntries[listIndex]);
	entry->translatedText = text;
	entry->isEdited = true;
	m_hasUnsavedChanges = true;
	m_list->RefreshItem(listIndex);

	if (listIndex == m_activeRowIndex && m_txtTranslated) {
		m_isUpdatingUI = true;
		m_txtTranslated->ChangeValue(text);
		m_textBeforeEdit = text;
		m_isUpdatingUI = false;
	}
}