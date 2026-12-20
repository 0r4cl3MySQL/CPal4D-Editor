#include "DefEditor.h"
#include "DefEncoder.h"
#include "DG_AddEditDef.h"
#include "PaDecoder.h"
#include "AniDecoder.h"
#include "GfxDecoder.h"
#include "GlobalHistory.h"
#include <set>
#include <wx/msgdlg.h>
#include <algorithm>

// Generic lambda-backed undo/redo command for DEF PropertyGrid and dialog edits.
class DefEditCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    DefEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "DEF Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Modal dialog wrapper for adding or editing a DefEntry (5 emotion tabs x 7 phoneme frame indices
// with live GFX preview and asset verification).
class DefAddDialogImpl : public DG_AddEditDef {
private:
    DefCanvas* m_canvas;
    std::filesystem::path m_editRoot;
    std::vector<wxBitmap> m_previewCache;
    std::vector<int> m_frameToGfxMap;

    wxSpinCtrl* m_spins[5][7];
    wxButton* m_previews[5][7];
    wxCheckBox* m_noEmotionChecks[5];

    // Maps generated dialog controls into [emotion][phoneme] arrays for loop-based wiring.
    void InitControlMaps() {
        m_spins[0][0] = SpnCtrl_PPGFXSelectionE1; m_spins[0][1] = SpnCtrl_PMGFXSelectionE1;
        m_spins[0][2] = SpnCtrl_PBGFXSelectionE1; m_spins[0][3] = SpnCtrl_PAGFXSelectionE1;
        m_spins[0][4] = SpnCtrl_PEGFXSelectionE1; m_spins[0][5] = SpnCtrl_PIGFXSelectionE1;
        m_spins[0][6] = SpnCtrl_POGFXSelectionE1;
        m_previews[0][0] = Btn_PPreviewE1; m_previews[0][1] = Btn_MPreviewE1;
        m_previews[0][2] = Btn_BPreviewE1; m_previews[0][3] = Btn_APreviewE1;
        m_previews[0][4] = Btn_EPreviewE1; m_previews[0][5] = Btn_IPreviewE1;
        m_previews[0][6] = Btn_OPreviewE1;
        m_noEmotionChecks[0] = ChcB_NoEmotionE1;

        m_spins[1][0] = SpnCtrl_PPGFXSelectionE2; m_spins[1][1] = SpnCtrl_PMGFXSelectionE2;
        m_spins[1][2] = SpnCtrl_PBGFXSelectionE2; m_spins[1][3] = SpnCtrl_PAGFXSelectionE2;
        m_spins[1][4] = SpnCtrl_PEGFXSelectionE2; m_spins[1][5] = SpnCtrl_PIGFXSelectionE2;
        m_spins[1][6] = SpnCtrl_POGFXSelectionE2;
        m_previews[1][0] = Btn_PPreviewE2; m_previews[1][1] = Btn_MPreviewE2;
        m_previews[1][2] = Btn_BPreviewE2; m_previews[1][3] = Btn_APreviewE2;
        m_previews[1][4] = Btn_EPreviewE2; m_previews[1][5] = Btn_IPreviewE2;
        m_previews[1][6] = Btn_OPreviewE2;
        m_noEmotionChecks[1] = ChcB_NoEmotionE2;

        m_spins[2][0] = SpnCtrl_PPGFXSelectionE3; m_spins[2][1] = SpnCtrl_PMGFXSelectionE3;
        m_spins[2][2] = SpnCtrl_PBGFXSelectionE3; m_spins[2][3] = SpnCtrl_PAGFXSelectionE3;
        m_spins[2][4] = SpnCtrl_PEGFXSelectionE3; m_spins[2][5] = SpnCtrl_PIGFXSelectionE3;
        m_spins[2][6] = SpnCtrl_POGFXSelectionE3;
        m_previews[2][0] = Btn_PPreviewE3; m_previews[2][1] = Btn_MPreviewE3;
        m_previews[2][2] = Btn_BPreviewE3; m_previews[2][3] = Btn_APreviewE3;
        m_previews[2][4] = Btn_EPreviewE3; m_previews[2][5] = Btn_IPreviewE3;
        m_previews[2][6] = Btn_OPreviewE3;
        m_noEmotionChecks[2] = ChcB_NoEmotionE3;

        m_spins[3][0] = SpnCtrl_PPGFXSelectionE4; m_spins[3][1] = SpnCtrl_PMGFXSelectionE4;
        m_spins[3][2] = SpnCtrl_PBGFXSelectionE4; m_spins[3][3] = SpnCtrl_PAGFXSelectionE4;
        m_spins[3][4] = SpnCtrl_PEGFXSelectionE4; m_spins[3][5] = SpnCtrl_PIGFXSelectionE4;
        m_spins[3][6] = SpnCtrl_POGFXSelectionE4;
        m_previews[3][0] = Btn_PPreviewE4; m_previews[3][1] = Btn_MPreviewE4;
        m_previews[3][2] = Btn_BPreviewE4; m_previews[3][3] = Btn_APreviewE4;
        m_previews[3][4] = Btn_EPreviewE4; m_previews[3][5] = Btn_IPreviewE4;
        m_previews[3][6] = Btn_OPreviewE4;
        m_noEmotionChecks[3] = ChcB_NoEmotionE4;

        m_spins[4][0] = SpnCtrl_PPGFXSelectionE5; m_spins[4][1] = SpnCtrl_PMGFXSelectionE5;
        m_spins[4][2] = SpnCtrl_PBGFXSelectionE5; m_spins[4][3] = SpnCtrl_PAGFXSelectionE5;
        m_spins[4][4] = SpnCtrl_PEGFXSelectionE5; m_spins[4][5] = SpnCtrl_PIGFXSelectionE5;
        m_spins[4][6] = SpnCtrl_POGFXSelectionE5;
        m_previews[4][0] = Btn_PPreviewE5; m_previews[4][1] = Btn_MPreviewE5;
        m_previews[4][2] = Btn_BPreviewE5; m_previews[4][3] = Btn_APreviewE5;
        m_previews[4][4] = Btn_EPreviewE5; m_previews[4][5] = Btn_IPreviewE5;
        m_previews[4][6] = Btn_OPreviewE5;
        m_noEmotionChecks[4] = ChcB_NoEmotionE5;
    }

