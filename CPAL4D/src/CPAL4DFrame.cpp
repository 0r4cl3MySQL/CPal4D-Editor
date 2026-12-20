#include "CPal4DFrame.h"
#include "GlobalHistory.h"
#include "ProjectManager.h"
#include "ResExtractor.h"
#include "ResPacker.h"
#include "AppDialogs.h"
#include "Utils.h"

#include <wx/msgdlg.h>
#include <wx/busyinfo.h>
#include <wx/progdlg.h>
#include <wx/wupdlock.h>
#include <wx/filename.h>

// Format editor controllers
#include "RomEditor.h"
#include "GfxEditor.h"
#include "CbxEditor.h"
#include "AniEditor.h"
#include "PthEditor.h"
#include "FltEditor.h"
#include "SprEditor.h"
#include "AnsEditor.h"
#include "PaEditor.h"
#include "LevEditor.h"
#include "TlkEditor.h"
#include "LayEditor.h"
#include "DskEditor.h"
#include "ItmEditor.h"
#include "MnuEditor.h"
#include "DefEditor.h"
#include "PidEditor.h"
#include "FtiEditor.h"
#include "TxfEditor.h"
#include "GidEditor.h"
#include "CinEditor.h"
#include "IniEditor.h"
#include "CrsEditor.h"
#include "HEditor.h"
#include "AudioEditor.h"
#include "VideoEditor.h"

#include "SaveEditor.h"
#include "AudioExport.h"
#include "About.h"

#ifdef __WXMSW__
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

