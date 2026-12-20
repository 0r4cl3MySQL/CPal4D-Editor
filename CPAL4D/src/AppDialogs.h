#pragma once

#include <wx/wx.h>
#include <wx/config.h>
#include <wx/msgdlg.h>
#include <wx/filename.h>
#include <wx/textdlg.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>
#include <cctype>
#include "DG_NewProject.h"
#include "DG_Settings.h"

namespace fs = std::filesystem;

/// Modal wizard for creating a new CPal4D project, with automatic CDROMEK issue detection and Czech-to-Romanian issue mapping.
class NewProjectDialog : public DG_NewProject {
public:
    NewProjectDialog(wxWindow* parent) : DG_NewProject(parent) {
        Btn_CreateNewProject->Bind(wxEVT_BUTTON, &NewProjectDialog::OnCreate, this);
        Btn_CloseNewProject->Bind(wxEVT_BUTTON, &NewProjectDialog::OnAttemptClose, this);
        this->Bind(wxEVT_CLOSE_WINDOW, &NewProjectDialog::OnWindowClose, this);

        DrP_GameFolder->Bind(wxEVT_DIRPICKER_CHANGED, &NewProjectDialog::OnGameFolderChanged, this);
        ChcB_RomanianDistCheck->Bind(wxEVT_CHECKBOX, &NewProjectDialog::OnRomanianToggled, this);
        SrcCtrl_CDRIssue->Bind(wxEVT_TEXT, &NewProjectDialog::OnIssueTextChanged, this);

        DrP_ProjectFolder->GetPickerCtrl()->SetLabel(_("Vyhledat"));
        DrP_GameFolder->GetPickerCtrl()->SetLabel(_("Vyhledat"));

        SrcCtrl_CDRIssue->SetValue("");
        SrcCtrl_CDRIssue->SetDescriptiveText(_("Např. 15"));

        wxConfigBase* config = wxConfigBase::Get();
        wxString defaultProjDir = config->Read("/Settings/DefaultProjectFolder", "");
        wxString defaultGameDir = config->Read("/Settings/DefaultGameFolder", "");

        if (defaultProjDir.IsEmpty()) defaultProjDir = config->Read("LastProjectFolder", "");
        if (defaultGameDir.IsEmpty()) defaultGameDir = config->Read("LastGameFolder", "");

        if (!defaultProjDir.IsEmpty() && fs::exists(defaultProjDir.ToStdString())) {
            DrP_ProjectFolder->SetPath(defaultProjDir);
        }
        if (!defaultGameDir.IsEmpty() && fs::exists(defaultGameDir.ToStdString())) {
            DrP_GameFolder->SetPath(defaultGameDir);
            AutoDetectCDRIssue();
        }
    }

    std::string GetProjectName() const { return SrcCtrl_ProjectName->GetValue().ToStdString(); }
    std::string GetProjectFolder() const { return DrP_ProjectFolder->GetPath().ToStdString(); }
    std::string GetGameFolder() const { return DrP_GameFolder->GetPath().ToStdString(); }
    std::string GetCDRIssue() const { return SrcCtrl_CDRIssue->GetValue().ToStdString(); }
    bool IsRomanian() const { return ChcB_RomanianDistCheck->GetValue(); }

private:
    int extractedCzIssue = -1;
    bool m_isAutoUpdating = false;
    bool m_isManuallyOverridden = false;

    bool HasUnsavedChanges() {
        wxString currentName = SrcCtrl_ProjectName->GetValue();
        if (!currentName.IsEmpty() && currentName != _("Nový projekt")) return true;
        if (m_isManuallyOverridden && !SrcCtrl_CDRIssue->GetValue().IsEmpty()) return true;
        return false;
    }

    void OnAttemptClose(wxCommandEvent& event) {
        if (HasUnsavedChanges()) {
            int res = wxMessageBox(_("Máte rozpracovaný nový projekt. Chcete okno opravdu zavřít a ztratit zadané údaje?"),
                _("Zrušit vytváření projektu"), wxYES_NO | wxICON_QUESTION, this);
            if (res == wxNO) return;
        }
        EndModal(wxID_CANCEL);
    }