    // Displays a 2x nearest-neighbor preview popup (capped at 600px) for the resolved GFX frame.
    void ShowPreviewDialog(int frameIndex) {
        if (frameIndex < 0 || frameIndex >= m_frameToGfxMap.size()) {
            wxMessageBox(L"Tento snímek v animaci neexistuje!", L"Chyba", wxICON_ERROR);
            return;
        }

        int gfxIndex = m_frameToGfxMap[frameIndex];
        if (gfxIndex < 0 || gfxIndex >= m_previewCache.size()) {
            wxMessageBox(L"K tomuto snímku nebyla nalezena platná GFX grafika!", L"Chyba", wxICON_ERROR);
            return;
        }

        wxBitmap& bmp = m_previewCache[gfxIndex];
        wxImage img = bmp.ConvertToImage();

        double w = img.GetWidth() * 2.0;
        double h = img.GetHeight() * 2.0;

        if (w > 600.0 || h > 600.0) {
            double ratio = std::min(600.0 / w, 600.0 / h);
            w *= ratio;
            h *= ratio;
        }

        img.Rescale((int)w, (int)h, wxIMAGE_QUALITY_NEAREST);

        wxDialog previewDlg(this, wxID_ANY, wxString::Format("Náhled (PA/ANI Snímek: %d -> GFX Snímek: %d)", frameIndex, gfxIndex), wxDefaultPosition, wxDefaultSize);
        wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
        wxStaticBitmap* staticBmp = new wxStaticBitmap(&previewDlg, wxID_ANY, wxBitmap(img));
        sizer->Add(staticBmp, 1, wxALIGN_CENTER | wxALL, 20);
        previewDlg.SetSizerAndFit(sizer);
        previewDlg.ShowModal();
    }

