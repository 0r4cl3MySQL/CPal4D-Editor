#include "AnsEditor.h"
#include "AnsEncoder.h"
#include "GfxDecoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <cstring>

// Defined in PidCanvas.cpp
extern wxString PidGetCharacterName(int type);

// Generic lambda-backed undo/redo command for ANS canvas and tools-panel edits.
class AnsModifyCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
    std::string m_desc;
public:
    AnsModifyCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "ANS Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Resolves a game-internal asset path against exported archive roots in priority order.
static std::filesystem::path ResolveAnsAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot) {
    if (internalPath.empty()) return std::filesystem::path();
    std::string normalized = internalPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');

    std::filesystem::path tryCdromek = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(tryCdromek)) return tryCdromek;

    std::filesystem::path trySpeech = editRoot / "Exported-speech.res" / normalized;
    if (std::filesystem::exists(trySpeech)) return trySpeech;

    std::filesystem::path tryDirect = editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;

    return std::filesystem::path();
}

// Initializes the ANS sidebar tools panel and wires bidirectional callbacks with AnsCanvas.
AnsEditor::AnsEditor(
    AnsCanvas* canvas,
    ProjectManager* pm,
    wxStatusBar* statusBar,
    wxScrolledWindow* toolsContainer,
    wxStaticText* titleLabel
)
    : m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar), m_toolsContainer(toolsContainer), m_titleLabel(titleLabel)
{
    if (m_toolsContainer) {
        m_toolsPanel = new P_AnsToolsPanel(m_toolsContainer);
        m_toolsPanel->Hide();

        m_toolsPanel->SpnCtrl_XPos->SetRange(-2000, 9999);
        m_toolsPanel->SpnCtrl_YPos->SetRange(-2000, 9999);
        m_toolsPanel->SpnCtrl_StereoCenter->SetRange(-9990, 9990);
        m_toolsPanel->Sld_StereoPan->SetRange(-9990, 9990);

        // 1. Channel list selection
        m_toolsPanel->LsB_LayersList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
            int sel = e.GetSelection();
            if (sel != wxNOT_FOUND && m_canvas && !m_isUpdatingUI) {
                intptr_t idx = (intptr_t)m_toolsPanel->LsB_LayersList->GetClientData(sel);
                m_canvas->SelectChannelByIndex((int)idx);
                m_canvas->SetFocus();
            }
            });

        // 2. X & Y position spin controls
        auto onXPosChange = [this](wxSpinEvent&) {
            if (m_isUpdatingUI || !m_canvas || !m_canvas->IsEditMode()) return;
            int selIdx = m_canvas->GetSelectedChannelIndex();
            const auto& objs = m_canvas->GetScene().objects;
            if (selIdx >= 0 && selIdx < static_cast<int>(objs.size())) {
                int newX = m_toolsPanel->SpnCtrl_XPos->GetValue();
                m_canvas->SetNodePositionByIndex(selIdx, newX, objs[selIdx].y);
                UpdateToolsUI();
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            }
            };
        m_toolsPanel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onXPosChange);

        auto onYPosChange = [this](wxSpinEvent&) {
            if (m_isUpdatingUI || !m_canvas || !m_canvas->IsEditMode()) return;
            int selIdx = m_canvas->GetSelectedChannelIndex();
            const auto& objs = m_canvas->GetScene().objects;
            if (selIdx >= 0 && selIdx < static_cast<int>(objs.size())) {
                int newY = m_toolsPanel->SpnCtrl_YPos->GetValue();
                m_canvas->SetNodePositionByIndex(selIdx, objs[selIdx].x, newY);
                UpdateToolsUI();
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            }
            };
        m_toolsPanel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onYPosChange);

        // 3. Stereo pan controls (mapped 1:1 to room half-width: -halfW .. +halfW)
        auto applyPanToX = [this](int panVal) {
            if (m_isUpdatingUI || !m_canvas || !m_canvas->IsEditMode()) return;
            int selIdx = m_canvas->GetSelectedChannelIndex();
            const auto& objs = m_canvas->GetScene().objects;
            if (selIdx >= 0 && selIdx < static_cast<int>(objs.size())) {
                int halfW = m_canvas->GetRoomWidth() / 2;
                if (halfW <= 0) halfW = 400;

                panVal = std::clamp(panVal, -halfW, halfW);
                int newX = halfW + panVal;

                m_canvas->SetNodePositionByIndex(selIdx, newX, objs[selIdx].y);
                UpdateToolsUI();
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            }
            };

        m_toolsPanel->Sld_StereoPan->Bind(wxEVT_SLIDER, [applyPanToX, this](wxCommandEvent& e) {
            applyPanToX(e.GetInt());
            if (m_canvas) m_canvas->SetFocus();
            });

        m_toolsPanel->SpnCtrl_StereoCenter->Bind(wxEVT_SPINCTRL, [applyPanToX, this](wxSpinEvent& e) {
            applyPanToX(e.GetPosition());
            });

        m_toolsPanel->Btn_Center->Bind(wxEVT_BUTTON, [applyPanToX, this](wxCommandEvent&) {
            applyPanToX(0);
            if (m_canvas) m_canvas->SetFocus();
            });

        // 4. Grid & snap controls
        m_toolsPanel->ChcB_ShowGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) {
                m_canvas->SetGridShown(e.IsChecked());
                UpdateToolsUI();
                m_canvas->SetFocus();
            }
            });

        m_toolsPanel->ChcB_SnapGrid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) {
                m_canvas->SetSnapEnabled(e.IsChecked());
                UpdateToolsUI();
                m_canvas->SetFocus();
            }
            });

        m_toolsPanel->Sld_GridSize->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
            if (m_canvas && !m_isUpdatingUI) {
                m_canvas->SetGridSize(e.GetInt());
                m_canvas->SetFocus();
            }
            });

        m_toolsPanel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) { e.Skip(); });
    }

    // Bind canvas history, modification, and selection callbacks
    if (m_canvas) {
        m_canvas->cb_PushHistory = [this](const AnsCanvasState& oldState, const AnsCanvasState& newState, const std::string& actionDesc) {
            auto execute = [this, newState]() {
                m_canvas->SetStateDirect(newState);
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                UpdateToolsUI();
                UpdateTitleDirtyState();
                };
            auto undo = [this, oldState]() {
                m_canvas->SetStateDirect(oldState);
                if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
                UpdateToolsUI();
                UpdateTitleDirtyState();
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared< AnsModifyCommand >(actionDesc, undo, execute));
            UpdateTitleDirtyState();
            };

        m_canvas->cb_PathsChanged = [this]() {
            if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
            UpdateToolsUI();
            UpdateTitleDirtyState();
            };

        m_canvas->cb_SelectionChanged = [this]() {
            UpdateToolsUI();
            };
    }
}

