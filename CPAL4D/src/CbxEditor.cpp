#include "CbxEditor.h"
#include "CbxEncoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>
#include <functional>
#include <memory>
#include <utility>
#include <string>

// Generic lambda-backed undo/redo command for CBX polygon edits.
class CbxModifyCommand : public ICommand {
private:
	std::function<void()> m_undo, m_execute;
	std::string m_desc;
public:
	CbxModifyCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
		: m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
	void Execute() override { m_execute(); }
	void Undo() override { m_undo(); }
	std::string GetModuleName() const override { return "CBX Editor"; }
	std::string GetDescription() const override { return m_desc; }
};

// Initializes the CBX sidebar tools panel and wires bidirectional callbacks with CbxCanvas.
CbxEditor::CbxEditor(CbxCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxScrolledWindow* toolsContainer)
	: m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar), m_toolsContainer(toolsContainer) {

	if (m_toolsContainer) {
		m_toolsPanel = new P_CbxToolsPanel(m_toolsContainer);
		m_toolsPanel->Hide();

		// Tool mode radio buttons & delete action
		m_toolsPanel->RdBtn_SelectHitbox->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) {
			if (!m_isUpdatingUI) SetToolMode(0);
			if (m_canvas) m_canvas->SetFocus();
			});

		m_toolsPanel->RdBtn_CreatePolygonCollision->Bind(wxEVT_RADIOBUTTON, [this](wxCommandEvent&) {
			if (!m_isUpdatingUI) SetToolMode(1);
			if (m_canvas) m_canvas->SetFocus();
			});

		m_toolsPanel->Btn_DeleteCollision->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
			DeleteNode();
			if (m_canvas) m_canvas->SetFocus();
			});

		// Collision ID and Flag spin controls (updates selected polygon and refreshes PropertyGrid)
		auto onIdChange = [this](wxCommandEvent& e) {
			if (m_isUpdatingUI || !m_canvas) return;
			int activeId = m_canvas->GetSelectedPolygonId();
			if (activeId != -1) {
				CbxPolygon* poly = m_canvas->GetPolygonById(activeId);
				if (poly) {
					poly->cbxId = m_toolsPanel->SpnCtrl_CollisionId->GetValue();
					m_canvas->SetSceneDirect(m_canvas->GetScene());
					if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
				}
			}
			};
		m_toolsPanel->SpnCtrl_CollisionId->Bind(wxEVT_SPINCTRL, onIdChange);
		m_toolsPanel->SpnCtrl_CollisionId->Bind(wxEVT_TEXT, onIdChange);

		auto onFlagChange = [this](wxCommandEvent& e) {
			if (m_isUpdatingUI || !m_canvas) return;
			int activeId = m_canvas->GetSelectedPolygonId();
			if (activeId != -1) {
				CbxPolygon* poly = m_canvas->GetPolygonById(activeId);
				if (poly) {
					poly->flag = m_toolsPanel->SpnCtrl_CollisionFlag->GetValue();
					m_canvas->SetSceneDirect(m_canvas->GetScene());
					if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
				}
			}
			};
		m_toolsPanel->SpnCtrl_CollisionFlag->Bind(wxEVT_SPINCTRL, onFlagChange);
		m_toolsPanel->SpnCtrl_CollisionFlag->Bind(wxEVT_TEXT, onFlagChange);

		// Grid overlay & snap-to-grid controls
		m_toolsPanel->ChcB_ShowGridCbx->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
			if (m_canvas && !m_isUpdatingUI) {
				m_canvas->SetGridShown(e.IsChecked());
				UpdateToolsUI();
				m_canvas->SetFocus();
			}
			});

		m_toolsPanel->ChcB_SnapGridCbx->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
			if (m_canvas && !m_isUpdatingUI) {
				m_canvas->SetSnapEnabled(e.IsChecked());
				UpdateToolsUI();
				m_canvas->SetFocus();
			}
			});

		m_toolsPanel->Sld_GridSizeCbx->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
			if (m_canvas && !m_isUpdatingUI) {
				m_canvas->SetGridSize(e.GetInt());
				m_canvas->SetFocus();
			}
			});

		// Polygon layer list selection
		m_toolsPanel->LsB_Layers->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
			int sel = e.GetSelection();
			if (sel != wxNOT_FOUND && m_canvas) {
				intptr_t polyId = (intptr_t)m_toolsPanel->LsB_Layers->GetClientData(sel);
				m_canvas->SelectPolygon((int)polyId);
				m_canvas->SetFocus();
			}
			});

		m_toolsPanel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) { e.Skip(); });
	}

	// Wire canvas undo history, geometry change, and selection callbacks
	if (m_canvas) {
		m_canvas->cb_PushHistory = [this](const CbxScene& oldScene, const CbxScene& newScene, const std::string& actionDesc) {
			auto execute = [this, newScene]() { m_canvas->SetSceneDirect(newScene); if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
			auto undo = [this, oldScene]() { m_canvas->SetSceneDirect(oldScene); if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
			GlobalHistory::GetInstance().AddCommand(std::make_shared< CbxModifyCommand >(actionDesc, undo, execute));
			};
		m_canvas->cb_PathsChanged = [this]() { if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); } UpdateToolsUI(); };
		m_canvas->cb_SelectionChanged = [this]() { UpdateToolsUI(); };
	}
}