    void OnWindowClose(wxCloseEvent& event) {
        if (event.CanVeto() && HasUnsavedChanges()) {
            int res = wxMessageBox(_("Máte rozpracovaný nový projekt. Chcete okno opravdu zavřít a ztratit zadané údaje?"),
                _("Zrušit vytváření projektu"), wxYES_NO | wxICON_QUESTION, this);
            if (res == wxNO) {
                event.Veto();
                return;
            }
        }
        EndModal(wxID_CANCEL);
    }

    void OnIssueTextChanged(wxCommandEvent& event) {
        if (!m_isAutoUpdating) {
            m_isManuallyOverridden = true;
            if (SrcCtrl_CDRIssue->GetValue().IsEmpty()) {
                m_isManuallyOverridden = false;
                AutoDetectCDRIssue();
            }
        }
        event.Skip();
    }

    void OnGameFolderChanged(wxFileDirPickerEvent& event) { AutoDetectCDRIssue(); }
    void OnRomanianToggled(wxCommandEvent& event) { AutoDetectCDRIssue(); }

    // Extracts the numeric issue ID from a "CDROMEK<num>" folder name and maps it if Romanian distribution is checked.
    void AutoDetectCDRIssue() {
        if (m_isManuallyOverridden) return;

        wxConfigBase* config = wxConfigBase::Get();
        if (!config->ReadBool("/Settings/AutoFillCDR", true)) return;

        wxString path = DrP_GameFolder->GetPath();
        if (path.IsEmpty()) return;

        wxFileName fn = wxFileName::DirName(path);
        wxArrayString dirs = fn.GetDirs();
        if (dirs.IsEmpty()) return;

        wxString folderName = dirs.Last();
        folderName.MakeUpper();

        int cdromekPos = folderName.Find("CDROMEK");
        if (cdromekPos != wxNOT_FOUND) {
            wxString numberStr = folderName.Mid(cdromekPos + 7);
            wxString cleanNum = "";

            for (size_t i = 0; i < numberStr.Length(); ++i) {
                if (wxIsdigit(numberStr[i])) cleanNum += numberStr[i];
                else break;
            }

            long parsedNumber;
            if (cleanNum.ToLong(&parsedNumber)) {
                extractedCzIssue = (int)parsedNumber;
                wxString newText = "";

                if (ChcB_RomanianDistCheck->GetValue()) {
                    int romanianIssue = GetRomanianEquivalent(extractedCzIssue);
                    if (romanianIssue != -1) newText = wxString::Format("%d", romanianIssue);
                    else newText = wxString::Format("%d (Chybí RO mapa)", extractedCzIssue);
                }
                else {
                    newText = wxString::Format("%d", extractedCzIssue);
                }

                m_isAutoUpdating = true;
                SrcCtrl_CDRIssue->SetValue(newText);
                m_isAutoUpdating = false;
            }
        }
    }

    int GetRomanianEquivalent(int czIssue) {
        std::map<int, int> czToRoMap = {
            { 14, 1 },{ 15, 2 },{ 16, 3 },{ 17, 4 },{ 18, 5 },
            { 19, 6 },{ 20, 7 },{ 21, 8 },{ 22, 9 },
            { 24, 10 },{ 26, 11 },{ 28, 12 },{ 30, 13 },{ 32, 14 },
            { 34, 15 },{ 36, 16 },{ 38, 17 },{ 40, 18 },{ 42, 19 }
        };

        auto it = czToRoMap.find(czIssue);
        return (it != czToRoMap.end()) ? it->second : -1;
    }

    void OnCreate(wxCommandEvent& event) {
        if (GetProjectName().empty() || GetProjectFolder().empty() || GetGameFolder().empty() || GetCDRIssue().empty()) {
            wxMessageBox(_("Prosím vyplňte všechna pole!"), _("Chyba"), wxOK | wxICON_WARNING, this);
            return;
        }

        wxConfigBase* config = wxConfigBase::Get();
        config->Write("LastProjectFolder", wxString(GetProjectFolder()));
        config->Write("LastGameFolder", wxString(GetGameFolder()));
        config->Flush();

        EndModal(wxID_OK);
    }
};

/// Application preferences dialog managing theme/icon colors, auto-save flags, default paths, audio format, and the games.cp4gl catalog.
class AppSettingsDialog : public DG_Settings {
public:
    bool RequiresRestart = false;
    bool m_wasSaved = false;