// Appends or strips the " *" suffix on the editor title label based on unsaved changes.
void AnsEditor::UpdateTitleDirtyState() {
    if (!m_titleLabel || !m_canvas) return;
    bool dirty = m_canvas->HasUnsavedChanges();
    wxString label = m_titleLabel->GetLabel();
    if (dirty && !label.EndsWith(" *")) {
        m_titleLabel->SetLabel(label + " *");
    }
    else if (!dirty && label.EndsWith(" *")) {
        m_titleLabel->SetLabel(label.Left(label.Length() - 2));
    }
}

// Parses fonts.fti and overlays any user FTI modifications from the project database.
void AnsEditor::LoadFtiFonts(const std::filesystem::path& editRoot) {
    m_fontMap.clear();

    std::filesystem::path ftiPath = ResolveAnsAssetPath("fonts.fti", editRoot);
    if (!ftiPath.empty() && std::filesystem::exists(ftiPath)) {
        std::ifstream f(ftiPath, std::ios::binary);
        std::vector< unsigned char > buf((std::istreambuf_iterator< char >(f)), std::istreambuf_iterator< char >());
        if (buf.size() >= 0x18) {
            // Locate the "\n\n" header terminator and align to a 4-byte boundary
            size_t pos = 0;
            while (pos + 1 < buf.size() && !(buf[pos] == '\n' && buf[pos + 1] == '\n')) pos++;
            if (pos + 2 <= buf.size()) {
                pos += 2;
                if (pos % 4 != 0) pos += (4 - (pos % 4));
                if (pos + 4 <= buf.size()) {
                    int count = *reinterpret_cast<const int*>(&buf[pos]);
                    pos += 4;
                    // Each FTI entry is 68 bytes (0x44): id, height, width, weight, italic, underline, strikeout, charset, char faceName[36]
                    for (int i = 0; i < count && pos + 68 <= buf.size(); ++i) {
                        int id = *reinterpret_cast<const int*>(&buf[pos]);
                        int height = *reinterpret_cast<const int*>(&buf[pos + 4]);
                        int weight = *reinterpret_cast<const int*>(&buf[pos + 12]);
                        bool italic = (*reinterpret_cast<const int*>(&buf[pos + 16])) != 0;
                        bool underline = (*reinterpret_cast<const int*>(&buf[pos + 20])) != 0;
                        char face[37] = { 0 };
                        std::memcpy(face, &buf[pos + 32], 36);

                        int ptSize = std::clamp(std::abs(height) > 0 ? std::abs(height) - 3 : 11, 8, 20);
                        wxFont font(
                            ptSize,
                            wxFONTFAMILY_DEFAULT,
                            italic ? wxFONTSTYLE_ITALIC : wxFONTSTYLE_NORMAL,
                            weight >= 600 ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL,
                            underline,
                            wxString::FromUTF8(face)
                        );
                        if (font.IsOk()) m_fontMap[id] = font;
                        pos += 68;
                    }
                }
            }
        }
    }

    // Apply any user FTI modifications stored in ProjectManager DB
    if (m_projectManager) {
        auto ftiMods = m_projectManager->GetAllFtiModifications("Exported-cdromek.res/fonts.fti");
        for (const auto& mod : ftiMods) {
            int ptSize = std::clamp(std::abs(mod.height) > 0 ? std::abs(mod.height) - 3 : 11, 8, 20);
            wxFont font(
                ptSize,
                wxFONTFAMILY_DEFAULT,
                mod.italic ? wxFONTSTYLE_ITALIC : wxFONTSTYLE_NORMAL,
                mod.weight >= 600 ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL,
                mod.underline,
                wxString::FromUTF8(mod.faceName)
            );
            if (font.IsOk()) m_fontMap[mod.id] = font;
        }
    }
}