    // Populates the existing-file dropdown, listing files matching the selected type first.
    void UpdateExistingFilesList() {
        int fileType = ChC_FileType->GetSelection();
        ChC_UseExistingFile->Clear();

        std::set<std::string> filteredFiles;
        std::set<std::string> allFiles;

        for (const auto& entry : m_canvas->GetScene().entries) {
            allFiles.insert(entry.filename);
            if (entry.fileType == fileType) filteredFiles.insert(entry.filename);
        }

        for (const auto& f : filteredFiles) ChC_UseExistingFile->Append(wxString::From8BitData(f.c_str()));

        if (!allFiles.empty()) {
            ChC_UseExistingFile->Append("--- VŠECHNY SOUBORY ---");
            for (const auto& f : allFiles) ChC_UseExistingFile->Append(wxString::From8BitData(f.c_str()));
        }

        if (ChC_UseExistingFile->GetCount() > 0) ChC_UseExistingFile->SetSelection(0);
    }

public:
    DefAddDialogImpl(DefCanvas* canvas, const std::filesystem::path& editRoot, const DefEntry* existingEntry = nullptr, int targetEmotion = -1, int targetPhoneme = -1)
        : DG_AddEditDef(canvas), m_canvas(canvas), m_editRoot(editRoot)
    {
        InitControlMaps();

        NB_Emotions->SetPageText(0, L"Normální");
        NB_Emotions->SetPageText(1, L"Veselý");
        NB_Emotions->SetPageText(2, L"Naštvaný");
        NB_Emotions->SetPageText(3, L"Překvapený");
        NB_Emotions->SetPageText(4, L"Smutný");

        ChC_FileType->Clear();
        ChC_FileType->Append(".pa (2D Sprite)");
        ChC_FileType->Append(".ani (3D Animace)");
        ChC_FileType->SetSelection(0);

        ChC_FileType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
            UpdateExistingFilesList();
            });

        UpdateExistingFilesList();
        ChC_UseExistingFile->Enable(false);
        TxtCtrl_FilePath->Enable(true);

        ChcB_UseExisting->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& evt) {
            bool useExisting = evt.IsChecked();
            TxtCtrl_FilePath->Enable(!useExisting);
            ChC_UseExistingFile->Enable(useExisting);
            });

        // Wire per-emotion disable checkboxes and per-phoneme preview buttons
        for (int e = 0; e < 5; e++) {
            m_noEmotionChecks[e]->SetValue(true);
            for (int p = 0; p < 7; p++) {
                m_spins[e][p]->Enable(false);
                m_previews[e][p]->Enable(false);
            }

            m_noEmotionChecks[e]->Bind(wxEVT_CHECKBOX, [this, e](wxCommandEvent& evt) {
                bool hasEmotion = !evt.IsChecked();
                for (int p = 0; p < 7; p++) {
                    m_spins[e][p]->Enable(hasEmotion);
                    m_previews[e][p]->Enable(hasEmotion);
                }
                });

            for (int p = 0; p < 7; p++) {
                m_previews[e][p]->Bind(wxEVT_BUTTON, [this, e, p](wxCommandEvent&) {
                    ShowPreviewDialog(m_spins[e][p]->GetValue());
                    });
            }
        }

        // Decodes the referenced .pa/.ani and its .gfx sheet to populate preview bitmaps and spin ranges
        Btn_LoadVerify->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            wxString targetWxStr = ChcB_UseExisting->GetValue() ? ChC_UseExistingFile->GetStringSelection() : TxtCtrl_FilePath->GetValue();
            std::string targetFile = targetWxStr.To8BitData().data();

            if (targetFile.empty() || targetFile == "--- VŠECHNY SOUBORY ---") {
                wxMessageBox(L"Vyberte platný soubor!", L"Chyba", wxICON_ERROR);
                return;
            }

            int fileType = ChC_FileType->GetSelection();
            std::string lowerPath = targetFile;
            std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::tolower);
            if (lowerPath.ends_with(".pa")) fileType = 0;
            else if (lowerPath.ends_with(".ani")) fileType = 1;

            std::string gfxPath = "";
            m_previewCache.clear();
            m_frameToGfxMap.clear();

            auto ResolvePath = [&](const std::string& relPath) -> std::filesystem::path {
                std::string cp = relPath; std::replace(cp.begin(), cp.end(), '\\', '/');
                std::filesystem::path p = m_editRoot / "Edited" / cp;
                if (std::filesystem::exists(p)) return p;
                p = m_editRoot / "Exported-cdromek.res" / cp;
                if (std::filesystem::exists(p)) return p;
                return m_editRoot / cp;
                };

            if (fileType == 0) {
                PaScene pa = PaDecoder::Decode(ResolvePath(targetFile));
                gfxPath = pa.gfxPath;
                for (const auto& seq : pa.sequences) {
                    for (const auto& action : seq) m_frameToGfxMap.push_back(action.gfxFrameIndex);
                }
            }
            else {
                AniSequence ani = AniDecoder::Decode(ResolvePath(targetFile));
                gfxPath = ani.gfxPath;
                for (const auto& frame : ani.frames) m_frameToGfxMap.push_back(frame.frameIndex);
            }

            if (!gfxPath.empty() && std::filesystem::exists(ResolvePath(gfxPath))) {
                auto images = GfxDecoder::DecodeInRAM(ResolvePath(gfxPath));
                for (const auto& img : images) if (img.IsOk()) m_previewCache.push_back(wxBitmap(img));

                int maxFrames = (int)m_frameToGfxMap.size() - 1;
                if (maxFrames >= 0) {
                    for (int e = 0; e < 5; e++) for (int p = 0; p < 7; p++) m_spins[e][p]->SetRange(0, maxFrames);
                }
                else {
                    wxMessageBox(L"Animace neobsahuje žádné platné snímky!", L"Varování", wxICON_WARNING);
                }
            }
            else {
                wxString errMsg = wxString::Format(L"Ověření selhalo! Nelze najít GFX soubor.\nHledaná cesta GFX: %s\nProhledávána absolutní cesta: %s",
                    gfxPath.empty() ? wxString(L"Nenalezena uvnitř PA/ANI souboru") : wxString::From8BitData(gfxPath.c_str()),
                    ResolvePath(gfxPath).wstring());
                wxMessageBox(errMsg, L"Chyba Odkazování", wxICON_ERROR);
            }
            });

        // Fills the active emotion tab with sequential frame indices 0..6
        Btn_FillGradually->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            int curTab = NB_Emotions->GetSelection();
            m_noEmotionChecks[curTab]->SetValue(false);
            for (int p = 0; p < 7; p++) {
                m_spins[curTab][p]->Enable(true);
                m_previews[curTab][p]->Enable(true);
                m_spins[curTab][p]->SetValue(p);
            }
            });

        // Copies frame indices from the Normal (tab 0) emotion into the currently active emotion tab
        Btn_Copy->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            int curTab = NB_Emotions->GetSelection();
            if (curTab == 0) {
                wxMessageBox(L"Tato funkce slouží ke zkopírování hodnot Z první (Normální) záložky DO aktuální záložky.", L"Info", wxICON_INFORMATION);
                return;
            }

            bool isNoEm = m_noEmotionChecks[0]->GetValue();
            m_noEmotionChecks[curTab]->SetValue(isNoEm);

            for (int p = 0; p < 7; p++) {
                m_spins[curTab][p]->Enable(!isNoEm);
                m_previews[curTab][p]->Enable(!isNoEm);
                m_spins[curTab][p]->SetValue(m_spins[0][p]->GetValue());
            }
            });

        Btn_Edit->SetLabel("Vytvořit");
        Btn_Edit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_OK); });
        Btn_Close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });

        // Pre-populate controls when editing an existing entry and focus the clicked emotion/phoneme
        if (existingEntry) {
            SetTitle(L"Upravit DEF záznam");
            Btn_Edit->SetLabel(L"Uložit úpravy");

            ChcB_UseExisting->SetValue(false);
            TxtCtrl_FilePath->SetValue(wxString::From8BitData(existingEntry->filename.c_str()));
            TxtCtrl_FilePath->Enable(true);
            ChC_UseExistingFile->Enable(false);
            ChC_FileType->SetSelection(existingEntry->fileType);

            m_previewCache = m_canvas->GetGfxCache();
            m_frameToGfxMap = m_canvas->GetFrameToGfxMap();

            int maxFrames = (int)m_frameToGfxMap.size() - 1;
            if (maxFrames >= 0) {
                for (int e = 0; e < 5; e++) for (int p = 0; p < 7; p++) m_spins[e][p]->SetRange(0, maxFrames);
            }

            for (int e = 0; e < 5; e++) {
                bool allEmpty = true;
                for (int p = 0; p < 7; p++) {
                    uint32_t val = existingEntry->frames[e][p];
                    if (val != 255 && val != 0xFFFFFFFF) {
                        allEmpty = false;
                        break;
                    }
                }

                m_noEmotionChecks[e]->SetValue(allEmpty);
                for (int p = 0; p < 7; p++) {
                    m_spins[e][p]->Enable(!allEmpty);
                    m_previews[e][p]->Enable(!allEmpty);

                    uint32_t val = existingEntry->frames[e][p];
                    if (val == 255 || val == 0xFFFFFFFF) val = 0;
                    else val = val & 0xFF;

                    m_spins[e][p]->SetValue(val);
                }
            }

            if (targetEmotion >= 0 && targetEmotion < 5) {
                NB_Emotions->SetSelection(targetEmotion);

                if (targetPhoneme >= 0 && targetPhoneme < 7) {
                    m_spins[targetEmotion][targetPhoneme]->SetFocus();
                    m_spins[targetEmotion][targetPhoneme]->SetSelection(-1, -1);
                }
            }
        }
        else {
            SetTitle(L"Přidat nový záznam do .def");
        }
    }

    // Collects dialog field values into a DefEntry (disabled emotion tabs write 255).
    DefEntry GetNewEntry() {
        DefEntry entry;
        wxString val = ChcB_UseExisting->GetValue() ? ChC_UseExistingFile->GetStringSelection() : TxtCtrl_FilePath->GetValue();
        entry.filename = val.To8BitData().data();
        entry.fileType = ChC_FileType->GetSelection();

        for (int e = 0; e < 5; e++) {
            for (int p = 0; p < 7; p++) {
                entry.frames[e][p] = m_noEmotionChecks[e]->GetValue() ? 255 : m_spins[e][p]->GetValue();
            }
        }
        return entry;
    }
};