CPal4DFrame::CPal4DFrame(wxWindow* parent, std::function<void(int, const wxString&)> onProgress)
	: MainFrame(parent)
{
	auto report = [&](int pct, const wxString& msg) {
		if (onProgress) onProgress(pct, msg);
		};

	m_audioQueueTimer.SetOwner(this);
	Bind(wxEVT_TIMER, &CPal4DFrame::OnAudioQueueTimer, this, m_audioQueueTimer.GetId());

	if (MS_StatusBar) MS_StatusBar->SetStatusText("Připraven");

	wxIconBundle appIcons;
	for (int sz : { 16, 24, 32, 48, 64, 128, 256 }) {
		wxIcon ic("IDI_APP_ICON", wxBITMAP_TYPE_ICO_RESOURCE, sz, sz);
		if (ic.IsOk()) appIcons.AddIcon(ic);
	}
	if (!appIcons.IsEmpty()) {
		SetIcons(appIcons);
	}

	// Prevent Windows paint bleed on native list controls
	if (LstCtrl_History) LstCtrl_History->SetDoubleBuffered(true);
	if (LCtrl_ContentBrowser) LCtrl_ContentBrowser->SetDoubleBuffered(true);

	// ROM toolbar tooltips
	if (ROMTB_RomToolbar) {
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_BCK, "Zobrazit pozadí scény");
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_LAY, "Zobrazit Z-Depth / Popředí (.lay)");
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_SPR, "Zobrazit 2D grafiku (.spr)");
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_CBX, "Zobrazit kolize (.cbx)");
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_PTH, "Zobrazit navigační cesty (.pth)");
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_ANS, "Zobrazit kanály odpovědí (.ans)");
		ROMTB_RomToolbar->SetToolShortHelp(wxID_ROM_SHOW_FLT, "Zobrazit barevné filtry (.flt)");
	}

	report(30, L"Inicializace: Nástrojových lišt a událostí...");

	// === MAIN MENU & GLOBAL TOOLBAR ===
	Bind(wxEVT_MENU, &CPal4DFrame::OnNewProject, this, wxID_NEW);
	Bind(wxEVT_MENU, &CPal4DFrame::OnOpenProject, this, wxID_OPEN);
	Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_QUIT);

	Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent& event) {
		bool hasUnsaved = (m_activeEditor && m_activeEditor->IsDirty());
		if (!hasUnsaved) {
			for (const auto& [pageIdx, ed] : m_editors) {
				if (ed && ed->IsDirty()) {
					hasUnsaved = true;
					break;
				}
			}
		}

		if (hasUnsaved && event.CanVeto()) {
			int answer = wxMessageBox(
				L"Máte neuložené změny.\n\nOpravdu chcete ukončit CPal4D Editor a zahodit veškeré neuložené úpravy?",
				L"Ukončit CPal4D Editor",
				wxYES_NO | wxNO_DEFAULT | wxICON_WARNING,
				this
			);
			if (answer != wxYES) {
				event.Veto();
				return;
			}
		}

		Destroy();
		});

	Bind(wxEVT_MENU, [this](wxCommandEvent&) { if (m_activeEditor) m_activeEditor->Save(); }, wxID_SAVE);
	Bind(wxEVT_MENU, &CPal4DFrame::OnUnpackGameRes, this, wxID_UNPACKGAMERES);
	Bind(wxEVT_MENU, &CPal4DFrame::OnUnpackSoundRes, this, wxID_UNPACKSOUNDRES);
	Bind(wxEVT_MENU, &CPal4DFrame::OnUnpackPatchRes, this, wxID_MIUNPACKPATCHRES);

	Bind(wxEVT_TOOL, &CPal4DFrame::OnUnpackPatchRes, this, wxID_MTUNPACKPATCHRES);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnPackPatchRes, this, wxID_MTPACKPATCHRES);

	Bind(wxEVT_MENU, &CPal4DFrame::OnOpenHistory, this, wxID_HISTORY);

	Bind(wxEVT_MENU, &CPal4DFrame::OnPackGameRes, this, wxID_EXPORTGAMERES);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnPackGameRes, this, wxID_PACKGAMERES);

	Bind(wxEVT_MENU, &CPal4DFrame::OnPackSoundRes, this, wxID_EXPORTSOUNDRES);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnPackSoundRes, this, wxID_PACKSOUNDRES);

	Bind(wxEVT_MENU, &CPal4DFrame::OnPackPatchRes, this, wxID_MIPACKPATCHRES);

	Bind(wxEVT_MENU, &CPal4DFrame::OnExportSelectedFile, this, wxID_EXPORTSELECTED);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnExportSelectedFile, this, wxID_EXPORTSELECTED);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool hasFile = m_projectManager.IsProjectLoaded() &&
			!m_currentRelativePath.empty() &&
			m_currentNodeText != "cdromek.res" &&
			m_currentNodeText != "speech.res";
		e.Enable(hasFile);
		}, wxID_EXPORTSELECTED);

	Bind(wxEVT_MENU, &CPal4DFrame::OnPackAndCopy, this, wxID_MIPACKANDCOPY);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnPackAndCopy, this, wxID_MTPACKANDCOPY);

	Bind(wxEVT_MENU, &CPal4DFrame::OnPackAndPlay, this, wxID_MIPACKANDPLAY);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnPackAndPlay, this, wxID_MTPACKANDPLAY);

	Bind(wxEVT_MENU, &CPal4DFrame::OnPlayGame, this, wxID_MIPLAY);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnPlayGame, this, wxID_MTPLAY);

	// Global Undo / Redo toolbar buttons
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { GlobalHistory::GetInstance().Undo(); }, wxID_MTUNDO);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { GlobalHistory::GetInstance().Redo(); }, wxID_MTREDO);

	Bind(wxEVT_MENU, [this](wxCommandEvent&) { OnOpenSettings(); }, wxID_PREFERENCES);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { OnOpenSettings(); }, wxID_PREFERENCES);

	Bind(wxEVT_MENU, [this](wxCommandEvent&) { SaveEditorDialog dlg(this); dlg.ShowModal(); }, wxID_SAVEEDITOR);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { SaveEditorDialog dlg(this); dlg.ShowModal(); }, wxID_SAVEEDITOR);

	Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenContextHelp(); }, wxID_HELP);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { OpenContextHelp(); }, wxID_HELP);
	Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenCuriositiesDialog(); }, wxID_MICURIOSITES);
	Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenAboutDialog(); }, wxID_ABOUT);

	Bind(wxEVT_TREE_SEL_CHANGING, &CPal4DFrame::OnTreeItemChanging, this, TCtrl_ResTree->GetId());
	Bind(wxEVT_TREE_SEL_CHANGED, &CPal4DFrame::OnTreeItemSelected, this, TCtrl_ResTree->GetId());
	Bind(wxEVT_LIST_ITEM_SELECTED, &CPal4DFrame::OnListItemSelected, this, LCtrl_ContentBrowser->GetId());
	Bind(wxEVT_CHAR_HOOK, &CPal4DFrame::OnGlobalKeyDown, this);

	// === UNIVERSAL GRID & ACTION ROUTING ===
	Bind(wxEVT_GRID_SELECT_CELL, [this](wxGridEvent& evt) {
		if (m_activeEditor) {
			m_activeEditor->OnGridCellSelected(evt.GetRow(), evt.GetCol());
			GP_PropertiesGrid->Clear();
			m_activeEditor->BuildPropertyGrid(GP_PropertiesGrid);
		}
		evt.Skip();
		});

	auto routeAction = [this](EditorAction action) {
		if (m_activeEditor) m_activeEditor->OnAction(action);

		if (SB_EditorWindowBook->GetSelection() == 24) UpdateAudioUI();
		if (SB_EditorWindowBook->GetSelection() == 9) UpdatePaUI();
		};

	// Queues and plays pipe-delimited voiceover paths from the active editor
	auto OnHandlePlayDabing = [this]() {
		if (!m_activeEditor || !m_soundCanvas) return;
		std::string audioPathStr = m_activeEditor->GetAudioPreviewPath();
		if (audioPathStr.empty()) {
			wxMessageBox(_("Nebyl vybrán platný uzel s dabingem!"), _("Info"), wxOK | wxICON_INFORMATION);
			return;
		}

		m_audioQueueTimer.Stop();
		m_audioQueue.clear();

		std::stringstream ss(audioPathStr);
		std::string item;
		while (std::getline(ss, item, '|')) {
			std::replace(item.begin(), item.end(), '\\', '/');
			if (!item.empty()) m_audioQueue.push_back(item);
		}

		PlayNextAudioInQueue();
		};

	// === AUDIO TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Play); }, wxID_PLAYSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Pause); }, wxID_PAUSESND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Stop); }, wxID_STOPSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SkipForward); }, wxID_FORWARDSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SkipBackward); }, wxID_BACKWARDSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleSpectrogram); }, wxID_SPECTROGRAMSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::FadeIn); }, wxID_FADEINSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::FadeOut); }, wxID_FADEOUTSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Cut); }, wxID_CUTAUDIOSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Copy); }, wxID_COPYSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Paste); }, wxID_PASTESND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddTrack); }, wxID_ADDTRACKSND);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::RemoveTrack); }, wxID_REMOVETRACK);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::InsertSilence); }, wxID_VOIDSND);

	// Export audio outside project with format & quality selection
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (!m_soundCanvas || !m_soundCanvas->IsLoaded()) {
			wxMessageBox(_("Není načten žádný zvuk k exportu."), _("Info"), wxOK | wxICON_INFORMATION, this);
			return;
		}

		int defaultIdx = 0; // WAV
		if (wxConfigBase* cfg = wxConfigBase::Get()) {
			wxString cfgFmt = cfg->Read("/Settings/DefaultSoundFormat", "WAV").Upper();
			if (cfgFmt == "FLAC") defaultIdx = 1;
			else if (cfgFmt == "OGG") defaultIdx = 2;
			else if (cfgFmt == "MP3") defaultIdx = 3;
		}

		AudioExportDialog dlg(this, defaultIdx);
		if (dlg.ShowModal() != wxID_OK) return;

		AudioExportOptions opts = dlg.GetOptions();
		wxString ext = "wav";
		wxString wildcard = _("WAV soubory (*.wav)|*.wav");
		if (opts.format == AudioExportFormat::FLAC) {
			ext = "flac";
			wildcard = _("FLAC soubory (*.flac)|*.flac");
		}
		else if (opts.format == AudioExportFormat::OGG) {
			ext = "ogg";
			wildcard = _("OGG Vorbis soubory (*.ogg)|*.ogg");
		}
		else if (opts.format == AudioExportFormat::MP3) {
			ext = "mp3";
			wildcard = _("MP3 soubory (*.mp3)|*.mp3");
		}

		wxString baseName = m_currentNodeText.empty()
			? wxString("export")
			: wxFileName(wxString::FromUTF8(m_currentNodeText)).GetName();

		wxFileDialog saveDlg(
			this,
			_("Exportovat zvuk do souboru"),
			"",
			baseName + "." + ext,
			wildcard,
			wxFD_SAVE | wxFD_OVERWRITE_PROMPT
		);
		if (saveDlg.ShowModal() == wxID_CANCEL) return;

		std::string targetPath = saveDlg.GetPath().ToStdString();
		wxProgressDialog prog(_("Export zvuku"), _("Kódování a export zvukového souboru..."), 100, this,
			wxPD_APP_MODAL | wxPD_AUTO_HIDE | wxPD_SMOOTH);

		bool exported = m_soundCanvas->ExportMix(targetPath, opts, [&](int pct) {
			return prog.Update(pct);
			});

		if (exported) {
			if (MS_StatusBar) MS_StatusBar->SetStatusText(_("Zvuk úspěšně exportován."));
			wxMessageBox(_("Zvuk byl úspěšně exportován!"), _("Úspěch"), wxOK | wxICON_INFORMATION, this);
		}
		else {
			wxMessageBox(_("Export zvuku selhal!"), _("Chyba"), wxOK | wxICON_ERROR, this);
		}
		}, wxID_EXPORTSND);

	// Import external audio file as a brand-new asset in Edit/Edited/ (never overwrites Exported-*)
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (!m_projectManager.IsProjectLoaded() || m_currentRelativePath.empty()) {
			wxMessageBox(_("Nejprve otevřete projekt a vyberte složku nebo zvukový soubor ve stromu."), _("Info"), wxOK | wxICON_INFORMATION, this);
			return;
		}

		wxFileDialog openDlg(
			this,
			_("Importovat nový zvukový soubor"),
			"",
			"",
			_("Podporované zvuky (*.wav;*.ogg;*.mp3;*.flac)|*.wav;*.ogg;*.mp3;*.flac|Všechny soubory (*.*)|*.*"),
			wxFD_OPEN | wxFD_FILE_MUST_EXIST
		);
		if (openDlg.ShowModal() == wxID_CANCEL) return;

		fs::path srcPath(openDlg.GetPath().ToStdWstring());
		std::string newFileName = srcPath.filename().string();

		fs::path currentRel(m_currentRelativePath);
		fs::path editRoot = m_projectManager.GetCurrentProject().projectRoot / "Edit";
		fs::path targetRelFolder = fs::is_directory(editRoot / currentRel) ? currentRel : currentRel.parent_path();

		std::string newRelPath = (targetRelFolder / newFileName).generic_string();
		fs::path destExportedPath = editRoot / newRelPath;
		fs::path destEditedPath = m_projectManager.GetEditedFilePath(newRelPath);

		if (fs::exists(destExportedPath) || fs::exists(destEditedPath)) {
			wxMessageBox(
				wxString::Format(_("Soubor '%s' v této složce již existuje!\n\nPřejmenujte importovaný soubor, aby nedošlo k přepsání originálu."), newFileName),
				_("Soubor již existuje"),
				wxOK | wxICON_WARNING,
				this
			);
			return;
		}

		try {
			fs::create_directories(destEditedPath.parent_path());
			fs::copy_file(srcPath, destEditedPath);
			m_projectManager.SaveImportedAudioBackup(newRelPath, srcPath);
		}
		catch (const std::exception& ex) {
			wxMessageBox(wxString::Format(_("Import souboru selhal:\n%s"), ex.what()), _("Chyba importu"), wxOK | wxICON_ERROR, this);
			return;
		}

		RefreshProjectTree();
		wxTreeItemId newNode = FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), newRelPath);
		if (newNode.IsOk()) {
			TCtrl_ResTree->SelectItem(newNode);
			TCtrl_ResTree->EnsureVisible(newNode);
		}

		if (MS_StatusBar) {
			MS_StatusBar->SetStatusText(wxString::Format(_("Nový zvuk '%s' byl úspěšně naimportován."), newFileName));
		}
		}, wxID_IMPORTSND);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* ed = dynamic_cast<AudioEditor*>(m_activeEditor)) {
			ed->RevertChanges();
			if (GP_PropertiesGrid) {
				GP_PropertiesGrid->Clear();
				ed->BuildPropertyGrid(GP_PropertiesGrid);
			}
		}
		}, wxID_SNDTREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_SNDTSAVE);

	// === VIDEO TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_VDTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool loaded = m_videoCanvas && m_videoCanvas->IsLoaded();
		e.Enable(loaded && !m_videoCanvas->IsPlaying());
		e.Check(loaded && m_videoCanvas->IsEditMode());
		}, wxID_VDTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Play); }, wxID_PLAYVID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_videoCanvas && m_videoCanvas->IsLoaded() && !m_videoCanvas->IsPlaying()); }, wxID_PLAYVID);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Pause); }, wxID_PAUSEVIDEO);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_videoCanvas && m_videoCanvas->IsPlaying()); }, wxID_PAUSEVIDEO);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Stop); }, wxID_STOPVIDEO);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_videoCanvas && m_videoCanvas->IsLoaded()); }, wxID_STOPVIDEO);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SkipBackward); }, wxID_BACKWARDPLAYVIDEO);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SkipForward); }, wxID_FORWARDPLAYVIDEO);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->SetToolMode(0); }, wxID_VDTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool ed = m_videoCanvas && m_videoCanvas->IsEditMode() && !m_videoCanvas->IsPlaying();
		e.Enable(ed); e.Check(ed && m_videoCanvas->GetToolMode() == 0);
		}, wxID_VDTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->SetToolMode(1); }, wxID_VDTRAZOR);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool ed = m_videoCanvas && m_videoCanvas->IsEditMode() && !m_videoCanvas->IsPlaying();
		e.Enable(ed); e.Check(ed && m_videoCanvas->GetToolMode() == 1);
		}, wxID_VDTRAZOR);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->MarkInAtPlayhead(); }, wxID_VDTMARKIN);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->MarkOutAtPlayhead(); }, wxID_VDTMARKOUT);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->AddTrack(NleTrackType::Video); }, wxID_VDTADDVIDTRACK);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->AddTrack(NleTrackType::Audio); }, wxID_VDTADDAUDIOTRACK);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->RemoveSelectedTrack(); }, wxID_VDTREMOVETRACK);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->DeleteSelectedClip(); }, wxID_VDTDELETECLIP);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->SetSnapEnabled(!m_videoCanvas->IsSnapEnabled()); }, wxID_VDTSNAP);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool ed = m_videoCanvas && m_videoCanvas->IsEditMode() && !m_videoCanvas->IsPlaying();
		e.Enable(ed); e.Check(ed && m_videoCanvas->IsSnapEnabled());
		}, wxID_VDTSNAP);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->LinkSelectedClips(); }, wxID_VDTLINKCLIPS);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->UnlinkSelectedClip(); }, wxID_VDTUNLINKCLIPS);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<VideoEditor*>(m_activeEditor)) ed->PromptAddEffect(); }, wxID_VDTADDEFFECT);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->QuickFadeIn(); }, wxID_VDTFADEIN);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_videoCanvas) m_videoCanvas->QuickFadeOut(); }, wxID_VDTFADEOUT);

	for (int id : { wxID_VDTMARKIN, wxID_VDTMARKOUT, wxID_VDTADDVIDTRACK, wxID_VDTADDAUDIOTRACK,
		wxID_VDTREMOVETRACK, wxID_VDTDELETECLIP, wxID_VDTLINKCLIPS, wxID_VDTUNLINKCLIPS,
		wxID_VDTADDEFFECT, wxID_VDTFADEIN, wxID_VDTFADEOUT }) {
		Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
			e.Enable(m_videoCanvas && m_videoCanvas->IsEditMode() && !m_videoCanvas->IsPlaying());
			}, id);
	}

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<VideoEditor*>(m_activeEditor)) ed->ExportVideoOutside(); }, wxID_EXPORTVIDEO);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<VideoEditor*>(m_activeEditor)) ed->ImportReplacementVideo(); }, wxID_IMPORTVIDEO);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<VideoEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_VDTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_VDTSAVE);

	// === ROM TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_ROMTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (m_romCanvas) e.Check(m_romCanvas->IsEditMode());
		}, wxID_ROMTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<RomEditor*>(m_activeEditor)) ed->ToggleCameraTest(); }, wxID_ROMTCAMERATEST);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_romCanvas && m_romCanvas->IsEditMode();
		e.Enable(isEdit);
		if (m_romCanvas) e.Check(m_romCanvas->IsCameraTestEnabled());
		}, wxID_ROMTCAMERATEST);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<RomEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_ROMTREVERTCHANGES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_romCanvas && m_romCanvas->IsEditMode()); }, wxID_ROMTREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_ROMTSAVE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_romCanvas && m_romCanvas->IsEditMode()); }, wxID_ROMTSAVE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { OpenRawView(); }, wxID_ROM_SHOW_RAW);

	// === ALL EDITOR "SHOW RAW" BUTTONS ===
	for (int rawBtnId : {
		wxID_ROM_SHOW_RAW, wxID_GFX_SHOW_RAW, wxID_CBX_SHOW_RAW, wxID_ANI_SHOW_RAW,
			wxID_PTH_SHOW_RAW, wxID_SPR_SHOW_RAW, wxID_FLT_SHOW_RAW, wxID_ANS_SHOW_RAW,
			wxID_PA_SHOW_RAW, wxID_LEV_SHOW_RAW, wxID_TLK_SHOW_RAW, wxID_LAY_SHOW_RAW,
			wxID_DSK_SHOW_RAW, wxID_ITM_SHOW_RAW, wxID_MNU_SHOW_RAW, wxID_DEF_SHOW_RAW,
			wxID_PID_SHOW_RAW, wxID_FTI_SHOW_RAW, wxID_GID_SHOW_RAW, wxID_TXF_SHOW_RAW,
			wxID_CIN_SHOW_RAW, wxID_CRS_SHOW_RAW
	}) {
		Bind(wxEVT_TOOL, [this](wxCommandEvent&) { OpenRawView(); }, rawBtnId);
	}

	// === RAW VIEWER TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_rawCanvas) m_rawCanvas->ToggleColors(); }, wxID_RAWCOLORVIEW);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_rawCanvas) m_rawCanvas->ToggleHidePadding(); }, wxID_RAWPADDING);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_rawCanvas) m_rawCanvas->ToggleTranslated(); }, wxID_RAWTRANSLATEDVIEW);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_rawCanvas) m_rawCanvas->ToggleOffsetBar(); }, wxID_RAWOFFSETVIEW);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_rawCanvas) m_rawCanvas->SetHexMode(true); }, wxID_RAWHEXVIEW);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_rawCanvas) m_rawCanvas->SetHexMode(false); }, wxID_RAWVIEW);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { CloseRawView(); }, wxID_RAWOFF);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Check(m_rawCanvas && m_rawCanvas->GetShowColors()); }, wxID_RAWCOLORVIEW);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Check(m_rawCanvas && m_rawCanvas->GetHidePadding()); }, wxID_RAWPADDING);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Check(m_rawCanvas && m_rawCanvas->GetShowTranslated()); }, wxID_RAWTRANSLATEDVIEW);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Check(m_rawCanvas && m_rawCanvas->GetShowOffsetBar()); }, wxID_RAWOFFSETVIEW);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Check(m_rawCanvas && m_rawCanvas->IsHexMode()); }, wxID_RAWHEXVIEW);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Check(m_rawCanvas && !m_rawCanvas->IsHexMode()); }, wxID_RAWVIEW);

	// === MGA0 (MINIGAME ASSEMBLY 0 - PACMAN) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga0Editor()) romEd->GetMga0Editor()->ExitEditMode();
		}
		}, wxID_MGA0TEXIT);

	auto bindMga0Tool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetMga0Editor()) romEd->GetMga0Editor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsMga0EditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetMga0ToolMode() == mode);
			}, id);
		};

	bindMga0Tool(wxID_MGA0TSELECT, 0);
	bindMga0Tool(wxID_MGA0TBRUSH, 1);
	bindMga0Tool(wxID_MGA0TERASE, 2);
	bindMga0Tool(wxID_MGA0TFILL, 3);
	bindMga0Tool(wxID_MGA0TRECTANGLETOOL, 4);
	bindMga0Tool(wxID_MGA0TEYEDROPPER, 5);
	bindMga0Tool(wxID_MGA0TPLACEENTIT, 6);
	bindMga0Tool(wxID_MGA0TLINKTELEPORT, 7);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga0Editor()) romEd->GetMga0Editor()->ToggleGrid();
		}
		}, wxID_MGA0TSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga0EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga0GridShown());
		}, wxID_MGA0TSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga0Editor()) romEd->GetMga0Editor()->ToggleSnap();
		}
		}, wxID_MGA0TSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga0EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga0SnapEnabled());
		}, wxID_MGA0TSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga0Editor()) romEd->GetMga0Editor()->RevertChanges();
		}
		}, wxID_MGA0TREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga0Editor()) romEd->GetMga0Editor()->Save();
		}
		}, wxID_MGA0TSAVE);

	// === MGA1 (MINIGAME ASSEMBLY 1) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga1Editor()) romEd->GetMga1Editor()->ExitEditMode();
		}
		}, wxID_MGA1TEXIT);

	auto bindMga1Tool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetMga1Editor()) romEd->GetMga1Editor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsMga1EditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetMga1ToolMode() == mode);
			}, id);
		};

	bindMga1Tool(wxID_MGA1TSELECT, 0);
	bindMga1Tool(wxID_MGA1TBRUSH, 1);
	bindMga1Tool(wxID_MGA1TERASE, 2);
	bindMga1Tool(wxID_MGA1TFILL, 3);
	bindMga1Tool(wxID_MGA1TRECTANGLETOOL, 4);
	bindMga1Tool(wxID_MGA1TEYEDROPPER, 5);
	bindMga1Tool(wxID_MGA1TPLACEENTIT, 6);
	bindMga1Tool(wxID_MGA1TDRAWPATH, 7);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga1Editor()) romEd->GetMga1Editor()->ToggleGrid();
		}
		}, wxID_MGA1TSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga1EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga1GridShown());
		}, wxID_MGA1TSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga1Editor()) romEd->GetMga1Editor()->ToggleSnap();
		}
		}, wxID_MGA1TSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga1EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga1SnapEnabled());
		}, wxID_MGA1TSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga1Editor()) romEd->GetMga1Editor()->RevertChanges();
		}
		}, wxID_MGA1TREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga1Editor()) romEd->GetMga1Editor()->Save();
		}
		}, wxID_MGA1TSAVE);

	// === MGA2 (MINIGAME ASSEMBLY 2) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga2Editor()) romEd->GetMga2Editor()->ExitEditMode();
		}
		}, wxID_MGA2TEXIT);

	auto bindMga2Tool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetMga2Editor()) romEd->GetMga2Editor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsMga2EditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetMga2ToolMode() == mode);
			}, id);
		};

	bindMga2Tool(wxID_MGA2TSELECT, 0);
	bindMga2Tool(wxID_MGA2TBRUSH, 1);
	bindMga2Tool(wxID_MGA2TERASE, 2);
	bindMga2Tool(wxID_MGA2TFILL, 3);
	bindMga2Tool(wxID_MGA2TRECTANGLETOOL, 4);
	bindMga2Tool(wxID_MGA2TEYEDROPPER, 5);
	bindMga2Tool(wxID_MGA2TPLACEENTIT, 6);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga2Editor()) romEd->GetMga2Editor()->ToggleGrid();
		}
		}, wxID_MGA2TSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga2EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga2GridShown());
		}, wxID_MGA2TSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga2Editor()) romEd->GetMga2Editor()->ToggleSnap();
		}
		}, wxID_MGA2TSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga2EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga2SnapEnabled());
		}, wxID_MGA2TSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga2Editor()) romEd->GetMga2Editor()->RevertChanges();
		}
		}, wxID_MGA2TREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga2Editor()) romEd->GetMga2Editor()->Save();
		}
		}, wxID_MGA2TSAVE);

	// === MGA3 (MINIGAME ASSEMBLY 3) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga3Editor()) romEd->GetMga3Editor()->ExitEditMode();
		}
		}, wxID_MGA3TEXIT);

	auto bindMga3Tool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetMga3Editor()) romEd->GetMga3Editor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsMga3EditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetMga3ToolMode() == mode);
			}, id);
		};

	bindMga3Tool(wxID_MGA3TSELECT, 0);
	bindMga3Tool(wxID_MGA3TBRUSH, 1);
	bindMga3Tool(wxID_MGA3TERASE, 2);
	bindMga3Tool(wxID_MGA3TFILL, 3);
	bindMga3Tool(wxID_MGA3TRECTANGLETOOL, 4);
	bindMga3Tool(wxID_MGA3TEYEDROPPER, 5);
	bindMga3Tool(wxID_MGA3TPLACEENTIT, 6);

	// Layer 4 object-linking tools (modes 7, 8, 9)
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga3 = romEd->GetMga3Editor()) mga3->ToggleLinkObjectsTool();
		}
		}, wxID_MGA3TLINKOBJECTS);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga3EditMode();
		int tm = active ? m_romCanvas->GetMga3ToolMode() : 0;
		e.Enable(active);
		e.Check(active && (tm == 7 || tm == 8 || tm == 9));
		}, wxID_MGA3TLINKOBJECTS);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga3 = romEd->GetMga3Editor()) mga3->ToggleSubLinkMode(8);
		}
		}, wxID_MGA3TLINKENTITE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga3EditMode();
		bool subEnabled = false;
		if (active) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (auto* mga3 = romEd->GetMga3Editor()) subEnabled = mga3->AreSubLinkToolsEnabled();
			}
		}
		e.Enable(active && subEnabled);
		e.Check(active && subEnabled && m_romCanvas->GetMga3ToolMode() == 8);
		}, wxID_MGA3TLINKENTITE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga3 = romEd->GetMga3Editor()) mga3->ToggleSubLinkMode(9);
		}
		}, wxID_MGA3TLINKANDS);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga3EditMode();
		bool subEnabled = false;
		if (active) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (auto* mga3 = romEd->GetMga3Editor()) subEnabled = mga3->AreSubLinkToolsEnabled();
			}
		}
		e.Enable(active && subEnabled);
		e.Check(active && subEnabled && m_romCanvas->GetMga3ToolMode() == 9);
		}, wxID_MGA3TLINKANDS);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga3Editor()) romEd->GetMga3Editor()->ToggleGrid();
		}
		}, wxID_MGA3TSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga3EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga3GridShown());
		}, wxID_MGA3TSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga3Editor()) romEd->GetMga3Editor()->ToggleSnap();
		}
		}, wxID_MGA3TSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMga3EditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsMga3SnapEnabled());
		}, wxID_MGA3TSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga3Editor()) romEd->GetMga3Editor()->RevertChanges();
		}
		}, wxID_MGA3TREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMga3Editor()) romEd->GetMga3Editor()->Save();
		}
		}, wxID_MGA3TSAVE);

	// === ATX (MINIGAME ATOMIX) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAtomixEditor()) romEd->GetAtomixEditor()->ExitEditMode();
		}
		}, wxID_ATXTEXIT);

	auto bindAtomixTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetAtomixEditor()) romEd->GetAtomixEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsAtomixEditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetAtomixToolMode() == mode);
			}, id);
		};

	bindAtomixTool(wxID_ATXTSELECT, 0);
	bindAtomixTool(wxID_ATXTBRUSH, 1);
	bindAtomixTool(wxID_ATXTERASE, 2);
	bindAtomixTool(wxID_ATXTFILL, 3);
	bindAtomixTool(wxID_ATXTRECTANGLETOOL, 4);
	bindAtomixTool(wxID_ATXTEYEDROPPER, 5);
	bindAtomixTool(wxID_ATXTPLACEATOM, 6);
	bindAtomixTool(wxID_ATXTLINKATOMS, 7);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAtomixEditor()) romEd->GetAtomixEditor()->ToggleGrid();
		}
		}, wxID_ATXTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsAtomixEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsAtomixGridShown());
		}, wxID_ATXTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAtomixEditor()) romEd->GetAtomixEditor()->ToggleSnap();
		}
		}, wxID_ATXTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsAtomixEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsAtomixSnapEnabled());
		}, wxID_ATXTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAtomixEditor()) romEd->GetAtomixEditor()->RevertChanges();
		}
		}, wxID_ATXTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAtomixEditor()) romEd->GetAtomixEditor()->Save();
		}
		}, wxID_ATXTSAVE);

	// === LOC (MINIGAME LOCO) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetLocoEditor()) romEd->GetLocoEditor()->ExitEditMode();
		}
		}, wxID_LOCTEXIT);

	auto bindLocoTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetLocoEditor()) romEd->GetLocoEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsLocoEditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetLocoToolMode() == mode);
			}, id);
		};

	bindLocoTool(wxID_LOCTSELECT, 0);
	bindLocoTool(wxID_LOCTBRUSH, 1);
	bindLocoTool(wxID_LOCTERASE, 2);
	bindLocoTool(wxID_LOCTFILL, 3);
	bindLocoTool(wxID_LOCTRECTANGLETOOL, 4);
	bindLocoTool(wxID_LOCTEYEDROPPER, 5);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetLocoEditor()) romEd->GetLocoEditor()->ToggleGrid();
		}
		}, wxID_LOCTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsLocoEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->GetLocoShowGrid());
		}, wxID_LOCTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetLocoEditor()) romEd->GetLocoEditor()->ToggleSnap();
		}
		}, wxID_LOCTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsLocoEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsLocoSnapEnabled());
		}, wxID_LOCTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetLocoEditor()) romEd->GetLocoEditor()->RevertChanges();
		}
		}, wxID_LOCTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetLocoEditor()) romEd->GetLocoEditor()->Save();
		}
		}, wxID_LOCTSAVE);

	// === UGH (MINIGAME UGH) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetUghEditor()) romEd->GetUghEditor()->ExitEditMode();
		}
		}, wxID_UGHTEXIT);

	auto bindUghTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetUghEditor()) romEd->GetUghEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsUghEditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetUghToolMode() == mode);
			}, id);
		};

	bindUghTool(wxID_UGHTSELECT, 0);
	bindUghTool(wxID_UGHTBRUSH, 1);
	bindUghTool(wxID_UGHTERASE, 2);
	bindUghTool(wxID_UGHTFILL, 3);
	bindUghTool(wxID_UGHTRECTANGLETOOL, 4);
	bindUghTool(wxID_UGHTEYEDROPPER, 5);
	bindUghTool(wxID_UGHTDRAWBUBLES, 6);
	bindUghTool(wxID_UGHTPERSONMODE, 7);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetUghEditor()) romEd->GetUghEditor()->ToggleGrid();
		}
		}, wxID_UGHTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsUghEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->GetUghShowGrid());
		}, wxID_UGHTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetUghEditor()) romEd->GetUghEditor()->ToggleSnap();
		}
		}, wxID_UGHTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsUghEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsUghSnapEnabled());
		}, wxID_UGHTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetUghEditor()) romEd->GetUghEditor()->RevertChanges();
		}
		}, wxID_UGHTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetUghEditor()) romEd->GetUghEditor()->Save();
		}
		}, wxID_UGHTSAVE);

	// === BOULDER (MINIGAME BOULDER) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetBoulderEditor()) romEd->GetBoulderEditor()->ExitEditMode();
		}
		}, wxID_BLDTEXIT);

	auto bindBoulderTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetBoulderEditor()) romEd->GetBoulderEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsBoulderEditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetBoulderToolMode() == mode);
			}, id);
		};

	bindBoulderTool(wxID_BLDTSELECT, 0);
	bindBoulderTool(wxID_BLDTBRUSH, 1);
	bindBoulderTool(wxID_BLDTERASE, 2);
	bindBoulderTool(wxID_BLDTFILL, 3);
	bindBoulderTool(wxID_BLDTRECTANGLETOOL, 4);
	bindBoulderTool(wxID_BLDTEYEDROPPER, 5);
	bindBoulderTool(wxID_BLDTPERSONMODE, 6);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetBoulderEditor()) romEd->GetBoulderEditor()->ToggleGrid();
		}
		}, wxID_BLDTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsBoulderEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->GetBoulderShowGrid());
		}, wxID_BLDTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetBoulderEditor()) romEd->GetBoulderEditor()->ToggleSnap();
		}
		}, wxID_BLDTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsBoulderEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsBoulderSnapEnabled());
		}, wxID_BLDTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetBoulderEditor()) romEd->GetBoulderEditor()->RevertChanges();
		}
		}, wxID_BLDTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetBoulderEditor()) romEd->GetBoulderEditor()->Save();
		}
		}, wxID_BLDTSAVE);

	// === ARK (MINIGAME ARKANOID) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetArkEditor()) romEd->GetArkEditor()->ExitEditMode();
		}
		}, wxID_ARKTEXIT);

	auto bindArkTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetArkEditor()) romEd->GetArkEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsArkEditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetArkToolMode() == mode);
			}, id);
		};
	bindArkTool(wxID_ARKTSELECT, 0);
	bindArkTool(wxID_ARKTBRUSH, 1);
	bindArkTool(wxID_ARKTERASE, 2);
	bindArkTool(wxID_ARKTFILL, 3);
	bindArkTool(wxID_ARKTRECTANGLETOOL, 4);
	bindArkTool(wxID_ARKTEYEDROPPER, 5);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetArkEditor()) romEd->GetArkEditor()->ToggleGrid();
		}
		}, wxID_ARKTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsArkEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->GetArkShowGrid());
		}, wxID_ARKTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetArkEditor()) romEd->GetArkEditor()->ToggleSnap();
		}
		}, wxID_ARKTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsArkEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsArkSnapEnabled());
		}, wxID_ARKTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetArkEditor()) romEd->GetArkEditor()->RevertChanges();
		}
		}, wxID_ARKTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetArkEditor()) romEd->GetArkEditor()->Save();
		}
		}, wxID_ARKTSAVE);

	// === QUIXY (MINIGAME QUIXY) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuixyEditor()) romEd->GetQuixyEditor()->ExitEditMode();
		}
		}, wxID_QXYTEXIT);

	auto bindQuixyTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetQuixyEditor()) romEd->GetQuixyEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsQuixyEditMode();
			e.Enable(active);
			e.Check(active && m_romCanvas->GetQuixyToolMode() == mode);
			}, id);
		};

	bindQuixyTool(wxID_QXYTSELECT, 0);
	bindQuixyTool(wxID_QXYTDRAWBLOCK, 1);
	bindQuixyTool(wxID_QXYTDELETEBLOCK, 2);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuixyEditor()) romEd->GetQuixyEditor()->ToggleGrid();
		}
		}, wxID_QXYTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsQuixyEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->GetQuixyShowGrid());
		}, wxID_QXYTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuixyEditor()) romEd->GetQuixyEditor()->ToggleSnap();
		}
		}, wxID_QXYTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsQuixyEditMode();
		e.Enable(active);
		e.Check(active && m_romCanvas->IsQuixySnapEnabled());
		}, wxID_QXYTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuixyEditor()) romEd->GetQuixyEditor()->RevertChanges();
		}
		}, wxID_QXYTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuixyEditor()) romEd->GetQuixyEditor()->Save();
		}
		}, wxID_QXYTSAVE);

	// === ASTRO (MINIGAME ASTRO) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAstroEditor()) romEd->GetAstroEditor()->ExitEditMode();
		}
		}, wxID_ASTTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAstroEditor()) romEd->GetAstroEditor()->RevertChanges();
		}
		}, wxID_ASTTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetAstroEditor()) romEd->GetAstroEditor()->Save();
		}
		}, wxID_ASTTSAVE);

	// === XQUEST (MINIGAME XQUEST) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetXQuestEditor()) romEd->GetXQuestEditor()->ExitEditMode();
		}
		}, wxID_XQSTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetXQuestEditor()) romEd->GetXQuestEditor()->RevertChanges();
		}
		}, wxID_XQSTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetXQuestEditor()) romEd->GetXQuestEditor()->Save();
		}
		}, wxID_XQSTSAVE);

	// === TAPPER (MINIGAME TAPPER) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetTapperEditor()) romEd->GetTapperEditor()->ExitEditMode();
		}
		}, wxID_TPRTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetTapperEditor()) romEd->GetTapperEditor()->RevertChanges();
		}
		}, wxID_TPRTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetTapperEditor()) romEd->GetTapperEditor()->Save();
		}
		}, wxID_TPRTSAVE);

	// === QUICKMANIA (BANDITI) TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuickmaniaEditor()) romEd->GetQuickmaniaEditor()->ExitEditMode();
		}
		}, wxID_QMTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuickmaniaEditor()) romEd->GetQuickmaniaEditor()->RevertChanges();
		}
		}, wxID_QMTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetQuickmaniaEditor()) romEd->GetQuickmaniaEditor()->Save();
		}
		}, wxID_QMTSAVE);

	// === EXE-DRIVEN MINIGAMES TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetExeMinigameEditor()) romEd->GetExeMinigameEditor()->ExitEditMode();
		}
		}, wxID_EXETEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetExeMinigameEditor()) romEd->GetExeMinigameEditor()->RevertChanges();
		}
		}, wxID_EXETREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetExeMinigameEditor()) romEd->GetExeMinigameEditor()->Save();
		}
		}, wxID_EXETSAVE);

	// === MATH TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMathEditor()) romEd->GetMathEditor()->ExitEditMode();
		}
		}, wxID_MTHTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMathEditor()) romEd->GetMathEditor()->RevertChanges();
		}
		}, wxID_MTHTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMathEditor()) romEd->GetMathEditor()->Save();
		}
		}, wxID_MTHTSAVE);

	// === POEMS TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPoemsEditor()) romEd->GetPoemsEditor()->ExitEditMode();
		}
		}, wxID_PMSTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPoemsEditor()) romEd->GetPoemsEditor()->RevertChanges();
		}
		}, wxID_PMSTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPoemsEditor()) romEd->GetPoemsEditor()->Save();
		}
		}, wxID_PMSTSAVE);

	// === ZEMEPIS TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->ExitEditMode();
		}
		}, wxID_ZEMTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->SetToolMode(0);
		}
		}, wxID_ZEMTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsZemepisEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetZemepisToolMode() == 0);
		}, wxID_ZEMTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->SetToolMode(1);
		}
		}, wxID_ZEMTADDPOINT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsZemepisEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetZemepisToolMode() == 1);
		}, wxID_ZEMTADDPOINT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->SetToolMode(2);
		}
		}, wxID_ZEMTREMOVEPOINT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsZemepisEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetZemepisToolMode() == 2);
		}, wxID_ZEMTREMOVEPOINT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->ToggleGrid();
		}
		}, wxID_ZEMTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsZemepisEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetZemepisShowGrid());
		}, wxID_ZEMTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->ToggleSnap();
		}
		}, wxID_ZEMTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsZemepisEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->IsZemepisSnapEnabled());
		}, wxID_ZEMTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->RevertChanges();
		}
		}, wxID_ZEMTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetZemepisEditor()) romEd->GetZemepisEditor()->Save();
		}
		}, wxID_ZEMTSAVE);

	// === OMAL TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetOmalEditor()) romEd->GetOmalEditor()->ExitEditMode();
		}
		}, wxID_OMLTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetOmalEditor()) romEd->GetOmalEditor()->SetToolMode(0);
		}
		}, wxID_OMLTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsOmalEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetOmalToolMode() == 0);
		}, wxID_OMLTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetOmalEditor()) romEd->GetOmalEditor()->SetToolMode(1);
		}
		}, wxID_OMLTPAINT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsOmalEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetOmalToolMode() == 1);
		}, wxID_OMLTPAINT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetOmalEditor()) romEd->GetOmalEditor()->SetToolMode(2);
		}
		}, wxID_OMLTEYEDROPPER);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsOmalEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetOmalToolMode() == 2);
		}, wxID_OMLTEYEDROPPER);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetOmalEditor()) romEd->GetOmalEditor()->RevertChanges();
		}
		}, wxID_OMLTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetOmalEditor()) romEd->GetOmalEditor()->Save();
		}
		}, wxID_OMLTSAVE);

	// === KSICHTY TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKsichtyEditor()) romEd->GetKsichtyEditor()->ExitEditMode();
		}
		}, wxID_KSTTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKsichtyEditor()) romEd->GetKsichtyEditor()->RevertChanges();
		}
		}, wxID_KSTTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKsichtyEditor()) romEd->GetKsichtyEditor()->Save();
		}
		}, wxID_KSTTSAVE);

	// === PEXESO TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPexesoEditor()) romEd->GetPexesoEditor()->ExitEditMode();
		}
		}, wxID_PEXTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPexesoEditor()) romEd->GetPexesoEditor()->SetToolMode(0);
		}
		}, wxID_PEXTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPexesoEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPexesoToolMode() == 0);
		}, wxID_PEXTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPexesoEditor()) romEd->GetPexesoEditor()->SetShowBacks(false);
		}
		if (PEXTB_PexesoToolbar) {
			PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTSHOWPEX, true);
			PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTHIDEPEX, false);
		}
		}, wxID_PEXTSHOWPEX);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPexesoEditMode();
		e.Enable(active); e.Check(active && !m_romCanvas->GetPexesoShowBacks());
		}, wxID_PEXTSHOWPEX);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPexesoEditor()) romEd->GetPexesoEditor()->SetShowBacks(true);
		}
		if (PEXTB_PexesoToolbar) {
			PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTSHOWPEX, false);
			PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTHIDEPEX, true);
		}
		}, wxID_PEXTHIDEPEX);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPexesoEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPexesoShowBacks());
		}, wxID_PEXTHIDEPEX);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPexesoEditor()) romEd->GetPexesoEditor()->RevertChanges();
		}
		}, wxID_PEXTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPexesoEditor()) romEd->GetPexesoEditor()->Save();
		}
		}, wxID_PEXTSAVE);

	// === PUZZLE TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->ExitEditMode();
		}
		}, wxID_PUZTEXIT);

	auto bindPuzzleTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsPuzzleEditMode();
			e.Enable(active); e.Check(active && m_romCanvas->GetPuzzleToolMode() == mode);
			}, id);
		};
	bindPuzzleTool(wxID_PUZTSELECT, 0);
	bindPuzzleTool(wxID_PUZTCUT, 1);
	bindPuzzleTool(wxID_PUZTRECTANGLECUT, 2);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->ToggleGrid();
		}
		}, wxID_PUZTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzleEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzleShowGrid());
		}, wxID_PUZTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->ToggleSnap();
		}
		}, wxID_PUZTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzleEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->IsPuzzleSnapEnabled());
		}, wxID_PUZTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->ToggleRulers();
		}
		}, wxID_PUZTRULLER);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzleEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzleShowRulers());
		}, wxID_PUZTRULLER);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->RevertChanges();
		}
		}, wxID_PUZTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzleEditor()) romEd->GetPuzzleEditor()->Save();
		}
		}, wxID_PUZTSAVE);

	// === PUZZLE 2 TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->ExitEditMode();
		}
		}, wxID_PUZ2TEXIT);

	auto bindPuzzle2Tool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsPuzzle2EditMode();
			e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle2ToolMode() == mode);
			}, id);
		};
	bindPuzzle2Tool(wxID_PUZ2TSELECT, 0);
	bindPuzzle2Tool(wxID_PUZ2TADDSPR, 1);
	bindPuzzle2Tool(wxID_PUZ2TSPROFFSET, 2);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->ToggleDebug();
		}
		}, wxID_PUZ2TDEBUG);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle2EditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle2ShowDebug());
		}, wxID_PUZ2TDEBUG);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->ToggleRulers();
		}
		}, wxID_PUZ2TRULLER);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle2EditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle2ShowRulers());
		}, wxID_PUZ2TRULLER);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->ToggleGrid();
		}
		}, wxID_PUZ2TSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle2EditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle2ShowGrid());
		}, wxID_PUZ2TSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->ToggleSnap();
		}
		}, wxID_PUZ2TSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle2EditMode();
		e.Enable(active); e.Check(active && m_romCanvas->IsPuzzle2SnapEnabled());
		}, wxID_PUZ2TSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->RevertChanges();
		}
		}, wxID_PUZ2TREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle2Editor()) romEd->GetPuzzle2Editor()->Save();
		}
		}, wxID_PUZ2TSAVE);

	// === PUZZLE 3D TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->ExitEditMode();
		}
		}, wxID_PUZ3DTEXIT);

	auto bindPuzzle3dTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
				if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->SetToolMode(mode);
			}
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_romCanvas && m_romCanvas->IsPuzzle3dEditMode();
			e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle3dToolMode() == mode);
			}, id);
		};
	bindPuzzle3dTool(wxID_PUZ3DTSELECT, 0);
	bindPuzzle3dTool(wxID_PUZ3DTBRUSH, 1);
	bindPuzzle3dTool(wxID_PUZ3DTSWAP, 2);
	bindPuzzle3dTool(wxID_PUZ3DTERASE, 3);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->ToggleGrid();
		}
		}, wxID_PUZ3DGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle3dEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle3dShowGhostGrid());
		}, wxID_PUZ3DGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->ToggleDebug();
		}
		}, wxID_PUZ3DTDEBUG);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle3dEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle3dShowLabels());
		}, wxID_PUZ3DTDEBUG);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->RotateCamera(-1);
		}
		if (PUZ3DTB_Puzzle3dToolbar) PUZ3DTB_Puzzle3dToolbar->ToggleTool(wxID_PUZ3DTROTATELEFT, false);
		}, wxID_PUZ3DTROTATELEFT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->RotateCamera(1);
		}
		if (PUZ3DTB_Puzzle3dToolbar) PUZ3DTB_Puzzle3dToolbar->ToggleTool(wxID_PUZ3DTROTATERIGHT, false);
		}, wxID_PUZ3DTROTATERIGHT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->ToggleRulers();
		}
		}, wxID_PUZ3DTRULLER);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsPuzzle3dEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetPuzzle3dShowRulers());
		}, wxID_PUZ3DTRULLER);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->RevertChanges();
		}
		}, wxID_PUZ3DTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetPuzzle3dEditor()) romEd->GetPuzzle3dEditor()->Save();
		}
		}, wxID_PUZ3DTSAVE);

	// === KRIZOVKA TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKrizovkaEditor()) romEd->GetKrizovkaEditor()->ExitEditMode();
		}
		}, wxID_KRZTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKrizovkaEditor()) romEd->GetKrizovkaEditor()->SetToolMode(0);
		}
		}, wxID_KRZTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsKrizovkaEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetKrizovkaToolMode() == 0);
		}, wxID_KRZTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKrizovkaEditor()) romEd->GetKrizovkaEditor()->AddWord();
		}
		}, wxID_KRZTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKrizovkaEditor()) romEd->GetKrizovkaEditor()->RemoveSelectedWord();
		}
		}, wxID_KRZTDELETE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKrizovkaEditor()) romEd->GetKrizovkaEditor()->RevertChanges();
		}
		}, wxID_KRZTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetKrizovkaEditor()) romEd->GetKrizovkaEditor()->Save();
		}
		}, wxID_KRZTSAVE);

	// === ENGLISH TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetEnglishEditor()) romEd->GetEnglishEditor()->ExitEditMode();
		}
		}, wxID_ENGTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetEnglishEditor()) romEd->GetEnglishEditor()->SetToolMode(0);
		}
		}, wxID_ENGTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsEnglishEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetEnglishToolMode() == 0);
		}, wxID_ENGTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetEnglishEditor()) romEd->GetEnglishEditor()->AddItem();
		}
		}, wxID_ENGTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetEnglishEditor()) romEd->GetEnglishEditor()->RemoveSelectedItem();
		}
		}, wxID_ENGTDELETE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetEnglishEditor()) romEd->GetEnglishEditor()->RevertChanges();
		}
		}, wxID_ENGTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetEnglishEditor()) romEd->GetEnglishEditor()->Save();
		}
		}, wxID_ENGTSAVE);

	// === MAINMENU TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->ExitEditMode();
		}
		}, wxID_MMTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->SetToolMode(0);
		}
		}, wxID_MMTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMainMenuEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetMainMenuToolMode() == 0);
		}, wxID_MMTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->SetToolMode(2);
		}
		}, wxID_MMTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMainMenuEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetMainMenuToolMode() == 2);
		}, wxID_MMTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->DeleteSelectedIcon();
		}
		}, wxID_MMTDELETE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->ToggleGrid();
		}
		}, wxID_MMTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMainMenuEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetMainMenuShowGrid());
		}, wxID_MMTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->ToggleSnap();
		}
		}, wxID_MMTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMainMenuEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->IsMainMenuSnapEnabled());
		}, wxID_MMTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->RevertChanges();
		}
		}, wxID_MMTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenuEditor()) romEd->GetMainMenuEditor()->Save();
		}
		}, wxID_MMTSAVE);

	// === MAINMENU 2 TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenu2Editor()) romEd->GetMainMenu2Editor()->ExitEditMode();
		}
		}, wxID_MM2TEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenu2Editor()) romEd->GetMainMenu2Editor()->SetToolMode(0);
		}
		}, wxID_MM2TSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMainMenu2EditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetMainMenu2ToolMode() == 0);
		}, wxID_MM2TSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenu2Editor()) romEd->GetMainMenu2Editor()->SetToolMode(2);
		}
		}, wxID_MM2TADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsMainMenu2EditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetMainMenu2ToolMode() == 2);
		}, wxID_MM2TADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenu2Editor()) romEd->GetMainMenu2Editor()->DeleteSelectedIcon();
		}
		}, wxID_MM2TDELETE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenu2Editor()) romEd->GetMainMenu2Editor()->RevertChanges();
		}
		}, wxID_MM2TREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetMainMenu2Editor()) romEd->GetMainMenu2Editor()->Save();
		}
		}, wxID_MM2TSAVE);

	// === GRATULACE TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetGratulaceEditor()) romEd->GetGratulaceEditor()->ExitEditMode();
		}
		}, wxID_GRTTEXIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetGratulaceEditor()) romEd->GetGratulaceEditor()->SetToolMode(0);
		}
		}, wxID_GRTTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsGratulaceEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetGratulaceToolMode() == 0);
		}, wxID_GRTTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetGratulaceEditor()) romEd->GetGratulaceEditor()->SetToolMode(2);
		}
		}, wxID_GRTTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_romCanvas && m_romCanvas->IsGratulaceEditMode();
		e.Enable(active); e.Check(active && m_romCanvas->GetGratulaceToolMode() == 2);
		}, wxID_GRTTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetGratulaceEditor()) romEd->GetGratulaceEditor()->DeleteSelectedCol();
		}
		}, wxID_GRTTDELETE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetGratulaceEditor()) romEd->GetGratulaceEditor()->RevertChanges();
		}
		}, wxID_GRTTREVERTCHANGES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (romEd->GetGratulaceEditor()) romEd->GetGratulaceEditor()->Save();
		}
		}, wxID_GRTTSAVE);

	// === GFX EDITOR TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_GFXTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (m_gfxCanvas) e.Check(m_gfxCanvas->IsEditMode());
		}, wxID_GFXTEDIT);

	auto bindGfxTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(mode);
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool isEdit = m_gfxCanvas && m_gfxCanvas->IsEditMode();
			e.Enable(isEdit);
			e.Check(isEdit && m_gfxCanvas->GetToolMode() == mode);
			}, id);
		};

	bindGfxTool(wxID_GFXTSELECT, 0);          // Select / Move
	bindGfxTool(wxID_GFXTMARQUEESELECT, 1);   // Marquee
	bindGfxTool(wxID_GFXTMAGICWAND, 2);       // Magic Wand
	bindGfxTool(wxID_GFXTBRUSH, 3);           // Brush
	bindGfxTool(wxID_GFXTERASER, 4);          // Eraser
	bindGfxTool(wxID_GFXTHEALINGBRUSH, 5);    // Healing Brush
	bindGfxTool(wxID_GFXTCLONESTAMP, 6);      // Clone Stamp
	bindGfxTool(wxID_GFXTEYEDROPPER, 7);      // Eyedropper
	bindGfxTool(wxID_GFXTFLOODFILL, 8);       // Flood Fill
	bindGfxTool(wxID_GFXTFREETRANSFORM, 9);   // Free Transform

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_gfxCanvas) m_gfxCanvas->SetShowPixelGrid(!m_gfxCanvas->IsPixelGridShown());
		}, wxID_GFXTPIXELGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true); if (m_gfxCanvas) e.Check(m_gfxCanvas->IsPixelGridShown());
		}, wxID_GFXTPIXELGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_gfxCanvas) m_gfxCanvas->SetShowRulers(!m_gfxCanvas->IsRulersShown());
		}, wxID_GFXTRULERS);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true); if (m_gfxCanvas) e.Check(m_gfxCanvas->IsRulersShown());
		}, wxID_GFXTRULERS);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_gfxCanvas) {
			m_gfxCanvas->SetShowGrid(!m_gfxCanvas->IsGridShown());
			if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->UpdateToolsUI();
		}
		}, wxID_GFXTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true); if (m_gfxCanvas) e.Check(m_gfxCanvas->IsGridShown());
		}, wxID_GFXTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_gfxCanvas) {
			m_gfxCanvas->SetSnapToGrid(!m_gfxCanvas->IsSnapEnabled());
			if (GFXTB_GfxToolbar) GFXTB_GfxToolbar->ToggleTool(wxID_GFXTSNAPTOGRID, m_gfxCanvas->IsSnapEnabled());
			if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->UpdateToolsUI();
		}
		}, wxID_GFXTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (m_gfxCanvas) e.Check(m_gfxCanvas->IsSnapEnabled());
		}, wxID_GFXTSNAPTOGRID);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_gfxCanvas && m_gfxCanvas->IsEditMode()); }, wxID_GFXTADDNEWCANVAS);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->AddNewCanvasFrame();
		}, wxID_GFXTADDNEWCANVAS);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_gfxCanvas && m_gfxCanvas->IsEditMode()); }, wxID_GFXTNEWLAYER);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->AddLayer();
		}, wxID_GFXTNEWLAYER);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_gfxCanvas && m_gfxCanvas->IsEditMode()); }, wxID_GFXTDELETELAYER);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->DeleteLayer();
		}, wxID_GFXTDELETELAYER);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->RevertChanges();
		}, wxID_GFXTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_GFXTSAVE);

	// === CONTENT BROWSER TOOLBAR ===
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ImportPngToSelectedFrame();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(2);
			});
		}, wxID_CTIMPORTIMG);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ExportSelectedFrameToPng();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(3);
			});
		}, wxID_UNPACKGFXIMG);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ExportAllFramesToPng();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(4);
			});
		}, wxID_UNPACKALLGFXIMG);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->DeleteSelectedFrame();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(1);
			});
		}, wxID_CTDELETESELECTEDFRAME);

	// === ANI TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Play); }, wxID_ANI_PLAY);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_aniCanvas) e.Enable(!m_aniCanvas->IsPlaying());
		}, wxID_ANI_PLAY);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Pause); }, wxID_ANI_PAUSE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_aniCanvas) e.Enable(m_aniCanvas->IsPlaying());
		}, wxID_ANI_PAUSE);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_ANITADDFRAME);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_aniCanvas) e.Enable(!m_aniCanvas->IsPlaying());
		}, wxID_ANITADDFRAME);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_aniCanvas) m_aniCanvas->RemoveSelectedFrame(); }, wxID_ANITREMOVEFRAME);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_aniCanvas) e.Enable(!m_aniCanvas->IsPlaying());
		}, wxID_ANITREMOVEFRAME);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[4]) {
			if (AniEditor* aniEd = dynamic_cast<AniEditor*>(m_activeEditor)) aniEd->OpenSingleEditDialog();
		}
		}, wxID_ANITEDITFRAMES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_aniCanvas && m_aniCanvas->IsPlaying();
		e.Enable(!isPlaying);
		if (auto* ed = dynamic_cast<AniEditor*>(m_activeEditor)) e.Check(ed->IsSingleEditOpen());
		}, wxID_ANITEDITFRAMES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[4]) {
			if (AniEditor* aniEd = dynamic_cast<AniEditor*>(m_activeEditor)) aniEd->OpenBulkEditDialog();
		}
		}, wxID_ANITBULKEDITFRAMES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_aniCanvas && m_aniCanvas->IsPlaying();
		e.Enable(!isPlaying);
		if (auto* ed = dynamic_cast<AniEditor*>(m_activeEditor)) e.Check(ed->IsBulkEditOpen());
		}, wxID_ANITBULKEDITFRAMES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[4]) {
			if (AniEditor* aniEd = dynamic_cast<AniEditor*>(m_activeEditor)) aniEd->RevertChanges();
		}
		}, wxID_ANITREVERTCHANGES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_aniCanvas) e.Enable(!m_aniCanvas->IsPlaying());
		}, wxID_ANITREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_ANITSAVE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_aniCanvas) e.Enable(!m_aniCanvas->IsPlaying());
		}, wxID_ANITSAVE);

	// === LAY TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_LAYTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_layCanvas) e.Check(m_layCanvas->IsEditMode()); }, wxID_LAYTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->SetToolMode(0); }, wxID_LAYTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_layCanvas && m_layCanvas->IsEditMode();
		bool noCam = m_layCanvas && !m_layCanvas->IsCameraTestEnabled();
		e.Enable(isEdit && noCam);
		e.Check(isEdit && noCam && m_layCanvas->GetToolMode() == 0);
		}, wxID_LAYTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->SetToolMode(1); }, wxID_LAYTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_layCanvas && m_layCanvas->IsEditMode();
		bool noCam = m_layCanvas && !m_layCanvas->IsCameraTestEnabled();
		e.Enable(isEdit && noCam);
		e.Check(isEdit && noCam && m_layCanvas->GetToolMode() == 1);
		}, wxID_LAYTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->DeleteLayer(); }, wxID_LAYTDELETE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_layCanvas && m_layCanvas->IsEditMode();
		bool noCam = m_layCanvas && !m_layCanvas->IsCameraTestEnabled();
		e.Enable(isEdit && noCam && m_layCanvas->HasSelectedLayer());
		}, wxID_LAYTDELETE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->ToggleCameraTest(); }, wxID_LAYTCAMERATEST);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_layCanvas && m_layCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_layCanvas->IsCameraTestEnabled());
		}, wxID_LAYTCAMERATEST);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_LAYTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_LAYTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_layCanvas && m_layCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_layCanvas->IsGridShown());
		}, wxID_LAYTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_layCanvas && m_layCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_layCanvas->IsSnapEnabled());
		}, wxID_LAYTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_LAYTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_LAYTSAVE);

	// === ANS TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_ANSTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_ansCanvas) e.Check(m_ansCanvas->IsEditMode()); }, wxID_ANSTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleNodeGraph); }, wxID_ANSTNODEGRAPH);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_ansCanvas) e.Check(m_ansCanvas->IsGraphShown()); }, wxID_ANSTNODEGRAPH);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<AnsEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_ANSTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<AnsEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_ANSTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_ansCanvas && m_ansCanvas->IsEditMode() && !m_ansCanvas->IsGraphShown();
		e.Enable(isEdit); e.Check(isEdit && m_ansCanvas->IsGridShown());
		}, wxID_ANSTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_ansCanvas && m_ansCanvas->IsEditMode() && !m_ansCanvas->IsGraphShown();
		e.Enable(isEdit); e.Check(isEdit && m_ansCanvas->IsSnapEnabled());
		}, wxID_ANSTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<AnsEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_ANSTREVERTCHANGES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_ansCanvas && m_ansCanvas->IsEditMode()); }, wxID_ANSTREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_ANSTSAVE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_ansCanvas && m_ansCanvas->IsEditMode()); }, wxID_ANSTSAVE);

	// === SPR TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_SPRTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_sprCanvas) e.Check(m_sprCanvas->IsEditMode()); }, wxID_SPRTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->SetToolMode(0); }, wxID_SPRTSELECT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_sprCanvas && m_sprCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_sprCanvas->GetToolMode() == 0);
		}, wxID_SPRTSELECT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->SetToolMode(1); }, wxID_SPRTADDSPR);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_sprCanvas && m_sprCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_sprCanvas->GetToolMode() == 1);
		}, wxID_SPRTADDSPR);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->DeleteNode(); }, wxID_SPRTDELETESPR);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_sprCanvas && m_sprCanvas->IsEditMode() && m_sprCanvas->HasSelectedNode()); }, wxID_SPRTDELETESPR);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_SPRTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_SPRTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_sprCanvas && m_sprCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_sprCanvas->IsGridShown());
		}, wxID_SPRTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_sprCanvas && m_sprCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_sprCanvas->IsSnapEnabled());
		}, wxID_SPRTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_SPRTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_SPRTSAVE);

	// === FLT TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_FLTTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_fltCanvas) e.Check(m_fltCanvas->IsEditMode()); }, wxID_FLTTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->SetToolMode(0); }, wxID_FLTTSELECT);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->SetToolMode(1); }, wxID_FLTTCREATEPOLY);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		bool noDummy = m_fltCanvas && !m_fltCanvas->IsDummyModeEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && noDummy && m_fltCanvas->GetToolMode() == 0);
		}, wxID_FLTTSELECT);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		bool noDummy = m_fltCanvas && !m_fltCanvas->IsDummyModeEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && noDummy && m_fltCanvas->GetToolMode() == 1);
		}, wxID_FLTTCREATEPOLY);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->DeleteNode(); }, wxID_FLTTDELETENODE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		bool noDummy = m_fltCanvas && !m_fltCanvas->IsDummyModeEnabled();
		e.Enable(isEdit && noDummy && m_fltCanvas->HasSelectedNode());
		}, wxID_FLTTDELETENODE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->ToggleDummyMode(); }, wxID_FLTTDUMMYTEST);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		e.Enable(isEdit);
		if (m_fltCanvas) e.Check(m_fltCanvas->IsDummyModeEnabled());
		}, wxID_FLTTDUMMYTEST);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->ToggleShowPaths(); }, wxID_FLTTSHOWPATHS);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		e.Enable(isEdit);
		if (m_fltCanvas) e.Check(m_fltCanvas->IsShowPathsEnabled());
		}, wxID_FLTTSHOWPATHS);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_FLTTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_FLTTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_fltCanvas->IsGridShown());
		}, wxID_FLTTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_fltCanvas && m_fltCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_fltCanvas->IsSnapEnabled());
		}, wxID_FLTTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_FLTTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_FLTTSAVE);

	// === CBX TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_CBXTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_cbxCanvas) e.Check(m_cbxCanvas->IsEditMode()); }, wxID_CBXTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->SetToolMode(0); }, wxID_CBXTSELECT);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->SetToolMode(1); }, wxID_CBXTCREATEPOLY);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_cbxCanvas && m_cbxCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_cbxCanvas->GetToolMode() == 0);
		}, wxID_CBXTSELECT);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_cbxCanvas && m_cbxCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_cbxCanvas->GetToolMode() == 1);
		}, wxID_CBXTCREATEPOLY);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->DeleteNode(); }, wxID_CBXTDELETENODE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_cbxCanvas && m_cbxCanvas->IsEditMode() && m_cbxCanvas->HasSelectedNode()); }, wxID_CBXTDELETENODE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_CBXTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_CBXTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_cbxCanvas && m_cbxCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_cbxCanvas->IsGridShown());
		}, wxID_CBXTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_cbxCanvas && m_cbxCanvas->IsEditMode();
		e.Enable(isEdit); e.Check(isEdit && m_cbxCanvas->IsSnapEnabled());
		}, wxID_CBXTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_CBXTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_CBXTSAVE);

	// === PTH TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_PTHTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_pthCanvas) e.Check(m_pthCanvas->IsEditMode()); }, wxID_PTHTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->SetToolMode(0); }, wxID_PTHTSELECTMOVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->SetToolMode(1); }, wxID_PTHTDRAWPATH);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->SetToolMode(2); }, wxID_PTHTDRAWLINE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->SetToolMode(3); }, wxID_PTHTDRAWHOLE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->ToggleAutoBind();
		}, wxID_PTHTAUTOBIND);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		bool noDummy = m_pthCanvas && !m_pthCanvas->IsDummyTestEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && m_pthCanvas->IsAutoBindEnabled());
		}, wxID_PTHTAUTOBIND);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->ToggleDummyTest();
		}, wxID_PTHTDUMMYTEST);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_pthCanvas->IsDummyTestEnabled());
		}, wxID_PTHTDUMMYTEST);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		bool noDummy = m_pthCanvas && !m_pthCanvas->IsDummyTestEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && m_pthCanvas->GetToolMode() == 0);
		}, wxID_PTHTSELECTMOVE);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		bool noDummy = m_pthCanvas && !m_pthCanvas->IsDummyTestEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && m_pthCanvas->GetToolMode() == 1);
		}, wxID_PTHTDRAWPATH);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		bool noDummy = m_pthCanvas && !m_pthCanvas->IsDummyTestEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && m_pthCanvas->GetToolMode() == 2);
		}, wxID_PTHTDRAWLINE);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		bool noDummy = m_pthCanvas && !m_pthCanvas->IsDummyTestEnabled();
		e.Enable(isEdit && noDummy);
		e.Check(isEdit && m_pthCanvas->GetToolMode() == 3);
		}, wxID_PTHTDRAWHOLE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->DeleteNode(); }, wxID_PTHTDELETENODE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		bool noDummy = m_pthCanvas && !m_pthCanvas->IsDummyTestEnabled();
		e.Enable(isEdit && noDummy && m_pthCanvas->HasSelectedNode());
		}, wxID_PTHTDELETENODE);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_PTHTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_PTHTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_pthCanvas->IsGridShown());
		}, wxID_PTHTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_pthCanvas && m_pthCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_pthCanvas->IsSnapEnabled());
		}, wxID_PTHTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_PTHTREVERTCHANGES);
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_PTHTSAVE);

	// === DSK TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_DSKTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_dskCanvas) e.Check(m_dskCanvas->IsEditMode()); }, wxID_DSKTEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<DskEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_DSKTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<DskEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_DSKTSNAPTOGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<DskEditor*>(m_activeEditor)) ed->ToggleFreeTransform(); }, wxID_DSKTFREETRANSFORM);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_dskCanvas && m_dskCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_dskCanvas->IsGridShown());
		}, wxID_DSKTSHOWGRID);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_dskCanvas && m_dskCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_dskCanvas->IsSnapEnabled());
		}, wxID_DSKTSNAPTOGRID);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_dskCanvas && m_dskCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_dskCanvas->IsFreeTransform());
		}, wxID_DSKTFREETRANSFORM);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_DSKTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<DskEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_DSKTREVERTCHANGES);

	// === INI TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_INITEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_iniCanvas) e.Check(m_iniCanvas->IsEditMode()); }, wxID_INITEDIT);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_iniCanvas && !m_iniCanvas->IsGraphShown()) m_iniCanvas->ShowSearchDialog();
		}, wxID_INITSEARCH);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool canSearch = m_iniCanvas && !m_iniCanvas->IsGraphShown();
		e.Enable(canSearch);
		e.Check(canSearch && m_iniCanvas->IsSearchDialogOpen());
		}, wxID_INITSEARCH);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleNodeGraph); }, wxID_INITSHOWNODE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_iniCanvas) e.Check(m_iniCanvas->IsGraphShown()); }, wxID_INITSHOWNODE);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_INITSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<IniEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_INITREVERTCHANGES);

	// === CRS TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_CRSTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_crsCanvas) e.Check(m_crsCanvas->IsEditMode()); }, wxID_CRSTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_CRSTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (auto* ed = dynamic_cast<CrsEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen()); }, wxID_CRSTADD);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_CRSTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CrsEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_CRSTREVERTCHANGES);

	// === CIN TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_CINTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (auto* ed = dynamic_cast<CinEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen()); }, wxID_CINTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_CINTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<CinEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_CINTREVERTCHANGES);

	// === ITM TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_ITMTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_itmCanvas) e.Check(m_itmCanvas->IsEditMode()); }, wxID_ITMTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_ITMTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (auto* ed = dynamic_cast<ItmEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen()); }, wxID_ITMTADD);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_ITMTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<ItmEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_ITMTREVERTCHANGES);

	// === MNU TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_MNUTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_mnuCanvas) e.Check(m_mnuCanvas->IsEditMode() && m_mnuCanvas->GetToolMode() == 0); }, wxID_MNUTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_MNUTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_mnuCanvas) e.Check(m_mnuCanvas->IsEditMode() && m_mnuCanvas->GetToolMode() == 1); }, wxID_MNUTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<MnuEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_MNUTSHOWGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<MnuEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_MNUTSNAPTOGRID);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<MnuEditor*>(m_activeEditor)) ed->ToggleFreeTransform(); }, wxID_MNUTFREETRANSFORM);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_mnuCanvas && m_mnuCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_mnuCanvas->IsGridShown());
		}, wxID_MNUTSHOWGRID);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_mnuCanvas && m_mnuCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_mnuCanvas->IsSnapEnabled());
		}, wxID_MNUTSNAPTOGRID);

	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isEdit = m_mnuCanvas && m_mnuCanvas->IsEditMode();
		e.Enable(isEdit);
		e.Check(isEdit && m_mnuCanvas->IsFreeTransform());
		}, wxID_MNUTFREETRANSFORM);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_MNUTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<MnuEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_MNUTREVERTCHANGES);

	// === PA TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Play); }, wxID_PATPLAYANIM);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_paCanvas) e.Enable(!m_paCanvas->IsPlaying());
		}, wxID_PATPLAYANIM);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::Pause); }, wxID_PATPAUSEANIM);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_paCanvas) e.Enable(m_paCanvas->IsPlaying());
		}, wxID_PATPAUSEANIM);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_PATADDFRAME);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_paCanvas) e.Enable(!m_paCanvas->IsPlaying());
		}, wxID_PATADDFRAME);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (m_paCanvas) m_paCanvas->RemoveSelectedFrame(); }, wxID_PATREMOVEFRAME);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_paCanvas) e.Enable(!m_paCanvas->IsPlaying());
		}, wxID_PATREMOVEFRAME);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[9]) {
			if (PaEditor* paEd = dynamic_cast<PaEditor*>(m_activeEditor)) paEd->OpenSingleEditDialog();
		}
		}, wxID_PATEDITFRAMES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_paCanvas && m_paCanvas->IsPlaying();
		e.Enable(!isPlaying);
		if (auto* ed = dynamic_cast<PaEditor*>(m_activeEditor)) e.Check(ed->IsSingleEditOpen());
		}, wxID_PATEDITFRAMES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[9]) {
			if (PaEditor* paEd = dynamic_cast<PaEditor*>(m_activeEditor)) paEd->OpenBulkEditDialog();
		}
		}, wxID_PATBULKEDITFRAMES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_paCanvas && m_paCanvas->IsPlaying();
		e.Enable(!isPlaying);
		if (auto* ed = dynamic_cast<PaEditor*>(m_activeEditor)) e.Check(ed->IsBulkEditOpen());
		}, wxID_PATBULKEDITFRAMES);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[9]) {
			if (PaEditor* paEd = dynamic_cast<PaEditor*>(m_activeEditor)) paEd->RevertChanges();
		}
		}, wxID_PATREVERTCHANGES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_paCanvas) e.Enable(!m_paCanvas->IsPlaying());
		}, wxID_PATREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_PATSAVE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_paCanvas) e.Enable(!m_paCanvas->IsPlaying());
		}, wxID_PATSAVE);

	// === LEV TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_LEVTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (m_levCanvas) e.Check(m_levCanvas->IsEditMode());
		}, wxID_LEVTEDIT);

	auto bindLevTool = [this](int id, int mode) {
		Bind(wxEVT_TOOL, [this, mode](wxCommandEvent&) {
			if (auto* ed = dynamic_cast<LevEditor*>(m_activeEditor)) ed->SetToolMode(mode);
			}, id);
		Bind(wxEVT_UPDATE_UI, [this, mode](wxUpdateUIEvent& e) {
			bool active = m_levCanvas && m_levCanvas->IsEditMode();
			e.Enable(active);
			e.Check(active && m_levCanvas->GetToolMode() == mode);
			}, id);
		};

	bindLevTool(wxID_LEVTSELECT, 0);
	bindLevTool(wxID_LEVTBRUSH, 1);
	bindLevTool(wxID_LEVTERASE, 2);
	bindLevTool(wxID_LEVTFILL, 3);
	bindLevTool(wxID_LEVTRECTANGLETOOL, 4);
	bindLevTool(wxID_LEVTEYEDROPPER, 5);
	bindLevTool(wxID_LEVTPLACEENTIT, 6);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LevEditor*>(m_activeEditor)) ed->ToggleGrid(); }, wxID_LEVTSHOWGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_levCanvas && m_levCanvas->IsEditMode();
		e.Enable(active); e.Check(active && m_levCanvas->IsGridShown());
		}, wxID_LEVTSHOWGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LevEditor*>(m_activeEditor)) ed->ToggleSnap(); }, wxID_LEVTSNAPTOGRID);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool active = m_levCanvas && m_levCanvas->IsEditMode();
		e.Enable(active); e.Check(active && m_levCanvas->IsSnapEnabled());
		}, wxID_LEVTSNAPTOGRID);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<LevEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_LEVTREVERTCHANGES);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_levCanvas && m_levCanvas->IsEditMode()); }, wxID_LEVTREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_LEVTSAVE);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(m_levCanvas && m_levCanvas->IsEditMode()); }, wxID_LEVTSAVE);

	// === TXF TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_TXFEDITTEXT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (m_txfCanvas) e.Check(m_txfCanvas->IsEditMode());
		}, wxID_TXFEDITTEXT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_TXFTADDSTRING);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (auto* ed = dynamic_cast<TxfEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen());
		}, wxID_TXFTADDSTRING);

	Bind(wxEVT_TOOL, [OnHandlePlayDabing](wxCommandEvent&) { OnHandlePlayDabing(); }, wxID_TXFPLAYDABING);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_soundCanvas && m_soundCanvas->IsPlaying();
		e.Enable(!isPlaying);
		e.Check(isPlaying);
		}, wxID_TXFPLAYDABING);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_txfCanvas) m_txfCanvas->ShowSearchDialog();
		}, wxID_TXFTSEARCH);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		if (m_txfCanvas) e.Check(m_txfCanvas->IsSearchDialogOpen());
		}, wxID_TXFTSEARCH);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_TXFSAVEEDIT);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[20]) {
			if (TxfEditor* txfEd = dynamic_cast<TxfEditor*>(m_editors[20])) txfEd->RevertChanges();
		}
		}, wxID_TXFTREVERTCHANGES);

	// === GID TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_GIDEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_gidCanvas) e.Check(m_gidCanvas->IsEditMode()); }, wxID_GIDEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_GIDADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (auto* ed = dynamic_cast<GidEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen()); }, wxID_GIDADD);

	Bind(wxEVT_TOOL, [OnHandlePlayDabing](wxCommandEvent&) { OnHandlePlayDabing(); }, wxID_GIDPLAYDABING);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_soundCanvas && m_soundCanvas->IsPlaying();
		e.Enable(!isPlaying);
		}, wxID_GIDPLAYDABING);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_GIDSAVEEDIT);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<GidEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_GIDTREVERTCHANGES);

	// === DEF TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_DEFTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (m_defCanvas) e.Check(m_defCanvas->IsEditMode());
		}, wxID_DEFTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_DEFTADDDEF);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (auto* ed = dynamic_cast<DefEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen());
		}, wxID_DEFTADDDEF);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_DEFTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<DefEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_DEFTREVERTCHANGES);

	// === FTI TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_FTITEDITFONT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_ftiCanvas) e.Check(m_ftiCanvas->IsEditMode()); }, wxID_FTITEDITFONT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_FTITADDFONT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (auto* ed = dynamic_cast<FtiEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen()); }, wxID_FTITADDFONT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_FTITSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<FtiEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_FTITREVERTCHANGES);

	// === TLK TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_TLKTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (auto* ed = dynamic_cast<TlkEditor*>(m_activeEditor)) e.Check(ed->IsEditDialogOpen());
		}, wxID_TLKTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_TLKTADD);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		e.Enable(true);
		if (auto* ed = dynamic_cast<TlkEditor*>(m_activeEditor)) e.Check(ed->IsAddDialogOpen());
		}, wxID_TLKTADD);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_tlkCanvas) m_tlkCanvas->DeleteSelectedNode();
		}, wxID_TLKTDELETE);

	Bind(wxEVT_TOOL, [OnHandlePlayDabing](wxCommandEvent&) { OnHandlePlayDabing(); }, wxID_TLKTPLAYDABING);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) {
		bool isPlaying = m_soundCanvas && m_soundCanvas->IsPlaying();
		e.Enable(!isPlaying);
		}, wxID_TLKTPLAYDABING);

	Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
		if (m_activeEditor == m_editors[11]) {
			if (TlkEditor* tlkEd = dynamic_cast<TlkEditor*>(m_editors[11])) tlkEd->RevertChanges();
		}
		}, wxID_TLKTREVERTCHANGES);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_TLKTSAVE);

	// === PID TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_PIDTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_pidCanvas) e.Check(m_pidCanvas->IsEditMode()); }, wxID_PIDTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::AddString); }, wxID_PIDTADDPERSON);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (auto* ed = dynamic_cast<PidEditor*>(m_activeEditor)) e.Check(ed->IsDialogOpen()); }, wxID_PIDTADDPERSON);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_PIDTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<PidEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_PIDTREVERTCHANGES);

	// === H TOOLBAR ===
	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::ToggleEditMode); }, wxID_HTEDIT);
	Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& e) { e.Enable(true); if (m_hCanvas) e.Check(m_hCanvas->IsEditMode()); }, wxID_HTEDIT);

	Bind(wxEVT_TOOL, [routeAction](wxCommandEvent&) { routeAction(EditorAction::SaveMemory); }, wxID_HTSAVE);
	Bind(wxEVT_TOOL, [this](wxCommandEvent&) { if (auto* ed = dynamic_cast<HEditor*>(m_activeEditor)) ed->RevertChanges(); }, wxID_HTREVERTCHANGES);

	// === VIEWPORT CANVASES & ROM SIDEBARS ===
	m_soundCanvas = new AudioCanvas(VP_SoundScreen);
	m_soundCanvas->SetStopButtonID(wxID_STOPSND);
	VP_SoundScreen->GetSizer()->Add(m_soundCanvas, 1, wxEXPAND | wxALL, 5);
	VP_SoundScreen->Layout();

	m_videoCanvas = new VideoCanvas(VP_VideoScreen);
	VP_VideoScreen->GetSizer()->Add(m_videoCanvas, 1, wxEXPAND | wxALL, 0);
	VP_VideoScreen->Layout();

	// WebScore patch installation
	Bind(wxEVT_MENU, &CPal4DFrame::OnInstallWebScorePatch, this, wxID_MIINSTALLWEBSCORE);
	Bind(wxEVT_TOOL, &CPal4DFrame::OnInstallWebScorePatch, this, wxID_MTINSTALLWEBSCORE);

	auto updateWebScoreUI = [this](wxUpdateUIEvent& e) {
		bool ready = m_projectManager.IsProjectLoaded() &&
			!m_projectManager.GetCurrentProject().gameDirectory.empty() &&
			fs::exists(m_projectManager.GetCurrentProject().gameDirectory);
		e.Enable(ready);
		};
	Bind(wxEVT_UPDATE_UI, updateWebScoreUI, wxID_MIINSTALLWEBSCORE);
	Bind(wxEVT_UPDATE_UI, updateWebScoreUI, wxID_MTINSTALLWEBSCORE);

	// ROM viewport + collapsible layer sidebars
	wxBoxSizer* romSplitSizer = new wxBoxSizer(wxHORIZONTAL);
	m_romCanvas = new RomCanvas(VP_RomScreen);
	romSplitSizer->Add(m_romCanvas, 1, wxEXPAND | wxALL, 0);

	auto* sidebarScroll = new wxScrolledWindow(VP_RomScreen, wxID_ANY, wxDefaultPosition, wxSize(240, -1), wxVSCROLL | wxTAB_TRAVERSAL);
	sidebarScroll->SetMinSize(wxSize(240, -1));
	sidebarScroll->SetScrollRate(0, 10);
	wxColour sbBg = wxSystemSettings::GetAppearance().IsDark() ? wxColour(40, 40, 40) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE);
	sidebarScroll->SetBackgroundColour(sbBg);
	m_sidebarContainer = sidebarScroll;
	wxBoxSizer* sidebarLayout = new wxBoxSizer(wxVERTICAL);
	m_sidebarContainer->SetSizer(sidebarLayout);

	m_polySidebar = new wxPanel(m_sidebarContainer, wxID_ANY);
	m_polySidebar->SetBackgroundColour(sbBg);
	m_polySidebarSizer = new wxBoxSizer(wxVERTICAL);
	m_polySidebar->SetSizer(m_polySidebarSizer);
	sidebarLayout->Add(m_polySidebar, 0, wxEXPAND | wxBOTTOM, 8);

	m_pathSidebar = new wxPanel(m_sidebarContainer, wxID_ANY);
	m_pathSidebar->SetBackgroundColour(sbBg);
	m_pathSidebarSizer = new wxBoxSizer(wxVERTICAL);
	m_pathSidebar->SetSizer(m_pathSidebarSizer);
	sidebarLayout->Add(m_pathSidebar, 0, wxEXPAND | wxBOTTOM, 8);

	m_sprSidebar = new wxPanel(m_sidebarContainer, wxID_ANY);
	m_sprSidebar->SetBackgroundColour(sbBg);
	m_sprSidebarSizer = new wxBoxSizer(wxVERTICAL);
	m_sprSidebar->SetSizer(m_sprSidebarSizer);
	sidebarLayout->Add(m_sprSidebar, 0, wxEXPAND, 0);

	romSplitSizer->Add(m_sidebarContainer, 0, wxEXPAND | wxLEFT, 5);
	VP_RomScreen->GetSizer()->Add(romSplitSizer, 1, wxEXPAND | wxALL, 5);
	VP_RomScreen->Layout();

	auto updateSidebars = [this]() {
		bool wasShown = m_sidebarContainer->IsShown();
		bool anyShown = m_polySidebar->IsShown() || m_pathSidebar->IsShown() || m_sprSidebar->IsShown();
		m_sidebarContainer->Show(anyShown);
		if (anyShown) {
			m_polySidebar->SetMinSize(m_polySidebarSizer->GetMinSize());
			m_pathSidebar->SetMinSize(m_pathSidebarSizer->GetMinSize());
			m_sprSidebar->SetMinSize(m_sprSidebarSizer->GetMinSize());
			m_sidebarContainer->Layout();
			m_sidebarContainer->FitInside();
		}
		VP_RomScreen->Layout();
		if (!wasShown && anyShown && m_romCanvas) {
			m_romCanvas->AutoFit();
		}
		};

	Bind(wxEVT_TOOL, [this, updateSidebars](wxCommandEvent& e) {
		if (m_polySidebar) m_polySidebar->Show(e.IsChecked());
		updateSidebars();
		}, wxID_ROM_SHOW_COLL_LIST);

	Bind(wxEVT_TOOL, [this, updateSidebars](wxCommandEvent& e) {
		if (m_pathSidebar) m_pathSidebar->Show(e.IsChecked());
		updateSidebars();
		}, wxID_SHOW_PTH_POLYGONS);

	Bind(wxEVT_TOOL, [this, updateSidebars](wxCommandEvent& e) {
		if (m_sprSidebar) m_sprSidebar->Show(e.IsChecked());
		updateSidebars();
		}, wxID_ROM_SHOW_SPR_LIST);

	auto ToggleLayerAndRefreshGrid = [this](int layerId, bool isChecked) {
		if (m_romCanvas) {
			m_romCanvas->ToggleLayer(layerId, isChecked);
			if (m_activeEditor && SB_EditorWindowBook->GetSelection() == 1) {
				m_activeEditor->BuildPropertyGrid(GP_PropertiesGrid);
			}
		}
		};

	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(0, e.IsChecked()); }, wxID_ROM_SHOW_BCK);
	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(1, e.IsChecked()); }, wxID_ROM_SHOW_LAY);
	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(2, e.IsChecked()); }, wxID_ROM_SHOW_SPR);
	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(3, e.IsChecked()); }, wxID_ROM_SHOW_CBX);
	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(4, e.IsChecked()); }, wxID_ROM_SHOW_PTH);
	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(5, e.IsChecked()); }, wxID_ROM_SHOW_ANS);
	Bind(wxEVT_TOOL, [ToggleLayerAndRefreshGrid](wxCommandEvent& e) { ToggleLayerAndRefreshGrid(6, e.IsChecked()); }, wxID_ROM_SHOW_FLT);

	bool isPolyChecked = ROMTB_RomToolbar->GetToolState(wxID_ROM_SHOW_COLL_LIST);
	bool isPathChecked = ROMTB_RomToolbar->GetToolState(wxID_SHOW_PTH_POLYGONS);
	bool isSprChecked = ROMTB_RomToolbar->GetToolState(wxID_ROM_SHOW_SPR_LIST);
	m_polySidebar->Show(isPolyChecked);
	m_pathSidebar->Show(isPathChecked);
	m_sprSidebar->Show(isSprChecked);
	m_sidebarContainer->Show(isPolyChecked || isPathChecked || isSprChecked);

	report(55, L"Inicializace: Pracovních pláten editorů...");

	// Instantiate remaining format canvases
	m_aniCanvas = new AniCanvas(VP_AniScreen); VP_AniScreen->GetSizer()->Add(m_aniCanvas, 1, wxEXPAND | wxALL, 0); VP_AniScreen->Layout();
	m_sprCanvas = new SprCanvas(VP_SprScreen); VP_SprScreen->GetSizer()->Add(m_sprCanvas, 1, wxEXPAND | wxALL, 0); VP_SprScreen->Layout();
	m_gfxCanvas = new GfxCanvas(VP_GfxScreen); VP_GfxScreen->GetSizer()->Add(m_gfxCanvas, 1, wxEXPAND | wxALL, 0); VP_GfxScreen->Layout();
	m_fltCanvas = new FltCanvas(VP_FltScreen); VP_FltScreen->GetSizer()->Add(m_fltCanvas, 1, wxEXPAND | wxALL, 0); VP_FltScreen->Layout();
	m_cbxCanvas = new CbxCanvas(VP_CbxScreen); VP_CbxScreen->GetSizer()->Add(m_cbxCanvas, 1, wxEXPAND | wxALL, 0); VP_CbxScreen->Layout();
	m_pthCanvas = new PthCanvas(VP_PthScreen); VP_PthScreen->GetSizer()->Add(m_pthCanvas, 1, wxEXPAND | wxALL, 0); VP_PthScreen->Layout();
	m_ansCanvas = new AnsCanvas(VP_AnsScreen); VP_AnsScreen->GetSizer()->Add(m_ansCanvas, 1, wxEXPAND | wxALL, 0); VP_AnsScreen->Layout();
	m_layCanvas = new LayCanvas(VP_LayScreen); VP_LayScreen->GetSizer()->Add(m_layCanvas, 1, wxEXPAND | wxALL, 0); VP_LayScreen->Layout();
	m_paCanvas = new PaCanvas(VP_PaScreen); VP_PaScreen->GetSizer()->Add(m_paCanvas, 1, wxEXPAND | wxALL, 0); VP_PaScreen->Layout();
	m_tlkCanvas = new TlkCanvas(VP_TlkScreen); VP_TlkScreen->GetSizer()->Add(m_tlkCanvas, 1, wxEXPAND | wxALL, 0); VP_TlkScreen->Layout();
	m_gidCanvas = new GidCanvas(VP_GidScreen); VP_GidScreen->GetSizer()->Add(m_gidCanvas, 1, wxEXPAND | wxALL, 0); VP_GidScreen->Layout();
	m_txfCanvas = static_cast<TxfCanvas*>(VP_TxfScreen);
	m_ftiCanvas = new FtiCanvas(VP_FtiScreen); VP_FtiScreen->GetSizer()->Add(m_ftiCanvas, 1, wxEXPAND | wxALL, 0); VP_FtiScreen->Layout();
	m_pidCanvas = new PidCanvas(VP_PidScreen); VP_PidScreen->GetSizer()->Add(m_pidCanvas, 1, wxEXPAND | wxALL, 0); VP_PidScreen->Layout();
	m_defCanvas = new DefCanvas(VP_DefScreen); VP_DefScreen->GetSizer()->Add(m_defCanvas, 1, wxEXPAND | wxALL, 0); VP_DefScreen->Layout();
	m_mnuCanvas = new MnuCanvas(VP_MnuScreen); VP_MnuScreen->GetSizer()->Add(m_mnuCanvas, 1, wxEXPAND | wxALL, 0); VP_MnuScreen->Layout();
	m_itmCanvas = new ItmCanvas(VP_ItmScreen); VP_ItmScreen->GetSizer()->Add(m_itmCanvas, 1, wxEXPAND | wxALL, 0); VP_ItmScreen->Layout();
	m_cinCanvas = new CinCanvas(VP_CinScreen); VP_CinScreen->GetSizer()->Add(m_cinCanvas, 1, wxEXPAND | wxALL, 0); VP_CinScreen->Layout();
	m_dskCanvas = new DskCanvas(VP_DskScreen); VP_DskScreen->GetSizer()->Add(m_dskCanvas, 1, wxEXPAND | wxALL, 0); VP_DskScreen->Layout();
	m_crsCanvas = new CrsCanvas(VP_CrsScreen); VP_CrsScreen->GetSizer()->Add(m_crsCanvas, 1, wxEXPAND | wxALL, 0); VP_CrsScreen->Layout();
	m_iniCanvas = new IniCanvas(VP_IniScreen); VP_IniScreen->GetSizer()->Add(m_iniCanvas, 1, wxEXPAND | wxALL, 0); VP_IniScreen->Layout();
	m_levCanvas = new LevCanvas(VP_LevScreen); VP_LevScreen->GetSizer()->Add(m_levCanvas, 1, wxEXPAND | wxALL, 0); VP_LevScreen->Layout();
	m_hCanvas = new HCanvas(VP_HScreen); VP_HScreen->GetSizer()->Add(m_hCanvas, 1, wxEXPAND | wxALL, 0); VP_HScreen->Layout();

	m_rawCanvas = new RawCanvas(VP_RawViewerScreen); VP_RawViewerScreen->GetSizer()->Add(m_rawCanvas, 1, wxEXPAND | wxALL, 0); VP_RawViewerScreen->Layout();

	m_rawCanvas->cb_OnFieldSelected = [this](int fieldIdx) {
		if (!GP_PropertiesGrid) return;
		if (fieldIdx < 0) {
			GP_PropertiesGrid->ClearSelection();
			return;
		}
		if (fieldIdx >= m_rawPgLoadedCount) {
			AppendRawPropertyGridChunk(fieldIdx + 100);
		}
		wxPGProperty* p = GP_PropertiesGrid->GetProperty(wxString::Format("raw_f_%d", fieldIdx));
		if (p) GP_PropertiesGrid->SelectProperty(p, true);
		};

	// Enable double buffering on all custom-painted canvases
	for (wxWindow* win : std::vector<wxWindow*>{
			m_romCanvas, m_aniCanvas, m_sprCanvas, m_gfxCanvas, m_fltCanvas,
			m_cbxCanvas, m_pthCanvas, m_ansCanvas, m_layCanvas, m_paCanvas,
			m_tlkCanvas, m_mnuCanvas, m_dskCanvas, m_iniCanvas, m_levCanvas, m_soundCanvas, m_videoCanvas }) {
		if (win) win->SetDoubleBuffered(true);
	}

	// Sync PropertyGrid when selecting rows in virtual list editors (TXF / GID)
	if (m_txfCanvas && m_txfCanvas->GetList()) {
		m_txfCanvas->GetList()->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& evt) {
			if (m_activeEditor && SB_EditorWindowBook->GetSelection() == 20) {
				GP_PropertiesGrid->Clear();
				m_activeEditor->BuildPropertyGrid(GP_PropertiesGrid);
			}
			evt.Skip();
			});
	}

	if (m_gidCanvas && m_gidCanvas->GetList()) {
		m_gidCanvas->GetList()->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& evt) {
			if (m_activeEditor && SB_EditorWindowBook->GetSelection() == 19) {
				GP_PropertiesGrid->Clear();
				m_activeEditor->BuildPropertyGrid(GP_PropertiesGrid);
			}
			evt.Skip();
			});
	}

	report(75, L"Inicializace: Panelů, historie a událostí...");

	BuildFolderView();

	SB_EditorWindowBook->SetSelection(0);
	BuildWelcomeScreen();

	// === PROPERTY GRID ROUTING ===
	GP_PropertiesGrid->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& event) {
		if (m_activeEditor) m_activeEditor->OnPropertyChanged(event);
		});

	GP_PropertiesGrid->Bind(wxEVT_PG_SELECTED, [this](wxPropertyGridEvent& event) {
		if (wxPGProperty* p = event.GetProperty()) {
			if (p->GetName().StartsWith("recent_proj_")) {
				std::string path = p->GetValueAsString().ToStdString();
				GP_PropertiesGrid->ClearSelection();
				CallAfter([this, path]() { LoadProjectFromPath(path); });
				return;
			}
		}

		if (SB_EditorWindowBook->GetSelection() == 26 && m_rawCanvas) {
			wxPGProperty* p = event.GetProperty();
			if (p && p->GetName() == "raw_load_more") {
				CallAfter([this]() { AppendRawPropertyGridChunk(m_rawPgLoadedCount + 500); });
				return;
			}
			if (p && p->GetName().StartsWith("raw_f_")) {
				long idx = -1;
				if (p->GetName().Mid(6).ToLong(&idx)) m_rawCanvas->SelectField(static_cast<int>(idx), true);
			}
			return;
		}
		if (m_activeEditor) m_activeEditor->OnPropertySelected(event);
		});

	// === HISTORY TAB SETUP ===
	LstCtrl_History->InsertColumn(0, _("Stav"), wxLIST_FORMAT_CENTER, 45);
	LstCtrl_History->InsertColumn(1, _("Modul"), wxLIST_FORMAT_LEFT, 130);
	LstCtrl_History->InsertColumn(2, _("Akce"), wxLIST_FORMAT_LEFT, 300);

	LstCtrl_History->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
		int w = LstCtrl_History->GetClientSize().GetWidth();
		int col2W = std::max(150, w - LstCtrl_History->GetColumnWidth(0) - LstCtrl_History->GetColumnWidth(1) - 4);
		LstCtrl_History->SetColumnWidth(2, col2W);
		e.Skip();
		});

	ChC_HIStoryFilter->Append(_("Všechny moduly"));
	ChC_HIStoryFilter->SetSelection(0);

	LstCtrl_History->Bind(wxEVT_LIST_ITEM_ACTIVATED, &CPal4DFrame::OnHistoryDoubleClicked, this);
	ChC_HIStoryFilter->Bind(wxEVT_CHOICE, &CPal4DFrame::OnHistoryFilterSelected, this);

	GlobalHistory::GetInstance().SetHistoryChangedCallback([this]() {
		CallAfter([this]() { RefreshHistoryList(); });
		});

	NB_ToolsNotebook->SetSelection(0);
	ShowToolsTab(false);

	report(85, L"Inicializace: Moduly editoru...");
	InitEditors();

	report(95, L"Inicializace: Ikon, vzhledu aplikace...");
	ApplyTheme();
	UpdateWelcomePropertyGrid();
	SetWelcomeMode(true);

	report(100, L"Inicializace: Dokončena");
}