// Scans the room folder's .gfx files for full-screen (>= 800x600) frames to use as the Visual Mode background.
wxBitmap AnsEditor::LoadRoomBackgroundBitmap(const std::string& ansRelPath, const std::filesystem::path& editRoot) {
    std::filesystem::path fullAnsPath = editRoot / ansRelPath;
    std::filesystem::path folder = fullAnsPath.parent_path();
    std::string stem = fullAnsPath.stem().string();

    if (!std::filesystem::exists(folder)) return wxNullBitmap;

    std::vector<std::filesystem::path> gfxFiles;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.is_regular_file()) {
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext == ".gfx") {
                gfxFiles.push_back(entry.path());
            }
        }
    }

    std::sort(gfxFiles.begin(), gfxFiles.end());

    std::vector<wxBitmap> validBackgrounds;
    wxBitmap stemMatchBmp;

    for (const auto& gfxPath : gfxFiles) {
        auto frames = GfxDecoder::DecodeInRAM(gfxPath);
        for (const auto& fr : frames) {
            if (fr.IsOk() && fr.GetWidth() > 799 && fr.GetHeight() > 599) {
                wxBitmap bmp(fr);
                validBackgrounds.push_back(bmp);

                if (!stemMatchBmp.IsOk() && gfxPath.stem().string() == stem) {
                    stemMatchBmp = bmp;
                }
            }
        }
    }

    if (validBackgrounds.empty()) return wxNullBitmap;

    // Respect the room background index chosen in RomEditor if saved in the DB
    if (m_projectManager) {
        std::string romRelPath = ansRelPath;
        if (romRelPath.length() >= 4) {
            romRelPath.replace(romRelPath.length() - 4, 4, ".rom");
        }
        int savedBgIdx = m_projectManager->GetRomBackground(romRelPath);
        if (savedBgIdx >= 0 && savedBgIdx < static_cast<int>(validBackgrounds.size())) {
            return validBackgrounds[savedBgIdx];
        }
    }

    if (stemMatchBmp.IsOk()) return stemMatchBmp;
    return validBackgrounds.front();
}

