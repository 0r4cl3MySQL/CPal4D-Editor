#include "TxfEditor.h"
#include "TxfEncoder.h"
#include "MainAppUI.h"
#include "DG_AddNewTxfID.h"
#include <wx/spinctrl.h>
#include <wx/dialog.h>
#include "GlobalHistory.h"

// Modal dialog wrapper for injecting a new TXF text ID, PA trigger byte, and audio path.
class TxfAddDialogImpl : public DG_AddStringTxf {
public:
	TxfAddDialogImpl(wxWindow* parent) : DG_AddStringTxf(parent) {
		Btn_Create->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
		BTN_Cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });

		this->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
			if (event.GetKeyCode() == WXK_ESCAPE) EndModal(wxID_CANCEL);
			else event.Skip();
			});
	}

	int GetNewId() const { return static_cast<int>(SpnCtrl_ID->GetValue()); }
	int GetNewTrigger() const { return SpnCtrl_PA->GetValue(); }
	wxString GetNewAudio() const { return TxtCtrl_Audio->GetValue(); }
};

TxfEditor::TxfEditor(TxfCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxToolBar* toolbar)
	: m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar), m_toolbar(toolbar)
{
	if (m_canvas) {
		m_canvas->cb_AddString = [this]() { ShowAddStringDialog(); };
		m_canvas->cb_Save = [this]() { Save(); };
	}
}

// Decodes the base .txf file, overlays saved SQLite translations, and syncs any Edited/.txf changes (text, trigger, audio).
void TxfEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
	if (!m_canvas) return;

	m_relativePath = relativePath;
	std::filesystem::path fullPath = editRoot / relativePath;
	m_fileName = fullPath.filename().string();

	if (m_statusBar) m_statusBar->SetStatusText("Načítání TXF...");

	bool isRomanian = m_projectManager->GetCurrentProject().isRomanian;
	m_scene = TxfDecoder::Decode(fullPath.string(), isRomanian);
	m_canvas->LoadTxfScene(m_scene, m_fileName);

	int loadedFromDb = 0;
	auto dbRows = m_projectManager->GetAllTxfTranslations(m_fileName);

	for (const auto& row : dbRows) {
		wxString dbAudio = wxString::FromUTF8(row.audioPath.c_str());
		m_canvas->InjectNewEntry(row.id, row.paByte, dbAudio, true);
		m_canvas->ApplyDbTranslation(row.id, row.partIndex, wxString::FromUTF8(row.text.c_str()), row.paByte, dbAudio);
		loadedFromDb++;
	}

	std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
	if (std::filesystem::exists(editedPath)) {
		TxfScene editedScene = TxfDecoder::Decode(editedPath.string(), isRomanian);
		for (const auto& e : editedScene.entries) {
			wxString txt;
			if (editedScene.isV42) {
				txt = wxString::FromUTF8(e.rawText.c_str());
			}
			else {
				wxCSConv conv1250(wxFONTENCODING_CP1250);
				txt = wxString(e.rawText.c_str(), conv1250);
				if (txt.IsEmpty() && !e.rawText.empty()) txt = wxString::From8BitData(e.rawText.c_str());
			}
			wxString edAudio = wxString::FromUTF8(e.audioPath.c_str());

			if (m_canvas->InjectNewEntry(e.id, e.animTrigger, edAudio, true)) {
				m_canvas->ApplyDbTranslation(e.id, e.partIndex, txt, e.animTrigger, edAudio);
				loadedFromDb++;
			}
			else {
				for (const auto& orig : m_scene.entries) {
					if (orig.id == e.id && orig.partIndex == e.partIndex) {
						if (orig.rawText != e.rawText || orig.animTrigger != e.animTrigger || orig.audioPath != e.audioPath) {
							wxString transTxt = (orig.rawText != e.rawText) ? txt : wxString();
							m_canvas->ApplyDbTranslation(e.id, e.partIndex, transTxt, e.animTrigger, edAudio);
							loadedFromDb++;
						}
						break;
					}
				}
			}
		}
	}

	m_canvas->RefreshGrid();
	m_canvas->SelectFirstRow();

	if (m_statusBar) {
		m_statusBar->SetStatusText(wxString::Format("Načteno: %d záznamů. (Obnoveno %d z DB)", (int)m_canvas->GetEntriesForExport().size(), loadedFromDb));
	}
}

void TxfEditor::Clear() {
	if (m_canvas) m_canvas->ClearCanvas();
	m_scene = TxfScene();
}

void TxfEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
	pg->Clear();

	wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti TXF", "Cat_TXF_Base"));
	pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "txf_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);

	if (!m_canvas) return;

	int totalStrings = 0;
	int injectedStrings = 0;
	int translatedStrings = 0;

	if (m_canvas->GetList()) {
		totalStrings = m_canvas->GetList()->GetItemCount();

		for (int i = 0; i < totalStrings; i++) {
			const UiEntry* entry = m_canvas->GetSelectedEntry(i);
			if (entry) {
				if (entry->isNewInjection) injectedStrings++;
				if (!entry->translatedText.IsEmpty() || entry->isDbLoaded || entry->isEdited) translatedStrings++;
			}
		}
	}

	pg->AppendIn(catBase, new wxStringProperty("Celkový počet", "txf_total", wxString::Format("%d", totalStrings)))->ChangeFlag(wxPG_PROP_READONLY, true);

	if (translatedStrings > 0) {
		wxPGProperty* pTrans = pg->AppendIn(catBase, new wxStringProperty("Přeloženo / Upraveno", "txf_translated", wxString::Format("%d", translatedStrings)));
		pg->SetPropertyReadOnly(pTrans, true);
		pg->SetPropertyBackgroundColour(pTrans, wxColour(30, 50, 70));
		pg->SetPropertyTextColour(pTrans, *wxWHITE);
	}

	if (injectedStrings > 0) {
		wxPGProperty* pInj = pg->AppendIn(catBase, new wxStringProperty("Nové řádky", "txf_injected", wxString::Format("%d", injectedStrings)));
		pg->SetPropertyReadOnly(pInj, true);
		pg->SetPropertyBackgroundColour(pInj, wxColour(0, 80, 0));
		pg->SetPropertyTextColour(pInj, *wxWHITE);
	}

	long selectedIdx = m_canvas->GetSelectedRowIndex();
	if (selectedIdx >= 0) {
		const UiEntry* entry = m_canvas->GetSelectedEntry(selectedIdx);
		if (entry) {
			wxPGProperty* catEntry = pg->Append(new wxPropertyCategory(wxString::Format("Detail záznamu: ID %d", entry->originalId), "Cat_TXF_Entry"));

			if (entry->isNewInjection) {
				wxPGProperty* pNew = pg->AppendIn(catEntry, new wxStringProperty("Stav", "txf_state", "Nově přidáno"));
				pg->SetPropertyReadOnly(pNew, true);
				pg->SetPropertyBackgroundColour(pNew, wxColour(0, 80, 0));
				pg->SetPropertyTextColour(pNew, *wxWHITE);
			}

			pg->AppendIn(catEntry, new wxIntProperty("Anim Trigger", "txf_anim_trigger", entry->animTrigger));
			pg->AppendIn(catEntry, new wxStringProperty("Audio cesta (Dabing)", "txf_audio_path", entry->audioPath));
		}
	}
}

void TxfEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
	if (!m_canvas) return;
	wxPGProperty* property = event.GetProperty();
	if (!property) return;

	wxString name = property->GetName();
	long selectedIdx = m_canvas->GetSelectedRowIndex();

	if (selectedIdx >= 0) {
		if (name == "txf_anim_trigger") {
			m_canvas->SetEntryTrigger(selectedIdx, property->GetValue().GetInteger());
		}
		else if (name == "txf_audio_path") {
			m_canvas->SetEntryAudio(selectedIdx, property->GetValueAsString());
		}
	}
}

void TxfEditor::OnGridCellSelected(int row, int col) {
	if (!m_canvas) return;
	const UiEntry* entry = m_canvas->GetSelectedEntry(row);
	if (!entry) return;
}

void TxfEditor::ShowAddStringDialog() {
	TxfAddDialogImpl dlg(m_canvas);
	if (dlg.ShowModal() == wxID_OK) {
		m_canvas->InjectNewEntry(dlg.GetNewId(), dlg.GetNewTrigger(), dlg.GetNewAudio());
	}
}

void TxfEditor::OnAction(EditorAction action) {
	if (!m_canvas) return;

	if (action == EditorAction::ToggleEditMode) {
		if (m_canvas->ToggleEditMode()) {
			if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsEditMode() ? "Režim úprav (Překlad) zapnut." : "Režim úprav vypnut.");
		}
	}
	else if (action == EditorAction::AddString) {
		SetDialogOpen(true);
		ShowAddStringDialog();
		SetDialogOpen(false);
	}
	else if (action == EditorAction::SaveMemory) {
		Save();
	}
	else if (action == EditorAction::Play) {
		if (m_canvas->cb_PlaySound) m_canvas->cb_PlaySound();
	}
}