// Loads a .cbx file (preferring any Edited copy), populates the canvas, and shows the CBX tools panel.
void CbxEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
	if (!m_canvas || !m_projectManager) return;
	m_relativePath = relativePath;

	std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(relativePath);
	std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
	std::filesystem::path dataPath = std::filesystem::exists(editedPath) ? editedPath : originalPath;

	m_fileName = dataPath.filename().string();
	if (m_statusBar) m_statusBar->SetStatusText("Načítání CBX kolizí...");

	m_canvas->LoadCbxFile(dataPath, originalPath, editRoot);
	if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("CBX kolize načteny: Nalezeno %d boxů.", m_canvas->GetPolygonCount()));
	ShowTools();
}

// Clears the canvas, layer list, and PropertyGrid reference.
void CbxEditor::Clear() {
	if (m_canvas) { m_canvas->SetEditMode(false); m_canvas->ClearCanvas(); }
	if (m_toolsPanel) m_toolsPanel->LsB_Layers->Clear();
	m_pg = nullptr;
}

bool CbxEditor::Save() {
	if (!IsDirty()) { wxMessageBox(L"Žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
	return InternalSave(false);
}

bool CbxEditor::SilentSave() { return InternalSave(true); }

// Encodes the polygon scene to the Edited folder and records the modification in the project database.
bool CbxEditor::InternalSave(bool silent) {
	if (!m_canvas || !m_projectManager) return false;

	std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
	std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(m_relativePath);

	if (CbxEncoder::Encode(originalPath.string(), savePath.string(), m_canvas->GetScene())) {
		m_projectManager->SaveCbxModification(m_relativePath, "1");
		m_canvas->MarkSaved();

		if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
		UpdateToolsUI();

		if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: CBX uložen." : "CBX kolize úspěšně uloženy.");
		if (!silent) wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()), L"Uloženo", wxOK | wxICON_INFORMATION);

		return true;
	}

	wxMessageBox(L"Nepodařilo se zapsat fyzický CBX soubor!", L"Chyba uložení", wxOK | wxICON_ERROR);
	return false;
}

// Deletes the Edited .cbx file and DB flag, clears undo history, and reloads the original game file.
void CbxEditor::RevertChanges() {
	if (m_relativePath.empty() || !m_projectManager) return;

	int answer = wxMessageBox(L"Opravdu chcete obnovit původní CBX soubor a smazat záznam z databáze?", L"Obnova", wxYES_NO | wxICON_WARNING);
	if (answer == wxYES) {
		m_projectManager->ClearCbxModifications(m_relativePath);

		std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
		if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

		GlobalHistory::GetInstance().ClearHistory();
		LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

		if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }

		wxMessageBox(L"Soubor byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
	}
}