// Loads the .ans file (preferring any Edited copy), resolves persons.pid and fonts.fti, and populates the canvas.
void AnsEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas || !m_projectManager) return;
    m_relativePath = relativePath;
    m_editRoot = editRoot;

    std::filesystem::path originalPath = m_projectManager->GetOriginalFilePath(relativePath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
    std::filesystem::path dataPath = std::filesystem::exists(editedPath) ? editedPath : originalPath;

    m_fileName = dataPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText(L"Načítání ANS Answerer souboru...");

    AnsScene scene = AnsDecoder::Decode(dataPath);

    // Load persons.pid and overlay any user PID modifications from the DB
    m_pidMap.clear();
    std::filesystem::path pidEdited = m_projectManager->GetEditedFilePath("Exported-cdromek.res/persons.pid");
    std::filesystem::path pidOrig = ResolveAnsAssetPath("persons.pid", editRoot);
    std::filesystem::path pidPath = std::filesystem::exists(pidEdited) ? pidEdited : pidOrig;

    if (!pidPath.empty() && std::filesystem::exists(pidPath)) {
        PidScene pidScene = PidDecoder::Decode(pidPath);
        for (const auto& pe : pidScene.entries) {
            m_pidMap[pe.characterId] = pe;
        }
        auto pidMods = m_projectManager->GetAllPidModifications("Exported-cdromek.res/persons.pid");
        for (const auto& mod : pidMods) {
            if (m_pidMap.count(mod.characterId)) {
                m_pidMap[mod.characterId].color = wxColour(mod.r, mod.g, mod.b);
                m_pidMap[mod.characterId].fontId = mod.fontId;
            }
        }
    }

    LoadFtiFonts(editRoot);
    wxBitmap roomBg = LoadRoomBackgroundBitmap(relativePath, editRoot);

    m_canvas->ClearCanvas();
    m_canvas->SetupPidTargets(m_pidMap);
    m_canvas->SetupFonts(m_fontMap);
    m_canvas->SetBackgroundBitmap(roomBg);
    m_canvas->LoadAnsScene(scene, m_fileName);
    UpdateTitleDirtyState();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"ANS načten (%s): Nalezeno %d kanálů.", scene.header, scene.masterCount));
    }
    ShowTools();
}

// Clears the canvas, tools list, cached PID/font maps, and PropertyGrid reference.
void AnsEditor::Clear() {
    if (m_canvas) {
        m_canvas->SetEditMode(false);
        m_canvas->ClearCanvas();
    }
    if (m_toolsPanel) m_toolsPanel->LsB_LayersList->Clear();
    m_pidMap.clear();
    m_fontMap.clear();
    m_pg = nullptr;
}

bool AnsEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

bool AnsEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool AnsEditor::SilentSave() {
    return InternalSave(true);
}

// Encodes the current scene to the Edited folder, records the DB flag, and exits Edit Mode.
bool AnsEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager || m_relativePath.empty()) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (AnsEncoder::EncodeToFile(m_canvas->GetScene(), savePath)) {
        m_projectManager->SaveAnsModification(m_relativePath, "1");
        m_canvas->MarkSaved();

        // Turn Edit Mode OFF on save while staying on the current sidebar tab
        m_canvas->SetEditMode(false);
        UpdateTitleDirtyState();

        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }
        UpdateToolsUI();

        if (m_statusBar) {
            m_statusBar->SetStatusText(silent ? L"Auto-Save: ANS uložen." : L"ANS změny úspěšně uloženy (Režim úprav vypnut).");
        }
        if (!silent) {
            wxMessageBox(wxString::Format(L"Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()), L"Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }

    wxMessageBox(L"Nepodařilo se zapsat fyzický ANS soubor!", L"Chyba uložení", wxOK | wxICON_ERROR);
    return false;
}

// Deletes the Edited .ans file and DB flag, reloads the original file, and switches back to the Properties tab.
void AnsEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;

    int answer = wxMessageBox(L"Opravdu chcete obnovit původní ANS soubor a smazat záznam z databáze?", L"Obnova", wxYES_NO | wxICON_WARNING);
    if (answer == wxYES) {
        m_projectManager->ClearAnsModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::error_code ec;
            std::filesystem::remove(editedPath, ec);
        }

        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

        if (m_canvas) m_canvas->SetEditMode(false);
        UpdateToolsUI();
        if (m_pg) { m_pg->Clear(); BuildPropertyGrid(m_pg); }

        // Return the parent notebook to the Properties tab (index 0)
        if (m_toolsContainer) {
            wxWindow* current = m_toolsContainer->GetParent();
            while (current) {
                wxBookCtrlBase* book = dynamic_cast<wxBookCtrlBase*>(current);
                if (book) {
                    book->SetSelection(0);
                    break;
                }
                current = current->GetParent();
            }
        }

        wxMessageBox(L"Soubor byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Handles shared toolbar actions (Edit Mode toggle + automatic sidebar tab switch, Node Graph toggle, Save).
void AnsEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        bool isEditing = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(isEditing);

        if (m_statusBar) {
            m_statusBar->SetStatusText(isEditing ? L"Režim úprav ANS AKTIVOVÁN." : L"Režim úprav ANS VYPNUT.");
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
    else if (action == EditorAction::ToggleNodeGraph) {
        m_canvas->ToggleNodeGraph();
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

void AnsEditor::ToggleGrid() {
    if (m_canvas) {
        m_canvas->SetGridShown(!m_canvas->IsGridShown());
        UpdateToolsUI();
    }
}

void AnsEditor::ToggleSnap() {
    if (m_canvas) {
        m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled());
        UpdateToolsUI();
    }
}

// Mounts the ANS tools panel inside the shared sidebar container, hiding any other editor's panel.
void AnsEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        if (node->GetData() != m_toolsPanel) node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }
    sizer->Clear(false);
    sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);
    m_toolsPanel->Show();
    UpdateToolsUI();
    m_toolsContainer->Layout();
    sizer->FitInside(m_toolsContainer);
}