CPal4DFrame::~CPal4DFrame() {
	for (auto& pair : m_editors) {
		delete pair.second;
	}
	m_editors.clear();
}

// Connects audio preview callbacks from text/dialogue canvases to the main toolbar handlers.
void CPal4DFrame::InitEditors() {
	if (m_txfCanvas) {
		m_txfCanvas->cb_PlaySound = [this]() {
			wxCommandEvent evt(wxEVT_TOOL, wxID_TXFPLAYDABING);
			wxPostEvent(this, evt);
			};
	}
	if (m_gidCanvas) {
		m_gidCanvas->cb_PlaySound = [this]() {
			wxCommandEvent evt(wxEVT_TOOL, wxID_GIDPLAYDABING);
			wxPostEvent(this, evt);
			};
	}
	if (m_tlkCanvas) {
		m_tlkCanvas->cb_PlaySound = [this]() {
			wxCommandEvent evt(wxEVT_TOOL, wxID_TXFPLAYDABING);
			wxPostEvent(this, evt);
			};
	}
}

// Lazily instantiates and caches the editor controller for the given notebook pageIndex.
IEditorBase* CPal4DFrame::GetOrCreateEditor(int pageIndex) {
	if (m_editors.count(pageIndex)) return m_editors[pageIndex];

	switch (pageIndex) {
	case 1: {
		RomEditor* romEd = new RomEditor(m_romCanvas, &m_projectManager, LCtrl_ContentBrowser, MS_StatusBar, Txt_EditorTitle, m_polySidebar, m_polySidebarSizer, m_pathSidebar, m_pathSidebarSizer, m_sprSidebar, m_sprSidebarSizer, ScrlWin_ToolsPanel);
		romEd->cb_OnToggleExeMinigameToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(EXETB_ExeMiniGamesToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (EXETB_ExeMiniGamesToolbar) EXETB_ExeMiniGamesToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleMga0Toolbar = [this](bool show) { if (show) ApplyThemeToToolbar(MGA0TB_MiniGameAssembly0Toolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (MGA0TB_MiniGameAssembly0Toolbar) MGA0TB_MiniGameAssembly0Toolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleMga1Toolbar = [this](bool show) { if (show) ApplyThemeToToolbar(MGA1TB_MiniGameAssembly1Toolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (MGA1TB_MiniGameAssembly1Toolbar) MGA1TB_MiniGameAssembly1Toolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleMga2Toolbar = [this](bool show) { if (show) ApplyThemeToToolbar(MGA2TB_MiniGameAssembly2Toolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (MGA2TB_MiniGameAssembly2Toolbar) MGA2TB_MiniGameAssembly2Toolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };

		romEd->cb_OnToggleMga3Toolbar = [this](bool show) {
			if (show) {
				ApplyThemeToToolbar(MGA3TB_MiniGameAssembly3Toolbar);
				if (MGA3TB_MiniGameAssembly3Toolbar && m_romCanvas) {
					bool isLaser = m_romCanvas->GetLaserConfig().isLaser;
					MGA3TB_MiniGameAssembly3Toolbar->SetToolLongHelp(wxID_MGA3TLINKENTITE,
						isLaser ? _("Zapne režim vazby Cíl > Dveře (T)") : _("Zapne režim spojování entit"));
					MGA3TB_MiniGameAssembly3Toolbar->SetToolLongHelp(wxID_MGA3TLINKANDS,
						isLaser ? _("Zapne režim vazby Tlačítko > Zrcadlo (A)") : _("Zapne režim propojení AND bloků"));
				}
			}
			if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show);
			if (MGA3TB_MiniGameAssembly3Toolbar) MGA3TB_MiniGameAssembly3Toolbar->Show(show);
			if (VP_RomScreen) VP_RomScreen->Layout();
			};

		romEd->cb_OnToggleAtomixToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(ATXTB_AtomixToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (ATXTB_AtomixToolbar) ATXTB_AtomixToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleLocoToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(LOCTB_LocoToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (LOCTB_LocoToolbar) LOCTB_LocoToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleUghToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(UGHTB_UghToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (UGHTB_UghToolbar) UGHTB_UghToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleBoulderToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(BLDTB_BoulderToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (BLDTB_BoulderToolbar) BLDTB_BoulderToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleArkToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(ARKTB_ArkToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (ARKTB_ArkToolbar) ARKTB_ArkToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleQuixyToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(QXYTB_QuixyToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (QXYTB_QuixyToolbar) QXYTB_QuixyToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleAstroToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(ASTTB_AstroToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (ASTTB_AstroToolbar) ASTTB_AstroToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleXQuestToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(XQSTB_XQuestToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (XQSTB_XQuestToolbar) XQSTB_XQuestToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleTapperToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(TPRTB_TapperToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (TPRTB_TapperToolbar) TPRTB_TapperToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleQuickmaniaToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(QMTB_QuickmaniaToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (QMTB_QuickmaniaToolbar) QMTB_QuickmaniaToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleMathToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(MTHTB_MathToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (MTHTB_MathToolbar) MTHTB_MathToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnTogglePoemsToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(PMSTB_PoemsToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (PMSTB_PoemsToolbar) PMSTB_PoemsToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleZemepisToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(ZEMTB_ZemepisToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (ZEMTB_ZemepisToolbar) ZEMTB_ZemepisToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleOmalToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(OMLTB_OmalToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (OMLTB_OmalToolbar) OMLTB_OmalToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleKsichtyToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(KSTTB_KsichtyToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (KSTTB_KsichtyToolbar) KSTTB_KsichtyToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnTogglePexesoToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(PEXTB_PexesoToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (PEXTB_PexesoToolbar) PEXTB_PexesoToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnTogglePuzzleToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(PUZTB_PuzzleToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (PUZTB_PuzzleToolbar) PUZTB_PuzzleToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnTogglePuzzle2Toolbar = [this](bool show) { if (show) ApplyThemeToToolbar(PUZ2TB_Puzzle2Toolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (PUZ2TB_Puzzle2Toolbar) PUZ2TB_Puzzle2Toolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnTogglePuzzle3dToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(PUZ3DTB_Puzzle3dToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (PUZ3DTB_Puzzle3dToolbar) PUZ3DTB_Puzzle3dToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleKrizovkaToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(KRZTB_KrizovkaToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (KRZTB_KrizovkaToolbar) KRZTB_KrizovkaToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleEnglishToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(ENGTB_EnglishToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (ENGTB_EnglishToolbar) ENGTB_EnglishToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleMainMenuToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(MMTB_MainMenuToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (MMTB_MainMenuToolbar) MMTB_MainMenuToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleMainMenu2Toolbar = [this](bool show) { if (show) ApplyThemeToToolbar(MM2TB_MainMenuToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (MM2TB_MainMenuToolbar) MM2TB_MainMenuToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };
		romEd->cb_OnToggleGratulaceToolbar = [this](bool show) { if (show) ApplyThemeToToolbar(GRTTB_GratulaceToolbar); if (ROMTB_RomToolbar) ROMTB_RomToolbar->Show(!show); if (GRTTB_GratulaceToolbar) GRTTB_GratulaceToolbar->Show(show); if (VP_RomScreen) VP_RomScreen->Layout(); };

		// Locate and open a matching .lev level file in LevEditor when requested from RomEditor
		romEd->cb_RequestOpenLev = [this](const std::string& levFileName) {
			wxTreeItemId root = TCtrl_ResTree->GetRootItem();
			int targetId = -1;
			try { targetId = std::stoi(fs::path(levFileName).stem().string()); }
			catch (...) {}

			wxTreeItemId bestNode;
			int bestScore = -1;

			std::function<void(wxTreeItemId)> scanTree = [&](wxTreeItemId parent) {
				wxTreeItemIdValue cookie;
				wxTreeItemId child = TCtrl_ResTree->GetFirstChild(parent, cookie);
				while (child.IsOk()) {
					if (TCtrl_ResTree->ItemHasChildren(child)) {
						scanTree(child);
					}
					else {
						std::string fname = TCtrl_ResTree->GetItemText(child).ToStdString();
						std::string lowerName = fname;
						std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);

						if (lowerName.size() > 4 && lowerName.substr(lowerName.size() - 4) == ".lev") {
							std::string stem = lowerName.substr(0, lowerName.size() - 4);
							size_t numStart = stem.size();
							while (numStart > 0 && std::isdigit(static_cast<unsigned char>(stem[numStart - 1]))) {
								--numStart;
							}
							int fileId = -1;
							if (numStart < stem.size()) {
								try { fileId = std::stoi(stem.substr(numStart)); }
								catch (...) {}
							}

							if (fileId == targetId) {
								std::string fullPath = GetFullPathFromTreeItem(child);
								std::string lowerPath = fullPath;
								std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::tolower);

								int score = 0;
								if (lowerPath.find("flappy") != std::string::npos) score += 100;
								if (lowerPath.find("levels") != std::string::npos) score += 20;
								if (lowerPath.rfind("exported-patch", 0) == 0) score += 50;
								if (lowerName == levFileName) score += 10;

								if (score > bestScore) {
									bestScore = score;
									bestNode = child;
								}
							}
						}
					}
					child = TCtrl_ResTree->GetNextChild(parent, cookie);
				}
				};

			if (targetId >= 0) scanTree(root);

			if (bestNode.IsOk()) {
				TCtrl_ResTree->SelectItem(bestNode);
				TCtrl_ResTree->EnsureVisible(bestNode);
				CallAfter([this]() {
					if (m_activeEditor && SB_EditorWindowBook->GetSelection() == 10)
						m_activeEditor->OnAction(EditorAction::ToggleEditMode);
					});
			}
			else {
				wxMessageBox(wxString::Format(L"Nepodařilo se najít soubor %s (ID %d) ve stromu projektu!", levFileName, targetId), L"Chyba", wxICON_ERROR);
			}
			};
		m_editors[1] = romEd;
		break;
	}
	case 2: m_editors[2] = new GfxEditor(m_gfxCanvas, LCtrl_ContentBrowser, MS_StatusBar, &m_projectManager, Txt_EditorTitle, ScrlWin_ToolsPanel); break;
	case 3: m_editors[3] = new CbxEditor(m_cbxCanvas, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel); break;
	case 4: m_editors[4] = new AniEditor(m_aniCanvas, LCtrl_ContentBrowser, MS_StatusBar, ANITB_AniToolbar, &m_projectManager, Txt_EditorTitle); break;
	case 5: m_editors[5] = new PthEditor(m_pthCanvas, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel); break;
	case 6: {
		SprEditor* sprEd = new SprEditor(m_sprCanvas, &m_projectManager, MS_StatusBar, Txt_EditorTitle, ScrlWin_ToolsPanel, LCtrl_ContentBrowser);
		sprEd->cb_RequestOpenGfx = [this](const std::string& gfxPath, int frameIndex, int action) {
			std::string normalized = gfxPath;
			std::replace(normalized.begin(), normalized.end(), '\\', '/');
			wxTreeItemId node = FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), "Exported-cdromek.res/" + normalized);
			if (!node.IsOk()) node = FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), "Exported-speech.res/" + normalized);
			if (!node.IsOk()) node = FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), "Edited/" + normalized);
			if (!node.IsOk()) node = FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), normalized);
			if (node.IsOk()) {
				TCtrl_ResTree->SelectItem(node);
				TCtrl_ResTree->EnsureVisible(node);
				CallAfter([this, frameIndex, action]() {
					if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) {
						gfxEd->SetSelectedFrame(frameIndex);
						if (action == 1) gfxEd->DeleteSelectedFrame();
						else if (action == 2) gfxEd->ImportPngToSelectedFrame();
						else if (action == 3) gfxEd->ExportSelectedFrameToPng();
						else if (action == 4) gfxEd->ExportAllFramesToPng();
					}
					});
			}
			else {
				wxMessageBox(wxString::Format(L"Nepodařilo se najít tento .gfx soubor ve stromu projektu!\n%s", normalized), L"Chyba", wxICON_ERROR);
			}
			};
		m_editors[6] = sprEd;
		break;
	}
	case 7: m_editors[7] = new FltEditor(m_fltCanvas, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel); break;
	case 8: m_editors[8] = new AnsEditor(m_ansCanvas, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel, Txt_EditorTitle); break;
	case 9: m_editors[9] = new PaEditor(m_paCanvas, LCtrl_ContentBrowser, MS_StatusBar, PATB_PaToolbar, &m_projectManager); break;
	case 10: m_editors[10] = new LevEditor(m_levCanvas, LCtrl_ContentBrowser, MS_StatusBar, &m_projectManager, Txt_EditorTitle, ScrlWin_ToolsPanel); break;
	case 11: m_editors[11] = new TlkEditor(m_tlkCanvas, &m_projectManager, MS_StatusBar, TLKTB_TlkToolbar); break;
	case 12: m_editors[12] = new LayEditor(m_layCanvas, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel, Txt_EditorTitle, LCtrl_ContentBrowser); break;
	case 13: m_editors[13] = new DskEditor(m_dskCanvas, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel); break;
	case 14: m_editors[14] = new ItmEditor(m_itmCanvas, LCtrl_ContentBrowser, MS_StatusBar, &m_projectManager); break;
	case 15: m_editors[15] = new MnuEditor(m_mnuCanvas, LCtrl_ContentBrowser, &m_projectManager, MS_StatusBar, ScrlWin_ToolsPanel); break;
	case 16: m_editors[16] = new DefEditor(m_defCanvas, &m_projectManager, MS_StatusBar); break;
	case 17: m_editors[17] = new PidEditor(m_pidCanvas, &m_projectManager, MS_StatusBar); break;
	case 18: m_editors[18] = new FtiEditor(m_ftiCanvas, &m_projectManager, MS_StatusBar); break;
	case 19: m_editors[19] = new GidEditor(m_gidCanvas, &m_projectManager, MS_StatusBar, GIDTB_GidToolbar); break;
	case 20: m_editors[20] = new TxfEditor(m_txfCanvas, &m_projectManager, MS_StatusBar, TXFTB_Toolbar); break;
	case 21: m_editors[21] = new CinEditor(m_cinCanvas, MS_StatusBar, &m_projectManager); break;
	case 22: m_editors[22] = new IniEditor(m_iniCanvas, MS_StatusBar, &m_projectManager); break;
	case 23: m_editors[23] = new CrsEditor(m_crsCanvas, LCtrl_ContentBrowser, MS_StatusBar, &m_projectManager); break;
	case 24: m_editors[24] = new AudioEditor(m_soundCanvas, &m_projectManager, MS_StatusBar); break;
	case 25: m_editors[25] = new VideoEditor(m_videoCanvas, &m_projectManager, MS_StatusBar, Txt_EditorTitle, ScrlWin_ToolsPanel, LCtrl_ContentBrowser); break;
	case 27: m_editors[27] = new HEditor(m_hCanvas, MS_StatusBar, &m_projectManager); break;
	default: return nullptr;
	}
	return m_editors[pageIndex];
}

// === RECENT PROJECTS & PROJECT LOADING ===

void CPal4DFrame::AddRecentProject(const std::string& dbPath) {
	if (dbPath.empty()) return;
	auto recents = GetRecentProjects();
	recents.erase(std::remove(recents.begin(), recents.end(), dbPath), recents.end());
	recents.insert(recents.begin(), dbPath);
	if (recents.size() > 12) recents.resize(12);

	wxConfigBase* cfg = wxConfigBase::Get();
	for (size_t i = 0; i < 12; ++i) {
		wxString key = wxString::Format("/RecentProjects/%zu", i);
		if (i < recents.size()) cfg->Write(key, wxString(recents[i]));
		else cfg->DeleteEntry(key);
	}
	cfg->Flush();
}

std::vector<std::string> CPal4DFrame::GetRecentProjects() const {
	std::vector<std::string> res;
	wxConfigBase* cfg = wxConfigBase::Get();
	for (size_t i = 0; i < 12; ++i) {
		wxString val;
		if (cfg->Read(wxString::Format("/RecentProjects/%zu", i), &val) && !val.IsEmpty()) {
			res.push_back(val.ToStdString());
		}
	}
	return res;
}

void CPal4DFrame::LoadProjectFromPath(const std::string& dbPath) {
	static bool s_isLoading = false;
	if (s_isLoading) return;
	s_isLoading = true;
	struct ResetGuard { bool& f; ~ResetGuard() { f = false; } } guard{ s_isLoading };

	if (!fs::exists(dbPath)) {
		wxMessageBox(_("Soubor projektu již na disku neexistuje!"), _("Chyba"), wxOK | wxICON_ERROR, this);
		return;
	}

	if (GP_PropertiesGrid) {
		GP_PropertiesGrid->ClearSelection();
		GP_PropertiesGrid->Clear();
	}

	int missingFiles = 0;
	std::string projName;

	{
		wxProgressDialog progress(
			L"Načítání projektu",
			L"Otevírání databáze projektu...",
			100,
			this,
			wxPD_APP_MODAL | wxPD_AUTO_HIDE | wxPD_SMOOTH
		);

		if (!m_projectManager.LoadProject(dbPath)) return;

		AddRecentProject(dbPath);
		projName = m_projectManager.GetCurrentProject().projectName;

		progress.Update(30, L"Ověřování integrity souborů...");
		missingFiles = m_projectManager.VerifyProjectIntegrity();

		{
			wxWindowUpdateLocker lock(this);
			progress.Update(50, L"Připravování pracovního prostředí...");
			SetWelcomeMode(false);
			this->Layout();

			progress.Update(65, L"Sestavování stromu zdrojů...");
			RefreshProjectTree();
			this->Layout();
		}

		progress.Update(100, L"Hotovo");
	}

	std::string lastFile = m_projectManager.GetLastOpenedFile();
	wxTreeItemId found = !lastFile.empty() ? FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), lastFile) : wxTreeItemId();
	if (found.IsOk()) {
		TCtrl_ResTree->SelectItem(found);
		TCtrl_ResTree->EnsureVisible(found);
	}
	else {
		UpdateWelcomePropertyGrid();
	}

	MS_StatusBar->SetStatusText(wxString::Format("Načtený projekt: %s", projName));
	this->Refresh();
	this->Update();
	TCtrl_ResTree->SetFocus();

	if (missingFiles > 0) {
		wxMessageBox(wxString::Format(_("Projekt načten, ale chybí %d souborů ve složce Edit."), missingFiles), _("Varování"), wxOK | wxICON_WARNING, this);
	}
	else {
		wxMessageBox(wxString::Format(_("Projekt '%s' byl úspěšně načten a ověřen!"), projName), _("Úspěch"), wxOK | wxICON_INFORMATION, this);
	}
}

void CPal4DFrame::UpdateWelcomePropertyGrid() {
	GP_PropertiesGrid->Clear();
	if (m_projectManager.IsProjectLoaded()) {
		const auto& proj = m_projectManager.GetCurrentProject();
		wxPGProperty* catProj = GP_PropertiesGrid->Append(new wxPropertyCategory(_("Informace o Projektu"), "Cat_Project_Info"));
		GP_PropertiesGrid->SetPropertyReadOnly(GP_PropertiesGrid->AppendIn(catProj, new wxStringProperty(_("Název projektu"), "proj_name", proj.projectName)), true);
		GP_PropertiesGrid->SetPropertyReadOnly(GP_PropertiesGrid->AppendIn(catProj, new wxStringProperty(_("Číslo CD-Romku"), "proj_cdr", proj.cdrIssue)), true);
		GP_PropertiesGrid->SetPropertyReadOnly(GP_PropertiesGrid->AppendIn(catProj, new wxStringProperty(_("Distribuce"), "proj_dist", proj.isRomanian ? L"Rumunská (RO)" : L"Česká (CZ)")), true);
		GP_PropertiesGrid->SetPropertyReadOnly(GP_PropertiesGrid->AppendIn(catProj, new wxStringProperty(_("Složka s hrou"), "proj_game", proj.gameDirectory.empty() ? wxString(L"Nenastaveno") : wxString(proj.gameDirectory.wstring()))), true);
		GP_PropertiesGrid->SetPropertyReadOnly(GP_PropertiesGrid->AppendIn(catProj, new wxStringProperty(_("Pracovní složka"), "proj_root", proj.projectRoot.string())), true);
	}

	auto recents = GetRecentProjects();
	if (!recents.empty()) {
		wxPGProperty* catRec = GP_PropertiesGrid->Append(new wxPropertyCategory(_("Nedávné projekty (Kliknutím otevřete)"), "Cat_Recent_Projects"));
		for (size_t i = 0; i < recents.size(); ++i) {
			fs::path p(recents[i]);
			wxString label = wxString::Format(L"%zu. %s  [Ctrl+F%zu]", i + 1, p.stem().wstring(), i + 1);
			wxPGProperty* prop = GP_PropertiesGrid->AppendIn(catRec, new wxStringProperty(
				label,
				wxString::Format("recent_proj_%zu", i),
				recents[i]
			));
			GP_PropertiesGrid->SetPropertyReadOnly(prop, true);
			bool isDark = wxSystemSettings::GetAppearance().IsDark();
			GP_PropertiesGrid->SetPropertyTextColour(prop, isDark ? wxColour(100, 200, 255) : wxColour(0, 95, 190));
		}
	}
}

// === FILE TYPE ROUTING & PROJECT TREE ===

int CPal4DFrame::GetEditorPageIndex(const std::string& fileName, wxString& outTitleName) {
	fs::path p(fileName);
	std::string ext = p.extension().string();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	if (ext == ".rom") { outTitleName = "ROM"; return 1; }
	if (ext == ".gfx") { outTitleName = "GFX"; return 2; }
	if (ext == ".cbx") { outTitleName = "CBX"; return 3; }
	if (ext == ".ani") { outTitleName = "ANI"; return 4; }
	if (ext == ".pth") { outTitleName = "PTH"; return 5; }
	if (ext == ".spr") { outTitleName = "SPR"; return 6; }
	if (ext == ".flt") { outTitleName = "FLT"; return 7; }
	if (ext == ".ans") { outTitleName = "ANS"; return 8; }
	if (ext == ".pa") { outTitleName = "PA"; return 9; }
	if (ext == ".lev") { outTitleName = "LEV"; return 10; }
	if (ext == ".tlk") { outTitleName = "TLK"; return 11; }
	if (ext == ".lay") { outTitleName = "LAY"; return 12; }
	if (ext == ".dsk") { outTitleName = "DSK"; return 13; }
	if (ext == ".itm") { outTitleName = "ITM"; return 14; }
	if (ext == ".mnu") { outTitleName = "MNU"; return 15; }
	if (ext == ".def") { outTitleName = "DEF"; return 16; }
	if (ext == ".pid") { outTitleName = "PID"; return 17; }
	if (ext == ".fti") { outTitleName = "FTI"; return 18; }
	if (ext == ".gid") { outTitleName = "GID"; return 19; }
	if (ext == ".txf") { outTitleName = "TXF"; return 20; }
	if (ext == ".cin") { outTitleName = "CIN"; return 21; }
	if (ext == ".ini") { outTitleName = "INI"; return 22; }
	if (ext == ".crs") { outTitleName = "CRS"; return 23; }
	if (ext == ".wav" || ext == ".ogg" || ext == ".mp3") { outTitleName = "Zvuk"; return 24; }
	if (ext == ".avi" || ext == ".smk" || ext == ".mp4") { outTitleName = "Video"; return 25; }
	if (ext == ".h") { outTitleName = "H"; return 27; }

	outTitleName = "Vítejte";
	return 0;
}

std::string CPal4DFrame::GetFullPathFromTreeItem(wxTreeItemId itemId) {
	std::string fullPath = "";
	wxTreeItemId current = itemId;
	wxTreeItemId root = TCtrl_ResTree->GetRootItem();
	while (current.IsOk() && current != root) {
		std::string nodeText = TCtrl_ResTree->GetItemText(current).ToStdString();
		wxTreeItemId parent = TCtrl_ResTree->GetItemParent(current);
		if (parent == root && nodeText.size() > 4 && nodeText.substr(nodeText.size() - 4) == ".res") {
			fullPath = "Exported-" + nodeText + "/" + fullPath;
		}
		else if (parent == root && nodeText == "videos") {
			fullPath = "Videos/" + fullPath;
		}
		else {
			fullPath = nodeText + "/" + fullPath;
		}
		current = parent;
	}
	if (!fullPath.empty() && fullPath.back() == '/') fullPath.pop_back();
	return fullPath;
}

void CPal4DFrame::BuildTreeRecursively(wxTreeItemId parentNode, const fs::path& folderPath) {
	std::vector<fs::directory_entry> entries;
	for (const auto& entry : fs::directory_iterator(folderPath)) entries.push_back(entry);
	std::sort(entries.begin(), entries.end(), [](const fs::directory_entry& a, const fs::directory_entry& b) {
		if (a.is_directory() != b.is_directory()) return a.is_directory() > b.is_directory();
		std::string nameA = a.path().filename().string();
		std::string nameB = b.path().filename().string();
		std::transform(nameA.begin(), nameA.end(), nameA.begin(), ::tolower);
		std::transform(nameB.begin(), nameB.end(), nameB.begin(), ::tolower);
		return nameA < nameB;
		});

	for (const auto& entry : entries) {
		wxTreeItemId newItem = TCtrl_ResTree->AppendItem(parentNode, entry.path().filename().string());
		if (entry.is_directory()) BuildTreeRecursively(newItem, entry.path());
	}
}

wxTreeItemId CPal4DFrame::FindTreeItemByPath(wxTreeItemId parent, const std::string& targetPath) {
	if (!parent.IsOk()) return wxTreeItemId();

	std::string lowerTarget = targetPath;
	std::transform(lowerTarget.begin(), lowerTarget.end(), lowerTarget.begin(), ::tolower);

	wxTreeItemIdValue cookie;
	wxTreeItemId child = TCtrl_ResTree->GetFirstChild(parent, cookie);
	while (child.IsOk()) {
		std::string path = GetFullPathFromTreeItem(child);
		std::transform(path.begin(), path.end(), path.begin(), ::tolower);
		if (path == lowerTarget) return child;

		if (TCtrl_ResTree->ItemHasChildren(child)) {
			wxTreeItemId found = FindTreeItemByPath(child, targetPath);
			if (found.IsOk()) return found;
		}
		child = TCtrl_ResTree->GetNextChild(parent, cookie);
	}
	return wxTreeItemId();
}

// === ARCHIVE UNPACKING, PACKING, EXPORT & GAME LAUNCH ===

void CPal4DFrame::OnUnpackSoundRes(wxCommandEvent& event) {
	ProcessExtraction("speech.res", "Exported-speech.res");
}

void CPal4DFrame::OnUnpackGameRes(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) return;
	const std::string& resName = m_projectManager.GetCurrentProject().primaryGameRes;
	ProcessExtraction(resName, "Exported-" + resName);
}

void CPal4DFrame::OnUnpackPatchRes(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Nejprve musíte vytvořit nebo otevřít projekt!"), _("Chyba"), wxOK | wxICON_WARNING, this);
		return;
	}
	auto patches = m_projectManager.GetPatchResFiles();
	if (patches.empty()) {
		wxMessageBox(_("Ve složce Edit nebyl nalezen žádný patch*.res soubor."), _("Info"), wxOK | wxICON_INFORMATION, this);
		return;
	}
	for (const auto& patchName : patches) {
		ProcessExtraction(patchName, "Exported-" + patchName);
	}
}

void CPal4DFrame::OnPackGameRes(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Žádný projekt není načten!"), _("Chyba"), wxICON_ERROR);
		return;
	}
	const auto& proj = m_projectManager.GetCurrentProject();
	fs::path origRes = proj.projectRoot / "Edit" / proj.primaryGameRes;
	fs::path editedDir = proj.projectRoot / "Edit" / "Edited";
	fs::path outRes = proj.projectRoot / "Final" / proj.primaryGameRes;

	if (!fs::exists(origRes)) {
		wxMessageBox(wxString::Format(_("Nebyl nalezen zdrojový %s ve složce Edit!"), proj.primaryGameRes), _("Chyba"), wxICON_ERROR);
		return;
	}
	if (ResPacker::PackArchive(origRes, editedDir, outRes, proj.cdrIssue)) {
		wxMessageBox(_("Herní data byla úspěšně zabalena do složky Final!"), _("Úspěch"), wxICON_INFORMATION);
	}
	else {
		wxMessageBox(_("Při balení herních dat došlo k chybě!"), _("Chyba"), wxICON_ERROR);
	}
}

void CPal4DFrame::OnPackPatchRes(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Žádný projekt není načten!"), _("Chyba"), wxICON_ERROR);
		return;
	}
	const auto& proj = m_projectManager.GetCurrentProject();
	auto patches = m_projectManager.GetPatchResFiles();
	if (patches.empty()) {
		wxMessageBox(_("Ve složce Edit nebyl nalezen žádný patch*.res soubor."), _("Info"), wxOK | wxICON_INFORMATION, this);
		return;
	}

	fs::path editedDir = proj.projectRoot / "Edit" / "Edited";
	bool allOk = true;
	for (const auto& patchName : patches) {
		fs::path origRes = proj.projectRoot / "Edit" / patchName;
		fs::path outRes = proj.projectRoot / "Final" / patchName;
		if (!ResPacker::PackArchive(origRes, editedDir, outRes, proj.cdrIssue)) {
			allOk = false;
		}
	}
	if (allOk) wxMessageBox(_("Patch soubory byly úspěšně zabaleny do složky Final!"), _("Úspěch"), wxICON_INFORMATION);
	else wxMessageBox(_("Při balení jednoho nebo více patch souborů došlo k chybě!"), _("Chyba"), wxICON_ERROR);
}

void CPal4DFrame::OnExportSelectedFile(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Žádný projekt není načten!"), _("Chyba"), wxICON_ERROR);
		return;
	}

	if (m_currentRelativePath.empty() || (m_currentNodeText.size() > 4 && m_currentNodeText.substr(m_currentNodeText.size() - 4) == ".res")) {
		wxMessageBox(_("Ve stromu projektu není vybrán žádný soubor k exportu!"), _("Upozornění"), wxOK | wxICON_WARNING, this);
		return;
	}

	fs::path editRoot = m_projectManager.GetCurrentProject().projectRoot / "Edit";
	fs::path editedPath = m_projectManager.GetEditedFilePath(m_currentRelativePath);
	fs::path sourcePath = fs::exists(editedPath) ? editedPath : (editRoot / m_currentRelativePath);

	if (!fs::exists(sourcePath) || fs::is_directory(sourcePath)) {
		wxMessageBox(_("Vybraná položka je složka nebo soubor na disku neexistuje!"), _("Upozornění"), wxOK | wxICON_WARNING, this);
		return;
	}

	wxString defaultName(sourcePath.filename().wstring());
	std::string ext = sourcePath.extension().string();
	wxString wildcard = ext.empty()
		? _("Všechny soubory (*.*)|*.*")
		: wxString::Format(_("Soubor (*%s)|*%s|Všechny soubory (*.*)|*.*"), ext, ext);

	wxFileDialog saveDlg(
		this,
		_("Exportovat vybraný soubor jako"),
		"",
		defaultName,
		wildcard,
		wxFD_SAVE | wxFD_OVERWRITE_PROMPT
	);

	if (saveDlg.ShowModal() == wxID_CANCEL) {
		TCtrl_ResTree->SetFocus();
		return;
	}

	fs::path destPath(saveDlg.GetPath().ToStdWstring());
	try {
		fs::copy_file(sourcePath, destPath, fs::copy_options::overwrite_existing);
		if (MS_StatusBar) {
			MS_StatusBar->SetStatusText(wxString::Format(_("Soubor '%s' byl úspěšně exportován."), defaultName));
		}
		wxMessageBox(_("Soubor byl úspěšně exportován!"), _("Úspěch"), wxOK | wxICON_INFORMATION, this);
	}
	catch (const std::exception& ex) {
		wxMessageBox(wxString::Format(_("Export souboru selhal:\n%s"), ex.what()), _("Chyba"), wxOK | wxICON_ERROR, this);
	}

	TCtrl_ResTree->SetFocus();
}

void CPal4DFrame::OnPackSoundRes(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Žádný projekt není načten!"), _("Chyba"), wxICON_ERROR);
		return;
	}

	const auto& proj = m_projectManager.GetCurrentProject();
	std::filesystem::path origRes = proj.projectRoot / "Edit" / "speech.res";
	std::filesystem::path editedDir = proj.projectRoot / "Edit" / "Edited";
	std::filesystem::path outRes = proj.projectRoot / "Final" / "speech.res";

	if (!std::filesystem::exists(origRes)) {
		wxMessageBox(_("Nebyl nalezen zdrojový speech.res ve složce Edit!"), _("Chyba"), wxICON_ERROR);
		return;
	}

	if (ResPacker::PackArchive(origRes, editedDir, outRes, proj.cdrIssue)) {
		wxMessageBox(_("Zvuková data byla úspěšně zabalena do složky Final!"), _("Úspěch"), wxICON_INFORMATION);
	}
	else {
		wxMessageBox(_("Při balení zvukových dat došlo k chybě!"), _("Chyba"), wxICON_ERROR);
	}
}

// Repacks all project .res archives and copies them (plus any edited videos) into the game directory, creating .bak backups on first overwrite.
bool CPal4DFrame::PerformPackAndCopy() {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Žádný projekt není načten!"), _("Chyba"), wxICON_ERROR);
		return false;
	}

	const auto& proj = m_projectManager.GetCurrentProject();
	fs::path gameDir = proj.gameDirectory;

	if (!fs::exists(gameDir)) {
		wxMessageBox(_("Složka s hrou neexistuje! Zkontrolujte nastavení projektu."), _("Chyba"), wxICON_ERROR);
		return false;
	}

	std::vector<std::string> targetFiles = { proj.primaryGameRes, "speech.res" };
	for (const auto& patchName : m_projectManager.GetPatchResFiles()) {
		targetFiles.push_back(patchName);
	}

	bool atLeastOnePacked = false;

	for (const auto& resName : targetFiles) {
		fs::path origRes = proj.projectRoot / "Edit" / resName;
		fs::path editedDir = proj.projectRoot / "Edit" / "Edited";
		fs::path finalRes = proj.projectRoot / "Final" / resName;

		fs::path gameRes = gameDir / resName;
		fs::path backupRes = gameDir / fs::path(resName).replace_extension(".bak");

		if (fs::exists(origRes)) {
			if (ResPacker::PackArchive(origRes, editedDir, finalRes, proj.cdrIssue)) {
				if (fs::exists(gameRes) && !fs::exists(backupRes)) {
					try {
						fs::copy_file(gameRes, backupRes, fs::copy_options::overwrite_existing);
					}
					catch (...) {}
				}

				try {
					fs::copy_file(finalRes, gameRes, fs::copy_options::overwrite_existing);
					atLeastOnePacked = true;
				}
				catch (...) {
					wxMessageBox(wxString::Format(_("Nepodařilo se nakopírovat %s do hry. Je hra aktuálně zapnutá?"), resName), _("Chyba zápisu"), wxICON_ERROR);
					return false;
				}
			}
		}
	}

	fs::path editedVideosDir = proj.projectRoot / "Edit" / "Edited" / "videos";
	if (fs::exists(editedVideosDir) && fs::is_directory(editedVideosDir)) {
		for (const auto& entry : fs::recursive_directory_iterator(editedVideosDir)) {
			if (!entry.is_regular_file()) continue;
			fs::path rel = fs::relative(entry.path(), editedVideosDir);
			fs::path gameVid = gameDir / "videos" / rel;
			fs::path backupVid = gameVid;
			backupVid.replace_extension(gameVid.extension().string() + ".bak");

			try {
				fs::create_directories(gameVid.parent_path());
				if (fs::exists(gameVid) && !fs::exists(backupVid)) {
					fs::copy_file(gameVid, backupVid, fs::copy_options::overwrite_existing);
				}
				fs::copy_file(entry.path(), gameVid, fs::copy_options::overwrite_existing);
				atLeastOnePacked = true;
			}
			catch (...) {
				wxMessageBox(wxString::Format(_("Nepodařilo se nakopírovat video %s do hry."), rel.string()), _("Chyba zápisu"), wxICON_ERROR);
				return false;
			}
		}
	}

	return atLeastOnePacked;
}

void CPal4DFrame::OnPackAndCopy(wxCommandEvent& event) {
	if (wxConfigBase::Get()->ReadBool("/Settings/AutoSaveCopy", true)) {
		if (m_activeEditor && m_activeEditor->IsDirty()) {
			bool saved = false;

			if (auto* tlkEd = dynamic_cast<TlkEditor*>(m_activeEditor)) saved = tlkEd->SilentSave();
			else if (auto* mnuEd = dynamic_cast<MnuEditor*>(m_activeEditor)) saved = mnuEd->SilentSave();
			else if (auto* txfEd = dynamic_cast<TxfEditor*>(m_activeEditor)) saved = txfEd->SilentSave();
			else if (auto* gidEd = dynamic_cast<GidEditor*>(m_activeEditor)) saved = gidEd->SilentSave();
			else if (auto* ftiEd = dynamic_cast<FtiEditor*>(m_activeEditor)) saved = ftiEd->SilentSave();
			else if (auto* pidEd = dynamic_cast<PidEditor*>(m_activeEditor)) saved = pidEd->SilentSave();
			else if (auto* defEd = dynamic_cast<DefEditor*>(m_activeEditor)) saved = defEd->SilentSave();
			else if (auto* paEd = dynamic_cast<PaEditor*>(m_activeEditor)) saved = paEd->SilentSave();
			else if (auto* levEd = dynamic_cast<LevEditor*>(m_activeEditor)) saved = levEd->SilentSave();
			else if (auto* itmEd = dynamic_cast<ItmEditor*>(m_activeEditor)) saved = itmEd->SilentSave();
			else if (auto* crsEd = dynamic_cast<CrsEditor*>(m_activeEditor)) saved = crsEd->SilentSave();
			else if (auto* cinEd = dynamic_cast<CinEditor*>(m_activeEditor)) saved = cinEd->SilentSave();
			else if (auto* iniEd = dynamic_cast<IniEditor*>(m_activeEditor)) saved = iniEd->SilentSave();
			else if (auto* dskEd = dynamic_cast<DskEditor*>(m_activeEditor)) saved = dskEd->SilentSave();
			else if (auto* pthEd = dynamic_cast<PthEditor*>(m_activeEditor)) saved = pthEd->SilentSave();
			else if (auto* cbxEd = dynamic_cast<CbxEditor*>(m_activeEditor)) saved = cbxEd->SilentSave();
			else if (auto* fltEd = dynamic_cast<FltEditor*>(m_activeEditor)) saved = fltEd->SilentSave();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) saved = sprEd->SilentSave();
			else if (auto* ansEd = dynamic_cast<AnsEditor*>(m_activeEditor)) saved = ansEd->SilentSave();
			else if (auto* layEd = dynamic_cast<LayEditor*>(m_activeEditor)) saved = layEd->SilentSave();
			else if (auto* aniEd = dynamic_cast<AniEditor*>(m_activeEditor)) saved = aniEd->SilentSave();
			else if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) saved = gfxEd->SilentSave();
			else if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) saved = romEd->SilentSave();
			else if (auto* audioEd = dynamic_cast<AudioEditor*>(m_activeEditor)) saved = audioEd->SilentSave();
			else if (auto* hEd = dynamic_cast<HEditor*>(m_activeEditor)) saved = hEd->SilentSave();
			else if (auto* vidEd = dynamic_cast<VideoEditor*>(m_activeEditor)) saved = vidEd->SilentSave();
			else saved = m_activeEditor->Save();

			if (saved) {
				if (MS_StatusBar) MS_StatusBar->SetStatusText("Auto-Save: Změny byly úspěšně uloženy.");
				wxString title = Txt_EditorTitle->GetLabel();
				if (title.EndsWith(" *")) Txt_EditorTitle->SetLabel(title.Left(title.Length() - 2));
			}
			else {
				wxMessageBox(_("Automatické uložení selhalo! Balení bylo přerušeno."), _("Chyba uložení"), wxICON_ERROR);
				TCtrl_ResTree->SetFocus();
				return;
			}
		}
	}

	if (PerformPackAndCopy()) {
		if (MS_StatusBar) MS_StatusBar->SetStatusText(_("Archivy byly zabaleny a nakopírovány do složky hry."));
		wxMessageBox(_("Všechny upravené archivy byly úspěšně zabaleny a nakopírovány do hry!"), _("Úspěch"), wxOK | wxICON_INFORMATION, this);
	}

	TCtrl_ResTree->SetFocus();
}

void CPal4DFrame::OnPackAndPlay(wxCommandEvent& event) {
	if (wxConfigBase::Get()->ReadBool("/Settings/AutoSaveCopyRun", true)) {
		if (m_activeEditor && m_activeEditor->IsDirty()) {
			bool saved = false;

			if (auto* tlkEd = dynamic_cast<TlkEditor*>(m_activeEditor)) saved = tlkEd->SilentSave();
			else if (auto* mnuEd = dynamic_cast<MnuEditor*>(m_activeEditor)) saved = mnuEd->SilentSave();
			else if (auto* txfEd = dynamic_cast<TxfEditor*>(m_activeEditor)) saved = txfEd->SilentSave();
			else if (auto* gidEd = dynamic_cast<GidEditor*>(m_activeEditor)) saved = gidEd->SilentSave();
			else if (auto* ftiEd = dynamic_cast<FtiEditor*>(m_activeEditor)) saved = ftiEd->SilentSave();
			else if (auto* pidEd = dynamic_cast<PidEditor*>(m_activeEditor)) saved = pidEd->SilentSave();
			else if (auto* defEd = dynamic_cast<DefEditor*>(m_activeEditor)) saved = defEd->SilentSave();
			else if (auto* paEd = dynamic_cast<PaEditor*>(m_activeEditor)) saved = paEd->SilentSave();
			else if (auto* levEd = dynamic_cast<LevEditor*>(m_activeEditor)) saved = levEd->SilentSave();
			else if (auto* itmEd = dynamic_cast<ItmEditor*>(m_activeEditor)) saved = itmEd->SilentSave();
			else if (auto* crsEd = dynamic_cast<CrsEditor*>(m_activeEditor)) saved = crsEd->SilentSave();
			else if (auto* cinEd = dynamic_cast<CinEditor*>(m_activeEditor)) saved = cinEd->SilentSave();
			else if (auto* iniEd = dynamic_cast<IniEditor*>(m_activeEditor)) saved = iniEd->SilentSave();
			else if (auto* dskEd = dynamic_cast<DskEditor*>(m_activeEditor)) saved = dskEd->SilentSave();
			else if (auto* pthEd = dynamic_cast<PthEditor*>(m_activeEditor)) saved = pthEd->SilentSave();
			else if (auto* cbxEd = dynamic_cast<CbxEditor*>(m_activeEditor)) saved = cbxEd->SilentSave();
			else if (auto* fltEd = dynamic_cast<FltEditor*>(m_activeEditor)) saved = fltEd->SilentSave();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) saved = sprEd->SilentSave();
			else if (auto* ansEd = dynamic_cast<AnsEditor*>(m_activeEditor)) saved = ansEd->SilentSave();
			else if (auto* layEd = dynamic_cast<LayEditor*>(m_activeEditor)) saved = layEd->SilentSave();
			else if (auto* aniEd = dynamic_cast<AniEditor*>(m_activeEditor)) saved = aniEd->SilentSave();
			else if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) saved = gfxEd->SilentSave();
			else if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) saved = romEd->SilentSave();
			else if (auto* audioEd = dynamic_cast<AudioEditor*>(m_activeEditor)) saved = audioEd->SilentSave();
			else if (auto* hEd = dynamic_cast<HEditor*>(m_activeEditor)) saved = hEd->SilentSave();
			else if (auto* vidEd = dynamic_cast<VideoEditor*>(m_activeEditor)) saved = vidEd->SilentSave();
			else saved = m_activeEditor->Save();

			if (saved) {
				if (MS_StatusBar) MS_StatusBar->SetStatusText("Auto-Save: Změny byly úspěšně uloženy.");
				wxString title = Txt_EditorTitle->GetLabel();
				if (title.EndsWith(" *")) Txt_EditorTitle->SetLabel(title.Left(title.Length() - 2));
			}
			else {
				wxMessageBox(_("Automatické uložení selhalo! Spuštění bylo přerušeno."), _("Chyba uložení"), wxICON_ERROR);
				TCtrl_ResTree->SetFocus();
				return;
			}
		}
	}

	if (PerformPackAndCopy()) {
		const auto& proj = m_projectManager.GetCurrentProject();
		std::filesystem::path exePath = proj.gameDirectory / proj.gameExeName;

		if (std::filesystem::exists(exePath)) {
#ifdef __WXMSW__
			wxString exeStr = exePath.wstring();
			wxString dirStr = proj.gameDirectory.wstring();

			HINSTANCE result = ShellExecute(
				NULL,
				L"runas",
				exeStr.c_str(),
				NULL,
				dirStr.c_str(),
				SW_SHOWNORMAL
			);

			if ((INT_PTR)result <= 32) {
				wxMessageBox(_("Spuštění hry selhalo nebo jste odmítli žádost o práva administrátora."), _("Spuštění zrušeno"), wxICON_WARNING);
			}
#else
			wxExecute("\"" + exePath.string() + "\"", wxEXEC_ASYNC);
#endif
		}
		else {
			wxMessageBox(wxString::Format(_("Ve složce hry nebyl nalezen spouštěcí soubor %s!"), proj.gameExeName), _("Chyba"), wxICON_ERROR);
		}
	}

	TCtrl_ResTree->SetFocus();
}

void CPal4DFrame::OnPlayGame(wxCommandEvent& event) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Žádný projekt není načten!"), _("Chyba"), wxICON_ERROR);
		TCtrl_ResTree->SetFocus();
		return;
	}

	const auto& proj = m_projectManager.GetCurrentProject();
	std::filesystem::path exePath = proj.gameDirectory / proj.gameExeName;

	if (std::filesystem::exists(exePath)) {
#ifdef __WXMSW__
		wxString exeStr = exePath.wstring();
		wxString dirStr = proj.gameDirectory.wstring();

		HINSTANCE result = ShellExecute(
			NULL,
			L"runas",
			exeStr.c_str(),
			NULL,
			dirStr.c_str(),
			SW_SHOWNORMAL
		);

		if ((INT_PTR)result <= 32) {
			wxMessageBox(_("Spuštění hry selhalo nebo jste odmítli žádost o práva administrátora."), _("Spuštění zrušeno"), wxICON_WARNING);
		}
#else
		wxExecute("\"" + exePath.string() + "\"", wxEXEC_ASYNC);
#endif
	}
	else {
		wxMessageBox(wxString::Format(_("Ve složce hry nebyl nalezen spouštěcí soubor %s!"), proj.gameExeName), _("Chyba"), wxICON_ERROR);
	}

	TCtrl_ResTree->SetFocus();
}

// Rebuilds the project resource tree from Exported-* archives, Videos, and any newly added files in Edit/Edited/.
void CPal4DFrame::RefreshProjectTree() {
	TCtrl_ResTree->DeleteAllItems();
	if (!m_projectManager.IsProjectLoaded()) return;

	const auto& proj = m_projectManager.GetCurrentProject();
	wxTreeItemId rootId = TCtrl_ResTree->AddRoot(proj.projectName);
	auto rootPath = proj.projectRoot;
	fs::path gameFolder = rootPath / ("Edit/Exported-" + proj.primaryGameRes);
	fs::path speechFolder = rootPath / "Edit/Exported-speech.res";
	fs::path editedFolder = rootPath / "Edit/Edited";

	wxTreeItemId gameNode, speechNode;

	if (fs::exists(gameFolder) && !fs::is_empty(gameFolder)) {
		gameNode = TCtrl_ResTree->AppendItem(rootId, proj.primaryGameRes);
		BuildTreeRecursively(gameNode, gameFolder);
	}
	if (fs::exists(speechFolder) && !fs::is_empty(speechFolder)) {
		speechNode = TCtrl_ResTree->AppendItem(rootId, "speech.res");
		BuildTreeRecursively(speechNode, speechFolder);
	}

	// Attach all extracted patch*.res archives below speech.res
	for (const auto& patchName : m_projectManager.GetPatchResFiles()) {
		fs::path patchFolder = rootPath / ("Edit/Exported-" + patchName);
		if (fs::exists(patchFolder) && !fs::is_empty(patchFolder)) {
			wxTreeItemId patchNode = TCtrl_ResTree->AppendItem(rootId, patchName);
			BuildTreeRecursively(patchNode, patchFolder);
		}
	}

	wxTreeItemId videosNode;
	fs::path videosFolder = rootPath / "Edit/Videos";
	if (fs::exists(videosFolder) && !fs::is_empty(videosFolder)) {
		videosNode = TCtrl_ResTree->AppendItem(rootId, "videos");
		BuildTreeRecursively(videosNode, videosFolder);
	}

	// Merge newly added files from Edit/Edited/ into the tree without modifying Exported-*
	if (fs::exists(editedFolder) && fs::is_directory(editedFolder)) {
		auto findChildCaseInsensitive = [this](wxTreeItemId parent, const std::string& name) -> wxTreeItemId {
			std::string lowerTarget = name;
			std::transform(lowerTarget.begin(), lowerTarget.end(), lowerTarget.begin(), ::tolower);
			wxTreeItemIdValue cookie;
			wxTreeItemId child = TCtrl_ResTree->GetFirstChild(parent, cookie);
			while (child.IsOk()) {
				std::string cur = TCtrl_ResTree->GetItemText(child).ToStdString();
				std::transform(cur.begin(), cur.end(), cur.begin(), ::tolower);
				if (cur == lowerTarget) return child;
				child = TCtrl_ResTree->GetNextChild(parent, cookie);
			}
			return wxTreeItemId();
			};

		for (const auto& entry : fs::recursive_directory_iterator(editedFolder)) {
			if (!entry.is_regular_file()) continue;

			fs::path relPath = fs::relative(entry.path(), editedFolder);
			std::string lowerRel = relPath.generic_string();
			std::transform(lowerRel.begin(), lowerRel.end(), lowerRel.begin(), ::tolower);

			bool isSpeech = (lowerRel.rfind("music/", 0) == 0 || lowerRel.rfind("dabing/", 0) == 0);
			bool isVideo = (lowerRel.rfind("videos/", 0) == 0);
			wxTreeItemId curParent = isVideo ? videosNode : (isSpeech ? speechNode : gameNode);
			if (!curParent.IsOk()) continue;

			fs::path iterateRel = isVideo ? fs::relative(relPath, "videos") : relPath;
			for (const auto& part : iterateRel) {
				std::string partStr = part.string();
				wxTreeItemId existing = findChildCaseInsensitive(curParent, partStr);
				if (existing.IsOk()) curParent = existing;
				else curParent = TCtrl_ResTree->AppendItem(curParent, partStr);
			}
		}
	}

	TCtrl_ResTree->Expand(rootId);
}

void CPal4DFrame::ProcessExtraction(const std::string& resFileName, const std::string& exportFolderName) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Nejprve musíte vytvořit nebo otevřít projekt!"), _("Chyba"), wxOK | wxICON_WARNING, this);
		return;
	}
	auto rootPath = m_projectManager.GetCurrentProject().projectRoot;
	fs::path resFile = rootPath / "Edit" / resFileName;
	fs::path exportFolder = rootPath / "Edit" / exportFolderName;

	if (!fs::exists(resFile)) {
		wxMessageBox(wxString::Format(_("Soubor %s nebyl nalezen ve složce Edit!"), resFileName), _("Chyba"), wxOK | wxICON_ERROR, this);
		return;
	}
	if (!fs::is_empty(exportFolder)) return;

	MS_StatusBar->SetStatusText(wxString::Format("Rozbaluji %s...", resFileName));
	if (ResExtractor::ExtractArchive(resFile, exportFolder)) {
		m_projectManager.RegisterExtractedFiles(resFileName, exportFolder);
		wxMessageBox(wxString::Format(_("Soubor %s byl úspěšně rozbalen!"), resFileName), _("Úspěch"), wxOK | wxICON_INFORMATION, this);
		MS_StatusBar->SetStatusText("Rozbalování dokončeno.");
		RefreshProjectTree();
	}
	else {
		wxMessageBox(wxString::Format(_("Chyba při extrakci %s!"), resFileName), _("Chyba"), wxOK | wxICON_ERROR, this);
		MS_StatusBar->SetStatusText("Chyba rozbalování.");
	}
}