    AppSettingsDialog(wxWindow* parent) : DG_Settings(parent) {
        LsB_SettingsList->SetPageText(0, _("Obecné"));
        LsB_SettingsList->SetPageText(1, _("Ukládání"));
        LsB_SettingsList->SetPageText(2, _("Cesty"));
        LsB_SettingsList->SetPageText(3, _("Audio"));
        LsB_SettingsList->SetPageText(4, _("Katalog her"));
        LsB_SettingsList->SetSelection(0);

        ChC_Theme->Bind(wxEVT_CHOICE, &AppSettingsDialog::OnThemeChanged, this);

        ChC_GameType->Bind(wxEVT_CHOICE, &AppSettingsDialog::OnCatalogRootChanged, this);
        ChC_Release->Bind(wxEVT_CHOICE, &AppSettingsDialog::OnCatalogIssueChanged, this);
        Btn_AddIssue->Bind(wxEVT_BUTTON, &AppSettingsDialog::OnCatalogAddIssue, this);
        Btn_RemoveIssue->Bind(wxEVT_BUTTON, &AppSettingsDialog::OnCatalogRemoveIssue, this);
        TxtCtrl_GameCatalogue->Bind(wxEVT_TEXT, [this](wxCommandEvent& e) {
            if (!m_catalogUpdating) m_catalogDirty = true;
            e.Skip();
            });

        Btn_Save->Bind(wxEVT_BUTTON, &AppSettingsDialog::OnSave, this);
        Btn_Restore->Bind(wxEVT_BUTTON, &AppSettingsDialog::OnRestore, this);
        Btn_Cancel->Bind(wxEVT_BUTTON, &AppSettingsDialog::OnAttemptClose, this);
        Btn_Close->Bind(wxEVT_BUTTON, &AppSettingsDialog::OnAttemptClose, this);
        this->Bind(wxEVT_CLOSE_WINDOW, &AppSettingsDialog::OnWindowClose, this);

        LoadSettings();
    }

private:
    std::map<std::string, std::map<int, std::string>> m_catalogData;
    std::string m_activeCatRoot = "CDROMEK";
    int m_activeCatIssue = -1;
    bool m_catalogDirty = false;
    bool m_catalogUpdating = false;

    std::string GetSelectedCatalogRoot() const {
        return (ChC_GameType && ChC_GameType->GetSelection() == 1) ? "MINI4L" : "CDROMEK";
    }

    static std::string TrimStr(std::string s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
    }

    void SyncCurrentIssueToMemory() {
        if (m_activeCatIssue >= 0 && TxtCtrl_GameCatalogue) {
            m_catalogData[m_activeCatRoot][m_activeCatIssue] = TxtCtrl_GameCatalogue->GetValue().ToStdString();
        }
    }

    void RefreshCatalogIssues(int selectIssue = -1) {
        m_catalogUpdating = true;
        ChC_Release->Clear();
        const auto& issues = m_catalogData[m_activeCatRoot];
        int selIdx = 0, idx = 0;
        for (const auto& kv : issues) {
            ChC_Release->Append(wxString::Format("%d", kv.first));
            if (kv.first == selectIssue) selIdx = idx;
            idx++;
        }

        if (ChC_Release->GetCount() > 0) {
            ChC_Release->SetSelection(selIdx);
            long iss = -1;
            ChC_Release->GetStringSelection().ToLong(&iss);
            m_activeCatIssue = static_cast<int>(iss);
            TxtCtrl_GameCatalogue->SetValue(wxString(m_catalogData[m_activeCatRoot][m_activeCatIssue]));
            TxtCtrl_GameCatalogue->Enable(true);
        }
        else {
            m_activeCatIssue = -1;
            TxtCtrl_GameCatalogue->Clear();
            TxtCtrl_GameCatalogue->Enable(false);
        }
        m_catalogUpdating = false;
    }