void AnsEditor::HideTools() {
    if (m_toolsPanel) m_toolsPanel->Hide();
}

// Synchronizes the channel list, grid controls, X/Y spinboxes, stereo pan slider, and subtitle preview.
void AnsEditor::UpdateToolsUI() {
    if (!m_toolsPanel || !m_canvas || m_isUpdatingUI) return;
    m_isUpdatingUI = true;

    bool isEdit = m_canvas->IsEditMode();
    if (m_toolsPanel->IsEnabled() != isEdit) {
        m_toolsPanel->Enable(isEdit);
    }

    const auto& objs = m_canvas->GetScene().objects;

    // 1. Rebuild channel list if the count changed
    if (m_toolsPanel->LsB_LayersList->GetCount() != objs.size()) {
        m_toolsPanel->LsB_LayersList->Clear();
        for (size_t i = 0; i < objs.size(); ++i) {
            const auto& obj = objs[i];
            wxString charName = (obj.personId >= 0) ? PidGetCharacterName(obj.personId) : wxString(L"Vlastní (-1)");
            wxString itemLabel = wxString::Format(L"Kanál ID: %d - %s", obj.channelId, charName);
            m_toolsPanel->LsB_LayersList->Append(itemLabel, (void*)(intptr_t)i);
        }
    }

    // 2. Sync grid checkboxes & size slider
    if (m_toolsPanel->ChcB_ShowGrid->GetValue() != m_canvas->IsGridShown()) {
        m_toolsPanel->ChcB_ShowGrid->SetValue(m_canvas->IsGridShown());
    }
    if (m_toolsPanel->ChcB_SnapGrid->GetValue() != m_canvas->IsSnapEnabled()) {
        m_toolsPanel->ChcB_SnapGrid->SetValue(m_canvas->IsSnapEnabled());
    }
    if (m_canvas->GetGridSize() > 0 && m_toolsPanel->Sld_GridSize->GetValue() != m_canvas->GetGridSize()) {
        m_toolsPanel->Sld_GridSize->SetValue(m_canvas->GetGridSize());
    }

    // 3. Sync selected channel coordinates, stereo pan, and styled subtitle preview
    int activeIdx = m_canvas->GetSelectedChannelIndex();
    if (activeIdx >= 0 && activeIdx < static_cast<int>(objs.size())) {
        if (m_toolsPanel->LsB_LayersList->GetSelection() != activeIdx) {
            m_toolsPanel->LsB_LayersList->SetSelection(activeIdx);
        }

        const auto& obj = objs[activeIdx];

        m_toolsPanel->SpnCtrl_XPos->Enable(isEdit);
        m_toolsPanel->SpnCtrl_YPos->Enable(isEdit);
        m_toolsPanel->Sld_StereoPan->Enable(isEdit);
        m_toolsPanel->SpnCtrl_StereoCenter->Enable(isEdit);
        m_toolsPanel->Btn_Center->Enable(isEdit);

        if (m_toolsPanel->SpnCtrl_XPos->GetValue() != obj.x) {
            m_toolsPanel->SpnCtrl_XPos->SetValue(obj.x);
        }
        if (m_toolsPanel->SpnCtrl_YPos->GetValue() != obj.y) {
            m_toolsPanel->SpnCtrl_YPos->SetValue(obj.y);
        }

        // Dynamically match slider & spin range to the loaded room's half-width (e.g. -400..+400 for 800x600)
        int halfW = m_canvas->GetRoomWidth() / 2;
        if (halfW <= 0) halfW = 400;

        if (m_toolsPanel->Sld_StereoPan->GetMin() != -halfW || m_toolsPanel->Sld_StereoPan->GetMax() != halfW) {
            m_toolsPanel->Sld_StereoPan->SetRange(-halfW, halfW);
        }
        if (m_toolsPanel->SpnCtrl_StereoCenter->GetMin() != -halfW || m_toolsPanel->SpnCtrl_StereoCenter->GetMax() != halfW) {
            m_toolsPanel->SpnCtrl_StereoCenter->SetRange(-halfW, halfW);
        }

        int pan = std::clamp(obj.x - halfW, -halfW, halfW);

        if (m_toolsPanel->Sld_StereoPan->GetValue() != pan) {
            m_toolsPanel->Sld_StereoPan->SetValue(pan);
        }
        if (m_toolsPanel->SpnCtrl_StereoCenter->GetValue() != pan) {
            m_toolsPanel->SpnCtrl_StereoCenter->SetValue(pan);
        }

        // Style preview label with the character's PID color/font (or legacy fallback)
        wxColour fgCol(
            (obj.legacyTextColor >> 16) & 0xFF,
            (obj.legacyTextColor >> 8) & 0xFF,
            obj.legacyTextColor & 0xFF
        );
        int fontId = obj.legacyFontId;

        if (obj.personId >= 0 && m_pidMap.count(obj.personId)) {
            fgCol = m_pidMap[obj.personId].color;
            fontId = m_pidMap[obj.personId].fontId;
        }

        wxFont previewFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
        if (m_fontMap.count(fontId) && m_fontMap[fontId].IsOk()) {
            previewFont = m_fontMap[fontId];
        }

        m_toolsPanel->Txt_PreviewText->SetForegroundColour(fgCol);
        m_toolsPanel->Txt_PreviewText->SetFont(previewFont);
        m_toolsPanel->Txt_PreviewText->SetLabel(L"Ahoj tady Čtyřlístek!");
        m_toolsPanel->Txt_PreviewText->Refresh();
        if (m_toolsPanel->Txt_PreviewText->GetParent()) {
            m_toolsPanel->Txt_PreviewText->GetParent()->Layout();
        }
    }
    else {
        m_toolsPanel->LsB_LayersList->SetSelection(wxNOT_FOUND);
        m_toolsPanel->SpnCtrl_XPos->Enable(false);
        m_toolsPanel->SpnCtrl_XPos->SetValue(0);
        m_toolsPanel->SpnCtrl_YPos->Enable(false);
        m_toolsPanel->SpnCtrl_YPos->SetValue(0);
        m_toolsPanel->Sld_StereoPan->Enable(false);
        m_toolsPanel->Sld_StereoPan->SetValue(0);
        m_toolsPanel->SpnCtrl_StereoCenter->Enable(false);
        m_toolsPanel->SpnCtrl_StereoCenter->SetValue(0);
        m_toolsPanel->Btn_Center->Enable(false);

        m_toolsPanel->Txt_PreviewText->SetForegroundColour(wxColour(180, 180, 180));
        m_toolsPanel->Txt_PreviewText->Refresh();
    }

    m_isUpdatingUI = false;
}