bool CbxEditor::IsDirty() const {
	return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

// Routes shared main-toolbar actions (Edit Mode + notebook tab switch, Save, Select/Draw tools, Delete).
void CbxEditor::OnAction(EditorAction action) {
	if (!m_canvas) return;

	if (action == EditorAction::ToggleEditMode) {
		bool isEditing = !m_canvas->IsEditMode();
		m_canvas->SetEditMode(isEditing);
		SetToolMode(isEditing ? 0 : -1);

		if (m_statusBar) {
			m_statusBar->SetStatusText(isEditing ? L"Režim úprav CBX AKTIVOVÁN." : L"Režim úprav CBX VYPNUT.");
		}
		UpdateToolsUI();

		// Automatically switch the sidebar notebook between Properties (0) and the Tools page
		if (m_toolsContainer) {
			wxWindow* current = m_toolsContainer->GetParent();
			while (current) {
				wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
				if (book) {
					for (size_t i = 0; i < book->GetPageCount(); i++) {
						wxWindow* page = book->GetPage(i);
						if (page == m_toolsContainer || m_toolsContainer->GetParent() == page || (m_toolsContainer->GetParent() && m_toolsContainer->GetParent()->GetParent() == page)) {
							book->SetSelection(m_canvas->IsEditMode() ? i : 0);
							break;
						}
					}
					break;
				}
				current = current->GetParent();
			}
		}
	}
	else if (action == EditorAction::SaveMemory) {
		Save();
	}

	if (m_canvas->IsEditMode()) {
		if (action == EditorAction::ToolSelect) SetToolMode(0);
		else if (action == EditorAction::ToolDrawPoly) SetToolMode(1);
		else if (action == EditorAction::DeleteSelected) DeleteNode();
	}
}

void CbxEditor::SetToolMode(int mode) {
	if (m_canvas) { m_canvas->SetToolMode(mode); UpdateToolsUI(); }
}

void CbxEditor::DeleteNode() {
	if (m_canvas) m_canvas->DeleteSelectedNode();
}

void CbxEditor::ToggleGrid() {
	if (m_canvas) { m_canvas->SetGridShown(!m_canvas->IsGridShown()); UpdateToolsUI(); }
}

void CbxEditor::ToggleSnap() {
	if (m_canvas) { m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled()); UpdateToolsUI(); }
}

// Mounts the CBX tools panel inside the shared sidebar container, hiding any other editor's panel.
void CbxEditor::ShowTools() {
	if (!m_toolsPanel || !m_toolsContainer) return;
	for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
		if (node->GetData() != m_toolsPanel) node->GetData()->Hide();
	}
	wxSizer* sizer = m_toolsContainer->GetSizer();
	if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
	sizer->Clear(false);
	sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);
	m_toolsPanel->Show();
	UpdateToolsUI();
	m_toolsContainer->Layout();
	sizer->FitInside(m_toolsContainer);
}

void CbxEditor::HideTools() { if (m_toolsPanel) m_toolsPanel->Hide(); }