    void LoadGamesCatalogFile() {
        m_catalogData.clear();
        m_catalogDirty = false;
        std::ifstream in("resource/games.cp4gl");
        if (in.is_open()) {
            std::string curRoot = "CDROMEK", line;
            while (std::getline(in, line)) {
                line = TrimStr(line);
                if (line.empty() || line[0] == '#' || line[0] == ';') continue;
                if (line.front() == '[' && line.back() == ']') {
                    curRoot = TrimStr(line.substr(1, line.size() - 2));
                    continue;
                }
                size_t eq = line.find('=');
                if (eq == std::string::npos) continue;
                try {
                    int iss = std::stoi(TrimStr(line.substr(0, eq)));
                    m_catalogData[curRoot][iss] = TrimStr(line.substr(eq + 1));
                }
                catch (...) {}
            }
        }
        m_activeCatRoot = GetSelectedCatalogRoot();
        m_activeCatIssue = -1;
        RefreshCatalogIssues();
    }

    void SaveGamesCatalogFile() {
        SyncCurrentIssueToMemory();
        std::ofstream out("resource/games.cp4gl", std::ios::trunc);
        if (!out.is_open()) return;

        out << "# CPal4D Game List (.cp4gl)\n";
        out << "# Format: [GAME_ROOT] followed by ISSUE=game1,game2,...\n";
        for (const auto& rootKv : m_catalogData) {
            out << "\n[" << rootKv.first << "]\n";
            for (const auto& issKv : rootKv.second) {
                std::stringstream ss(issKv.second);
                std::string tok, clean;
                while (std::getline(ss, tok, ',')) {
                    tok = TrimStr(tok);
                    if (tok.empty()) continue;
                    if (!clean.empty()) clean += ",";
                    clean += tok;
                }
                out << issKv.first << "=" << clean << "\n";
            }
        }
        m_catalogDirty = false;
    }

    void OnCatalogRootChanged(wxCommandEvent&) {
        SyncCurrentIssueToMemory();
        m_activeCatRoot = GetSelectedCatalogRoot();
        m_activeCatIssue = -1;
        RefreshCatalogIssues();
    }

    void OnCatalogIssueChanged(wxCommandEvent&) {
        SyncCurrentIssueToMemory();
        long iss = -1;
        if (ChC_Release->GetStringSelection().ToLong(&iss)) {
            m_activeCatIssue = static_cast<int>(iss);
            m_catalogUpdating = true;
            TxtCtrl_GameCatalogue->SetValue(wxString(m_catalogData[m_activeCatRoot][m_activeCatIssue]));
            m_catalogUpdating = false;
        }
    }

    void OnCatalogAddIssue(wxCommandEvent&) {
        SyncCurrentIssueToMemory();
        wxTextEntryDialog dlg(this, _("Zadejte číslo nového vydání (např. 43):"), _("Přidat vydání"));
        if (dlg.ShowModal() != wxID_OK) return;
        long iss = 0;
        if (!dlg.GetValue().Trim(true).Trim(false).ToLong(&iss) || iss <= 0) {
            wxMessageBox(_("Zadejte platné kladné číslo!"), _("Chyba"), wxOK | wxICON_WARNING, this);
            return;
        }
        int newIss = static_cast<int>(iss);
        if (!m_catalogData[m_activeCatRoot].count(newIss)) {
            m_catalogData[m_activeCatRoot][newIss] = "adventure";
            m_catalogDirty = true;
        }
        RefreshCatalogIssues(newIss);
    }

    void OnCatalogRemoveIssue(wxCommandEvent&) {
        if (m_activeCatIssue < 0) return;
        if (wxMessageBox(wxString::Format(_("Opravdu smazat vydání #%d ze seznamu?"), m_activeCatIssue),
            _("Smazat vydání"), wxYES_NO | wxICON_QUESTION, this) != wxYES) return;
        m_catalogData[m_activeCatRoot].erase(m_activeCatIssue);
        m_activeCatIssue = -1;
        m_catalogDirty = true;
        RefreshCatalogIssues();
    }