// Populates the PropertyGrid with file metadata, display toggles, and per-channel binary fields.
void AnsEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas) return;
    m_pg = pg;
    const auto& scene = m_canvas->GetScene();
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti ANS Souboru", "Cat_ANS_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "ans_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Hlavička", "ans_hdr", scene.header))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Počet kanálů", "ans_mc", scene.masterCount))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catDisp = pg->Append(new wxPropertyCategory("Nastavení zobrazení", "Cat_ANS_Disp"));
    wxPGProperty* pBgW = pg->AppendIn(catDisp, new wxBoolProperty("Bílé testovací pozadí", "ans_bg_white", m_canvas->IsWhiteBackground()));
    pg->SetPropertyAttribute(pBgW, wxPG_BOOL_USE_CHECKBOX, true);

    for (size_t i = 0; i < scene.objects.size(); ++i) {
        const auto& obj = scene.objects[i];
        wxString charName = (obj.personId >= 0) ? PidGetCharacterName(obj.personId) : wxString(L"Vlastní (-1)");
        wxString catName = wxString::Format(L"Kanál [%d] (ID: %d — %s)", (int)i, obj.channelId, charName);
        wxPGProperty* catItem = pg->Append(new wxPropertyCategory(catName, wxString::Format("ans_cat_%d", (int)i)));

        pg->AppendIn(catItem, new wxIntProperty(L"ID Kanálu (+0x00)", wxString::Format("ans_obj_%d_cid", (int)i), obj.channelId))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty(L"X pozice titulku (+0x04)", wxString::Format("ans_obj_%d_x", (int)i), obj.x))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty(L"Y pozice titulku (+0x08)", wxString::Format("ans_obj_%d_y", (int)i), obj.y))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty(L"ID Postavy z persons.pid (+0x1C)", wxString::Format("ans_obj_%d_pid", (int)i), obj.personId))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxStringProperty(L"Jméno postavy (PID)", wxString::Format("ans_obj_%d_pname", (int)i), charName))->ChangeFlag(wxPG_PROP_READONLY, true);

        // Read-only primary/alternate channel flag from the .ans file (+0x20)
        wxPGProperty* pDef = pg->AppendIn(catItem, new wxBoolProperty(L"Výchozí kanál postavy (+0x20)", wxString::Format("ans_obj_%d_def", (int)i), obj.isDefault != 0));
        pg->SetPropertyAttribute(pDef, wxPG_BOOL_USE_CHECKBOX, true);
        pDef->ChangeFlag(wxPG_PROP_READONLY, true);

        if (obj.personId >= 0 && m_pidMap.count(obj.personId)) {
            const PidEntry& pe = m_pidMap[obj.personId];
            wxString pidColStr = wxString::Format("RGB(%d, %d, %d) | Font ID: %d", pe.color.Red(), pe.color.Green(), pe.color.Blue(), pe.fontId);
            pg->AppendIn(catItem, new wxStringProperty(L"Styl z persons.pid", wxString::Format("ans_obj_%d_pidcol", (int)i), pidColStr))->ChangeFlag(wxPG_PROP_READONLY, true);
        }

        pg->AppendIn(catItem, new wxIntProperty(L"Legacy Font ID (+0x0C)", wxString::Format("ans_obj_%d_font", (int)i), obj.legacyFontId))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxStringProperty(L"Legacy Barva textu (+0x10)", wxString::Format("ans_obj_%d_col1", (int)i), wxString::Format("0x%08X", obj.legacyTextColor)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxStringProperty(L"Legacy Barva stínu (+0x14)", wxString::Format("ans_obj_%d_col2", (int)i), wxString::Format("0x%08X", obj.legacyBackColor)))->ChangeFlag(wxPG_PROP_READONLY, true);
        pg->AppendIn(catItem, new wxIntProperty(L"Legacy Časovač (+0x18)", wxString::Format("ans_obj_%d_timer", (int)i), obj.legacyTimer))->ChangeFlag(wxPG_PROP_READONLY, true);

        // Editor-only visibility toggle to show/hide this channel marker on the canvas
        wxPGProperty* pVis = pg->AppendIn(catItem, new wxBoolProperty(L"Viditelnost", wxString::Format("ans_obj_%d_vis", (int)i), obj.isVisible != 0));
        pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
    }
}

// Handles PropertyGrid toggles for the white test background and per-channel canvas visibility.
void AnsEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxString name = event.GetProperty()->GetName();

    if (name == "ans_bg_white") {
        m_canvas->SetWhiteBackground(event.GetProperty()->GetValue().GetBool());
    }
    else if (name.StartsWith("ans_obj_")) {
        long idx = -1;
        if (name.Mid(8).BeforeFirst('_').ToLong(&idx) && name.EndsWith("_vis")) {
            m_canvas->SetNodeVisibilityByIndex((int)idx, event.GetProperty()->GetValue().GetBool());
        }
    }
}