// Synchronizes tool radio buttons, grid controls, polygon layer list, and selected ID/Flag spinboxes.
void CbxEditor::UpdateToolsUI() {
	if (!m_toolsPanel || !m_canvas || m_isUpdatingUI) return;
	m_isUpdatingUI = true;

	bool isEdit = m_canvas->IsEditMode();
	if (m_toolsPanel->IsEnabled() != isEdit) {
		m_toolsPanel->Enable(isEdit);
	}

	if (isEdit) {
		int mode = m_canvas->GetToolMode();
		m_toolsPanel->RdBtn_SelectHitbox->SetValue(mode == 0);
		m_toolsPanel->RdBtn_CreatePolygonCollision->SetValue(mode == 1);

		if (m_toolsPanel->ChcB_ShowGridCbx->GetValue() != m_canvas->IsGridShown()) m_toolsPanel->ChcB_ShowGridCbx->SetValue(m_canvas->IsGridShown());
		if (m_toolsPanel->ChcB_SnapGridCbx->GetValue() != m_canvas->IsSnapEnabled()) m_toolsPanel->ChcB_SnapGridCbx->SetValue(m_canvas->IsSnapEnabled());
		if (m_canvas->GetGridSize() > 0 && m_toolsPanel->Sld_GridSizeCbx->GetValue() != m_canvas->GetGridSize()) m_toolsPanel->Sld_GridSizeCbx->SetValue(m_canvas->GetGridSize());

		// Rebuild the layer listbox only when polygon count or IDs have changed
		const auto& polys = m_canvas->GetScene().polygons;
		bool needsRebuildLayers = false;

		if (m_toolsPanel->LsB_Layers->GetCount() != polys.size()) {
			needsRebuildLayers = true;
		}
		else {
			for (size_t i = 0; i < polys.size(); i++) {
				if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) != polys[i].id) {
					needsRebuildLayers = true; break;
				}
			}
		}

		if (needsRebuildLayers) {
			m_toolsPanel->LsB_Layers->Clear();
			for (const auto& poly : polys) {
				wxString name = wxString::Format("Kolize ID: %d", poly.cbxId);
				m_toolsPanel->LsB_Layers->Append(name, (void*)(intptr_t)poly.id);
			}
		}

		// Sync active selection and ID/Flag spinboxes
		int activeId = m_canvas->GetSelectedPolygonId();
		if (activeId != -1) {
			for (unsigned int i = 0; i < m_toolsPanel->LsB_Layers->GetCount(); i++) {
				if ((intptr_t)m_toolsPanel->LsB_Layers->GetClientData(i) == activeId) {
					if (m_toolsPanel->LsB_Layers->GetSelection() != i) m_toolsPanel->LsB_Layers->SetSelection(i);
					break;
				}
			}

			CbxPolygon* poly = m_canvas->GetPolygonById(activeId);
			if (poly) {
				m_toolsPanel->SpnCtrl_CollisionId->Enable(true);
				m_toolsPanel->SpnCtrl_CollisionFlag->Enable(true);

				if (m_toolsPanel->SpnCtrl_CollisionId->GetValue() != poly->cbxId) {
					m_toolsPanel->SpnCtrl_CollisionId->SetValue(poly->cbxId);
				}
				if (m_toolsPanel->SpnCtrl_CollisionFlag->GetValue() != poly->flag) {
					m_toolsPanel->SpnCtrl_CollisionFlag->SetValue(poly->flag);
				}
			}
		}
		else {
			m_toolsPanel->LsB_Layers->SetSelection(wxNOT_FOUND);
			m_toolsPanel->SpnCtrl_CollisionId->Enable(false);
			m_toolsPanel->SpnCtrl_CollisionId->SetValue(0);
			m_toolsPanel->SpnCtrl_CollisionFlag->Enable(false);
			m_toolsPanel->SpnCtrl_CollisionFlag->SetValue(0);
		}

		m_toolsPanel->Btn_DeleteCollision->Enable(activeId != -1);
	}

	m_isUpdatingUI = false;
}