DefEditor::DefEditor(DefCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar)
{
    if (m_canvas) {
        m_canvas->cb_AddDef = [this]() { OnAction(EditorAction::AddString); };
        m_canvas->cb_Save = [this]() { OnAction(EditorAction::SaveMemory); };
    }
}

// Decodes the .def file (preferring Edited/ and DB modifications) and populates the graph canvas.
void DefEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;
    m_editRoot = editRoot;

    std::filesystem::path editedPath = editRoot / "Edited" / relativePath;
    std::filesystem::path fullPath = std::filesystem::exists(editedPath) ? editedPath : (editRoot / relativePath);

    m_fileName = fullPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání DEF (Mouth) animací...");

    m_scene = DefDecoder::Decode(fullPath.string());

    // Overlay saved DB modifications if present
    if (m_projectManager) {
        auto dbMods = m_projectManager->GetAllDefModifications(m_relativePath);
        if (!dbMods.empty()) {
            m_scene.entries.clear();
            for (const auto& row : dbMods) {
                DefEntry entry;
                entry.fileType = row.fileType;
                entry.filename = row.filename;
                std::memcpy(entry.frames, row.frames, sizeof(row.frames));
                m_scene.entries.push_back(entry);
            }
            m_scene.totalCount = (int)m_scene.entries.size();
        }
    }

    m_canvas->LoadDefScene(m_scene, m_fileName, editRoot);

    m_canvas->cb_SelectionChanged = [this]() {
        if (m_pg) {
            m_pg->Freeze();
            BuildPropertyGrid(m_pg);
            m_pg->Thaw();
        }
        };
}

void DefEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = DefScene();
}

// Populates the PropertyGrid with file metadata, selected entry root fields, and active phoneme frame index.
void DefEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti DEF", "Cat_DEF_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "def_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);

    int totalCount = m_canvas ? m_canvas->GetScene().totalCount : m_scene.totalCount;
    pg->AppendIn(catBase, new wxIntProperty("Počet definic postav", "def_count", totalCount))->ChangeFlag(wxPG_PROP_READONLY, true);

    if (!m_canvas) return;

    int selEntryIdx = m_canvas->GetSelectedIndex();

    if (selEntryIdx >= 0 && selEntryIdx < (int)m_canvas->GetScene().entries.size()) {
        const DefEntry& curEntry = m_canvas->GetScene().entries[selEntryIdx];

        wxPGProperty* catNode = pg->Append(new wxPropertyCategory("Základní nastavení postavy", "Cat_DEF_Root"));

        wxPGProperty* pName = pg->AppendIn(catNode, new wxStringProperty("Cesta k animaci", "def_root_filename", wxString::From8BitData(curEntry.filename.c_str())));
        pName->ChangeFlag(wxPG_PROP_READONLY, false);

        wxPGChoices typeChoices;
        typeChoices.Add(".pa (2D Sprite)", 0);
        typeChoices.Add(".ani (3D Animace)", 1);
        wxPGProperty* pType = pg->AppendIn(catNode, new wxEnumProperty("Typ souboru", "def_root_type", typeChoices, curEntry.fileType));
        pType->ChangeFlag(wxPG_PROP_READONLY, false);

        const DefUiNode* node = m_canvas->GetSelectedNode();
        if (node && node->type == DefNodeType::Phoneme) {
            const char* phNames[] = { "P", "M", "B", "A", "E", "I", "O" };
            const char* emNames[] = { "Normální", "Veselý", "Naštvaný", "Překvapený", "Smutný" };

            wxString catTitle = wxString::Format("Vybraná Hláska [%s] - Emoce: %s", phNames[node->phonemeIndex], emNames[node->emotionIndex]);
            wxPGProperty* catPh = pg->Append(new wxPropertyCategory(catTitle, "Cat_DEF_Phoneme"));

            uint32_t curVal = curEntry.frames[node->emotionIndex][node->phonemeIndex];
            wxPGProperty* pFrame = pg->AppendIn(catPh, new wxIntProperty("Index snímku (0-255)", "def_phoneme_frame", (curVal & 0xFF)));
            pFrame->ChangeFlag(wxPG_PROP_READONLY, false);
        }
    }
}