// === EVENT HANDLERS ===

void CPal4DFrame::OnWelcomeLinkClick(wxTextUrlEvent& event) {
	wxString url = event.GetString();
	CallAfter([this, url]() {
		wxCommandEvent dummyEvent;
		if (url == "new_project") OnNewProject(dummyEvent);
		else if (url == "open_project") OnOpenProject(dummyEvent);
		});
}

void CPal4DFrame::OnOpenHistory(wxCommandEvent& event) {
	if (NB_ToolsNotebook) {
		int histIdx = -1;
		for (size_t i = 0; i < NB_ToolsNotebook->GetPageCount(); i++) {
			if (NB_ToolsNotebook->GetPage(i) == WP_HistoryPagePanel) { histIdx = i; break; }
		}

		if (histIdx != -1) {
			NB_ToolsNotebook->SetSelection((NB_ToolsNotebook->GetSelection() == histIdx) ? 0 : histIdx);
		}
	}
}

// Routes tree selection to FolderView or the matching format editor, checking for patch*.res overrides first.
void CPal4DFrame::OnTreeItemSelected(wxTreeEvent& event) {
	wxTreeItemId itemId = event.GetItem();
	if (!itemId.IsOk()) return;

	m_currentNodeText = TCtrl_ResTree->GetItemText(itemId).ToStdString();
	auto rootPath = m_projectManager.GetCurrentProject().projectRoot;
	m_currentRelativePath = GetFullPathFromTreeItem(itemId);

	if (LCtrl_ContentBrowser) {
		LCtrl_ContentBrowser->DeleteAllItems();
		LCtrl_ContentBrowser->AssignImageList(nullptr, wxIMAGE_LIST_NORMAL);
	}

	fs::path fullDiskPath = (itemId == TCtrl_ResTree->GetRootItem())
		? (rootPath / "Edit")
		: (rootPath / "Edit" / m_currentRelativePath);

	if (itemId == TCtrl_ResTree->GetRootItem() ||
		m_currentNodeText == "cdromek.res" ||
		m_currentNodeText == "speech.res" ||
		m_currentNodeText == "videos" ||
		fs::is_directory(fullDiskPath))
	{
		ShowFolderView(itemId, fullDiskPath);
		return;
	}

	// Offer to jump to the newer version if this file is overridden inside a patch*.res archive
	if (m_currentRelativePath.rfind("Exported-patch", 0) != 0 && m_currentRelativePath.rfind("Exported-", 0) == 0) {
		size_t slash = m_currentRelativePath.find('/');
		if (slash != std::string::npos) {
			std::string innerPath = m_currentRelativePath.substr(slash + 1);
			auto patches = m_projectManager.GetPatchResFiles();
			for (auto it = patches.rbegin(); it != patches.rend(); ++it) {
				std::string patchRel = "Exported-" + *it + "/" + innerPath;
				if (fs::exists(rootPath / "Edit" / patchRel)) {
					int ans = wxMessageBox(
						wxString::Format(L"Tento soubor je ve hře přepsán novější verzí v archivu '%s'!\n\nChcete se přepnout přímo na verzi z patche?", *it),
						L"Nalezena novější verze v patchi",
						wxYES_NO | wxICON_INFORMATION,
						this
					);
					if (ans == wxYES) {
						wxTreeItemId patchNode = FindTreeItemByPath(TCtrl_ResTree->GetRootItem(), patchRel);
						if (patchNode.IsOk()) {
							CallAfter([this, patchNode]() {
								TCtrl_ResTree->SelectItem(patchNode);
								TCtrl_ResTree->EnsureVisible(patchNode);
								});
							return;
						}
					}
					break;
				}
			}
		}
	}

	if (!m_currentRelativePath.empty()) {
		m_projectManager.SetLastOpenedFile(m_currentRelativePath);
	}

	wxString newTitle;
	int targetPage = GetEditorPageIndex(m_currentNodeText, newTitle);

	bool showCB = true;
	switch (targetPage) {
	case 0:  // Welcome
	case 3:  // CBX
	case 5:  // PTH
	case 7:  // FLT
	case 8:  // ANS
	case 11: // TLK
	case 13: // DSK
	case 16: // DEF
	case 17: // PID
	case 18: // FTI
	case 19: // GID
	case 20: // TXF
	case 21: // CIN
	case 22: // INI
	case 24: // Sound
	case 27: // H
		showCB = false;
		break;
	default:
		showCB = true;
		break;
	}
	SetContentBrowserVisible(showCB);

	SB_EditorWindowBook->SetSelection(targetPage);
	Txt_EditorTitle->SetLabel("Editor - " + newTitle);

	// Lazily apply SVG icon theme to the target editor's toolbar (runs once per toolbar)
	switch (targetPage) {
	case 1:  ApplyThemeToToolbar(ROMTB_RomToolbar); break;
	case 2:  ApplyThemeToToolbar(GFXTB_GfxToolbar); break;
	case 3:  ApplyThemeToToolbar(CBXTB_CbxToolbar); break;
	case 4:  ApplyThemeToToolbar(ANITB_AniToolbar); break;
	case 5:  ApplyThemeToToolbar(PTHTB_PthToolbar); break;
	case 6:  ApplyThemeToToolbar(SPRTB_SprToolbar); break;
	case 7:  ApplyThemeToToolbar(FLTTB_FltToolbar); break;
	case 8:  ApplyThemeToToolbar(ANSTB_AnsToolbar); break;
	case 9:  ApplyThemeToToolbar(PATB_PaToolbar); break;
	case 10: ApplyThemeToToolbar(LEVTB_LevToolbar); break;
	case 11: ApplyThemeToToolbar(TLKTB_TlkToolbar); break;
	case 12: ApplyThemeToToolbar(LAYTB_LayToolbar); break;
	case 13: ApplyThemeToToolbar(DSKTB_DskToolbar); break;
	case 14: ApplyThemeToToolbar(ITMTB_ItmToolbar); break;
	case 15: ApplyThemeToToolbar(MNUTB_MnuToolbar); break;
	case 16: ApplyThemeToToolbar(DEFTB_DefToolbar); break;
	case 17: ApplyThemeToToolbar(PIDTB_PidToolbar); break;
	case 18: ApplyThemeToToolbar(FTITB_FtiToolbar); break;
	case 19: ApplyThemeToToolbar(GIDTB_GidToolbar); break;
	case 20: ApplyThemeToToolbar(TXFTB_Toolbar); break;
	case 21: ApplyThemeToToolbar(CINTB_CinToolbar); break;
	case 22: ApplyThemeToToolbar(INITB_IniToolbar); break;
	case 23: ApplyThemeToToolbar(CRSTB_CrsToolbar); break;
	case 24: ApplyThemeToToolbar(SNDTB_SoundToolbar); break;
	case 25: ApplyThemeToToolbar(VIDTB_Toolbar); break;
	case 27: ApplyThemeToToolbar(HTB_HToolbar); break;
	default: break;
	}

	if (Txt_CBTitle) {
		if (targetPage == 12) Txt_CBTitle->SetLabel(_("Seznam spritů"));
		else if (targetPage == 25) Txt_CBTitle->SetLabel(_("Media Pool"));
		else Txt_CBTitle->SetLabel(_("Obsah gfx"));
	}

	// Auto-filter History tab to the active editor module
	wxString targetModule = newTitle + " Editor";
	int choiceIdx = ChC_HIStoryFilter->FindString(targetModule);
	if (choiceIdx == wxNOT_FOUND) {
		choiceIdx = ChC_HIStoryFilter->Append(targetModule);
	}
	ChC_HIStoryFilter->SetSelection(choiceIdx);
	m_historyFilter = targetModule;
	RefreshHistoryList();

	if (m_activeEditor) {
		m_activeEditor->Clear();
		m_activeEditor = nullptr;
	}

	if (NB_ToolsNotebook) NB_ToolsNotebook->SetSelection(0);

	wxWindowUpdateLocker lockTools(WP_ToolPagePanel);
	GP_PropertiesGrid->Clear();

	if (IEditorBase* ed = GetOrCreateEditor(targetPage)) {
		m_activeEditor = ed;
		m_activeEditor->LoadFile(m_currentRelativePath, rootPath / "Edit");

		GP_PropertiesGrid->Clear();
		m_activeEditor->BuildPropertyGrid(GP_PropertiesGrid);

		if (targetPage == 0) {
			ShowToolsTab(false);
			UpdateWelcomePropertyGrid();
		}
		else if (targetPage == 1) {
			ShowToolsTab(true);
			if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) romEd->ShowTools();
		}
		else if (targetPage == 2) {
			ShowToolsTab(true);
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ShowTools();
		}
		else if (targetPage == 3) {
			ShowToolsTab(true);
			if (auto* cbxEd = dynamic_cast<CbxEditor*>(m_activeEditor)) cbxEd->ShowTools();
		}
		else if (targetPage == 5) {
			ShowToolsTab(true);
			if (auto* pthEd = dynamic_cast<PthEditor*>(m_activeEditor)) pthEd->ShowTools();
		}
		else if (targetPage == 6) {
			ShowToolsTab(true);
			if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->ShowTools();
		}
		else if (targetPage == 7) {
			ShowToolsTab(true);
			if (auto* fltEd = dynamic_cast<FltEditor*>(m_activeEditor)) fltEd->ShowTools();
		}
		else if (targetPage == 8) {
			ShowToolsTab(true);
			if (auto* ansEd = dynamic_cast<AnsEditor*>(m_activeEditor)) ansEd->ShowTools();
		}
		else if (targetPage == 10) {
			ShowToolsTab(true);
			if (auto* levEd = dynamic_cast<LevEditor*>(m_activeEditor)) levEd->ShowTools();
		}
		else if (targetPage == 12) {
			ShowToolsTab(true);
			if (auto* layEd = dynamic_cast<LayEditor*>(m_activeEditor)) layEd->ShowTools();
		}
		else if (targetPage == 13) {
			ShowToolsTab(true);
			if (auto* dskEd = dynamic_cast<DskEditor*>(m_activeEditor)) dskEd->ShowTools();
		}
		else if (targetPage == 15) {
			ShowToolsTab(true);
			if (auto* mnuEd = dynamic_cast<MnuEditor*>(m_activeEditor)) mnuEd->ShowTools();
		}
		else if (targetPage == 25) {
			ShowToolsTab(true);
			if (auto* vidEd = dynamic_cast<VideoEditor*>(m_activeEditor)) vidEd->ShowTools();
		}
		else {
			if (m_editors.count(1)) dynamic_cast<RomEditor*>(m_editors[1])->HideTools();
			if (m_editors.count(2)) dynamic_cast<GfxEditor*>(m_editors[2])->HideTools();
			if (m_editors.count(3)) dynamic_cast<CbxEditor*>(m_editors[3])->HideTools();
			if (m_editors.count(5)) dynamic_cast<PthEditor*>(m_editors[5])->HideTools();
			if (m_editors.count(6)) dynamic_cast<SprEditor*>(m_editors[6])->HideTools();
			if (m_editors.count(7)) dynamic_cast<FltEditor*>(m_editors[7])->HideTools();
			if (m_editors.count(8)) dynamic_cast<AnsEditor*>(m_editors[8])->HideTools();
			if (m_editors.count(10)) dynamic_cast<LevEditor*>(m_editors[10])->HideTools();
			if (m_editors.count(12)) dynamic_cast<LayEditor*>(m_editors[12])->HideTools();
			if (m_editors.count(13)) dynamic_cast<DskEditor*>(m_editors[13])->HideTools();
			if (m_editors.count(15)) dynamic_cast<MnuEditor*>(m_editors[15])->HideTools();
			if (m_editors.count(25)) dynamic_cast<VideoEditor*>(m_editors[25])->HideTools();

			if (ScrlWin_ToolsPanel) {
				wxSizer* sizer = ScrlWin_ToolsPanel->GetSizer();
				if (sizer) sizer->Clear(false);
			}
			ShowToolsTab(false);
		}

		if (targetPage == 1 && ROMTB_RomToolbar && m_romCanvas) {
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_BCK, m_romCanvas->GetLayerVisibility(0));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_LAY, m_romCanvas->GetLayerVisibility(1));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_SPR, m_romCanvas->GetLayerVisibility(2));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_CBX, m_romCanvas->GetLayerVisibility(3));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_PTH, m_romCanvas->GetLayerVisibility(4));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_ANS, m_romCanvas->GetLayerVisibility(5));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_FLT, m_romCanvas->GetLayerVisibility(6));
			ROMTB_RomToolbar->ToggleTool(wxID_ROM_SHOW_COLL_LIST, m_polySidebar->IsShown());
			ROMTB_RomToolbar->ToggleTool(wxID_SHOW_PTH_POLYGONS, m_pathSidebar->IsShown());
		}
	}
}