    bool HasUnsavedChanges() {
        wxConfigBase* config = wxConfigBase::Get();

        if (ChC_Theme->GetSelection() != config->ReadLong("/Settings/Theme", 0)) return true;
        if (ClrP_IconColor->GetColour().GetAsString(wxC2S_HTML_SYNTAX) != config->Read("/Settings/IconColor", "#E3E3E3")) return true;
        if (ChB_LastProject->GetValue() != config->ReadBool("/Settings/RememberLastProject", false)) return true;
        if (ChB_AutoFillCDR->GetValue() != config->ReadBool("/Settings/AutoFillCDR", true)) return true;
        if (ChcB_SaveCopy->GetValue() != config->ReadBool("/Settings/AutoSaveCopy", true)) return true;
        if (ChcB_SaveCopyRun->GetValue() != config->ReadBool("/Settings/AutoSaveCopyRun", true)) return true;
        if (DrP_GameFolder->GetPath() != config->Read("/Settings/DefaultGameFolder", "")) return true;
        if (DrP_ProjectFolder->GetPath() != config->Read("/Settings/DefaultProjectFolder", "")) return true;
        if (CmbB_SoundFormat->GetStringSelection() != config->Read("/Settings/DefaultSoundFormat", "WAV")) return true;
        if (m_catalogDirty) return true;

        return false;
    }

    void OnAttemptClose(wxCommandEvent& event) {
        if (HasUnsavedChanges()) {
            int res = wxMessageBox(_("Máte neuložené změny v nastavení. Chcete je před zavřením zahodit?"),
                _("Neuložené změny"), wxYES_NO | wxICON_QUESTION, this);
            if (res == wxNO) return;
        }
        EndModal(m_wasSaved ? wxID_OK : wxID_CANCEL);
    }

    void OnWindowClose(wxCloseEvent& event) {
        if (event.CanVeto() && HasUnsavedChanges()) {
            int res = wxMessageBox(_("Máte neuložené změny v nastavení. Chcete je před zavřením zahodit?"),
                _("Neuložené změny"), wxYES_NO | wxICON_QUESTION, this);
            if (res == wxNO) {
                event.Veto();
                return;
            }
        }
        EndModal(m_wasSaved ? wxID_OK : wxID_CANCEL);
    }

    // Auto-adjusts icon color when switching themes (prompts with Switch/Keep when selecting System Default).
    void OnThemeChanged(wxCommandEvent& event) {
        int themeId = ChC_Theme->GetSelection();
        wxColour selectedColor = ClrP_IconColor->GetColour();
        double luminance = (0.299 * selectedColor.Red()) + (0.587 * selectedColor.Green()) + (0.114 * selectedColor.Blue());

        if (themeId == 0) { // Výchozí (Systém)
            bool isSysDark = wxSystemSettings::GetAppearance().IsSystemDark();
            bool tooDark = (isSysDark && luminance < 65);
            bool tooLight = (!isSysDark && luminance > 190);

            if (tooDark || tooLight) {
                wxString msg = isSysDark
                    ? _("Aktuální barva ikon je příliš tmavá pro tmavý systémový motiv Windows.\n\nChcete barvu ikon automaticky přepnout na světlou (#E3E3E3)?")
                    : _("Aktuální barva ikon je příliš světlá pro světlý systémový motiv Windows.\n\nChcete barvu ikon automaticky přepnout na tmavou (#303030)?");

                wxMessageDialog dlg(this, msg, _("Kontrola kontrastu ikon"), wxYES_NO | wxICON_QUESTION);
                dlg.SetYesNoLabels(_("Přepnout"), _("Ponechat"));
                if (dlg.ShowModal() == wxID_YES) {
                    ClrP_IconColor->SetColour(wxColour(isSysDark ? "#E3E3E3" : "#303030"));
                }
            }
            return;
        }

        bool isBgDark = (themeId == 1);
        if (isBgDark && luminance < 65) ClrP_IconColor->SetColour(wxColour("#E3E3E3"));
        else if (!isBgDark && luminance > 190) ClrP_IconColor->SetColour(wxColour("#303030"));
    }

    void LoadSettings() {
        wxConfigBase* config = wxConfigBase::Get();

        ChC_Theme->SetSelection(config->ReadLong("/Settings/Theme", 0));
        ClrP_IconColor->SetColour(wxColour(config->Read("/Settings/IconColor", "#E3E3E3")));
        ChB_LastProject->SetValue(config->ReadBool("/Settings/RememberLastProject", false));
        ChB_AutoFillCDR->SetValue(config->ReadBool("/Settings/AutoFillCDR", true));
        ChcB_SaveCopy->SetValue(config->ReadBool("/Settings/AutoSaveCopy", true));
        ChcB_SaveCopyRun->SetValue(config->ReadBool("/Settings/AutoSaveCopyRun", true));
        DrP_GameFolder->SetPath(config->Read("/Settings/DefaultGameFolder", ""));
        DrP_ProjectFolder->SetPath(config->Read("/Settings/DefaultProjectFolder", ""));

        wxString soundFormat = config->Read("/Settings/DefaultSoundFormat", "WAV");
        int formatIdx = CmbB_SoundFormat->FindString(soundFormat);
        if (formatIdx != wxNOT_FOUND) CmbB_SoundFormat->SetSelection(formatIdx);

        LoadGamesCatalogFile();
    }