// Applies PropertyGrid edits to the selected entry or phoneme node and pushes an undoable command.
void DefEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxPGProperty* prop = event.GetProperty();
    if (!prop) return;

    wxString name = prop->GetName();
    int selEntryIdx = m_canvas->GetSelectedIndex();
    if (selEntryIdx < 0 || selEntryIdx >= (int)m_canvas->GetScene().entries.size()) return;

    const DefUiNode* node = m_canvas->GetSelectedNode();
    DefScene oldScene = m_canvas->GetScene();
    DefScene newScene = oldScene;

    bool changed = false;
    if (name == "def_root_filename") {
        std::string newName = prop->GetValue().GetString().To8BitData().data();
        int curType = newScene.entries[selEntryIdx].fileType;
        newScene.entries[selEntryIdx].filename = newName;
        newScene.entries[selEntryIdx].fileType = curType;
        changed = true;
    }
    else if (name == "def_root_type") {
        int newType = prop->GetValue().GetInteger();
        std::string curName = newScene.entries[selEntryIdx].filename;
        newScene.entries[selEntryIdx].filename = curName;
        newScene.entries[selEntryIdx].fileType = newType;
        changed = true;
    }
    else if (name == "def_phoneme_frame" && node && node->type == DefNodeType::Phoneme) {
        int newFrame = prop->GetValue().GetInteger();
        if (newFrame < 0) newFrame = 0;
        if (newFrame > 255) newFrame = 255;
        newScene.entries[selEntryIdx].frames[node->emotionIndex][node->phonemeIndex] = newFrame;
        changed = true;
    }

    if (changed) {
        auto execute = [this, newScene]() {
            m_canvas->SetSceneDirect(newScene);
            };
        auto undo = [this, oldScene]() {
            m_canvas->SetSceneDirect(oldScene);
            };

        GlobalHistory::GetInstance().AddCommand(std::make_shared<DefEditCommand>("Úprava vlastností DEF", undo, execute));
        execute();
    }
}

bool DefEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

