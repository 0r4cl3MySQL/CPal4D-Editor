#include "MathEditor.h"
#include "MathEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cctype>

// Undo/redo command wrapping full MathEditor state snapshots.
class MathEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    MathEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Recursive-descent evaluator for arithmetic expressions (+, -, *, /, :, x, parentheses).
namespace {
    struct ExprParser {
        const std::string& s;
        size_t pos = 0;
        bool error = false;
        wxString errMsg;

        void SkipSpaces() {
            while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) pos++;
        }

        double ParseExpr() {
            double val = ParseTerm();
            while (!error) {
                SkipSpaces();
                if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) {
                    char op = s[pos++];
                    double rhs = ParseTerm();
                    val = (op == '+') ? (val + rhs) : (val - rhs);
                }
                else break;
            }
            return val;
        }

        double ParseTerm() {
            double val = ParseFactor();
            while (!error) {
                SkipSpaces();
                if (pos < s.size() && (s[pos] == '*' || s[pos] == '/' || s[pos] == ':' || s[pos] == 'x' || s[pos] == 'X')) {
                    char op = s[pos++];
                    double rhs = ParseFactor();
                    if (op == '/' || op == ':') {
                        if (std::abs(rhs) < 1e-9) {
                            error = true;
                            errMsg = L"Dělení nulou!";
                            return 0.0;
                        }
                        val /= rhs;
                    }
                    else {
                        val *= rhs;
                    }
                }
                else break;
            }
            return val;
        }

        double ParseFactor() {
            SkipSpaces();
            if (pos >= s.size()) {
                error = true;
                errMsg = L"Neúplný výraz.";
                return 0.0;
            }
            if (s[pos] == '+') { pos++; return ParseFactor(); }
            if (s[pos] == '-') { pos++; return -ParseFactor(); }
            if (s[pos] == '(') {
                pos++;
                double val = ParseExpr();
                SkipSpaces();
                if (pos >= s.size() || s[pos] != ')') {
                    error = true;
                    errMsg = L"Chybí uzavírací závorka ')'.";
                    return 0.0;
                }
                pos++;
                return val;
            }
            if (!std::isdigit(static_cast<unsigned char>(s[pos]))) {
                error = true;
                errMsg = wxString::Format(L"Neplatný znak '%c' v zadání.", s[pos]);
                return 0.0;
            }
            double num = 0.0;
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
                num = num * 10.0 + (s[pos++] - '0');
            }
            return num;
        }
    };
}

// Evaluates an exercise formula and verifies it yields an integer within the game's 1..20 button range.
bool MathEditor::EvaluateFormula(const std::string& expr, int& outResult, wxString& outError) {
    if (expr.empty()) {
        outError = L"Zadání příkladu je prázdné.";
        return false;
    }
    ExprParser p{ expr };
    double val = p.ParseExpr();
    p.SkipSpaces();
    if (p.error) { outError = p.errMsg; return false; }
    if (p.pos != expr.size()) {
        outError = wxString::Format(L"Neočekávaný znak '%c' v zadání.", expr[p.pos]);
        return false;
    }
    double rounded = std::round(val);
    if (std::abs(val - rounded) > 1e-6) {
        outError = wxString::Format(L"Výsledek (%.2f) není celé číslo!", val);
        return false;
    }
    int res = static_cast<int>(rounded);
    if (res < 1 || res > 20) {
        outError = wxString::Format(L"Výsledek (%d) je mimo povolený rozsah 1 až 20 (hra má pouze tlačítka 1–20)!", res);
        return false;
    }
    outResult = res;
    return true;
}

MathEditor::MathEditor(
    RomCanvas* canvas,
    ProjectManager* pm,
    wxStatusBar* statusBar,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas),
    m_projectManager(pm),
    m_statusBar(statusBar),
    m_editorTitle(editorTitle),
    m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGameMathPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_Result) m_panel->SpnCtrl_Result->SetRange(1, 20);
        m_panel->Hide();
        BindPanelEvents();
    }
}

MathEditor::~MathEditor() {}

MathEditor::MathSnapshot MathEditor::CaptureSnapshot() const {
    MathSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetMathConfig();
        snap.selectedExercise = m_canvas->GetMathSelectedExercise();
    }
    return snap;
}

void MathEditor::ApplySnapshot(const MathSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetMathConfigMutable() = snap.cfg;
    m_canvas->SetMathSelectedExercise(snap.selectedExercise);
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void MathEditor::PushHistory(const std::string& desc, const MathSnapshot& before, const MathSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<MathEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void MathEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void MathEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void MathEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetMathConfig().isMath) return;

    m_isActive = true;
    m_canvas->SetMathEditMode(true);

    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }
    sizer->Clear(false);
    sizer->Add(m_panel, 1, wxEXPAND | wxALL, 0);
    m_panel->Show();

    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();

    if (m_statusBar) {
        m_statusBar->SetStatusText(L"Režim úprav minihry Matematika AKTIVOVÁN.");
    }
}