    void OnSave(wxCommandEvent& event) {
        wxConfigBase* config = wxConfigBase::Get();

        int themeId = ChC_Theme->GetSelection();
        wxColour selectedColor = ClrP_IconColor->GetColour();
        double luminance = (0.299 * selectedColor.Red()) + (0.587 * selectedColor.Green()) + (0.114 * selectedColor.Blue());

        bool showWarning = false;
        wxString warningMsg;
        if (themeId == 1 && luminance < 65) {
            showWarning = true;
            warningMsg = _("Vybrali jste příliš tmavou barvu ikon pro Tmavý motiv.\nIkony nebudou na tmavém panelu vidět.\n\nChcete toto nastavení přesto uložit?");
        }
        else if (themeId == 2 && luminance > 190) {
            showWarning = true;
            warningMsg = _("Vybrali jste příliš světlou barvu ikon pro Světlý motiv.\nIkony na světlém panelu zcela zaniknou.\n\nChcete toto nastavení přesto uložit?");
        }

        if (showWarning) {
            int res = wxMessageBox(warningMsg, _("Varování: Nízký kontrast"), wxYES_NO | wxICON_WARNING | wxNO_DEFAULT, this);
            if (res == wxNO) return;
        }

        long oldTheme = config->ReadLong("/Settings/Theme", 0);
        wxString oldIconColor = config->Read("/Settings/IconColor", "#E3E3E3");
        if (oldTheme != themeId || oldIconColor != selectedColor.GetAsString(wxC2S_HTML_SYNTAX)) {
            RequiresRestart = true;
        }

        config->Write("/Settings/Theme", (long)themeId);
        config->Write("/Settings/IconColor", selectedColor.GetAsString(wxC2S_HTML_SYNTAX));
        config->Write("/Settings/RememberLastProject", ChB_LastProject->GetValue());
        config->Write("/Settings/AutoFillCDR", ChB_AutoFillCDR->GetValue());
        config->Write("/Settings/AutoSaveCopy", ChcB_SaveCopy->GetValue());
        config->Write("/Settings/AutoSaveCopyRun", ChcB_SaveCopyRun->GetValue());
        config->Write("/Settings/DefaultGameFolder", DrP_GameFolder->GetPath());
        config->Write("/Settings/DefaultProjectFolder", DrP_ProjectFolder->GetPath());
        config->Write("/Settings/DefaultSoundFormat", CmbB_SoundFormat->GetStringSelection());

        SaveGamesCatalogFile();
        config->Flush();
        m_wasSaved = true;

        wxMessageBox(_("Nastavení bylo úspěšně uloženo."), _("Uloženo"), wxOK | wxICON_INFORMATION, this);
    }

    void OnRestore(wxCommandEvent& event) {
        int res = wxMessageBox(
            _("Opravdu chcete obnovit všechna nastavení na tovární hodnoty?\nVaše aktuální neuložené změny v tomto okně budou ztraceny."),
            _("Obnovit výchozí nastavení"),
            wxYES_NO | wxICON_WARNING | wxNO_DEFAULT,
            this
        );
        if (res == wxNO) return;

        ChC_Theme->SetSelection(0);
        bool isSysDark = wxSystemSettings::GetAppearance().IsSystemDark();
        ClrP_IconColor->SetColour(wxColour(isSysDark ? "#E3E3E3" : "#303030"));
        ChB_LastProject->SetValue(false);
        ChB_AutoFillCDR->SetValue(true);
        ChcB_SaveCopy->SetValue(true);
        ChcB_SaveCopyRun->SetValue(true);
        DrP_GameFolder->SetPath("");
        DrP_ProjectFolder->SetPath("");
        CmbB_SoundFormat->SetSelection(1);

        LoadGamesCatalogFile();
    }
};