// Deletes the Edited .def file and DB records, clears undo history, and reloads the original file.
void DefEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní DEF soubor ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearDefModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::filesystem::remove(editedPath);
        }

        GlobalHistory::GetInstance().ClearHistory();

        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_canvas) m_canvas->Refresh();
        wxMessageBox(L"Soubor byl úspěšně obnoven do původního stavu.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Handles shared toolbar actions: edit selected entry, add new entry, or save changes.
void DefEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        int selIdx = m_canvas->GetSelectedIndex();
        const DefUiNode* node = m_canvas->GetSelectedNode();
        int emIdx = -1;
        int phIdx = -1;

        if (node) {
            if (node->type == DefNodeType::Emotion || node->type == DefNodeType::Phoneme) {
                emIdx = node->emotionIndex;
                if (node->type == DefNodeType::Phoneme) {
                    phIdx = node->phonemeIndex;
                }
            }
        }

        if (selIdx >= 0 && selIdx < m_canvas->GetScene().entries.size()) {
            m_canvas->SetEditMode(true);

            DefScene oldScene = m_canvas->GetScene();
            const DefEntry& existing = oldScene.entries[selIdx];
            DefAddDialogImpl dlg(m_canvas, m_editRoot, &existing, emIdx, phIdx);

            if (dlg.ShowModal() == wxID_OK) {
                DefEntry updatedEntry = dlg.GetNewEntry();
                DefScene newScene = oldScene;
                newScene.entries[selIdx] = updatedEntry;

                auto execute = [this, newScene]() {
                    m_canvas->SetSceneDirect(newScene);
                    };
                auto undo = [this, oldScene]() {
                    m_canvas->SetSceneDirect(oldScene);
                    };

                GlobalHistory::GetInstance().AddCommand(std::make_shared<DefEditCommand>("Úprava DEF záznamu přes dialog", undo, execute));
                execute();

                if (m_pg) {
                    m_pg->Freeze();
                    BuildPropertyGrid(m_pg);
                    m_pg->Thaw();
                }
            }

            m_canvas->SetEditMode(false);
        }
        else {
            wxMessageBox(L"Nejprve vyberte postavu ze seznamu pro úpravu!", L"Info", wxICON_INFORMATION);
        }
    }
    else if (action == EditorAction::AddString) {
        SetDialogOpen(true);

        DefAddDialogImpl dlg(m_canvas, m_editRoot);
        if (dlg.ShowModal() == wxID_OK) {
            DefEntry newEntry = dlg.GetNewEntry();

            DefScene oldScene = m_canvas->GetScene();
            DefScene newScene = oldScene;
            newScene.entries.push_back(newEntry);
            newScene.totalCount = (int)newScene.entries.size();

            auto execute = [this, newScene]() {
                m_canvas->SetSceneDirect(newScene);
                };
            auto undo = [this, oldScene]() {
                m_canvas->SetSceneDirect(oldScene);
                };

            GlobalHistory::GetInstance().AddCommand(std::make_shared<DefEditCommand>("Přidán nový DEF záznam", undo, execute));
            execute();
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

// Saves all DEF entries to the project database and encodes the binary .def file to Edited/.
bool DefEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;

    // 1. Persist entries to SQLite database
    std::vector<ProjectManager::DbDefRow> dbEntries;
    const auto& entries = m_canvas->GetScene().entries;
    for (size_t i = 0; i < entries.size(); ++i) {
        ProjectManager::DbDefRow row;
        row.entryIndex = (int)i;
        row.fileType = entries[i].fileType;
        row.filename = entries[i].filename;
        std::memcpy(row.frames, entries[i].frames, sizeof(row.frames));
        dbEntries.push_back(row);
    }

    if (!m_projectManager->SaveDefModifications(m_relativePath, dbEntries)) {
        if (!silent) {
            wxMessageBox(L"Chyba při zápisu do databáze!", L"Chyba DB", wxOK | wxICON_ERROR);
        }
        return false;
    }

    // 2. Write binary .def file to Edited/
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (DefEncoder::Encode(savePath.string(), m_canvas->GetScene())) {
        m_canvas->MarkSaved();

        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: DEF animace uloženy." : "DEF soubor úspěšně uložen do databáze a Edited složky!");

        if (!silent) {
            wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do souboru:\n%s", savePath.filename().string()), "Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }
    else {
        if (!silent) {
            wxMessageBox("Nepodařilo se zapsat DEF soubor na disk!", "Chyba uložení", wxOK | wxICON_ERROR);
        }
        return false;
    }
}

bool DefEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool DefEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}