void MathEditor::ExitEditMode() {
    if (!m_isActive) return;
    CommitFormulaFromUI();
    m_isActive = false;
    if (m_canvas) {
        m_canvas->SetMathEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void MathEditor::CommitFormulaFromUI() {
    if (m_isUpdatingUI || !m_canvas || !m_panel) return;
    auto& cfg = m_canvas->GetMathConfigMutable();
    int idx = m_canvas->GetMathSelectedExercise();
    if (idx < 0 || idx >= static_cast<int>(cfg.exercises.size())) return;

    std::string newEq = m_panel->TxtCtrl_Formula->GetValue().Trim(true).Trim(false).ToStdString();
    if (newEq == cfg.exercises[idx].equation) return;

    MathSnapshot before = CaptureSnapshot();
    cfg.exercises[idx].equation = newEq;
    MathSnapshot after = CaptureSnapshot();
    PushHistory("Úprava zadání příkladu #" + std::to_string(idx + 1), before, after);
    RefreshExerciseDropdown();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void MathEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        CommitFormulaFromUI();
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_canvas->SetMathSelectedExercise(sel);
            RefreshSelectedExerciseFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        CommitFormulaFromUI();
        MathSnapshot before = CaptureSnapshot();
        auto& exs = m_canvas->GetMathConfigMutable().exercises;
        MathExercise ex;
        ex.id = static_cast<int>(exs.size()) + 1;
        ex.equation = "1+1";
        ex.answer = 2;
        exs.push_back(ex);
        m_canvas->SetMathSelectedExercise(static_cast<int>(exs.size()) - 1);
        MathSnapshot after = CaptureSnapshot();
        PushHistory("Přidání příkladu Matematika", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        CommitFormulaFromUI();
        auto& exs = m_canvas->GetMathConfigMutable().exercises;
        int idx = m_canvas->GetMathSelectedExercise();
        if (idx < 0 || idx >= static_cast<int>(exs.size())) return;

        MathSnapshot before = CaptureSnapshot();
        MathExercise copy = exs[idx];
        copy.id = static_cast<int>(exs.size()) + 1;
        exs.push_back(copy);
        m_canvas->SetMathSelectedExercise(static_cast<int>(exs.size()) - 1);
        MathSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování příkladu Matematika", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& exs = m_canvas->GetMathConfigMutable().exercises;
        if (exs.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední příklad!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        int idx = m_canvas->GetMathSelectedExercise();
        if (idx < 0 || idx >= static_cast<int>(exs.size())) return;

        MathSnapshot before = CaptureSnapshot();
        exs.erase(exs.begin() + idx);
        for (size_t i = 0; i < exs.size(); ++i) exs[i].id = static_cast<int>(i) + 1;
        m_canvas->SetMathSelectedExercise(std::min(idx, static_cast<int>(exs.size()) - 1));
        MathSnapshot after = CaptureSnapshot();
        PushHistory("Smazání příkladu Matematika", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        MathSnapshot before = CaptureSnapshot();
        auto& m = m_canvas->GetMathConfigMutable().medalsAfter;
        m.resize(3, 0);
        m[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
        m[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
        MathSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí Matematika", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->TxtCtrl_Formula->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { CommitFormulaFromUI(); });
    m_panel->TxtCtrl_Formula->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& e) { CommitFormulaFromUI(); e.Skip(); });

    m_panel->SpnCtrl_Result->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& exs = m_canvas->GetMathConfigMutable().exercises;
        int idx = m_canvas->GetMathSelectedExercise();
        if (idx < 0 || idx >= static_cast<int>(exs.size())) return;

        int newAns = m_panel->SpnCtrl_Result->GetValue();
        if (newAns == exs[idx].answer) return;

        MathSnapshot before = CaptureSnapshot();
        exs[idx].answer = newAns;
        MathSnapshot after = CaptureSnapshot();
        PushHistory("Změna výsledku příkladu #" + std::to_string(idx + 1), before, after);
        RefreshExerciseDropdown();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_QuickCheck->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        CommitFormulaFromUI();
        auto& exs = m_canvas->GetMathConfigMutable().exercises;
        int idx = m_canvas->GetMathSelectedExercise();
        if (idx < 0 || idx >= static_cast<int>(exs.size())) return;

        int calcRes = 0;
        wxString err;
        if (!EvaluateFormula(exs[idx].equation, calcRes, err)) {
            wxMessageBox(err, L"Chyba ve výrazu", wxOK | wxICON_ERROR);
            return;
        }
        if (exs[idx].answer != calcRes) {
            MathSnapshot before = CaptureSnapshot();
            exs[idx].answer = calcRes;
            MathSnapshot after = CaptureSnapshot();
            PushHistory("Rychlý výpočet příkladu #" + std::to_string(idx + 1), before, after);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh(false);
        }
        if (m_statusBar) {
            m_statusBar->SetStatusText(wxString::Format(L"Rychlý výpočet OK: %s = %d", exs[idx].equation, calcRes));
        }
        wxMessageBox(
            wxString::Format(L"Příklad je v pořádku!\n\n%s = %d", exs[idx].equation, calcRes),
            L"Rychlý výpočet OK", wxOK | wxICON_INFORMATION);
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        MathSnapshot before = CaptureSnapshot();
        m_canvas->GetMathConfigMutable().extraParams[key] = val;
        MathSnapshot after = CaptureSnapshot();
        PushHistory("Změna INI parametru Matematika: " + key, before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void MathEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetMathConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s [%s]", fname, cfg.sectionName));

    int b = cfg.medalsAfter.size() > 0 ? cfg.medalsAfter[0] : 0;
    int s = cfg.medalsAfter.size() > 1 ? cfg.medalsAfter[1] : 0;
    int g = cfg.medalsAfter.size() > 2 ? cfg.medalsAfter[2] : 0;
    m_panel->SpnCtrl_BronzeMedal->SetValue(b);
    m_panel->SpnCtrl_SilverMedal->SetValue(s);
    m_panel->SpnCtrl_GoldMedal->SetValue(g);

    m_isUpdatingUI = false;
    RefreshExerciseDropdown();
    RefreshSelectedExerciseFields();
    RefreshPropertiesGrid();
}

void MathEditor::RefreshExerciseDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& exs = m_canvas->GetMathConfig().exercises;
    for (size_t i = 0; i < exs.size(); ++i) {
        m_panel->ChC_LevelSelect->Append(wxString::Format("ex%zu: %s = %d", i + 1, exs[i].equation, exs[i].answer));
    }
    int sel = m_canvas->GetMathSelectedExercise();
    if (!exs.empty()) {
        if (sel < 0 || sel >= static_cast<int>(exs.size())) sel = 0;
        m_panel->ChC_LevelSelect->SetSelection(sel);
    }
    m_isUpdatingUI = false;
}

void MathEditor::RefreshSelectedExerciseFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& exs = m_canvas->GetMathConfig().exercises;
    int idx = m_canvas->GetMathSelectedExercise();
    if (idx >= 0 && idx < static_cast<int>(exs.size())) {
        m_panel->TxtCtrl_Formula->SetValue(exs[idx].equation);
        m_panel->SpnCtrl_Result->SetValue(std::clamp(exs[idx].answer, 1, 20));
    }
    else {
        m_panel->TxtCtrl_Formula->SetValue("");
        m_panel->SpnCtrl_Result->SetValue(1);
    }
    m_isUpdatingUI = false;
}

void MathEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetMathConfig();
    wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Ostatní INI parametry", "math_cat_extra"));
    for (const auto& [k, v] : cfg.extraParams) {
        pg->AppendIn(cat, new wxStringProperty(k, k, v));
    }
    m_isUpdatingUI = false;
}

bool MathEditor::ValidateAllExercises(wxString& outError) const {
    if (!m_canvas) return false;
    const auto& exs = m_canvas->GetMathConfig().exercises;
    for (size_t i = 0; i < exs.size(); ++i) {
        int calcRes = 0;
        wxString err;
        if (!EvaluateFormula(exs[i].equation, calcRes, err)) {
            outError = wxString::Format(L"Příklad ex%zu (%s): %s", i + 1, exs[i].equation, err);
            return false;
        }
        if (exs[i].answer < 1 || exs[i].answer > 20) {
            outError = wxString::Format(L"Příklad ex%zu (%s): Výsledek (%d) musí být v rozsahu 1 až 20!", i + 1, exs[i].equation, exs[i].answer);
            return false;
        }
        if (exs[i].answer != calcRes) {
            outError = wxString::Format(L"Příklad ex%zu (%s): Zadaný výsledek (%d) neodpovídá výpočtu (%d)!", i + 1, exs[i].equation, exs[i].answer, calcRes);
            return false;
        }
    }
    return true;
}

bool MathEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    CommitFormulaFromUI();

    wxString err;
    if (!ValidateAllExercises(err)) {
        wxMessageBox(L"Nelze uložit!\n\n" + err, L"Chyba validace příkladů", wxOK | wxICON_ERROR);
        return false;
    }

    const auto& cfg = m_canvas->GetMathConfig();
    std::string relPath = "Exported-cdromek.res/cdromek.ini";
    if (!cfg.masterIniPath.empty()) {
        relPath = "Exported-cdromek.res/" + cfg.masterIniPath.filename().string();
    }

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (MathEncoder::SaveMasterIni(cfg, origPath, editedPath)) {
        std::ifstream in(editedPath, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool MathEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Matematika byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Matematika byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void MathEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Matematika a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetMathConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) {
        std::error_code ec;
        std::filesystem::remove(editedPath, ec);
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}