// Populates the PropertyGrid with file metadata, display options, and per-polygon vertices/flags.
void CbxEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
	if (!m_canvas) return;
	m_pg = pg;
	int count = m_canvas->GetPolygonCount();
	pg->Clear();

	wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti CBX", "Cat_CBX"));
	pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "cbx_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
	pg->AppendIn(catBase, new wxIntProperty("Počet kolizních boxů", "cbx_count", count))->ChangeFlag(wxPG_PROP_READONLY, true);

	wxPGProperty* catDisp = pg->Append(new wxPropertyCategory("Nastavení zobrazení", "Cat_CBX_Disp"));
	wxPGProperty* pBgW = pg->AppendIn(catDisp, new wxBoolProperty("Bílé testovací pozadí", "cbx_bg_white", m_canvas->IsWhiteBackground()));
	pg->SetPropertyAttribute(pBgW, wxPG_BOOL_USE_CHECKBOX, true);

	for (int i = 0; i < count; ++i) {
		CbxPolygon* poly = m_canvas->GetPolygon(i);
		wxString catName = wxString::Format("Kolize [ID: %d]", poly->cbxId);
		wxPGProperty* catItem = pg->Append(new wxPropertyCategory(catName, wxString::Format("cbx_cat_%d", poly->id)));

		pg->AppendIn(catItem, new wxIntProperty("Počet bodů", wxString::Format("cbx_obj_%d_pts", poly->id), (int)poly->points.size()))->ChangeFlag(wxPG_PROP_READONLY, true);
		pg->AppendIn(catItem, new wxIntProperty("True ID", wxString::Format("cbx_obj_%d_cbxid", poly->id), poly->cbxId));
		pg->AppendIn(catItem, new wxIntProperty("Flag", wxString::Format("cbx_obj_%d_flag", poly->id), poly->flag));

		// Read-only vertex coordinate readout
		for (size_t p = 0; p < poly->points.size(); ++p) {
			wxString ptStr = wxString::Format("[%.1f, %.1f]", poly->points[p].m_x, poly->points[p].m_y);
			wxPGProperty* prop = pg->AppendIn(catItem, new wxStringProperty(wxString::Format("Bod %d", (int)p), wxString::Format("cbx_obj_%d_p_%d", poly->id, (int)p), ptStr));
			prop->ChangeFlag(wxPG_PROP_READONLY, true);
		}

		wxPGProperty* pVis = pg->AppendIn(catItem, new wxBoolProperty("Viditelnost", wxString::Format("cbx_obj_%d_vis", poly->id), poly->isVisible));
		pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
	}
}

// Applies PropertyGrid edits (white background, polygon visibility, True ID, flag, or vertex coordinates).
void CbxEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
	if (!m_canvas) return;
	wxString name = event.GetProperty()->GetName();

	if (name == "cbx_bg_white") {
		m_canvas->SetWhiteBackground(event.GetProperty()->GetValue().GetBool());
	}
	else if (name.StartsWith("cbx_obj_")) {
		long objId;
		if (name.Mid(8).BeforeFirst('_').ToLong(&objId)) {
			CbxPolygon* poly = m_canvas->GetPolygonById((int)objId);
			if (poly) {
				if (name.EndsWith("_vis")) {
					m_canvas->SetPolygonVisibility((int)objId, event.GetProperty()->GetValue().GetBool());
				}
				else if (name.EndsWith("_cbxid")) {
					poly->cbxId = event.GetProperty()->GetValue().GetInteger();
					m_canvas->SetSceneDirect(m_canvas->GetScene());
					UpdateToolsUI();
				}
				else if (name.EndsWith("_flag")) {
					poly->flag = event.GetProperty()->GetValue().GetInteger();
					m_canvas->SetSceneDirect(m_canvas->GetScene());
					UpdateToolsUI();
				}
				else if (name.Contains("_p_")) {
					long ptIdx;
					wxString ptStr = name.AfterLast('_');
					if (ptStr.ToLong(&ptIdx) && ptIdx >= 0 && ptIdx < (long)poly->points.size()) {
						wxString valStr = event.GetProperty()->GetValue().GetString();
						valStr.Replace("[", ""); valStr.Replace("]", "");
						double x, y;
						if (valStr.BeforeFirst(',').ToDouble(&x) && valStr.AfterFirst(',').ToDouble(&y)) {
							poly->points[ptIdx] = wxPoint2DDouble(x, y);
							m_canvas->SetSceneDirect(m_canvas->GetScene());
							UpdateToolsUI();
						}
					}
				}
			}
		}
	}
}