void CPal4DFrame::OnTreeItemChanging(wxTreeEvent& event) {
	if (m_activeEditor && m_activeEditor->IsDirty()) {
		int answer = wxMessageBox(
			_("Existují neuložené změny.\n\nChcete načíst jiný soubor a zahodit úpravy? (Pro uložení zrušte akci a stiskněte CTRL+S)"),
			_("Neuložené změny"), wxYES_NO | wxICON_WARNING | wxNO_DEFAULT, this);

		if (answer != wxYES) {
			event.Veto();
			return;
		}
	}
	event.Skip();
}

void CPal4DFrame::OnListItemSelected(wxListEvent& event) {
	if (m_activeEditor) {
		m_activeEditor->OnListItemSelected(event.GetIndex());
	}
}

void CPal4DFrame::OnOpenProject(wxCommandEvent& event) {
	wxFileDialog openFileDialog(this, _("Otevřít"), "", "", "Projekt CPal4D (*.cp4db)|*.cp4db", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (openFileDialog.ShowModal() == wxID_CANCEL) return;

	LoadProjectFromPath(openFileDialog.GetPath().ToStdString());
}

void CPal4DFrame::OnNewProject(wxCommandEvent& event) {
	NewProjectDialog dialog(this);
	if (dialog.ShowModal() == wxID_OK) {
		std::string projName = dialog.GetProjectName();

		if (m_projectManager.CreateNewProject(projName, dialog.GetProjectFolder(), dialog.GetGameFolder(), dialog.GetCDRIssue(), dialog.IsRomanian())) {
			AddRecentProject((m_projectManager.GetCurrentProject().projectRoot / (projName + ".cp4db")).string());

			wxMessageBox(wxString::Format(_("Projekt '%s' byl úspěšně vytvořen!"), projName), _("Úspěch"), wxOK | wxICON_INFORMATION, this);
			MS_StatusBar->SetStatusText(wxString::Format("Načtený projekt: %s", projName));

			{
				wxWindowUpdateLocker lock(this);
				SetWelcomeMode(false);
				RefreshProjectTree();

				if (m_activeEditor) m_activeEditor->Clear();
				m_activeEditor = nullptr;

				LCtrl_ContentBrowser->DeleteAllItems();
				GP_PropertiesGrid->Clear();
				SB_EditorWindowBook->SetSelection(0);
				Txt_EditorTitle->SetLabel(_("Editor - Vítejte"));
				UpdateWelcomePropertyGrid();
				this->Layout();
			}

			TCtrl_ResTree->SetFocus();
		}
	}
}

// === PLAYBACK-LOCKED TOOLBAR SYNC ===

void CPal4DFrame::UpdateAudioUI() {
	if (!m_soundCanvas || !SNDTB_SoundToolbar) return;

	bool isPlaying = m_soundCanvas->IsPlaying();
	SNDTB_SoundToolbar->ToggleTool(wxID_PLAYSND, isPlaying);

	bool canEdit = !isPlaying;
	SNDTB_SoundToolbar->EnableTool(wxID_CUTAUDIOSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_COPYSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_PASTESND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_ADDTRACKSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_REMOVETRACK, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_VOIDSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_FADEINSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_FADEOUTSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_EXPORTSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_IMPORTSND, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_SNDTREVERTCHANGES, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_SNDTSAVE, canEdit);
	SNDTB_SoundToolbar->EnableTool(wxID_SPECTROGRAMSND, canEdit);
	SNDTB_SoundToolbar->Realize();
}

void CPal4DFrame::UpdatePaUI() {
	if (!m_paCanvas || !PATB_PaToolbar) return;

	bool isPlaying = m_paCanvas->IsPlaying();
	PATB_PaToolbar->EnableTool(wxID_PATPLAYANIM, !isPlaying);
	PATB_PaToolbar->EnableTool(wxID_PATPAUSEANIM, isPlaying);

	bool canEdit = !isPlaying;
	PATB_PaToolbar->EnableTool(wxID_PATADDFRAME, canEdit);
	PATB_PaToolbar->EnableTool(wxID_PATREMOVEFRAME, canEdit);
	PATB_PaToolbar->EnableTool(wxID_PATEDITFRAMES, canEdit);
	PATB_PaToolbar->EnableTool(wxID_PATBULKEDITFRAMES, canEdit);
	PATB_PaToolbar->EnableTool(wxID_PATREVERTCHANGES, canEdit);
	PATB_PaToolbar->EnableTool(wxID_PATSAVE, canEdit);
	PATB_PaToolbar->Realize();
}

void CPal4DFrame::UpdateAniUI() {
	if (!m_aniCanvas || !ANITB_AniToolbar) return;

	bool isPlaying = m_aniCanvas->IsPlaying();
	ANITB_AniToolbar->EnableTool(wxID_ANI_PLAY, !isPlaying);
	ANITB_AniToolbar->EnableTool(wxID_ANI_PAUSE, isPlaying);

	bool canEdit = !isPlaying;
	ANITB_AniToolbar->EnableTool(wxID_ANITADDFRAME, canEdit);
	ANITB_AniToolbar->EnableTool(wxID_ANITREMOVEFRAME, canEdit);
	ANITB_AniToolbar->EnableTool(wxID_ANITEDITFRAMES, canEdit);
	ANITB_AniToolbar->EnableTool(wxID_ANITBULKEDITFRAMES, canEdit);
	ANITB_AniToolbar->EnableTool(wxID_ANITREVERTCHANGES, canEdit);
	ANITB_AniToolbar->EnableTool(wxID_ANITSAVE, canEdit);
	ANITB_AniToolbar->Realize();
}

// === GLOBAL KEYBOARD SHORTCUT ROUTER ===

void CPal4DFrame::OnGlobalKeyDown(wxKeyEvent& event) {
	wxWindow* focused = wxWindow::FindFocus();
	wxString className = focused ? focused->GetClassInfo()->GetClassName() : wxEmptyString;
	bool isCtrlDown = event.ControlDown();
	bool isAltDown = event.AltDown();
	int keyCode = event.GetKeyCode();

	if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_F1) {
		OpenContextHelp();
		return;
	}

	// 1. Protect native text/list/grid input shortcuts unless explicitly whitelisted
	if (focused && (className.Contains("Text") || className.Contains("Edit") || className.Contains("ComboBox") || className.Contains("Grid") || className.Contains("List"))) {
		bool isAllowedShortcut = (isCtrlDown && (
			keyCode == 's' || keyCode == 'S' ||
			keyCode == 'e' || keyCode == 'E' ||
			keyCode == 'd' || keyCode == 'D' ||
			keyCode == 'n' || keyCode == 'N' ||
			keyCode == 'j' || keyCode == 'J' ||
			keyCode == 't' || keyCode == 'T' ||
			keyCode == 'r' || keyCode == 'R' ||
			keyCode == 'g' || keyCode == 'G' ||
			keyCode == 'F' || keyCode == 'f' ||
			keyCode == 'm' || keyCode == 'M')) ||
			(keyCode == WXK_ESCAPE) || (keyCode == WXK_F11);

		if (className.Contains("List") || className.Contains("Grid")) {
			if (isCtrlDown && (keyCode == 'z' || keyCode == 'Z' || keyCode == 'y' || keyCode == 'Y' || keyCode == 'g' || keyCode == 'G' || keyCode == 'p' || keyCode == 'P' || keyCode == 'l' || keyCode == 'L')) isAllowedShortcut = true;

			if (isCtrlDown && event.ShiftDown() && (keyCode == 'I' || keyCode == 'i' || keyCode == 'T' || keyCode == 't')) isAllowedShortcut = true;
			if (isCtrlDown && isAltDown && !event.ShiftDown() && (keyCode == 'T' || keyCode == 't')) isAllowedShortcut = true;

			if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
				if (keyCode == WXK_DELETE ||
					keyCode == 'v' || keyCode == 'V' ||
					keyCode == 'q' || keyCode == 'Q' ||
					keyCode == 'w' || keyCode == 'W' ||
					keyCode == 'e' || keyCode == 'E' ||
					keyCode == 'm' || keyCode == 'M' ||
					keyCode == 'b' || keyCode == 'B' ||
					keyCode == 'j' || keyCode == 'J' ||
					keyCode == 's' || keyCode == 'S' ||
					keyCode == 'i' || keyCode == 'I' ||
					keyCode == 'g' || keyCode == 'G' ||
					keyCode == 'F' || keyCode == 'f' ||
					keyCode == 'p' || keyCode == 'P' ||
					keyCode == 'a' || keyCode == 'A' ||
					keyCode == 'o' || keyCode == 'O' ||
					keyCode == 'd' || keyCode == 'D' ||
					keyCode == 'l' || keyCode == 'L') {
					isAllowedShortcut = true;
				}
			}
			if (!isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == WXK_DELETE || keyCode == WXK_NUMPAD_DELETE)) {
				isAllowedShortcut = true;
			}
		}

		if (!isAllowedShortcut) {
			event.Skip();
			return;
		}
	}

	// 2. Prevent TreeCtrl letter-jump from stealing single-key editor shortcuts
	if (className.Contains("TreeCtrl")) {
		if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
			if (keyCode == 'V' || keyCode == 'v' || keyCode == 'Q' || keyCode == 'q' ||
				keyCode == 'W' || keyCode == 'w' || keyCode == 'E' || keyCode == 'e' ||
				keyCode == 'R' || keyCode == 'r' || keyCode == 'G' || keyCode == 'g' ||
				keyCode == 'M' || keyCode == 'm' || keyCode == 'T' || keyCode == 't' ||
				keyCode == 'I' || keyCode == 'i' || keyCode == 'B' || keyCode == 'b' ||
				keyCode == 'J' || keyCode == 'j' || keyCode == 'S' || keyCode == 's' ||
				keyCode == 'p' || keyCode == 'P' || keyCode == 'l' || keyCode == 'L' ||
				keyCode == 'F' || keyCode == 'f' || keyCode == WXK_SPACE) {
				// Pass through to editor shortcuts below
			}
			else {
				event.Skip();
				return;
			}
		}
	}

	// Quick-open recent projects on Welcome screen (Ctrl+F1 .. Ctrl+F12)
	if (!m_projectManager.IsProjectLoaded() && SB_EditorWindowBook->GetSelection() == 0) {
		if (isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode >= WXK_F1 && keyCode <= WXK_F12) {
			size_t idx = static_cast<size_t>(keyCode - WXK_F1);
			auto recents = GetRecentProjects();
			if (idx < recents.size()) {
				CallAfter([this, path = recents[idx]]() { LoadProjectFromPath(path); });
				return;
			}
		}
	}

	// === RAW VIEWER SHORTCUTS (Page 26) ===
	if (SB_EditorWindowBook->GetSelection() == 26 && m_rawCanvas) {
		if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
			if (keyCode == 'C' || keyCode == 'c') { m_rawCanvas->ToggleColors(); return; }
			if (keyCode == 'P' || keyCode == 'p') { m_rawCanvas->ToggleHidePadding(); return; }
			if (keyCode == 'T' || keyCode == 't') { m_rawCanvas->ToggleTranslated(); return; }
			if (keyCode == 'O' || keyCode == 'o') { m_rawCanvas->ToggleOffsetBar(); return; }
			if (keyCode == 'H' || keyCode == 'h') { m_rawCanvas->SetHexMode(true); return; }
			if (keyCode == 'R' || keyCode == 'r') { m_rawCanvas->SetHexMode(false); return; }
			if (keyCode == WXK_ESCAPE) { CloseRawView(); return; }
		}
	}

	// 'F': Center camera on active minigame player in ROM Editor
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && !isCtrlDown && !isAltDown && !event.ShiftDown()) {
		if (keyCode == 'F' || keyCode == 'f') {
			m_romCanvas->FocusOnActiveMinigamePlayer();
			return;
		}
	}

	// === 2.0 MINIGAME ASSEMBLY 0 (PACMAN) SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMga0EditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga0 = romEd->GetMga0Editor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { mga0->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { mga0->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { mga0->SetToolMode(2); return; }
					if (keyCode == 'G' || keyCode == 'g') { mga0->SetToolMode(3); return; }
					if (keyCode == 'M' || keyCode == 'm') { mga0->SetToolMode(4); return; }
					if (keyCode == 'I' || keyCode == 'i') { mga0->SetToolMode(5); return; }
					if (keyCode == 'P' || keyCode == 'p') { mga0->SetToolMode(6); return; }
					if (keyCode == 'L' || keyCode == 'l') { mga0->ToggleLinkTeleportTool(); return; }
					if (keyCode == WXK_DELETE) { mga0->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { mga0->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga0->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga0->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mga0->RevertChanges(); return; }
			}
		}
	}

	// === 2A. MINIGAME ASSEMBLY 1 SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMga1EditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga1 = romEd->GetMga1Editor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { mga1->SetToolMode(0); return; } // Select
					if (keyCode == 'B' || keyCode == 'b') { mga1->SetToolMode(1); return; } // Brush
					if (keyCode == 'E' || keyCode == 'e') { mga1->SetToolMode(2); return; } // Erase
					if (keyCode == 'G' || keyCode == 'g') { mga1->SetToolMode(3); return; } // Fill
					if (keyCode == 'M' || keyCode == 'm') { mga1->SetToolMode(4); return; } // Rectangle
					if (keyCode == 'I' || keyCode == 'i') { mga1->SetToolMode(5); return; } // Eyedropper
					if (keyCode == 'P' || keyCode == 'p') { mga1->SetToolMode(6); return; } // Place entity
					if (keyCode == 'L' || keyCode == 'l') { mga1->ToggleDrawPathTool(); return; } // Draw path (wayXX)
					if (keyCode == WXK_DELETE) { mga1->DeleteSelectedEntity(); return; }
					if (keyCode == WXK_ESCAPE) { mga1->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga1->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga1->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mga1->RevertChanges(); return; }
			}
		}
	}

	// === 2B. MINIGAME ASSEMBLY 2 SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMga2EditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga2 = romEd->GetMga2Editor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { mga2->SetToolMode(0); return; } // Select
					if (keyCode == 'B' || keyCode == 'b') { mga2->SetToolMode(1); return; } // Brush
					if (keyCode == 'E' || keyCode == 'e') { mga2->SetToolMode(2); return; } // Erase
					if (keyCode == 'G' || keyCode == 'g') { mga2->SetToolMode(3); return; } // Fill
					if (keyCode == 'M' || keyCode == 'm') { mga2->SetToolMode(4); return; } // Rectangle
					if (keyCode == 'I' || keyCode == 'i') { mga2->SetToolMode(5); return; } // Eyedropper
					if (keyCode == 'P' || keyCode == 'p') { mga2->SetToolMode(6); return; } // Place entity
					if (keyCode == WXK_DELETE) { mga2->DeleteSelectedEntity(); return; }
					if (keyCode == WXK_ESCAPE) { mga2->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga2->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga2->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mga2->RevertChanges(); return; }
			}
		}
	}

	// === 2C. MINIGAME ASSEMBLY 3 SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMga3EditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mga3 = romEd->GetMga3Editor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { mga3->SetToolMode(0); return; } // Select
					if (keyCode == 'B' || keyCode == 'b') { mga3->SetToolMode(1); return; } // Brush
					if (keyCode == 'E' || keyCode == 'e') { mga3->SetToolMode(2); return; } // Erase
					if (keyCode == 'G' || keyCode == 'g') { mga3->SetToolMode(3); return; } // Fill
					if (keyCode == 'M' || keyCode == 'm') { mga3->SetToolMode(4); return; } // Rectangle
					if (keyCode == 'I' || keyCode == 'i') { mga3->SetToolMode(5); return; } // Eyedropper
					if (keyCode == 'P' || keyCode == 'p') { mga3->SetToolMode(6); return; } // Place entity
					if (keyCode == 'L' || keyCode == 'l') { mga3->ToggleLinkObjectsTool(); return; } // Toggle object-linking mode
					if ((keyCode == 'T' || keyCode == 't') && mga3->AreSubLinkToolsEnabled()) {
						mga3->ToggleSubLinkMode(8); return; // T = Link Entities (Target > AND)
					}
					if ((keyCode == 'A' || keyCode == 'a') && mga3->AreSubLinkToolsEnabled()) {
						mga3->ToggleSubLinkMode(9); return; // A = Link AND Blocks (AND > Door/Laser)
					}
					if (keyCode == WXK_ESCAPE) { mga3->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga3->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mga3->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mga3->RevertChanges(); return; }
			}
		}
	}

	// === 2D. ATOMIX MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsAtomixEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* atx = romEd->GetAtomixEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { atx->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { atx->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { atx->SetToolMode(2); return; }
					if (keyCode == 'G' || keyCode == 'g') { atx->SetToolMode(3); return; }
					if (keyCode == 'M' || keyCode == 'm') { atx->SetToolMode(4); return; }
					if (keyCode == 'I' || keyCode == 'i') { atx->SetToolMode(5); return; }
					if (keyCode == 'A' || keyCode == 'a') { atx->SetToolMode(6); return; } // Place atom (A)
					if (keyCode == 'L' || keyCode == 'l') { atx->ToggleLinkAtomsTool(); return; }
					if (keyCode == WXK_DELETE) { atx->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { atx->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { atx->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { atx->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { atx->RevertChanges(); return; }
			}
		}
	}

	// === 2E. LOCO MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsLocoEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* loco = romEd->GetLocoEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { loco->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { loco->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { loco->SetToolMode(2); return; }
					if (keyCode == 'G' || keyCode == 'g') { loco->SetToolMode(3); return; }
					if (keyCode == 'M' || keyCode == 'm') { loco->SetToolMode(4); return; }
					if (keyCode == 'I' || keyCode == 'i') { loco->SetToolMode(5); return; }
					if (keyCode == WXK_DELETE) { loco->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { loco->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { loco->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { loco->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { loco->RevertChanges(); return; }
			}
		}
	}

	// === 2F. UGH MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsUghEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* ugh = romEd->GetUghEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { ugh->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { ugh->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { ugh->SetToolMode(2); return; }
					if (keyCode == 'G' || keyCode == 'g') { ugh->SetToolMode(3); return; }
					if (keyCode == 'M' || keyCode == 'm') { ugh->SetToolMode(4); return; }
					if (keyCode == 'I' || keyCode == 'i') { ugh->SetToolMode(5); return; }
					if (keyCode == 'U' || keyCode == 'u') { ugh->SetToolMode(6); return; }
					if (keyCode == 'P' || keyCode == 'p') { ugh->SetToolMode(7); return; }
					if (keyCode == WXK_DELETE) { ugh->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { ugh->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { ugh->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { ugh->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { ugh->RevertChanges(); return; }
			}
		}
	}

	// === 2G. BOULDER MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsBoulderEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* bld = romEd->GetBoulderEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { bld->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { bld->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { bld->SetToolMode(2); return; }
					if (keyCode == 'G' || keyCode == 'g') { bld->SetToolMode(3); return; }
					if (keyCode == 'M' || keyCode == 'm') { bld->SetToolMode(4); return; }
					if (keyCode == 'I' || keyCode == 'i') { bld->SetToolMode(5); return; }
					if (keyCode == 'P' || keyCode == 'p') { bld->SetToolMode(6); return; }
					if (keyCode == WXK_DELETE) { bld->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { bld->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { bld->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { bld->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { bld->RevertChanges(); return; }
			}
		}
	}

	// === 2H. ARKANOID MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsArkEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* ark = romEd->GetArkEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { ark->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { ark->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { ark->SetToolMode(2); return; }
					if (keyCode == 'G' || keyCode == 'g') { ark->SetToolMode(3); return; }
					if (keyCode == 'M' || keyCode == 'm') { ark->SetToolMode(4); return; }
					if (keyCode == 'I' || keyCode == 'i') { ark->SetToolMode(5); return; }
					if (keyCode == WXK_DELETE) { ark->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { ark->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { ark->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { ark->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { ark->RevertChanges(); return; }
			}
		}
	}

	// === 2I. QUIXY MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsQuixyEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* qxy = romEd->GetQuixyEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { qxy->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b' || keyCode == 'M' || keyCode == 'm') { qxy->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { qxy->SetToolMode(2); return; }
					if (keyCode == WXK_DELETE) { qxy->DeleteSelected(); return; }
					if (keyCode == WXK_ESCAPE) { qxy->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { qxy->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { qxy->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { qxy->RevertChanges(); return; }
			}
		}
	}

	// === 2J. ASTRO MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsAstroEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* ast = romEd->GetAstroEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { ast->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { ast->RevertChanges(); return; }
			}
		}
	}

	// === 2K. XQUEST MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsXQuestEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* xq = romEd->GetXQuestEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { xq->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { xq->RevertChanges(); return; }
			}
		}
	}

	// === 2L. TAPPER MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsTapperEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* tap = romEd->GetTapperEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { tap->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { tap->RevertChanges(); return; }
			}
		}
	}

	// === 2M. LEV EDITOR (FLAPPY) SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 10 && m_levCanvas && m_levCanvas->IsEditMode()) {
		if (auto* levEd = dynamic_cast<LevEditor*>(m_activeEditor)) {
			if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
				if (keyCode == 'V' || keyCode == 'v') { levEd->SetToolMode(0); return; }
				if (keyCode == 'B' || keyCode == 'b') { levEd->SetToolMode(1); return; }
				if (keyCode == 'E' || keyCode == 'e') { levEd->SetToolMode(2); return; }
				if (keyCode == 'G' || keyCode == 'g') { levEd->SetToolMode(3); return; }
				if (keyCode == 'M' || keyCode == 'm') { levEd->SetToolMode(4); return; }
				if (keyCode == 'I' || keyCode == 'i') { levEd->SetToolMode(5); return; }
				if (keyCode == 'P' || keyCode == 'p') { levEd->SetToolMode(6); return; }
				if (keyCode == WXK_ESCAPE) { levEd->OnAction(EditorAction::ToggleEditMode); return; }
				if (keyCode == WXK_DELETE) { levEd->OnAction(EditorAction::DeleteSelected); return; }
			}
		}
	}

	// === 2N. QUICKMANIA MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsQuickmaniaEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* qm = romEd->GetQuickmaniaEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { qm->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { qm->RevertChanges(); return; }
			}
		}
	}

	// === 2O. EXE-DRIVEN MINIGAMES SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsExeMinigameEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* exeEd = romEd->GetExeMinigameEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { exeEd->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { exeEd->RevertChanges(); return; }
			}
		}
	}

	// === 2P. MATH MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMathEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mathEd = romEd->GetMathEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { mathEd->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mathEd->RevertChanges(); return; }
			}
		}
	}

	// === 2Q. POEMS MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsPoemsEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* poemsEd = romEd->GetPoemsEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { poemsEd->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { poemsEd->RevertChanges(); return; }
			}
		}
	}

	// === 2R. ZEMEPIS MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsZemepisEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* zemEd = romEd->GetZemepisEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { zemEd->SetToolMode(0); return; }
					if (keyCode == 'P' || keyCode == 'p') { zemEd->SetToolMode(1); return; }
					if (keyCode == 'E' || keyCode == 'e') { zemEd->SetToolMode(2); return; }
					if (keyCode == WXK_DELETE) { zemEd->DeleteSelectedPoint(); return; }
					if (keyCode == WXK_ESCAPE) { zemEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { zemEd->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { zemEd->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { zemEd->RevertChanges(); return; }
			}
		}
	}

	// === 2S. OMAL MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsOmalEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* omalEd = romEd->GetOmalEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { omalEd->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { omalEd->SetToolMode(1); return; }
					if (keyCode == 'I' || keyCode == 'i') { omalEd->SetToolMode(2); return; }
					if (keyCode == WXK_ESCAPE) { omalEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { omalEd->RevertChanges(); return; }
			}
		}
	}

	// === 2T. KSICHTY MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsKsichtyEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* kshEd = romEd->GetKsichtyEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_ESCAPE) { kshEd->ExitEditMode(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { kshEd->RevertChanges(); return; }
			}
		}
	}

	// === 2U. PEXESO MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsPexesoEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* pexEd = romEd->GetPexesoEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { pexEd->SetToolMode(0); return; }
					if (keyCode == 'S' || keyCode == 's') {
						pexEd->SetShowBacks(false);
						if (PEXTB_PexesoToolbar) {
							PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTSHOWPEX, true);
							PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTHIDEPEX, false);
						}
						return;
					}
					if (keyCode == 'H' || keyCode == 'h') {
						pexEd->SetShowBacks(true);
						if (PEXTB_PexesoToolbar) {
							PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTSHOWPEX, false);
							PEXTB_PexesoToolbar->ToggleTool(wxID_PEXTHIDEPEX, true);
						}
						return;
					}
					if (keyCode == WXK_ESCAPE) { pexEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { pexEd->RevertChanges(); return; }
			}
		}
	}

	// === 2V. PUZZLE MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsPuzzleEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* puzEd = romEd->GetPuzzleEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { puzEd->SetToolMode(0); return; }
					if (keyCode == 'C' || keyCode == 'c') { puzEd->SetToolMode(1); return; }
					if (keyCode == 'M' || keyCode == 'm') { puzEd->SetToolMode(2); return; }
					if (keyCode == WXK_DELETE) { puzEd->DeleteSelectedBox(); return; }
					if (keyCode == WXK_ESCAPE) { puzEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { puzEd->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { puzEd->ToggleSnap(); return; }
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'R' || keyCode == 'r')) { puzEd->ToggleRulers(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { puzEd->RevertChanges(); return; }
			}
		}
	}

	// === 2W. PUZZLE 2 MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsPuzzle2EditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* puz2Ed = romEd->GetPuzzle2Editor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { puz2Ed->SetToolMode(0); return; }
					if (keyCode == 'A' || keyCode == 'a') { puz2Ed->SetToolMode(1); return; }
					if (keyCode == 'O' || keyCode == 'o') { puz2Ed->SetToolMode(2); return; }
					if (keyCode == 'D' || keyCode == 'd') { puz2Ed->ToggleDebug(); return; }
					if (keyCode == WXK_DELETE) { puz2Ed->DeleteSelectedPiece(); return; }
					if (keyCode == WXK_ESCAPE) { puz2Ed->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { puz2Ed->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { puz2Ed->ToggleSnap(); return; }
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'R' || keyCode == 'r')) { puz2Ed->ToggleRulers(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { puz2Ed->RevertChanges(); return; }
			}
		}
	}

	// === 2X. PUZZLE 3D MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsPuzzle3dEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* p3dEd = romEd->GetPuzzle3dEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { p3dEd->SetToolMode(0); return; }
					if (keyCode == 'B' || keyCode == 'b') { p3dEd->SetToolMode(1); return; }
					if (keyCode == 'S' || keyCode == 's') { p3dEd->SetToolMode(2); return; }
					if (keyCode == 'E' || keyCode == 'e') { p3dEd->SetToolMode(3); return; }
					if (keyCode == 'Q' || keyCode == 'q') { p3dEd->RotateCamera(-1); return; }
					if (keyCode == 'R' || keyCode == 'r') { p3dEd->RotateCamera(1); return; }
					if (keyCode == 'D' || keyCode == 'd') { p3dEd->ToggleDebug(); return; }
					if (keyCode == WXK_DELETE) { p3dEd->ClearSelectedSlot(); return; }
					if (keyCode == WXK_ESCAPE) { p3dEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { p3dEd->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'R' || keyCode == 'r')) { p3dEd->ToggleRulers(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { p3dEd->RevertChanges(); return; }
			}
		}
	}

	// === 2Y. KRIZOVKA MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsKrizovkaEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* krzEd = romEd->GetKrizovkaEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { krzEd->SetToolMode(0); return; }
					if (keyCode == 'A' || keyCode == 'a') { krzEd->AddWord(); return; }
					if (keyCode == WXK_DELETE) { krzEd->RemoveSelectedWord(); return; }
					if (keyCode == WXK_ESCAPE) { krzEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { krzEd->RevertChanges(); return; }
			}
		}
	}

	// === 2Z. ENGLISH MINIGAME SHORTCUTS ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsEnglishEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* engEd = romEd->GetEnglishEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { engEd->SetToolMode(0); return; }
					if (keyCode == 'A' || keyCode == 'a') { engEd->AddItem(); return; }
					if (keyCode == WXK_DELETE) { engEd->RemoveSelectedItem(); return; }
					if (keyCode == WXK_ESCAPE) { engEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { engEd->RevertChanges(); return; }
			}
		}
	}

	// === MAINMENU EDITOR SHORTCUTS (ROM Editor) ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMainMenuEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mmEd = romEd->GetMainMenuEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { mmEd->SetToolMode(0); return; }
					if (keyCode == 'A' || keyCode == 'a') { mmEd->SetToolMode(2); return; }
					if (keyCode == WXK_DELETE) { mmEd->DeleteSelectedIcon(); return; }
					if (keyCode == WXK_ESCAPE) { mmEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mmEd->ToggleGrid(); return; }
				if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) { mmEd->ToggleSnap(); return; }
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mmEd->RevertChanges(); return; }
			}
		}
	}

	// === MAINMENU 2 EDITOR SHORTCUTS (ROM Editor) ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsMainMenu2EditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* mm2Ed = romEd->GetMainMenu2Editor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { mm2Ed->SetToolMode(0); return; }
					if (keyCode == 'A' || keyCode == 'a') { mm2Ed->SetToolMode(2); return; }
					if (keyCode == WXK_DELETE) { mm2Ed->DeleteSelectedIcon(); return; }
					if (keyCode == WXK_ESCAPE) { mm2Ed->ExitEditMode(); return; }
				}
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { mm2Ed->RevertChanges(); return; }
			}
		}
	}

	// === GRATULACE EDITOR SHORTCUTS (ROM Editor) ===
	if (SB_EditorWindowBook->GetSelection() == 1 && m_romCanvas && m_romCanvas->IsGratulaceEditMode()) {
		if (auto* romEd = dynamic_cast<RomEditor*>(m_activeEditor)) {
			if (auto* grtEd = romEd->GetGratulaceEditor()) {
				if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
					if (keyCode == 'V' || keyCode == 'v') { grtEd->SetToolMode(0); return; }
					if (keyCode == 'A' || keyCode == 'a') { grtEd->SetToolMode(2); return; }
					if (keyCode == WXK_DELETE) { grtEd->DeleteSelectedCol(); return; }
					if (keyCode == WXK_ESCAPE) { grtEd->ExitEditMode(); return; }
				}
				if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) { grtEd->RevertChanges(); return; }
			}
		}
	}

	// === VIDEO EDITOR SHORTCUTS (Page 25) ===
	if (SB_EditorWindowBook->GetSelection() == 25 && m_videoCanvas) {
		if (!isCtrlDown && !isAltDown && !event.ShiftDown()) {
			if (keyCode == WXK_SPACE) { m_videoCanvas->TogglePlay(); return; }
			if (keyCode == WXK_LEFT) { m_videoCanvas->StepFrames(-1); return; }
			if (keyCode == WXK_RIGHT) { m_videoCanvas->StepFrames(1); return; }

			if (m_videoCanvas->IsEditMode() && !m_videoCanvas->IsPlaying()) {
				if (keyCode == 'V' || keyCode == 'v') { m_videoCanvas->SetToolMode(0); return; } // Select / Move
				if (keyCode == 'C' || keyCode == 'c') { m_videoCanvas->SetToolMode(1); return; } // Razor
				if (keyCode == 'B' || keyCode == 'b') { m_videoCanvas->SplitAtTime(m_videoCanvas->GetCurrentTime()); return; } // Instant split at playhead
				if (keyCode == 'I' || keyCode == 'i') { m_videoCanvas->MarkInAtPlayhead(); return; }
				if (keyCode == 'O' || keyCode == 'o') { m_videoCanvas->MarkOutAtPlayhead(); return; }
				if (keyCode == 'N' || keyCode == 'n') { m_videoCanvas->SetSnapEnabled(!m_videoCanvas->IsSnapEnabled()); return; }
				if (keyCode == 'L' || keyCode == 'l') {
					const NleClip* sel = m_videoCanvas->GetSelectedClip();
					if (sel && sel->linkedClipId >= 0) m_videoCanvas->UnlinkSelectedClip();
					else m_videoCanvas->LinkSelectedClips();
					return;
				}
				if (keyCode == WXK_DELETE) { m_videoCanvas->DeleteSelectedClip(); return; }
			}
		}
	}

	// === 3. UNIVERSAL TOOL SHORTCUTS ===
	if (m_activeEditor && !isCtrlDown && !isAltDown && !event.ShiftDown()) {
		if (keyCode == 'V' || keyCode == 'v') { m_activeEditor->OnAction(EditorAction::ToolSelect); return; }
		if (keyCode == 'Q' || keyCode == 'q') { m_activeEditor->OnAction(EditorAction::ToolDrawPoly); return; }
		if (keyCode == 'W' || keyCode == 'w') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> W = Magic Wand (Mode 2)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(2);
				return;
			}
			m_activeEditor->OnAction(EditorAction::ToolDrawLine);
			return;
		}
		if (keyCode == 'E' || keyCode == 'e') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> E = Eraser (Mode 4)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(4);
				return;
			}
			m_activeEditor->OnAction(EditorAction::ToolDrawHole);
			return;
		}
		if (keyCode == 'M' || keyCode == 'm') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> M = Marquee (Mode 1)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(1);
				return;
			}
		}
		if (keyCode == 'B' || keyCode == 'b') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> B = Brush (Mode 3)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(3);
				return;
			}
		}
		if (keyCode == 'J' || keyCode == 'j') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> J = Healing Brush (Mode 5)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(5);
				return;
			}
		}
		if (keyCode == 'S' || keyCode == 's') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> S = Clone Stamp (Mode 6)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(6);
				return;
			}
		}
		if (keyCode == 'I' || keyCode == 'i') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> I = Eyedropper (Mode 7)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(7);
				return;
			}
		}
		if (keyCode == 'G' || keyCode == 'g') {
			if (SB_EditorWindowBook->GetSelection() == 2) { // GFX Editor -> G = Flood Fill (Mode 8)
				if (auto* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(8);
				return;
			}
		}
		if (keyCode == 'L' || keyCode == 'l') {
			if (SB_EditorWindowBook->GetSelection() == 5 && m_pthCanvas && m_pthCanvas->IsEditMode() && !m_pthCanvas->IsDummyTestEnabled()) {
				if (auto* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->ToggleAutoBind(); // PTH Editor -> L = Toggle AutoBind
				return;
			}
		}
		if (keyCode == WXK_DELETE) { m_activeEditor->OnAction(EditorAction::DeleteSelected); return; }
	}

	// DUMMY / CAMERA TESTER / DESELECT (CTRL+D)
	if (m_activeEditor && isCtrlDown && (keyCode == 'D' || keyCode == 'd') && !event.ShiftDown() && !isAltDown) {
		int sel = SB_EditorWindowBook->GetSelection();
		if (sel == 1) { // ROM Editor -> Camera Test
			if (RomEditor* ed = dynamic_cast<RomEditor*>(m_activeEditor)) ed->ToggleCameraTest();
			return;
		}
		if (sel == 2) { // GFX Editor -> Clear Selection
			if (GfxEditor* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->ClearSelection();
			return;
		}
		if (sel == 5) { // PTH Editor -> Dummy Test
			if (PthEditor* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->ToggleDummyTest();
			return;
		}
		if (sel == 7) { // FLT Editor -> Dummy Mode
			if (FltEditor* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->ToggleDummyMode();
			return;
		}
		if (sel == 12) { // LAY Editor -> Camera Test
			if (LayEditor* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->ToggleCameraTest();
			return;
		}
	}

	// SHIFT+DELETE (Delete selected frame from Content Browser)
	if (!isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == WXK_DELETE || keyCode == WXK_NUMPAD_DELETE)) {
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->DeleteSelectedFrame();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(1);
			});
		return;
	}

	// CTRL+SHIFT+I (Import PNG to Content Browser / Import Audio in Audio Editor)
	if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'I' || keyCode == 'i')) {
		if (SB_EditorWindowBook->GetSelection() == 24) {
			if (m_soundCanvas && !m_soundCanvas->IsPlaying()) {
				wxCommandEvent e(wxEVT_TOOL, wxID_IMPORTSND);
				wxPostEvent(this, e);
			}
			return;
		}
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ImportPngToSelectedFrame();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(2);
			});
		return;
	}

	// CTRL+SHIFT+T (Export selected frame from Content Browser / Export Audio in Audio Editor)
	if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'T' || keyCode == 't')) {
		if (SB_EditorWindowBook->GetSelection() == 24) {
			if (m_soundCanvas && !m_soundCanvas->IsPlaying()) {
				wxCommandEvent e(wxEVT_TOOL, wxID_EXPORTSND);
				wxPostEvent(this, e);
			}
			return;
		}
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ExportSelectedFrameToPng();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(3);
			});
		return;
	}

	// CTRL+ALT+T (Export all frames from Content Browser)
	if (isCtrlDown && isAltDown && !event.ShiftDown() && (keyCode == 'T' || keyCode == 't')) {
		CallAfter([this]() {
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->ExportAllFramesToPng();
			else if (auto* sprEd = dynamic_cast<SprEditor*>(m_activeEditor)) sprEd->PromptSwitchToGfx(4);
			});
		return;
	}

	// UNIVERSAL SAVE (CTRL+S)
	if (isCtrlDown && (keyCode == 'S' || keyCode == 's')) {
		if (m_activeEditor) {
			bool wasDirty = m_activeEditor->IsDirty();
			if (m_activeEditor->Save()) {
				if (wasDirty) {
					MS_StatusBar->SetStatusText("Změny byly uloženy do databáze.");
					wxString title = Txt_EditorTitle->GetLabel();
					if (title.EndsWith(" *")) Txt_EditorTitle->SetLabel(title.Left(title.Length() - 2));
				}
			}
			else {
				MS_StatusBar->SetStatusText("Chyba při ukládání!");
			}
		}
		return;
	}

	// UNPACK / PACK PATCH .RES (CTRL+ALT+SHIFT+O / CTRL+ALT+SHIFT+E)
	if (isCtrlDown && isAltDown && event.ShiftDown()) {
		if (keyCode == 'O' || keyCode == 'o') {
			wxCommandEvent evt(wxEVT_MENU, wxID_MIUNPACKPATCHRES);
			wxPostEvent(this, evt);
			return;
		}
		if (keyCode == 'E' || keyCode == 'e') {
			wxCommandEvent evt(wxEVT_MENU, wxID_MIPACKPATCHRES);
			wxPostEvent(this, evt);
			return;
		}
	}

	// UNIVERSAL TOGGLE EDIT MODE (CTRL+E) / BULK EDIT & MERGE LAYERS (CTRL+SHIFT+E)
	if (isCtrlDown && !isAltDown && (keyCode == 'E' || keyCode == 'e')) {
		if (event.ShiftDown()) {
			if (SB_EditorWindowBook->GetSelection() == 9 && m_activeEditor) {
				if (PaEditor* paEd = dynamic_cast<PaEditor*>(m_activeEditor)) paEd->OpenBulkEditDialog();
			}
			else if (SB_EditorWindowBook->GetSelection() == 4 && m_activeEditor) {
				if (AniEditor* aniEd = dynamic_cast<AniEditor*>(m_activeEditor)) aniEd->OpenBulkEditDialog();
			}
			else if (SB_EditorWindowBook->GetSelection() == 2 && m_activeEditor) {
				if (GfxEditor* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->MergeSelectedLayers();
			}
		}
		else {
			if (m_activeEditor) {
				m_activeEditor->OnAction(EditorAction::ToggleEditMode);
			}
		}
		return;
	}

	// TOGGLE NODE GRAPH FOR INI / ANS (CTRL+M)
	if (isCtrlDown && !event.ShiftDown() && (keyCode == 'M' || keyCode == 'm')) {
		int sel = SB_EditorWindowBook->GetSelection();
		if (m_activeEditor && (sel == 22 || sel == 8)) { // INI or ANS Editor
			m_activeEditor->OnAction(EditorAction::ToggleNodeGraph);
		}
		return;
	}

	// SEARCH IN INI EDITOR (CTRL+F)
	if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'F' || keyCode == 'f')) {
		if (SB_EditorWindowBook->GetSelection() == 22 && m_iniCanvas && !m_iniCanvas->IsGraphShown()) {
			m_iniCanvas->ShowSearchDialog();
			return;
		}
	}

	// SNAP TO GRID (CTRL+SHIFT+G)
	if (isCtrlDown && !isAltDown && event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) {
		int sel = SB_EditorWindowBook->GetSelection();
		if (sel == 2) { wxCommandEvent e(wxEVT_TOOL, wxID_GFXTSNAPTOGRID); wxPostEvent(this, e); }  // GFX
		if (sel == 3) { wxCommandEvent e(wxEVT_TOOL, wxID_CBXTSNAPTOGRID); wxPostEvent(this, e); }  // CBX
		if (sel == 5) { wxCommandEvent e(wxEVT_TOOL, wxID_PTHTSNAPTOGRID); wxPostEvent(this, e); }  // PTH
		if (sel == 6) { wxCommandEvent e(wxEVT_TOOL, wxID_SPRTSNAPTOGRID); wxPostEvent(this, e); }  // SPR
		if (sel == 7) { wxCommandEvent e(wxEVT_TOOL, wxID_FLTTSNAPTOGRID); wxPostEvent(this, e); }  // FLT
		if (sel == 8) { wxCommandEvent e(wxEVT_TOOL, wxID_ANSTSNAPTOGRID); wxPostEvent(this, e); }  // ANS
		if (sel == 10) { wxCommandEvent e(wxEVT_TOOL, wxID_LEVTSNAPTOGRID); wxPostEvent(this, e); } // LEV
		if (sel == 12) { wxCommandEvent e(wxEVT_TOOL, wxID_LAYTSNAPTOGRID); wxPostEvent(this, e); } // LAY
		if (sel == 13) { wxCommandEvent e(wxEVT_TOOL, wxID_DSKTSNAPTOGRID); wxPostEvent(this, e); } // DSK
		if (sel == 15) { wxCommandEvent e(wxEVT_TOOL, wxID_MNUTSNAPTOGRID); wxPostEvent(this, e); } // MNU
		return;
	}

	// SHOW GRID (CTRL+G)
	if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) {
		int sel = SB_EditorWindowBook->GetSelection();
		if (sel == 2) { wxCommandEvent e(wxEVT_TOOL, wxID_GFXTSHOWGRID); wxPostEvent(this, e); }  // GFX
		if (sel == 3) { wxCommandEvent e(wxEVT_TOOL, wxID_CBXTSHOWGRID); wxPostEvent(this, e); }  // CBX
		if (sel == 5) { wxCommandEvent e(wxEVT_TOOL, wxID_PTHTSHOWGRID); wxPostEvent(this, e); }  // PTH
		if (sel == 6) { wxCommandEvent e(wxEVT_TOOL, wxID_SPRTSHOWGRID); wxPostEvent(this, e); }  // SPR
		if (sel == 7) { wxCommandEvent e(wxEVT_TOOL, wxID_FLTTSHOWGRID); wxPostEvent(this, e); }  // FLT
		if (sel == 8) { wxCommandEvent e(wxEVT_TOOL, wxID_ANSTSHOWGRID); wxPostEvent(this, e); }  // ANS
		if (sel == 10) { wxCommandEvent e(wxEVT_TOOL, wxID_LEVTSHOWGRID); wxPostEvent(this, e); } // LEV
		if (sel == 12) { wxCommandEvent e(wxEVT_TOOL, wxID_LAYTSHOWGRID); wxPostEvent(this, e); } // LAY
		if (sel == 13) { wxCommandEvent e(wxEVT_TOOL, wxID_DSKTSHOWGRID); wxPostEvent(this, e); } // DSK
		if (sel == 15) { wxCommandEvent e(wxEVT_TOOL, wxID_MNUTSHOWGRID); wxPostEvent(this, e); } // MNU
		return;
	}

	// FREE TRANSFORM / ADD TRACK (CTRL+T)
	if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'T' || keyCode == 't')) {
		int sel = SB_EditorWindowBook->GetSelection();
		if (sel == 15) { wxCommandEvent e(wxEVT_TOOL, wxID_MNUTFREETRANSFORM); wxPostEvent(this, e); return; }
		if (sel == 13) { wxCommandEvent e(wxEVT_TOOL, wxID_DSKTFREETRANSFORM); wxPostEvent(this, e); return; }
		if (sel == 2) {
			if (m_gfxCanvas && m_gfxCanvas->IsEditMode()) {
				if (GFXTB_GfxToolbar) GFXTB_GfxToolbar->ToggleTool(wxID_GFXTFREETRANSFORM, true);
				if (GfxEditor* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->SetToolMode(9);
			}
			return;
		}
		if (sel == 24 && m_activeEditor) {
			m_activeEditor->OnAction(EditorAction::AddTrack);
			UpdateAudioUI();
			return;
		}
	}

	// REVERT FILE CHANGES (CTRL+ALT+R)
	if (isCtrlDown && isAltDown && (keyCode == 'R' || keyCode == 'r')) {
		if (m_activeEditor) {
			int sel = SB_EditorWindowBook->GetSelection();
			if (sel == 2) { if (GfxEditor* ed = dynamic_cast<GfxEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 5) { if (PthEditor* ed = dynamic_cast<PthEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 4) { if (AniEditor* ed = dynamic_cast<AniEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 3) { if (CbxEditor* ed = dynamic_cast<CbxEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 6) { if (SprEditor* ed = dynamic_cast<SprEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 7) { if (FltEditor* ed = dynamic_cast<FltEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 8) { if (AnsEditor* ed = dynamic_cast<AnsEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 9) { if (PaEditor* ed = dynamic_cast<PaEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 10) { if (LevEditor* ed = dynamic_cast<LevEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 11) { if (TlkEditor* ed = dynamic_cast<TlkEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 12) { if (LayEditor* ed = dynamic_cast<LayEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 13) { if (DskEditor* ed = dynamic_cast<DskEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 14) { if (ItmEditor* ed = dynamic_cast<ItmEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 15) { if (MnuEditor* ed = dynamic_cast<MnuEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 16) { if (DefEditor* ed = dynamic_cast<DefEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 17) { if (PidEditor* ed = dynamic_cast<PidEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 18) { if (FtiEditor* ed = dynamic_cast<FtiEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 19) { if (GidEditor* ed = dynamic_cast<GidEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 20) { if (TxfEditor* ed = dynamic_cast<TxfEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 21) { if (CinEditor* ed = dynamic_cast<CinEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 22) { if (IniEditor* ed = dynamic_cast<IniEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 23) { if (CrsEditor* ed = dynamic_cast<CrsEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 24) { if (AudioEditor* ed = dynamic_cast<AudioEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 25) { if (VideoEditor* ed = dynamic_cast<VideoEditor*>(m_activeEditor)) ed->RevertChanges(); }
			else if (sel == 27) { if (HEditor* ed = dynamic_cast<HEditor*>(m_activeEditor)) ed->RevertChanges(); }
		}
		return;
	}

	// ESC (Cancel Free Transform / Exit text edit mode)
	if (keyCode == WXK_ESCAPE) {
		if (SB_EditorWindowBook->GetSelection() == 2 && m_gfxCanvas && m_gfxCanvas->IsEditMode()) {
			if (m_gfxCanvas->GetToolMode() == 9) {
				m_gfxCanvas->CancelActiveTool();
				return;
			}
		}
		if (className.Contains("Text") && m_activeEditor) {
			m_activeEditor->OnAction(EditorAction::ToggleEditMode);
		}
		return;
	}

	// ENTER (Commit Free Transform)
	if (keyCode == WXK_RETURN || keyCode == WXK_NUMPAD_ENTER) {
		if (SB_EditorWindowBook->GetSelection() == 2 && m_gfxCanvas && m_gfxCanvas->IsEditMode()) {
			if (m_gfxCanvas->GetToolMode() == 9) {
				m_gfxCanvas->CommitActiveTool();
				return;
			}
		}
	}

	// TOGGLE HISTORY TAB (F11)
	if (keyCode == WXK_F11) {
		if (NB_ToolsNotebook) {
			static int lastActiveTab = 0;
			int currentSel = NB_ToolsNotebook->GetSelection();

			int histIdx = -1;
			for (size_t i = 0; i < NB_ToolsNotebook->GetPageCount(); i++) {
				if (NB_ToolsNotebook->GetPage(i) == WP_HistoryPagePanel) { histIdx = i; break; }
			}

			if (histIdx != -1) {
				if (currentSel == histIdx) {
					if (lastActiveTab >= NB_ToolsNotebook->GetPageCount()) lastActiveTab = 0;
					NB_ToolsNotebook->SetSelection(lastActiveTab);
				}
				else {
					lastActiveTab = currentSel;
					NB_ToolsNotebook->SetSelection(histIdx);
				}
			}
		}
		return;
	}

	// PIXEL GRID (CTRL+ALT+G)
	if (isCtrlDown && isAltDown && !event.ShiftDown() && (keyCode == 'G' || keyCode == 'g')) {
		if (SB_EditorWindowBook->GetSelection() == 2 && m_gfxCanvas) {
			wxCommandEvent e(wxEVT_TOOL, wxID_GFXTPIXELGRID);
			wxPostEvent(this, e);
			return;
		}
	}

	// RULERS (CTRL+R)
	if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'R' || keyCode == 'r')) {
		if (SB_EditorWindowBook->GetSelection() == 2 && m_gfxCanvas) {
			wxCommandEvent e(wxEVT_TOOL, wxID_GFXTRULERS);
			wxPostEvent(this, e);
			return;
		}
	}

	// FAST PACK & PLAY (F4 = Pack & Copy, F5 = Pack & Play, Shift+F5 = Play)
	if (keyCode == WXK_F4) {
		wxCommandEvent evt(wxEVT_MENU, wxID_MIPACKANDCOPY);
		wxPostEvent(this, evt);
		return;
	}
	if (keyCode == WXK_F5) {
		if (event.ShiftDown()) {
			wxCommandEvent evt(wxEVT_MENU, wxID_MIPLAY);
			wxPostEvent(this, evt);
		}
		else {
			wxCommandEvent evt(wxEVT_MENU, wxID_MIPACKANDPLAY);
			wxPostEvent(this, evt);
		}
		return;
	}

	// HELP (F1), CURIOSITIES (F2), ABOUT (F12)
	if (keyCode == WXK_F1) { OpenContextHelp(); return; }
	if (!isCtrlDown && !isAltDown && !event.ShiftDown() && keyCode == WXK_F2) { OpenCuriositiesDialog(); return; }
	if (keyCode == WXK_F12) { OpenAboutDialog(); return; }

	// NEW FRAME / LAYER / STRING (CTRL+N, CTRL+SHIFT+N)
	if (isCtrlDown && !isAltDown && (keyCode == 'N' || keyCode == 'n')) {
		int sel = SB_EditorWindowBook->GetSelection();

		if (sel == 2 && m_activeEditor) { // GFX Editor
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) {
				if (event.ShiftDown()) gfxEd->AddLayer();        // Ctrl+Shift+N = New Layer
				else gfxEd->AddNewCanvasFrame();                 // Ctrl+N = New Canvas Frame
				return;
			}
		}
		else if (!event.ShiftDown() && m_activeEditor && (sel == 20 || sel == 9 || sel == 16 || sel == 15 || sel == 18 || sel == 14 || sel == 23 || sel == 12 || sel == 4)) {
			m_activeEditor->OnAction(EditorAction::AddString);
			return;
		}
	}

	// DUPLICATE LAYER IN GFX (CTRL+J)
	if (isCtrlDown && !isAltDown && !event.ShiftDown() && (keyCode == 'J' || keyCode == 'j' || keyCode == 10)) {
		int sel = SB_EditorWindowBook->GetSelection();
		if (m_activeEditor && sel == 2) { // GFX Editor
			if (auto* gfxEd = dynamic_cast<GfxEditor*>(m_activeEditor)) gfxEd->DuplicateLayer();
			return;
		}
	}

	// === 4. GLOBAL HISTORY (CTRL+Z / CTRL+Y) ===
	if (isCtrlDown && (keyCode == 'Z' || keyCode == 'z')) {
		GlobalHistory::GetInstance().Undo();
		return;
	}
	if (isCtrlDown && (keyCode == 'Y' || keyCode == 'y')) {
		GlobalHistory::GetInstance().Redo();
		return;
	}

	// === CLIPBOARD, TRACK & PLAYBACK SHORTCUTS ===
	if (isCtrlDown && (keyCode == 'X' || keyCode == 'x')) {
		if (m_activeEditor) m_activeEditor->OnAction(EditorAction::Cut);
		return;
	}
	if (isCtrlDown && (keyCode == 'C' || keyCode == 'c')) {
		if (m_activeEditor) m_activeEditor->OnAction(EditorAction::Copy);
		return;
	}
	if (isCtrlDown && (keyCode == 'V' || keyCode == 'v')) {
		if (m_activeEditor) m_activeEditor->OnAction(EditorAction::Paste);
		return;
	}
	if (isCtrlDown && (keyCode == 'T' || keyCode == 't')) {
		if (m_activeEditor) m_activeEditor->OnAction(EditorAction::AddTrack);
		return;
	}
	if (keyCode == WXK_SPACE) {
		if (m_activeEditor) m_activeEditor->OnAction(EditorAction::Play);
		if (SB_EditorWindowBook->GetSelection() == 24) UpdateAudioUI();
		if (SB_EditorWindowBook->GetSelection() == 9) UpdatePaUI();
		if (SB_EditorWindowBook->GetSelection() == 4) UpdateAniUI();
		return;
	}

	event.Skip();
}

// ============================================================================
// HISTORY TAB
// ============================================================================

void CPal4DFrame::RefreshHistoryList() {
	LstCtrl_History->DeleteAllItems();
	m_historyRowToGlobalMap.clear();

	auto historyList = GlobalHistory::GetInstance().GetHistoryList();
	int currentIndex = GlobalHistory::GetInstance().GetCurrentIndex();

	wxArrayString currentChoices = ChC_HIStoryFilter->GetStrings();
	for (const auto& item : historyList) {
		wxString modName(item.moduleName);
		if (currentChoices.Index(modName) == wxNOT_FOUND) {
			ChC_HIStoryFilter->Append(modName);
		}
	}

	int row = 0;
	int activeRowIndex = -1;

	// Virtual initial state row so the user can always jump back to the beginning
	wxString stateStr = (currentIndex == -1) ? "->" : "";
	LstCtrl_History->InsertItem(row, stateStr);
	LstCtrl_History->SetItem(row, 1, "-");
	LstCtrl_History->SetItem(row, 2, _("[ Počáteční stav ]"));

	if (currentIndex == -1) {
		LstCtrl_History->SetItemTextColour(row, wxColour(0, 180, 0));
		wxFont font = LstCtrl_History->GetFont(); font.MakeBold();
		LstCtrl_History->SetItemFont(row, font);
		activeRowIndex = row;
	}
	else {
		bool isDark = wxSystemSettings::GetAppearance().IsDark();
		LstCtrl_History->SetItemTextColour(row, isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
	}

	m_historyRowToGlobalMap.push_back(-1);
	row++;

	for (const auto& item : historyList) {
		wxString modName(item.moduleName);
		if (m_historyFilter != _("Všechny moduly") && modName != m_historyFilter) continue;

		wxString itemStateStr = item.isCurrentState ? "->" : "";
		if (item.globalIndex > currentIndex) itemStateStr = "X";

		LstCtrl_History->InsertItem(row, itemStateStr);
		LstCtrl_History->SetItem(row, 1, modName);
		LstCtrl_History->SetItem(row, 2, item.description);
		m_historyRowToGlobalMap.push_back(item.globalIndex);

		if (item.globalIndex > currentIndex) {
			LstCtrl_History->SetItemTextColour(row, wxColour(120, 120, 120));
		}
		else if (item.isCurrentState) {
			LstCtrl_History->SetItemTextColour(row, wxColour(0, 180, 0));
			wxFont font = LstCtrl_History->GetFont(); font.MakeBold();
			LstCtrl_History->SetItemFont(row, font);
			activeRowIndex = row;
		}
		else {
			LstCtrl_History->SetItemTextColour(row, wxColour(220, 220, 220));
		}
		row++;
	}

	if (activeRowIndex >= 0) {
		LstCtrl_History->EnsureVisible(activeRowIndex);
	}
}

void CPal4DFrame::OnHistoryFilterSelected(wxCommandEvent& event) {
	m_historyFilter = ChC_HIStoryFilter->GetStringSelection();
	RefreshHistoryList();
}

void CPal4DFrame::OnHistoryDoubleClicked(wxListEvent& event) {
	int row = event.GetIndex();
	if (row >= 0 && row < m_historyRowToGlobalMap.size()) {
		GlobalHistory::GetInstance().JumpToState(m_historyRowToGlobalMap[row]);
	}
}

// ============================================================================
// SETTINGS & THEMING
// ============================================================================

void CPal4DFrame::OnOpenSettings() {
	AppSettingsDialog dialog(this);
	if (dialog.ShowModal() == wxID_OK) {
		if (m_helpDialog) m_helpDialog->ApplyIconColor();
		if (m_curiositesDialog) m_curiositesDialog->ApplyIconColor();
		if (MS_StatusBar) MS_StatusBar->SetStatusText(_("Nastavení bylo úspěšně uloženo."));

		if (dialog.RequiresRestart) {
			int res = wxMessageBox(
				_("Vzhled byl změněn. Pro správné zobrazení všech prvků je nutný restart aplikace.\n\nChcete CPal4D Editor restartovat nyní?"),
				_("Vyžadován restart"),
				wxYES_NO | wxICON_QUESTION, this
			);

			if (res == wxYES) {
				wxString exePath = wxStandardPaths::Get().GetExecutablePath();
				wxExecute(wxString::Format("\"%s\"", exePath), wxEXEC_ASYNC);
				this->Close(true);
			}
		}
	}
}

void CPal4DFrame::ApplyTheme() {
	wxConfigBase* config = wxConfigBase::Get();
	int themeId = config->ReadLong("/Settings/Theme", 0);
	wxColour iconColor(config->Read("/Settings/IconColor", "#E3E3E3"));

	wxColour bgColor;
	wxColour fgColor;
	if (themeId == 1) { // Dark
		bgColor = wxColour(40, 40, 40);
		fgColor = *wxWHITE;
	}
	else if (themeId == 2) { // Light
		bgColor = wxColour(240, 240, 240);
		fgColor = *wxBLACK;
	}
	else { // System default
		bgColor = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
		fgColor = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
	}

	m_cachedIconColor = iconColor;
	m_svgCache.clear();
	m_themedToolbars.clear();

	this->Freeze();
	// Theme only the two visible toolbars at startup; editor toolbars are themed lazily on first open
	ApplyThemeToToolbar(MT_MainToolbar);
	ApplyThemeToToolbar(CT_MainToolbar);

	this->SetBackgroundColour(bgColor);
	this->SetForegroundColour(fgColor);
	this->Thaw();
	this->Refresh();
}

void CPal4DFrame::ApplyThemeToToolbar(wxToolBar* tb) {
	if (!tb || m_themedToolbars.count(tb)) return;
	m_themedToolbars.insert(tb);

	struct AppIcon {
		wxToolBar* toolbar;
		int toolId;
		wxString svgPath;
	};

	const std::vector<AppIcon> allIcons = {
		// --- Hlavní Horní Toolbar ---
		{ MT_MainToolbar, wxID_UNPACKGAMERES, "resource/icons/open_game_res.svg" },
		{ MT_MainToolbar, wxID_UNPACKSOUNDRES, "resource/icons/open_sound_res.svg" },
		{ MT_MainToolbar, wxID_MTUNPACKPATCHRES, "resource/icons/patch_open.svg" },
		{ MT_MainToolbar, wxID_PACKGAMERES, "resource/icons/pack_game_res.svg" },
		{ MT_MainToolbar, wxID_PACKSOUNDRES, "resource/icons/pack_sound_res.svg" },
		{ MT_MainToolbar, wxID_MTPACKPATCHRES, "resource/icons/patch_pack.svg" },
		{ MT_MainToolbar, wxID_EXPORTSELECTED, "resource/icons/export_selected.svg" },
		{ MT_MainToolbar, wxID_MTPACKANDCOPY, "resource/icons/pack_and_copy.svg" },
		{ MT_MainToolbar, wxID_MTPACKANDPLAY, "resource/icons/pack_and_play.svg" },
		{ MT_MainToolbar, wxID_MTPLAY, "resource/icons/play.svg" },
		{ MT_MainToolbar, wxID_MTUNDO, "resource/icons/undo.svg" },
		{ MT_MainToolbar, wxID_MTREDO, "resource/icons/redo.svg" },
		{ MT_MainToolbar, wxID_MTINSTALLWEBSCORE, "resource/icons/score.svg" },
		{ MT_MainToolbar, wxID_SAVEEDITOR, "resource/icons/save_edit.svg" },
		{ MT_MainToolbar, wxID_PREFERENCES, "resource/icons/settings.svg" },
		{ MT_MainToolbar, wxID_HELP, "resource/icons/help.svg" },

		// --- ROM Toolbar ---
		{ ROMTB_RomToolbar, wxID_ROMTEDIT, "resource/icons/edit.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_BCK, "resource/icons/background.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_SPR, "resource/icons/sprites.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_CBX, "resource/icons/collisions.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_PTH, "resource/icons/paths.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_ANS, "resource/icons/logic.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_FLT, "resource/icons/filters.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_LAY, "resource/icons/layers.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_COLL_LIST, "resource/icons/list_coll.svg" },
		{ ROMTB_RomToolbar, wxID_SHOW_PTH_POLYGONS, "resource/icons/list_path.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_SPR_LIST, "resource/icons/list_spr.svg" },
		{ ROMTB_RomToolbar, wxID_ROMTCAMERATEST, "resource/icons/camera_preview.svg" },
		{ ROMTB_RomToolbar, wxID_ROMTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ROMTB_RomToolbar, wxID_ROMTSAVE, "resource/icons/save.svg" },
		{ ROMTB_RomToolbar, wxID_ROM_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- EXE-driven Minigames Toolbar ---
		{ EXETB_ExeMiniGamesToolbar, wxID_EXETEXIT, "resource/icons/exit.svg" },
		{ EXETB_ExeMiniGamesToolbar, wxID_EXETREVERTCHANGES, "resource/icons/revert.svg" },
		{ EXETB_ExeMiniGamesToolbar, wxID_EXETSAVE, "resource/icons/save.svg" },

		// --- MGA0 Toolbar ---
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TEXIT, "resource/icons/exit.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TSELECT, "resource/icons/select.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TBRUSH, "resource/icons/brush.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TERASE, "resource/icons/eraser.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TFILL, "resource/icons/flood_fill.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TPLACEENTIT, "resource/icons/add_person.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TLINKTELEPORT, "resource/icons/draw_line.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TSHOWGRID, "resource/icons/grid.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TREVERTCHANGES, "resource/icons/revert.svg" },
		{ MGA0TB_MiniGameAssembly0Toolbar, wxID_MGA0TSAVE, "resource/icons/save.svg" },

		// --- MGA1 Toolbar ---
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TEXIT, "resource/icons/exit.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TSELECT, "resource/icons/select.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TBRUSH, "resource/icons/brush.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TERASE, "resource/icons/eraser.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TFILL, "resource/icons/flood_fill.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TPLACEENTIT, "resource/icons/add_person.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TDRAWPATH, "resource/icons/draw_line.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TSHOWGRID, "resource/icons/grid.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TREVERTCHANGES, "resource/icons/revert.svg" },
		{ MGA1TB_MiniGameAssembly1Toolbar, wxID_MGA1TSAVE, "resource/icons/save.svg" },

		// --- MGA2 Toolbar ---
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TEXIT, "resource/icons/exit.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TSELECT, "resource/icons/select.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TBRUSH, "resource/icons/brush.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TERASE, "resource/icons/eraser.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TFILL, "resource/icons/flood_fill.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TPLACEENTIT, "resource/icons/add_person.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TSHOWGRID, "resource/icons/grid.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TREVERTCHANGES, "resource/icons/revert.svg" },
		{ MGA2TB_MiniGameAssembly2Toolbar, wxID_MGA2TSAVE, "resource/icons/save.svg" },

		// --- MGA3 Toolbar ---
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TEXIT, "resource/icons/exit.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TSELECT, "resource/icons/select.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TBRUSH, "resource/icons/brush.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TERASE, "resource/icons/eraser.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TFILL, "resource/icons/flood_fill.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TPLACEENTIT, "resource/icons/add_person.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TLINKOBJECTS, "resource/icons/draw_line.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TLINKENTITE, "resource/icons/link_entite.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TLINKANDS, "resource/icons/link_and.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TSHOWGRID, "resource/icons/grid.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TREVERTCHANGES, "resource/icons/revert.svg" },
		{ MGA3TB_MiniGameAssembly3Toolbar, wxID_MGA3TSAVE, "resource/icons/save.svg" },

		// --- ATX Toolbar ---
		{ ATXTB_AtomixToolbar, wxID_ATXTEXIT, "resource/icons/exit.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTSELECT, "resource/icons/select.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTBRUSH, "resource/icons/brush.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTERASE, "resource/icons/eraser.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTFILL, "resource/icons/flood_fill.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTPLACEATOM, "resource/icons/add_atom.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTLINKATOMS, "resource/icons/draw_line.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTSHOWGRID, "resource/icons/grid.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ATXTB_AtomixToolbar, wxID_ATXTSAVE, "resource/icons/save.svg" },

		// --- LOC Toolbar ---
		{ LOCTB_LocoToolbar, wxID_LOCTEXIT, "resource/icons/exit.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTSELECT, "resource/icons/select.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTBRUSH, "resource/icons/brush.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTERASE, "resource/icons/eraser.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTFILL, "resource/icons/flood_fill.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTSHOWGRID, "resource/icons/grid.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTREVERTCHANGES, "resource/icons/revert.svg" },
		{ LOCTB_LocoToolbar, wxID_LOCTSAVE, "resource/icons/save.svg" },

		// --- UGH Toolbar ---
		{ UGHTB_UghToolbar, wxID_UGHTEXIT, "resource/icons/exit.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTSELECT, "resource/icons/select.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTBRUSH, "resource/icons/brush.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTERASE, "resource/icons/eraser.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTFILL, "resource/icons/flood_fill.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTPERSONMODE, "resource/icons/add_person.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTDRAWBUBLES, "resource/icons/draw_bubles.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTSHOWGRID, "resource/icons/grid.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTREVERTCHANGES, "resource/icons/revert.svg" },
		{ UGHTB_UghToolbar, wxID_UGHTSAVE, "resource/icons/save.svg" },

		// --- Boulder Toolbar ---
		{ BLDTB_BoulderToolbar, wxID_BLDTEXIT, "resource/icons/exit.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTSELECT, "resource/icons/select.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTBRUSH, "resource/icons/brush.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTERASE, "resource/icons/eraser.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTFILL, "resource/icons/flood_fill.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTPERSONMODE, "resource/icons/add_person.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTSHOWGRID, "resource/icons/grid.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTREVERTCHANGES, "resource/icons/revert.svg" },
		{ BLDTB_BoulderToolbar, wxID_BLDTSAVE, "resource/icons/save.svg" },

		// --- Ark Toolbar ---
		{ ARKTB_ArkToolbar, wxID_ARKTEXIT, "resource/icons/exit.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTSELECT, "resource/icons/select.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTBRUSH, "resource/icons/brush.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTERASE, "resource/icons/eraser.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTFILL, "resource/icons/flood_fill.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTSHOWGRID, "resource/icons/grid.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ARKTB_ArkToolbar, wxID_ARKTSAVE, "resource/icons/save.svg" },

		// --- QUIXY Toolbar ---
		{ QXYTB_QuixyToolbar, wxID_QXYTEXIT, "resource/icons/exit.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTSELECT, "resource/icons/select.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTDRAWBLOCK, "resource/icons/brush.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTDELETEBLOCK, "resource/icons/eraser.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTSHOWGRID, "resource/icons/grid.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTREVERTCHANGES, "resource/icons/revert.svg" },
		{ QXYTB_QuixyToolbar, wxID_QXYTSAVE, "resource/icons/save.svg" },

		// --- Astro Toolbar ---
		{ ASTTB_AstroToolbar, wxID_ASTTEXIT, "resource/icons/exit.svg" },
		{ ASTTB_AstroToolbar, wxID_ASTTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ASTTB_AstroToolbar, wxID_ASTTSAVE, "resource/icons/save.svg" },

		// --- xQuest Toolbar ---
		{ XQSTB_XQuestToolbar, wxID_XQSTEXIT, "resource/icons/exit.svg" },
		{ XQSTB_XQuestToolbar, wxID_XQSTREVERTCHANGES, "resource/icons/revert.svg" },
		{ XQSTB_XQuestToolbar, wxID_XQSTSAVE, "resource/icons/save.svg" },

		// --- Tapper Toolbar ---
		{ TPRTB_TapperToolbar, wxID_TPRTEXIT, "resource/icons/exit.svg" },
		{ TPRTB_TapperToolbar, wxID_TPRTREVERTCHANGES, "resource/icons/revert.svg" },
		{ TPRTB_TapperToolbar, wxID_TPRTSAVE, "resource/icons/save.svg" },

		// --- Quickmania Toolbar ---
		{ QMTB_QuickmaniaToolbar, wxID_QMTEXIT, "resource/icons/exit.svg" },
		{ QMTB_QuickmaniaToolbar, wxID_QMTREVERTCHANGES, "resource/icons/revert.svg" },
		{ QMTB_QuickmaniaToolbar, wxID_QMTSAVE, "resource/icons/save.svg" },

		// --- Math Toolbar ---
		{ MTHTB_MathToolbar, wxID_MTHTEXIT, "resource/icons/exit.svg" },
		{ MTHTB_MathToolbar, wxID_MTHTREVERTCHANGES, "resource/icons/revert.svg" },
		{ MTHTB_MathToolbar, wxID_MTHTSAVE, "resource/icons/save.svg" },

		// --- Poems Toolbar ---
		{ PMSTB_PoemsToolbar, wxID_PMSTEXIT, "resource/icons/exit.svg" },
		{ PMSTB_PoemsToolbar, wxID_PMSTREVERTCHANGES, "resource/icons/revert.svg" },
		{ PMSTB_PoemsToolbar, wxID_PMSTSAVE, "resource/icons/save.svg" },

		// --- Omal Toolbar ---
		{ OMLTB_OmalToolbar, wxID_OMLTEXIT, "resource/icons/exit.svg" },
		{ OMLTB_OmalToolbar, wxID_OMLTSELECT, "resource/icons/select.svg" },
		{ OMLTB_OmalToolbar, wxID_OMLTPAINT, "resource/icons/brush.svg" },
		{ OMLTB_OmalToolbar, wxID_OMLTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ OMLTB_OmalToolbar, wxID_OMLTREVERTCHANGES, "resource/icons/revert.svg" },
		{ OMLTB_OmalToolbar, wxID_OMLTSAVE, "resource/icons/save.svg" },

		// --- Zemepis Toolbar ---
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTEXIT, "resource/icons/exit.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTSELECT, "resource/icons/select.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTADDPOINT, "resource/icons/add_point.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTREMOVEPOINT, "resource/icons/remove_point.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTSHOWGRID, "resource/icons/grid.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ZEMTB_ZemepisToolbar, wxID_ZEMTSAVE, "resource/icons/save.svg" },

		// --- Ksichty Toolbar ---
		{ KSTTB_KsichtyToolbar, wxID_KSTTEXIT, "resource/icons/exit.svg" },
		{ KSTTB_KsichtyToolbar, wxID_KSTTREVERTCHANGES, "resource/icons/revert.svg" },
		{ KSTTB_KsichtyToolbar, wxID_KSTTSAVE, "resource/icons/save.svg" },

		// --- Pexeso Toolbar ---
		{ PEXTB_PexesoToolbar, wxID_PEXTEXIT, "resource/icons/exit.svg" },
		{ PEXTB_PexesoToolbar, wxID_PEXTSELECT, "resource/icons/select.svg" },
		{ PEXTB_PexesoToolbar, wxID_PEXTSHOWPEX, "resource/icons/visibility_on.svg" },
		{ PEXTB_PexesoToolbar, wxID_PEXTHIDEPEX, "resource/icons/visibility_off.svg" },
		{ PEXTB_PexesoToolbar, wxID_PEXTREVERTCHANGES, "resource/icons/revert.svg" },
		{ PEXTB_PexesoToolbar, wxID_PEXTSAVE, "resource/icons/save.svg" },

		// --- Puzzle Toolbar ---
		{ PUZTB_PuzzleToolbar, wxID_PUZTEXIT, "resource/icons/exit.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTSELECT, "resource/icons/select.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTCUT, "resource/icons/cut.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTRECTANGLECUT, "resource/icons/marquee_select.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTRULLER, "resource/icons/rulers.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTSHOWGRID, "resource/icons/grid.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTREVERTCHANGES, "resource/icons/revert.svg" },
		{ PUZTB_PuzzleToolbar, wxID_PUZTSAVE, "resource/icons/save.svg" },

		// --- Puzzle 2 Toolbar ---
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TEXIT, "resource/icons/exit.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TSELECT, "resource/icons/select.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TDEBUG, "resource/icons/tooltip.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TADDSPR, "resource/icons/add.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TSPROFFSET, "resource/icons/offset.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TRULLER, "resource/icons/rulers.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TSHOWGRID, "resource/icons/grid.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TREVERTCHANGES, "resource/icons/revert.svg" },
		{ PUZ2TB_Puzzle2Toolbar, wxID_PUZ2TSAVE, "resource/icons/save.svg" },

		// --- Puzzle 3D Toolbar ---
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTEXIT, "resource/icons/exit.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTSELECT, "resource/icons/select.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTBRUSH, "resource/icons/brush.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTSWAP, "resource/icons/swap.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DGRID, "resource/icons/grid_small.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTERASE, "resource/icons/eraser.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTDEBUG, "resource/icons/tooltip.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTROTATELEFT, "resource/icons/rotate_left.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTROTATERIGHT, "resource/icons/rotate_right.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTRULLER, "resource/icons/rulers.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTREVERTCHANGES, "resource/icons/revert.svg" },
		{ PUZ3DTB_Puzzle3dToolbar, wxID_PUZ3DTSAVE, "resource/icons/save.svg" },

		// --- Krizovka Toolbar ---
		{ KRZTB_KrizovkaToolbar, wxID_KRZTEXIT, "resource/icons/exit.svg" },
		{ KRZTB_KrizovkaToolbar, wxID_KRZTSELECT, "resource/icons/select.svg" },
		{ KRZTB_KrizovkaToolbar, wxID_KRZTADD, "resource/icons/add.svg" },
		{ KRZTB_KrizovkaToolbar, wxID_KRZTDELETE, "resource/icons/delete.svg" },
		{ KRZTB_KrizovkaToolbar, wxID_KRZTREVERTCHANGES, "resource/icons/revert.svg" },
		{ KRZTB_KrizovkaToolbar, wxID_KRZTSAVE, "resource/icons/save.svg" },

		// --- English Toolbar ---
		{ ENGTB_EnglishToolbar, wxID_ENGTEXIT, "resource/icons/exit.svg" },
		{ ENGTB_EnglishToolbar, wxID_ENGTSELECT, "resource/icons/select.svg" },
		{ ENGTB_EnglishToolbar, wxID_ENGTADD, "resource/icons/add.svg" },
		{ ENGTB_EnglishToolbar, wxID_ENGTDELETE, "resource/icons/delete.svg" },
		{ ENGTB_EnglishToolbar, wxID_ENGTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ENGTB_EnglishToolbar, wxID_ENGTSAVE, "resource/icons/save.svg" },

		// --- MainMenu Toolbar ---
		{ MMTB_MainMenuToolbar, wxID_MMTEXIT, "resource/icons/exit.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTSELECT, "resource/icons/select.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTADD, "resource/icons/add.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTDELETE, "resource/icons/delete.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTSHOWGRID, "resource/icons/grid.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTREVERTCHANGES, "resource/icons/revert.svg" },
		{ MMTB_MainMenuToolbar, wxID_MMTSAVE, "resource/icons/save.svg" },

		// --- MainMenu 2 Toolbar ---
		{ MM2TB_MainMenuToolbar, wxID_MM2TEXIT, "resource/icons/exit.svg" },
		{ MM2TB_MainMenuToolbar, wxID_MM2TSELECT, "resource/icons/select.svg" },
		{ MM2TB_MainMenuToolbar, wxID_MM2TADD, "resource/icons/add.svg" },
		{ MM2TB_MainMenuToolbar, wxID_MM2TDELETE, "resource/icons/delete.svg" },
		{ MM2TB_MainMenuToolbar, wxID_MM2TREVERTCHANGES, "resource/icons/revert.svg" },
		{ MM2TB_MainMenuToolbar, wxID_MM2TSAVE, "resource/icons/save.svg" },

		// --- Gratulace Toolbar ---
		{ GRTTB_GratulaceToolbar, wxID_GRTTEXIT, "resource/icons/exit.svg" },
		{ GRTTB_GratulaceToolbar, wxID_GRTTSELECT, "resource/icons/select.svg" },
		{ GRTTB_GratulaceToolbar, wxID_GRTTADD, "resource/icons/add.svg" },
		{ GRTTB_GratulaceToolbar, wxID_GRTTDELETE, "resource/icons/delete.svg" },
		{ GRTTB_GratulaceToolbar, wxID_GRTTREVERTCHANGES, "resource/icons/revert.svg" },
		{ GRTTB_GratulaceToolbar, wxID_GRTTSAVE, "resource/icons/save.svg" },

		// --- GFX Toolbar ---
		{ GFXTB_GfxToolbar, wxID_GFXTEDIT, "resource/icons/edit.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTSELECT, "resource/icons/select.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTNEWLAYER, "resource/icons/new_layer.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTADDNEWCANVAS, "resource/icons/add.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTDELETELAYER, "resource/icons/delete_layer.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTMARQUEESELECT, "resource/icons/marquee_select.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTFREETRANSFORM, "resource/icons/free_transform.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTMAGICWAND, "resource/icons/magic_wand.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTBRUSH, "resource/icons/brush.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTERASER, "resource/icons/eraser.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTHEALINGBRUSH, "resource/icons/healing_brush.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTCLONESTAMP, "resource/icons/clone_stamp.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTFLOODFILL, "resource/icons/flood_fill.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTPIXELGRID, "resource/icons/pixel_grid.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTRULERS, "resource/icons/rulers.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTSHOWGRID, "resource/icons/grid.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTREVERTCHANGES, "resource/icons/revert.svg" },
		{ GFXTB_GfxToolbar, wxID_GFXTSAVE, "resource/icons/save.svg" },
		{ GFXTB_GfxToolbar, wxID_GFX_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- ANI Toolbar ---
		{ ANITB_AniToolbar, wxID_ANI_PLAY, "resource/icons/play.svg" },
		{ ANITB_AniToolbar, wxID_ANI_PAUSE, "resource/icons/pause.svg" },
		{ ANITB_AniToolbar, wxID_ANITADDFRAME, "resource/icons/add_frame.svg" },
		{ ANITB_AniToolbar, wxID_ANITREMOVEFRAME, "resource/icons/remove_frame.svg" },
		{ ANITB_AniToolbar, wxID_ANITEDITFRAMES, "resource/icons/edit_frames.svg" },
		{ ANITB_AniToolbar, wxID_ANITBULKEDITFRAMES, "resource/icons/bulk_edit_frames.svg" },
		{ ANITB_AniToolbar, wxID_ANITREVERTCHANGES, "resource/icons/revert.svg" },
		{ ANITB_AniToolbar, wxID_ANITSAVE, "resource/icons/save.svg" },
		{ ANITB_AniToolbar, wxID_ANI_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- LAY Toolbar ---
		{ LAYTB_LayToolbar, wxID_LAYTEDIT, "resource/icons/edit.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTSELECT, "resource/icons/select.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTADD, "resource/icons/add.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTDELETE, "resource/icons/delete.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTCAMERATEST, "resource/icons/camera_preview.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTSHOWGRID, "resource/icons/grid.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTREVERTCHANGES, "resource/icons/revert.svg" },
		{ LAYTB_LayToolbar, wxID_LAYTSAVE, "resource/icons/save.svg" },
		{ LAYTB_LayToolbar, wxID_LAY_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- ANS Toolbar ---
		{ ANSTB_AnsToolbar, wxID_ANSTEDIT, "resource/icons/edit.svg" },
		{ ANSTB_AnsToolbar, wxID_ANSTNODEGRAPH, "resource/icons/node_graph.svg" },
		{ ANSTB_AnsToolbar, wxID_ANSTSHOWGRID, "resource/icons/grid.svg" },
		{ ANSTB_AnsToolbar, wxID_ANSTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ ANSTB_AnsToolbar, wxID_ANSTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ANSTB_AnsToolbar, wxID_ANSTSAVE, "resource/icons/save.svg" },
		{ ANSTB_AnsToolbar, wxID_ANS_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- SPR Toolbar ---
		{ SPRTB_SprToolbar, wxID_SPRTEDIT, "resource/icons/edit.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTSELECT, "resource/icons/select.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTADDSPR, "resource/icons/add.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTDELETESPR, "resource/icons/delete.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTSHOWGRID, "resource/icons/grid.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTREVERTCHANGES, "resource/icons/revert.svg" },
		{ SPRTB_SprToolbar, wxID_SPRTSAVE, "resource/icons/save.svg" },
		{ SPRTB_SprToolbar, wxID_SPR_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- FLT Toolbar ---
		{ FLTTB_FltToolbar, wxID_FLTTEDIT, "resource/icons/edit.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTSELECT, "resource/icons/select.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTCREATEPOLY, "resource/icons/draw_polygon.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTDELETENODE, "resource/icons/delete.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTDUMMYTEST, "resource/icons/dummy_test.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTSHOWPATHS, "resource/icons/paths.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTSHOWGRID, "resource/icons/grid.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTREVERTCHANGES, "resource/icons/revert.svg" },
		{ FLTTB_FltToolbar, wxID_FLTTSAVE, "resource/icons/save.svg" },
		{ FLTTB_FltToolbar, wxID_FLT_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- CBX Toolbar ---
		{ CBXTB_CbxToolbar, wxID_CBXTEDIT, "resource/icons/edit.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTSELECT, "resource/icons/select.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTCREATEPOLY, "resource/icons/draw_polygon.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTDELETENODE, "resource/icons/delete.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTSHOWGRID, "resource/icons/grid.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTREVERTCHANGES, "resource/icons/revert.svg" },
		{ CBXTB_CbxToolbar, wxID_CBXTSAVE, "resource/icons/save.svg" },
		{ CBXTB_CbxToolbar, wxID_CBX_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- PTH Toolbar ---
		{ PTHTB_PthToolbar, wxID_PTHTEDIT, "resource/icons/edit.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTSELECTMOVE, "resource/icons/select.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTDRAWPATH, "resource/icons/draw_polygon.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTDRAWLINE, "resource/icons/draw_line.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTDRAWHOLE, "resource/icons/draw_hole.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTAUTOBIND, "resource/icons/link_path.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTDUMMYTEST, "resource/icons/dummy_test.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTDELETENODE, "resource/icons/delete.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTSHOWGRID, "resource/icons/grid.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTREVERTCHANGES, "resource/icons/revert.svg" },
		{ PTHTB_PthToolbar, wxID_PTHTSAVE, "resource/icons/save.svg" },
		{ PTHTB_PthToolbar, wxID_PTH_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- DSK Toolbar ---
		{ DSKTB_DskToolbar, wxID_DSKTEDIT, "resource/icons/edit.svg" },
		{ DSKTB_DskToolbar, wxID_DSKTFREETRANSFORM, "resource/icons/free_transform.svg" },
		{ DSKTB_DskToolbar, wxID_DSKTSHOWGRID, "resource/icons/grid.svg" },
		{ DSKTB_DskToolbar, wxID_DSKTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ DSKTB_DskToolbar, wxID_DSKTREVERTCHANGES, "resource/icons/revert.svg" },
		{ DSKTB_DskToolbar, wxID_DSKTSAVE, "resource/icons/save.svg" },
		{ DSKTB_DskToolbar, wxID_DSK_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- INI Toolbar ---
		{ INITB_IniToolbar, wxID_INITEDIT, "resource/icons/edit.svg" },
		{ INITB_IniToolbar, wxID_INITSEARCH, "resource/icons/search.svg" },
		{ INITB_IniToolbar, wxID_INITSHOWNODE, "resource/icons/node_graph.svg" },
		{ INITB_IniToolbar, wxID_INITREVERTCHANGES, "resource/icons/revert.svg" },
		{ INITB_IniToolbar, wxID_INITSAVE, "resource/icons/save.svg" },

		// --- CIN Toolbar ---
		{ CINTB_CinToolbar, wxID_CINTEDIT, "resource/icons/edit.svg" },
		{ CINTB_CinToolbar, wxID_CINTREVERTCHANGES, "resource/icons/revert.svg" },
		{ CINTB_CinToolbar, wxID_CINTSAVE, "resource/icons/save.svg" },
		{ CINTB_CinToolbar, wxID_CIN_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- CRS Toolbar ---
		{ CRSTB_CrsToolbar, wxID_CRSTEDIT, "resource/icons/edit.svg" },
		{ CRSTB_CrsToolbar, wxID_CRSTADD, "resource/icons/add.svg" },
		{ CRSTB_CrsToolbar, wxID_CRSTREVERTCHANGES, "resource/icons/revert.svg" },
		{ CRSTB_CrsToolbar, wxID_CRSTSAVE, "resource/icons/save.svg" },
		{ CRSTB_CrsToolbar, wxID_CRS_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- ITM Toolbar ---
		{ ITMTB_ItmToolbar, wxID_ITMTEDIT, "resource/icons/edit.svg" },
		{ ITMTB_ItmToolbar, wxID_ITMTADD, "resource/icons/add.svg" },
		{ ITMTB_ItmToolbar, wxID_ITMTREVERTCHANGES, "resource/icons/revert.svg" },
		{ ITMTB_ItmToolbar, wxID_ITMTSAVE, "resource/icons/save.svg" },
		{ ITMTB_ItmToolbar, wxID_ITM_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- MNU Toolbar ---
		{ MNUTB_MnuToolbar, wxID_MNUTEDIT, "resource/icons/edit.svg" },
		{ MNUTB_MnuToolbar, wxID_MNUTADD, "resource/icons/add.svg" },
		{ MNUTB_MnuToolbar, wxID_MNUTFREETRANSFORM, "resource/icons/free_transform.svg" },
		{ MNUTB_MnuToolbar, wxID_MNUTSHOWGRID, "resource/icons/grid.svg" },
		{ MNUTB_MnuToolbar, wxID_MNUTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ MNUTB_MnuToolbar, wxID_MNUTREVERTCHANGES, "resource/icons/revert.svg" },
		{ MNUTB_MnuToolbar, wxID_MNUTSAVE, "resource/icons/save.svg" },
		{ MNUTB_MnuToolbar, wxID_MNU_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- PA Toolbar ---
		{ PATB_PaToolbar, wxID_PATPLAYANIM, "resource/icons/play.svg" },
		{ PATB_PaToolbar, wxID_PATPAUSEANIM, "resource/icons/pause.svg" },
		{ PATB_PaToolbar, wxID_PATADDFRAME, "resource/icons/add_frame.svg" },
		{ PATB_PaToolbar, wxID_PATREMOVEFRAME, "resource/icons/remove_frame.svg" },
		{ PATB_PaToolbar, wxID_PATEDITFRAMES, "resource/icons/edit_frames.svg" },
		{ PATB_PaToolbar, wxID_PATBULKEDITFRAMES, "resource/icons/bulk_edit_frames.svg" },
		{ PATB_PaToolbar, wxID_PATREVERTCHANGES, "resource/icons/revert.svg" },
		{ PATB_PaToolbar, wxID_PATSAVE, "resource/icons/save.svg" },
		{ PATB_PaToolbar, wxID_PA_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- LEV Toolbar ---
		{ LEVTB_LevToolbar, wxID_LEVTEDIT, "resource/icons/edit.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTSELECT, "resource/icons/select.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTBRUSH, "resource/icons/brush.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTERASE, "resource/icons/eraser.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTFILL, "resource/icons/flood_fill.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTRECTANGLETOOL, "resource/icons/marquee_select.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTEYEDROPPER, "resource/icons/eye_dropper.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTPLACEENTIT, "resource/icons/add_person.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTSHOWGRID, "resource/icons/grid.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTSNAPTOGRID, "resource/icons/snap_grid.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTREVERTCHANGES, "resource/icons/revert.svg" },
		{ LEVTB_LevToolbar, wxID_LEVTSAVE, "resource/icons/save.svg" },
		{ LEVTB_LevToolbar, wxID_LEV_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- TLK Toolbar ---
		{ TLKTB_TlkToolbar, wxID_TLKTEDIT, "resource/icons/edit.svg" },
		{ TLKTB_TlkToolbar, wxID_TLKTADD, "resource/icons/add.svg" },
		{ TLKTB_TlkToolbar, wxID_TLKTDELETE, "resource/icons/delete.svg" },
		{ TLKTB_TlkToolbar, wxID_TLKTPLAYDABING, "resource/icons/play.svg" },
		{ TLKTB_TlkToolbar, wxID_TLKTREVERTCHANGES, "resource/icons/revert.svg" },
		{ TLKTB_TlkToolbar, wxID_TLKTSAVE, "resource/icons/save.svg" },
		{ TLKTB_TlkToolbar, wxID_TLK_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- PID Toolbar ---
		{ PIDTB_PidToolbar, wxID_PIDTEDIT, "resource/icons/edit.svg" },
		{ PIDTB_PidToolbar, wxID_PIDTADDPERSON, "resource/icons/add_person.svg" },
		{ PIDTB_PidToolbar, wxID_PIDTREVERTCHANGES, "resource/icons/revert.svg" },
		{ PIDTB_PidToolbar, wxID_PIDTSAVE, "resource/icons/save.svg" },
		{ PIDTB_PidToolbar, wxID_PID_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- DEF Toolbar ---
		{ DEFTB_DefToolbar, wxID_DEFTEDIT, "resource/icons/edit.svg" },
		{ DEFTB_DefToolbar, wxID_DEFTADDDEF, "resource/icons/add_def.svg" },
		{ DEFTB_DefToolbar, wxID_DEFTREVERTCHANGES, "resource/icons/revert.svg" },
		{ DEFTB_DefToolbar, wxID_DEFTSAVE, "resource/icons/save.svg" },
		{ DEFTB_DefToolbar, wxID_DEF_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- FTI Toolbar ---
		{ FTITB_FtiToolbar, wxID_FTITEDITFONT, "resource/icons/edit.svg" },
		{ FTITB_FtiToolbar, wxID_FTITADDFONT, "resource/icons/add_font.svg" },
		{ FTITB_FtiToolbar, wxID_FTITREVERTCHANGES, "resource/icons/revert.svg" },
		{ FTITB_FtiToolbar, wxID_FTITSAVE, "resource/icons/save.svg" },
		{ FTITB_FtiToolbar, wxID_FTI_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- GID Toolbar ---
		{ GIDTB_GidToolbar, wxID_GIDEDIT, "resource/icons/edit.svg" },
		{ GIDTB_GidToolbar, wxID_GIDADD, "resource/icons/add.svg" },
		{ GIDTB_GidToolbar, wxID_GIDPLAYDABING, "resource/icons/play.svg" },
		{ GIDTB_GidToolbar, wxID_GIDTREVERTCHANGES, "resource/icons/revert.svg" },
		{ GIDTB_GidToolbar, wxID_GIDSAVEEDIT, "resource/icons/save.svg" },
		{ GIDTB_GidToolbar, wxID_GID_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- TXF Toolbar ---
		{ TXFTB_Toolbar, wxID_TXFEDITTEXT, "resource/icons/edit.svg" },
		{ TXFTB_Toolbar, wxID_TXFTADDSTRING, "resource/icons/add.svg" },
		{ TXFTB_Toolbar, wxID_TXFTSEARCH, "resource/icons/search.svg" },
		{ TXFTB_Toolbar, wxID_TXFPLAYDABING, "resource/icons/play.svg" },
		{ TXFTB_Toolbar, wxID_TXFTREVERTCHANGES, "resource/icons/revert.svg" },
		{ TXFTB_Toolbar, wxID_TXFSAVEEDIT, "resource/icons/save.svg" },
		{ TXFTB_Toolbar, wxID_TXF_SHOW_RAW, "resource/icons/raw_view.svg" },

		// --- Audio Toolbar ---
		{ SNDTB_SoundToolbar, wxID_PLAYSND, "resource/icons/play.svg" },
		{ SNDTB_SoundToolbar, wxID_PAUSESND, "resource/icons/pause.svg" },
		{ SNDTB_SoundToolbar, wxID_STOPSND, "resource/icons/stop.svg" },
		{ SNDTB_SoundToolbar, wxID_BACKWARDSND, "resource/icons/rewind.svg" },
		{ SNDTB_SoundToolbar, wxID_FORWARDSND, "resource/icons/forward.svg" },
		{ SNDTB_SoundToolbar, wxID_ADDTRACKSND, "resource/icons/add.svg" },
		{ SNDTB_SoundToolbar, wxID_REMOVETRACK, "resource/icons/remove.svg" },
		{ SNDTB_SoundToolbar, wxID_COPYSND, "resource/icons/copy.svg" },
		{ SNDTB_SoundToolbar, wxID_PASTESND, "resource/icons/paste.svg" },
		{ SNDTB_SoundToolbar, wxID_SPECTROGRAMSND, "resource/icons/spectrogram_sound.svg" },
		{ SNDTB_SoundToolbar, wxID_VOIDSND, "resource/icons/insert_void_sound.svg" },
		{ SNDTB_SoundToolbar, wxID_FADEINSND, "resource/icons/fade_in_sound.svg" },
		{ SNDTB_SoundToolbar, wxID_FADEOUTSND, "resource/icons/fade_out_sound.svg" },
		{ SNDTB_SoundToolbar, wxID_CUTAUDIOSND, "resource/icons/cut_sound.svg" },
		{ SNDTB_SoundToolbar, wxID_EXPORTSND, "resource/icons/export.svg" },
		{ SNDTB_SoundToolbar, wxID_IMPORTSND, "resource/icons/import.svg" },
		{ SNDTB_SoundToolbar, wxID_SNDTREVERTCHANGES, "resource/icons/revert.svg" },
		{ SNDTB_SoundToolbar, wxID_SNDTSAVE, "resource/icons/save.svg" },

		// --- Video Toolbar ---
		{ VIDTB_Toolbar, wxID_VDTEDIT, "resource/icons/edit.svg" },
		{ VIDTB_Toolbar, wxID_PLAYVID, "resource/icons/play.svg" },
		{ VIDTB_Toolbar, wxID_PAUSEVIDEO, "resource/icons/pause.svg" },
		{ VIDTB_Toolbar, wxID_STOPVIDEO, "resource/icons/stop.svg" },
		{ VIDTB_Toolbar, wxID_BACKWARDPLAYVIDEO, "resource/icons/rewind.svg" },
		{ VIDTB_Toolbar, wxID_FORWARDPLAYVIDEO, "resource/icons/forward.svg" },
		{ VIDTB_Toolbar, wxID_VDTSELECT, "resource/icons/select.svg" },
		{ VIDTB_Toolbar, wxID_VDTRAZOR, "resource/icons/razor.svg" },
		{ VIDTB_Toolbar, wxID_VDTMARKIN, "resource/icons/mark_in.svg" },
		{ VIDTB_Toolbar, wxID_VDTMARKOUT, "resource/icons/mark_out.svg" },
		{ VIDTB_Toolbar, wxID_VDTADDVIDTRACK, "resource/icons/add_video.svg" },
		{ VIDTB_Toolbar, wxID_VDTADDAUDIOTRACK, "resource/icons/add_audio.svg" },
		{ VIDTB_Toolbar, wxID_VDTREMOVETRACK, "resource/icons/remove_track.svg" },
		{ VIDTB_Toolbar, wxID_VDTDELETECLIP, "resource/icons/delete_clip.svg" },
		{ VIDTB_Toolbar, wxID_VDTSNAP, "resource/icons/snap_grid.svg" },
		{ VIDTB_Toolbar, wxID_VDTLINKCLIPS, "resource/icons/link.svg" },
		{ VIDTB_Toolbar, wxID_VDTUNLINKCLIPS, "resource/icons/unlink.svg" },
		{ VIDTB_Toolbar, wxID_VDTADDEFFECT, "resource/icons/effect.svg" },
		{ VIDTB_Toolbar, wxID_VDTFADEIN, "resource/icons/fade_in_sound.svg" },
		{ VIDTB_Toolbar, wxID_VDTFADEOUT, "resource/icons/fade_out_sound.svg" },
		{ VIDTB_Toolbar, wxID_EXPORTVIDEO, "resource/icons/export.svg" },
		{ VIDTB_Toolbar, wxID_IMPORTVIDEO, "resource/icons/import.svg" },
		{ VIDTB_Toolbar, wxID_VDTREVERTCHANGES, "resource/icons/revert.svg" },
		{ VIDTB_Toolbar, wxID_VDTSAVE, "resource/icons/save.svg" },

		// --- RAW Viewer Toolbar ---
		{ RAWTB_Toolbar, wxID_RAWCOLORVIEW, "resource/icons/color_view.svg" },
		{ RAWTB_Toolbar, wxID_RAWPADDING, "resource/icons/padding.svg" },
		{ RAWTB_Toolbar, wxID_RAWTRANSLATEDVIEW, "resource/icons/translated_view.svg" },
		{ RAWTB_Toolbar, wxID_RAWOFFSETVIEW, "resource/icons/offset_view.svg" },
		{ RAWTB_Toolbar, wxID_RAWHEXVIEW, "resource/icons/hex_view.svg" },
		{ RAWTB_Toolbar, wxID_RAWVIEW, "resource/icons/raw_view.svg" },
		{ RAWTB_Toolbar, wxID_RAWOFF, "resource/icons/raw_off.svg" },

		// --- H Toolbar ---
		{ HTB_HToolbar, wxID_HTEDIT, "resource/icons/edit.svg" },
		{ HTB_HToolbar, wxID_HTREVERTCHANGES, "resource/icons/revert.svg" },
		{ HTB_HToolbar, wxID_HTSAVE, "resource/icons/save.svg" },

		// --- Content Browser Toolbar (GFX) ---
		{ CT_MainToolbar, wxID_CTIMPORTIMG, "resource/icons/import_img_gfx.svg" },
		{ CT_MainToolbar, wxID_UNPACKGFXIMG, "resource/icons/export_img_gfx.svg" },
		{ CT_MainToolbar, wxID_UNPACKALLGFXIMG, "resource/icons/export_all_img_gfx.svg" },
		{ CT_MainToolbar, wxID_CTDELETESELECTEDFRAME, "resource/icons/delete.svg" },
	};

	tb->Freeze();
	for (const auto& icon : allIcons) {
		if (icon.toolbar != tb) continue;
		auto it = m_svgCache.find(icon.svgPath);
		if (it == m_svgCache.end()) {
			it = m_svgCache.emplace(icon.svgPath, GetThemedSVG(icon.svgPath, m_cachedIconColor, wxSize(24, 24))).first;
		}
		tb->SetToolNormalBitmap(icon.toolId, it->second);
	}
	tb->Realize();
	tb->Thaw();
}

// ============================================================================
// AUDIO PLAYLIST QUEUE
// ============================================================================

void CPal4DFrame::PlayNextAudioInQueue() {
	if (m_audioQueue.empty()) {
		m_audioQueueTimer.Stop();
		return;
	}

	std::string currentAudio = m_audioQueue.front();
	m_audioQueue.erase(m_audioQueue.begin());

	auto rootPath = m_projectManager.GetCurrentProject().projectRoot;
	std::filesystem::path realAudioPath = rootPath / "Edit" / "Edited" / currentAudio;

	if (!std::filesystem::exists(realAudioPath)) {
		realAudioPath = rootPath / "Edit" / "Exported-speech.res" / currentAudio;
	}
	if (!std::filesystem::exists(realAudioPath)) {
		realAudioPath = rootPath / "Edit" / "Exported-cdromek.res" / currentAudio;
	}

	if (!std::filesystem::exists(realAudioPath)) {
		wxMessageBox(wxString::Format(_("Audio soubor nebyl nalezen na disku:\n%s"), currentAudio), _("Chyba"), wxOK | wxICON_WARNING);
		PlayNextAudioInQueue();
		return;
	}

	std::string format, sampleRate, channels, duration;
	m_soundCanvas->LoadAudioFile(realAudioPath.string(), format, sampleRate, channels, duration);
	m_soundCanvas->TogglePlay();

	if (SNDTB_SoundToolbar) {
		SNDTB_SoundToolbar->ToggleTool(wxID_PLAYSND, true);
		SNDTB_SoundToolbar->Realize();
	}

	m_audioQueueTimer.Start(100);
}

void CPal4DFrame::OnAudioQueueTimer(wxTimerEvent& event) {
	if (m_soundCanvas && !m_soundCanvas->IsPlaying()) {
		PlayNextAudioInQueue();
	}
}

// ============================================================================
// TOOLS TAB & RAW VIEWER
// ============================================================================

void CPal4DFrame::ShowToolsTab(bool show) {
	if (!NB_ToolsNotebook || !WP_ToolPagePanel) return;

	int toolsIndex = -1;
	for (size_t i = 0; i < NB_ToolsNotebook->GetPageCount(); i++) {
		if (NB_ToolsNotebook->GetPage(i) == WP_ToolPagePanel) {
			toolsIndex = i;
			break;
		}
	}

	if (show && toolsIndex == -1) {
		int histIndex = NB_ToolsNotebook->GetPageCount();
		for (size_t i = 0; i < NB_ToolsNotebook->GetPageCount(); i++) {
			if (NB_ToolsNotebook->GetPage(i) == WP_HistoryPagePanel) {
				histIndex = i;
				break;
			}
		}
		NB_ToolsNotebook->Freeze();
		NB_ToolsNotebook->InsertPage(histIndex, WP_ToolPagePanel, _("Nástroje"), false);
		NB_ToolsNotebook->Thaw();
	}
	else if (!show && toolsIndex != -1) {
		NB_ToolsNotebook->Freeze();
		if (NB_ToolsNotebook->GetSelection() == toolsIndex) {
			NB_ToolsNotebook->SetSelection(0);
		}
		NB_ToolsNotebook->RemovePage(toolsIndex);
		NB_ToolsNotebook->Thaw();
	}
}

void CPal4DFrame::OpenRawView() {
	m_rawReturnTitle = Txt_EditorTitle->GetLabel();
	if (!m_rawCanvas || m_currentRelativePath.empty() || !m_projectManager.IsProjectLoaded()) return;

	fs::path editRoot = m_projectManager.GetCurrentProject().projectRoot / "Edit";
	fs::path editedPath = m_projectManager.GetEditedFilePath(m_currentRelativePath);
	fs::path fullPath = fs::exists(editedPath) ? editedPath : (editRoot / m_currentRelativePath);
	if (!fs::exists(fullPath)) return;

	m_rawReturnPage = SB_EditorWindowBook->GetSelection();
	ApplyThemeToToolbar(RAWTB_Toolbar);

	RawDocument doc = RawAnalyzers::AnalyzeFile(fullPath);
	wxString titleName = "RAW Viewer - " + doc.fileName;
	m_rawCanvas->SetDocument(std::move(doc));
	SB_EditorWindowBook->SetSelection(26);
	Txt_EditorTitle->SetLabel(titleName);
	BuildRawPropertyGrid();
}

void CPal4DFrame::CloseRawView() {
	if (SB_EditorWindowBook->GetSelection() != 26) return;
	SB_EditorWindowBook->SetSelection(m_rawReturnPage);

	if (!m_rawReturnTitle.IsEmpty()) Txt_EditorTitle->SetLabel(m_rawReturnTitle);

	if (m_activeEditor) {
		GP_PropertiesGrid->Clear();
		m_activeEditor->BuildPropertyGrid(GP_PropertiesGrid);
	}
}

void CPal4DFrame::BuildRawPropertyGrid() {
	if (!GP_PropertiesGrid || !m_rawCanvas) return;
	GP_PropertiesGrid->Freeze();
	GP_PropertiesGrid->Clear();
	m_rawPgLoadedCount = 0;
	m_rawPgCategories.clear();
	GP_PropertiesGrid->Thaw();

	AppendRawPropertyGridChunk(500);
}

void CPal4DFrame::AppendRawPropertyGridChunk(int targetCount) {
	if (!GP_PropertiesGrid || !m_rawCanvas) return;
	const auto& doc = m_rawCanvas->GetDocument();
	int total = static_cast<int>(doc.fields.size());
	int endIdx = std::min(total, targetCount);
	if (endIdx <= m_rawPgLoadedCount) return;

	GP_PropertiesGrid->Freeze();

	if (wxPGProperty* moreProp = GP_PropertiesGrid->GetProperty("raw_load_more")) {
		GP_PropertiesGrid->DeleteProperty(moreProp);
	}

	for (int i = m_rawPgLoadedCount; i < endIdx; ++i) {
		const auto& f = doc.fields[i];
		if (!m_rawPgCategories.count(f.category)) {
			m_rawPgCategories[f.category] = GP_PropertiesGrid->Append(new wxPropertyCategory(f.category, "raw_cat_" + f.category));
		}
		wxString label = wxString::Format("[0x%04zX | %zuB] %s", f.offset, f.length, f.name);
		wxPGProperty* prop = GP_PropertiesGrid->AppendIn(m_rawPgCategories[f.category],
			new wxStringProperty(label, wxString::Format("raw_f_%d", i), wxString::FromUTF8(f.decodedValue)));
		GP_PropertiesGrid->SetPropertyReadOnly(prop, true);
		GP_PropertiesGrid->SetPropertyBackgroundColour(prop, wxColour(f.color.Red() / 3, f.color.Green() / 3, f.color.Blue() / 3));
		GP_PropertiesGrid->SetPropertyTextColour(prop, f.isPadding ? wxColour(150, 150, 155) : *wxWHITE);
	}

	m_rawPgLoadedCount = endIdx;

	if (m_rawPgLoadedCount < total) {
		int remaining = total - m_rawPgLoadedCount;
		wxPGProperty* moreProp = GP_PropertiesGrid->Append(new wxStringProperty(
			L"[ + Načíst další ]", "raw_load_more",
			wxString::Format(L"Klikněte pro načtení dalších 500 (%d / %d, zbývá %d)", m_rawPgLoadedCount, total, remaining)));
		GP_PropertiesGrid->SetPropertyReadOnly(moreProp, true);
		GP_PropertiesGrid->SetPropertyBackgroundColour(moreProp, wxColour(45, 70, 95));
		GP_PropertiesGrid->SetPropertyTextColour(moreProp, wxColour(255, 220, 90));
	}

	GP_PropertiesGrid->Thaw();
}

// ============================================================================
// CONTEXT HELP, ABOUT & CURIOSITIES
// ============================================================================

std::string CPal4DFrame::GetCurrentHelpTopicId() const {
	int page = SB_EditorWindowBook->GetSelection();
	if (page == 1 && m_romCanvas) {
		if (m_romCanvas->IsMga0EditMode())        return "minigames/mga0";
		if (m_romCanvas->IsMga1EditMode())        return "minigames/mga1";
		if (m_romCanvas->IsMga2EditMode())        return "minigames/mga2";
		if (m_romCanvas->IsMga3EditMode())        return "minigames/mga3";
		if (m_romCanvas->IsAtomixEditMode())      return "minigames/atomix";
		if (m_romCanvas->IsLocoEditMode())        return "minigames/loco";
		if (m_romCanvas->IsUghEditMode())         return "minigames/ugh";
		if (m_romCanvas->IsBoulderEditMode())     return "minigames/boulder";
		if (m_romCanvas->IsArkEditMode())         return "minigames/arkanoid";
		if (m_romCanvas->IsQuixyEditMode())       return "minigames/quixy";
		if (m_romCanvas->IsAstroEditMode())       return "minigames/astro";
		if (m_romCanvas->IsXQuestEditMode())      return "minigames/xquest";
		if (m_romCanvas->IsTapperEditMode())      return "minigames/tapper";
		if (m_romCanvas->IsQuickmaniaEditMode())  return "minigames/quickmania";
		if (m_romCanvas->IsExeMinigameEditMode()) return "minigames/exe_games";
		if (m_romCanvas->IsMathEditMode())        return "minigames/math";
		if (m_romCanvas->IsPoemsEditMode())       return "minigames/poems";
		if (m_romCanvas->IsZemepisEditMode())     return "minigames/zemepis";
		if (m_romCanvas->IsOmalEditMode())        return "minigames/omal";
		if (m_romCanvas->IsKsichtyEditMode())     return "minigames/ksichty";
		if (m_romCanvas->IsPexesoEditMode())      return "minigames/pexeso";
		if (m_romCanvas->IsPuzzleEditMode())      return "minigames/puzzle";
		if (m_romCanvas->IsPuzzle2EditMode())     return "minigames/puzzle2";
		if (m_romCanvas->IsPuzzle3dEditMode())    return "minigames/puzzle3d";
		if (m_romCanvas->IsKrizovkaEditMode())    return "minigames/krizovka";
		if (m_romCanvas->IsEnglishEditMode())     return "minigames/english";
		if (m_romCanvas->IsMainMenuEditMode())    return "minigames/mainmenu";
		if (m_romCanvas->IsMainMenu2EditMode())   return "minigames/mainmenu2";
		if (m_romCanvas->IsGratulaceEditMode())   return "minigames/gratulace";
		return "editors/rom";
	}
	switch (page) {
	case 2:  return "editors/gfx";
	case 3:  return "editors/cbx";
	case 4:  return "editors/ani";
	case 5:  return "editors/pth";
	case 6:  return "editors/spr";
	case 7:  return "editors/flt";
	case 8:  return "editors/ans";
	case 9:  return "editors/pa";
	case 10: return "editors/lev";
	case 11: return "editors/tlk";
	case 12: return "editors/lay";
	case 13: return "editors/dsk";
	case 14: return "editors/itm";
	case 15: return "editors/mnu";
	case 16: return "editors/def";
	case 17: return "editors/pid";
	case 18: return "editors/fti";
	case 19: return "editors/gid";
	case 20: return "editors/txf";
	case 21: return "editors/cin";
	case 22: return "editors/ini";
	case 23: return "editors/crs";
	case 24: return "editors/audio";
	case 25: return "editors/video";
	case 26: return "raw_viewer";
	default: return "index";
	}
}

void CPal4DFrame::OpenContextHelp() {
	if (!m_helpDialog) {
		m_helpDialog = new HelpDialog(this);
		m_helpDialog->Bind(wxEVT_DESTROY, [this](wxWindowDestroyEvent& e) {
			if (e.GetWindow() == m_helpDialog) m_helpDialog = nullptr;
			e.Skip();
			});
	}
	m_helpDialog->OpenTopic(GetCurrentHelpTopicId());
}

void CPal4DFrame::OpenAboutDialog() {
	AboutDialog dlg(this);
	dlg.ShowModal();
}

void CPal4DFrame::OpenCuriositiesDialog() {
	if (!m_curiositesDialog) {
		m_curiositesDialog = new CuriositesDialog(this);
		m_curiositesDialog->Bind(wxEVT_DESTROY, [this](wxWindowDestroyEvent& e) {
			if (e.GetWindow() == m_curiositesDialog) {
				m_curiositesDialog = nullptr;
			}
			e.Skip();
			});
	}
	if (m_projectManager.IsProjectLoaded()) {
		const auto& proj = m_projectManager.GetCurrentProject();
		m_curiositesDialog->SetProjectEditRoot(proj.projectRoot / "Edit", proj.cdrIssue);
	}
	else {
		m_curiositesDialog->SetProjectEditRoot({}, "");
	}
	m_curiositesDialog->OpenTopic("index");
}

// ============================================================================
// WELCOME SCREEN & FOLDER BROWSER VIEW
// ============================================================================

void CPal4DFrame::BuildWelcomeScreen() {
	if (!VP_WelcomeScreen) return;
	if (RTxt_WelcomeScreen) RTxt_WelcomeScreen->Hide();

	wxSizer* rootSizer = VP_WelcomeScreen->GetSizer();
	if (!rootSizer) {
		rootSizer = new wxBoxSizer(wxVERTICAL);
		VP_WelcomeScreen->SetSizer(rootSizer);
	}
	rootSizer->Clear(false);

	rootSizer->AddStretchSpacer(1);
	wxBoxSizer* centerBox = new wxBoxSizer(wxVERTICAL);

	// 1. Application icon (128x128)
	wxIcon appIcon("IDI_APP_ICON", wxBITMAP_TYPE_ICO_RESOURCE, 128, 128);
	if (appIcon.IsOk()) {
		wxBitmap bmp;
		bmp.CopyFromIcon(appIcon);
		if (bmp.IsOk()) {
			auto* iconCtrl = new wxStaticBitmap(VP_WelcomeScreen, wxID_ANY, bmp);
			centerBox->Add(iconCtrl, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 14);
		}
	}

	// 2. Title & subtitle
	auto* lblTitle = new wxStaticText(VP_WelcomeScreen, wxID_ANY, L"CPal4D Editor");
	lblTitle->SetFont(wxFont(24, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
	centerBox->Add(lblTitle, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 4);

	bool isDark = wxSystemSettings::GetAppearance().IsDark();

	auto* lblCpal = new wxStaticText(VP_WelcomeScreen, wxID_ANY, L"Centauri Production Adventure Language");
	lblCpal->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_ITALIC, wxFONTWEIGHT_BOLD));
	lblCpal->SetForegroundColour(isDark ? wxColour(65, 160, 255) : wxColour(0, 102, 204));
	centerBox->Add(lblCpal, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 10);

	auto* lblDesc = new wxStaticText(
		VP_WelcomeScreen, wxID_ANY,
		L"Modifikační editor pro herní engine CPal2D",
		wxDefaultPosition, wxDefaultSize, wxALIGN_CENTRE_HORIZONTAL
	);
	lblDesc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
	lblDesc->SetForegroundColour(isDark ? wxColour(170, 170, 175) : wxColour(75, 80, 90));
	centerBox->Add(lblDesc, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 26);

	// 3. Primary actions (New / Open Project)
	wxBoxSizer* primaryBtns = new wxBoxSizer(wxHORIZONTAL);

	auto* btnNew = new wxButton(VP_WelcomeScreen, wxID_ANY, L"  Nový projekt  ", wxDefaultPosition, wxSize(190, 42));
	btnNew->SetFont(wxFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
	btnNew->Bind(wxEVT_BUTTON, [this](wxCommandEvent& e) { OnNewProject(e); });

	auto* btnOpen = new wxButton(VP_WelcomeScreen, wxID_ANY, L"  Otevřít projekt  ", wxDefaultPosition, wxSize(190, 42));
	btnOpen->SetFont(wxFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
	btnOpen->Bind(wxEVT_BUTTON, [this](wxCommandEvent& e) { OnOpenProject(e); });

	primaryBtns->Add(btnNew, 0, wxRIGHT, 14);
	primaryBtns->Add(btnOpen, 0, 0, 0);
	centerBox->Add(primaryBtns, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 18);

	// 4. Secondary actions
	wxBoxSizer* secondaryBtns = new wxBoxSizer(wxHORIZONTAL);

	auto* btnSaveEd = new wxButton(VP_WelcomeScreen, wxID_ANY, L"Editor Savu (F10)");
	btnSaveEd->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { SaveEditorDialog dlg(this); dlg.ShowModal(); });

	auto* btnSettings = new wxButton(VP_WelcomeScreen, wxID_ANY, L"Nastavení");
	btnSettings->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OnOpenSettings(); });

	auto* btnHelp = new wxButton(VP_WelcomeScreen, wxID_ANY, L"Nápověda (F1)");
	btnHelp->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OpenContextHelp(); });

	secondaryBtns->Add(btnSaveEd, 0, wxRIGHT, 8);
	secondaryBtns->Add(btnSettings, 0, wxRIGHT, 8);
	secondaryBtns->Add(btnHelp, 0, 0, 0);
	centerBox->Add(secondaryBtns, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 26);

	// 5. Shortcut hints
	centerBox->Add(new wxStaticLine(VP_WelcomeScreen, wxID_ANY, wxDefaultPosition, wxSize(420, -1)), 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 14);

	auto* lblHints = new wxStaticText(
		VP_WelcomeScreen, wxID_ANY,
		L"Ctrl+N  Nový projekt   •   Ctrl+O  Otevřít projekt   •   F10  Editor Savu   •   F1  Nápověda",
		wxDefaultPosition, wxDefaultSize, wxALIGN_CENTRE_HORIZONTAL
	);
	lblHints->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
	lblHints->SetForegroundColour(isDark ? wxColour(135, 135, 140) : wxColour(85, 90, 100));
	centerBox->Add(lblHints, 0, wxALIGN_CENTER_HORIZONTAL);

	rootSizer->Add(centerBox, 0, wxALIGN_CENTER_HORIZONTAL | wxLEFT | wxRIGHT, 20);
	rootSizer->AddStretchSpacer(1);

	VP_WelcomeScreen->Layout();
}

void CPal4DFrame::SetWelcomeMode(bool isWelcome) {
	this->Freeze();

	if (VP_RefTree) VP_RefTree->Show(!isWelcome);
	if (SplitterResFileEditor) SplitterResFileEditor->Show(!isWelcome);

	if (VP_ContentBrowser) {
		VP_ContentBrowser->Show(!isWelcome);
		if (wxSizer* cbSizer = VP_ContentBrowser->GetContainingSizer()) {
			cbSizer->SetMinSize(isWelcome ? wxSize(-1, 0) : wxSize(-1, 250));
		}
	}

	if (NB_ToolsNotebook && WP_HistoryPagePanel) {
		int histIdx = -1;
		for (size_t i = 0; i < NB_ToolsNotebook->GetPageCount(); ++i) {
			if (NB_ToolsNotebook->GetPage(i) == WP_HistoryPagePanel) {
				histIdx = static_cast<int>(i);
				break;
			}
		}

		if (isWelcome && histIdx != -1) {
			if (NB_ToolsNotebook->GetSelection() == histIdx) NB_ToolsNotebook->SetSelection(0);
			NB_ToolsNotebook->RemovePage(histIdx);
			WP_HistoryPagePanel->Hide();
		}
		else if (!isWelcome && histIdx == -1) {
			WP_HistoryPagePanel->Show();
			NB_ToolsNotebook->AddPage(WP_HistoryPagePanel, _("Historie"), false);
		}
	}

	if (NB_ToolsNotebook && NB_ToolsNotebook->GetPageCount() > 0) {
		NB_ToolsNotebook->SetPageText(0, isWelcome ? _("Poslední") : _("Vlastnosti"));
	}
	if (Txt_PropertiesTitle) {
		Txt_PropertiesTitle->SetLabel(isWelcome ? _("Poslední projekty") : _("Nástroje"));
	}
	if (isWelcome) {
		ShowToolsTab(false);
		if (Txt_EditorTitle) Txt_EditorTitle->SetLabel(_("Vítejte"));
	}

	if (VP_Properties && VP_Properties->GetSizer()) {
		VP_Properties->GetSizer()->SetMinSize(wxSize(isWelcome ? 500 : 650, -1));
	}

	this->Layout();
	this->Thaw();
}

void CPal4DFrame::BuildFolderView() {
	if (!SB_EditorWindowBook) return;

	m_folderPanel = new wxPanel(SB_EditorWindowBook, wxID_ANY);
	wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);

	// Header
	wxBoxSizer* headerRow = new wxBoxSizer(wxHORIZONTAL);
	wxBoxSizer* titleCol = new wxBoxSizer(wxVERTICAL);

	m_folderBreadcrumb = new wxStaticText(m_folderPanel, wxID_ANY, "");
	m_folderBreadcrumb->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
	m_folderBreadcrumb->SetForegroundColour(wxColour(65, 160, 255));
	titleCol->Add(m_folderBreadcrumb, 0, wxBOTTOM, 2);

	m_folderTitle = new wxStaticText(m_folderPanel, wxID_ANY, L"Složka");
	m_folderTitle->SetFont(wxFont(18, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
	titleCol->Add(m_folderTitle, 0, wxBOTTOM, 2);

	m_folderInfo = new wxStaticText(m_folderPanel, wxID_ANY, "");
	m_folderInfo->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
	m_folderInfo->SetForegroundColour(wxColour(155, 155, 160));
	titleCol->Add(m_folderInfo, 0);

	headerRow->Add(titleCol, 1, wxALIGN_CENTER_VERTICAL);

	// Action buttons
	wxBoxSizer* actionCol = new wxBoxSizer(wxHORIZONTAL);
	m_btnFolderUp = new wxButton(m_folderPanel, wxID_ANY, L"↑  Nadřazená");
	m_btnFolderExplorer = new wxButton(m_folderPanel, wxID_ANY, L"Otevřít v Průzkumníku");

	m_btnFolderUp->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		if (m_currentFolderItem.IsOk() && m_currentFolderItem != TCtrl_ResTree->GetRootItem()) {
			wxTreeItemId parent = TCtrl_ResTree->GetItemParent(m_currentFolderItem);
			if (parent.IsOk()) {
				TCtrl_ResTree->SelectItem(parent);
				TCtrl_ResTree->EnsureVisible(parent);
			}
		}
		});

	m_btnFolderExplorer->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		if (!m_currentFolderPath.empty() && fs::exists(m_currentFolderPath)) {
			wxLaunchDefaultApplication(m_currentFolderPath.wstring());
		}
		});

	actionCol->Add(m_btnFolderUp, 0, wxRIGHT, 8);
	actionCol->Add(m_btnFolderExplorer, 0);
	headerRow->Add(actionCol, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 16);

	rootSizer->Add(headerRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 22);
	rootSizer->Add(new wxStaticLine(m_folderPanel, wxID_ANY), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 14);

	// Filter bar
	m_folderFilter = new wxSearchCtrl(m_folderPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize);
	m_folderFilter->ShowSearchButton(true);
	m_folderFilter->ShowCancelButton(true);
	m_folderFilter->SetDescriptiveText(L"Filtrovat soubory a podsložky...");
	m_folderFilter->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { RefreshFolderList(); });
	m_folderFilter->Bind(wxEVT_SEARCHCTRL_CANCEL_BTN, [this](wxCommandEvent&) {
		m_folderFilter->Clear();
		RefreshFolderList();
		});
	rootSizer->Add(m_folderFilter, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 22);

	// File / folder list
	m_folderItemsList = new wxListCtrl(m_folderPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
		wxLC_REPORT | wxLC_SINGLE_SEL | wxBORDER_SIMPLE);
	m_folderItemsList->SetDoubleBuffered(true);
	m_folderItemsList->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));

	if (wxSystemSettings::GetAppearance().IsDark()) {
		m_folderItemsList->SetBackgroundColour(wxColour(30, 30, 32));
		m_folderItemsList->SetTextColour(wxColour(220, 220, 220));
	}

	m_folderItemsList->InsertColumn(0, L"Název", wxLIST_FORMAT_LEFT, 360);
	m_folderItemsList->InsertColumn(1, L"Typ", wxLIST_FORMAT_LEFT, 140);
	m_folderItemsList->InsertColumn(2, L"Velikost", wxLIST_FORMAT_RIGHT, 110);

	m_folderItemsList->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
		int w = m_folderItemsList->GetClientSize().GetWidth();
		if (w > 280) {
			m_folderItemsList->SetColumnWidth(1, 140);
			m_folderItemsList->SetColumnWidth(2, 110);
			m_folderItemsList->SetColumnWidth(0, std::max(150, w - 254));
		}
		e.Skip();
		});

	auto openSelected = [this]() {
		long sel = m_folderItemsList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (sel != -1 && sel < (long)m_folderVisibleIds.size() && m_folderVisibleIds[sel].IsOk()) {
			wxTreeItemId target = m_folderVisibleIds[sel];
			TCtrl_ResTree->Expand(m_currentFolderItem);
			TCtrl_ResTree->SelectItem(target);
			TCtrl_ResTree->EnsureVisible(target);
		}
		};

	m_folderItemsList->Bind(wxEVT_LIST_ITEM_ACTIVATED, [openSelected](wxListEvent&) { openSelected(); });
	m_folderItemsList->Bind(wxEVT_KEY_DOWN, [this, openSelected](wxKeyEvent& e) {
		if (e.GetKeyCode() == WXK_BACK && m_btnFolderUp->IsEnabled()) {
			if (m_currentFolderItem.IsOk() && m_currentFolderItem != TCtrl_ResTree->GetRootItem()) {
				wxTreeItemId parent = TCtrl_ResTree->GetItemParent(m_currentFolderItem);
				if (parent.IsOk()) {
					TCtrl_ResTree->SelectItem(parent);
					TCtrl_ResTree->EnsureVisible(parent);
				}
			}
			return;
		}
		if (e.GetKeyCode() == WXK_RETURN || e.GetKeyCode() == WXK_NUMPAD_ENTER) {
			openSelected();
			return;
		}
		e.Skip();
		});

	rootSizer->Add(m_folderItemsList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 22);
	m_folderPanel->SetSizer(rootSizer);

	SB_EditorWindowBook->AddPage(m_folderPanel, L"Složka", false);
	m_folderPageIdx = static_cast<int>(SB_EditorWindowBook->GetPageCount()) - 1;
}

void CPal4DFrame::RefreshFolderList() {
	if (!m_folderItemsList) return;
	wxString filter = m_folderFilter ? m_folderFilter->GetValue().Lower() : wxString();

	m_folderItemsList->Freeze();
	m_folderItemsList->DeleteAllItems();
	m_folderVisibleIds.clear();

	long row = 0;
	for (const auto& entry : m_folderEntries) {
		if (!filter.IsEmpty() && !entry.name.Lower().Contains(filter) && !entry.typeLabel.Lower().Contains(filter)) {
			continue;
		}
		long idx = m_folderItemsList->InsertItem(row, entry.isDir ? (L"▸  " + entry.name) : (L"    " + entry.name));
		m_folderItemsList->SetItem(idx, 1, entry.typeLabel);
		m_folderItemsList->SetItem(idx, 2, entry.sizeLabel);
		if (entry.isDir) {
			bool isDark = wxSystemSettings::GetAppearance().IsDark();
			m_folderItemsList->SetItemTextColour(idx, isDark ? wxColour(100, 190, 255) : wxColour(0, 95, 190));
		}
		m_folderVisibleIds.push_back(entry.item);
		row++;
	}
	m_folderItemsList->Thaw();
}

void CPal4DFrame::ShowFolderView(wxTreeItemId folderItem, const fs::path& folderPath) {
	if (m_activeEditor) {
		m_activeEditor->Clear();
		m_activeEditor = nullptr;
	}

	if (NB_ToolsNotebook) NB_ToolsNotebook->SetSelection(0);
	ShowToolsTab(false);
	SetContentBrowserVisible(false);

	m_currentFolderItem = folderItem;
	m_currentFolderPath = folderPath;

	wxString folderName = TCtrl_ResTree->GetItemText(folderItem);
	if (Txt_EditorTitle) Txt_EditorTitle->SetLabel(L"Složka - " + folderName);

	wxString breadcrumb;
	wxTreeItemId cur = folderItem;
	while (cur.IsOk()) {
		wxString part = TCtrl_ResTree->GetItemText(cur);
		breadcrumb = breadcrumb.IsEmpty() ? part : (part + L"  ›  " + breadcrumb);
		cur = TCtrl_ResTree->GetItemParent(cur);
	}

	m_folderEntries.clear();
	int childFolders = 0, childFiles = 0;
	auto rootEdit = m_projectManager.GetCurrentProject().projectRoot / "Edit";

	wxTreeItemIdValue cookie;
	wxTreeItemId child = TCtrl_ResTree->GetFirstChild(folderItem, cookie);
	while (child.IsOk()) {
		FolderEntry fe;
		fe.item = child;
		fe.name = TCtrl_ResTree->GetItemText(child);
		fe.isDir = TCtrl_ResTree->ItemHasChildren(child);

		if (fe.isDir) {
			fe.typeLabel = L"Složka";
			fe.sizeLabel = L"—";
			childFolders++;
		}
		else {
			wxString editorTitle;
			GetEditorPageIndex(fe.name.ToStdString(), editorTitle);
			fe.typeLabel = (editorTitle == "Vítejte") ? wxString(L"Soubor") : (editorTitle + L" soubor");

			std::string childRel = GetFullPathFromTreeItem(child);
			fs::path childEdited = m_projectManager.GetEditedFilePath(childRel);
			fs::path childDisk = fs::exists(childEdited) ? childEdited : (rootEdit / childRel);
			if (fs::exists(childDisk) && fs::is_regular_file(childDisk)) {
				uintmax_t sz = fs::file_size(childDisk);
				if (sz >= 1024 * 1024) fe.sizeLabel = wxString::Format("%.2f MB", sz / (1024.0 * 1024.0));
				else if (sz >= 1024)   fe.sizeLabel = wxString::Format("%.1f KB", sz / 1024.0);
				else                   fe.sizeLabel = wxString::Format("%ju B", sz);
			}
			else {
				fe.sizeLabel = L"—";
			}
			childFiles++;
		}
		m_folderEntries.push_back(std::move(fe));
		child = TCtrl_ResTree->GetNextChild(folderItem, cookie);
	}

	uintmax_t totalSize = 0;
	int totalFiles = 0;
	if (fs::exists(folderPath) && fs::is_directory(folderPath)) {
		for (auto& p : fs::recursive_directory_iterator(folderPath)) {
			if (p.is_regular_file()) { totalFiles++; totalSize += fs::file_size(p.path()); }
		}
	}
	double sizeMb = static_cast<double>(totalSize) / (1024.0 * 1024.0);

	if (m_folderPageIdx >= 0 && m_folderPanel) {
		m_folderBreadcrumb->SetLabel(breadcrumb);
		m_folderTitle->SetLabel(folderName);
		m_folderInfo->SetLabel(wxString::Format(
			L"%d složek  •  %d souborů  •  Celkem %.2f MB   (Dvojklik nebo Enter otevře položku)",
			childFolders, childFiles, sizeMb
		));
		m_btnFolderUp->Enable(folderItem != TCtrl_ResTree->GetRootItem());
		m_btnFolderExplorer->Enable(fs::exists(folderPath));
		if (m_folderFilter) m_folderFilter->ChangeValue("");

		RefreshFolderList();
		SB_EditorWindowBook->SetSelection(m_folderPageIdx);
		m_folderPanel->Layout();
	}

	GP_PropertiesGrid->Clear();
	if (fs::exists(folderPath) && fs::is_directory(folderPath)) {
		wxPGProperty* cat = GP_PropertiesGrid->Append(new wxPropertyCategory(_("Vlastnosti složky"), "Cat_Folder_Info"));
		GP_PropertiesGrid->AppendIn(cat, new wxStringProperty(_("Název"), "fld_name", folderName))->ChangeFlag(wxPG_PROP_READONLY, true);
		GP_PropertiesGrid->AppendIn(cat, new wxIntProperty(_("Počet souborů (včetně podsložek)"), "fld_count", totalFiles))->ChangeFlag(wxPG_PROP_READONLY, true);
		GP_PropertiesGrid->AppendIn(cat, new wxStringProperty(_("Velikost na disku"), "fld_size", wxString::Format("%.2f MB", sizeMb)))->ChangeFlag(wxPG_PROP_READONLY, true);
	}
	else {
		UpdateWelcomePropertyGrid();
	}
}

void CPal4DFrame::SetContentBrowserVisible(bool show) {
	if (!VP_ContentBrowser || !GetSizer()) return;
	if (VP_ContentBrowser->IsShown() == show) return;

	if (wxSizer* cbSizer = VP_ContentBrowser->GetContainingSizer()) {
		cbSizer->SetMinSize(show ? wxSize(-1, 250) : wxSize(-1, 0));
		GetSizer()->Show(cbSizer, show, true);
	}
	VP_ContentBrowser->Show(show);
	Layout();
}

// ============================================================================
// WEBSCORE PATCH & STARTUP AUTO-LOAD
// ============================================================================

static bool AreFilesIdentical(const fs::path& a, const fs::path& b) {
	std::error_code ec;
	if (!fs::exists(a, ec) || !fs::exists(b, ec)) return false;
	if (fs::file_size(a, ec) != fs::file_size(b, ec)) return false;

	std::ifstream fa(a, std::ios::binary);
	std::ifstream fb(b, std::ios::binary);
	if (!fa || !fb) return false;

	return std::equal(
		std::istreambuf_iterator<char>(fa.rdbuf()),
		std::istreambuf_iterator<char>(),
		std::istreambuf_iterator<char>(fb.rdbuf())
	);
}

bool CPal4DFrame::IsWebScorePatchInstalled() const {
	if (!m_projectManager.IsProjectLoaded()) return false;
	const fs::path& gameDir = m_projectManager.GetCurrentProject().gameDirectory;
	if (gameDir.empty() || !fs::exists(gameDir)) return false;

	fs::path srcDll = fs::path("resource/external/version.dll");
	fs::path dstDll = gameDir / "version.dll";
	return AreFilesIdentical(srcDll, dstDll);
}

void CPal4DFrame::OnInstallWebScorePatch(wxCommandEvent&) {
	if (!m_projectManager.IsProjectLoaded()) {
		wxMessageBox(_("Nejprve musíte vytvořit nebo otevřít projekt!"), _("Chyba"), wxOK | wxICON_WARNING, this);
		return;
	}

	const fs::path& gameDir = m_projectManager.GetCurrentProject().gameDirectory;
	if (gameDir.empty() || !fs::exists(gameDir)) {
		wxMessageBox(_("Složka s hrou neexistuje! Zkontrolujte nastavení projektu."), _("Chyba"), wxOK | wxICON_ERROR, this);
		return;
	}

	fs::path srcDll = fs::path("resource/external/version.dll");
	fs::path srcIni = fs::path("resource/external/cpprx.cp4scr");
	fs::path dstDll = gameDir / "version.dll";
	fs::path dstIni = gameDir / "cpprx.cp4scr";

	if (!fs::exists(srcDll)) {
		wxMessageBox(_("Zdrojový soubor 'resource/external/version.dll' nebyl nalezen!"), _("Chyba"), wxOK | wxICON_ERROR, this);
		return;
	}

	try {
		if (fs::exists(dstDll)) {
			if (AreFilesIdentical(srcDll, dstDll)) {
				if (fs::exists(srcIni) && !fs::exists(dstIni)) {
					fs::copy_file(srcIni, dstIni);
				}

				int ans = wxMessageBox(
					_("Patch pro online žebříčky (version.dll) je ve složce hry již nainstalován a aktuální.\n\nChcete jej ze složky hry odebrat?"),
					_("Online žebříčky jsou již aktivní"),
					wxYES_NO | wxNO_DEFAULT | wxICON_INFORMATION,
					this
				);
				if (ans == wxYES) {
					fs::remove(dstDll);
					if (fs::exists(dstIni)) fs::remove(dstIni);
					if (MS_StatusBar) MS_StatusBar->SetStatusText(_("Patch pro online žebříčky byl ze složky hry odebrán."));
					wxMessageBox(_("Patch pro online žebříčky byl úspěšně odebrán ze složky hry."), _("Odebráno"), wxOK | wxICON_INFORMATION, this);
				}
				return;
			}
			else {
				fs::copy_file(srcDll, dstDll, fs::copy_options::overwrite_existing);
				if (fs::exists(srcIni) && !fs::exists(dstIni)) {
					fs::copy_file(srcIni, dstIni);
				}
				if (MS_StatusBar) MS_StatusBar->SetStatusText(_("Patch pro online žebříčky byl aktualizován."));
				wxMessageBox(_("Existující soubor version.dll ve složce hry byl aktualizován na nejnovější verzi!"), _("Aktualizováno"), wxOK | wxICON_INFORMATION, this);
				return;
			}
		}

		// Fresh install
		fs::copy_file(srcDll, dstDll, fs::copy_options::overwrite_existing);
		if (fs::exists(srcIni) && !fs::exists(dstIni)) {
			fs::copy_file(srcIni, dstIni);
		}

		if (MS_StatusBar) MS_StatusBar->SetStatusText(_("Patch pro online žebříčky byl nainstalován do složky hry."));
		wxMessageBox(
			wxString::Format(_("Patch pro online žebříčky (version.dll) byl úspěšně zkopírován do složky hry:\n%s"), gameDir.wstring()),
			_("Úspěch"),
			wxOK | wxICON_INFORMATION,
			this
		);
	}
	catch (const std::exception& ex) {
		wxMessageBox(
			wxString::Format(_("Operace selhala (zkontrolujte, zda hra právě neběží nebo máte práva k zápisu):\n%s"), ex.what()),
			_("Chyba zápisu"),
			wxOK | wxICON_ERROR,
			this
		);
	}
}

void CPal4DFrame::AutoLoadLastProject() {
	if (wxConfigBase::Get()->ReadBool("/Settings/RememberLastProject", false)) {
		auto recents = GetRecentProjects();
		if (!recents.empty() && fs::exists(recents[0])) {
			LoadProjectFromPath(recents[0]);
		}
	}
}