std::string TxfEditor::GetAudioPreviewPath() const {
	if (!m_canvas) return "";
	long selectedIdx = m_canvas->GetSelectedRowIndex();
	if (selectedIdx != -1) {
		const UiEntry* entry = m_canvas->GetSelectedEntry(selectedIdx);
		if (entry && !entry->audioPath.IsEmpty()) return entry->audioPath.ToStdString();
	}
	return "";
}

// Saves modified entries to SQLite and writes the patched binary .txf into Edited/.
bool TxfEditor::InternalSave(bool silent) {
	if (m_canvas && m_canvas->GetList()) {
		m_canvas->GetList()->SetFocus();
	}

	if (m_canvas) m_canvas->CommitCurrentEditToHistory();
	if (!m_canvas || !m_canvas->HasUnsavedChanges()) return true;

	std::vector<UiEntry> edited = m_canvas->GetModifiedEntries();
	if (edited.empty()) {
		m_canvas->MarkSaved();
		return true;
	}

	if (m_statusBar) m_statusBar->SetStatusText("Ukládám data do DB a generuji fyzický soubor...");

	for (const auto& entry : edited) {
		m_projectManager->SaveTxfTranslation(
			m_fileName,
			entry.originalId,
			entry.partIndex,
			std::string(entry.translatedText.ToUTF8().data()),
			entry.animTrigger,
			std::string(entry.audioPath.ToUTF8().data()),
			entry.isNewInjection
		);
	}

	std::string relPath = m_projectManager->GetLastOpenedFile();
	std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(relPath);
	std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

	if (!std::filesystem::exists(targetEditedPath)) {
		try {
			std::filesystem::create_directories(targetEditedPath.parent_path());
			std::filesystem::copy_file(originalPath, targetEditedPath, std::filesystem::copy_options::overwrite_existing);
		}
		catch (const std::filesystem::filesystem_error& e) {
			if (!silent) {
				wxMessageBox(wxString::Format("Nepodařilo se vytvořit kopii souboru v Edited:\n%s", e.what()), "Chyba kopírování", wxICON_ERROR);
			}
			return false;
		}
	}

	std::vector<UiEntry> exportData = m_canvas->GetEntriesForExport();

	if (TxfEncoder::Save(targetEditedPath, exportData)) {
		m_canvas->MarkSaved();

		if (m_statusBar) m_statusBar->SetStatusText(silent ? wxString("Auto-Save: TXF texty uloženy.") : wxString::Format("Uloženo: DB (%zu změn) + TXF zapsáno (%zu textů).", edited.size(), exportData.size()));

		if (m_canvas->GetList()) {
			m_canvas->GetList()->SetFocus();
		}

		if (!silent) {
			wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", targetEditedPath.filename().string()),
				"Uloženo", wxOK | wxICON_INFORMATION);
		}

		return true;
	}
	else {
		if (!silent) {
			wxMessageBox("Soubor se zkopíroval, ale Encoder selhal při zápisu úprav!", "Chyba zápisu", wxICON_ERROR);
		}
		if (m_statusBar) m_statusBar->SetStatusText("Chyba vygenerování fyzického TXF.");
		return false;
	}
}

bool TxfEditor::Save() {
	if (!IsDirty()) {
		wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
		return true;
	}
	return InternalSave(false);
}

bool TxfEditor::SilentSave() {
	if (!IsDirty()) return true;
	return InternalSave(true);
}

bool TxfEditor::IsDirty() const {
	return m_canvas && m_canvas->HasUnsavedChanges();
}

void TxfEditor::RevertChanges() {
	if (!m_projectManager || m_fileName.empty()) return;

	int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní texty ze hry?",
		L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

	if (answer == wxYES) {
		m_projectManager->ClearTxfTranslations(m_fileName);

		std::string relPath = m_projectManager->GetLastOpenedFile();
		std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
		if (std::filesystem::exists(editedPath)) {
			std::filesystem::remove(editedPath);
		}

		GlobalHistory::GetInstance().ClearHistory();
		LoadFile(relPath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
		if (m_canvas) m_canvas->Refresh();

		wxMessageBox(L"Soubor byl úspěšně obnoven do původního stavu.", L"Obnoveno", wxOK | wxICON_INFORMATION);
	}
}