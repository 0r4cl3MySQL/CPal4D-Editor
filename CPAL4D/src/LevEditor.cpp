#include "LevEditor.h"
#include "LevEncoder.h"
#include "GfxDecoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <queue>

// Generic lambda-backed undo/redo command for LEV map, entity, header, and medal edits.
class LevEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    LevEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "LEV Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerLev(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// Scales img with preserved aspect ratio and centers it on a transparent 128x128 thumbnail bitmap.
static wxBitmap MakePaddedThumb128(const wxImage& img) {
    if (!img.IsOk()) return wxBitmap(128, 128);
    int origW = img.GetWidth(), origH = img.GetHeight();
    float scale = std::min(128.0f / std::max(1, origW), 128.0f / std::max(1, origH));
    if (scale > 1.0f) scale = 1.0f;
    int newW = std::max(1, (int)(origW * scale));
    int newH = std::max(1, (int)(origH * scale));
    wxImage scaled = (scale < 1.0f) ? img.Scale(newW, newH, wxIMAGE_QUALITY_HIGH) : img;
    wxImage padded(128, 128, true);
    padded.InitAlpha();
    memset(padded.GetAlpha(), 0, 128 * 128);
    padded.Paste(scaled, (128 - newW) / 2, (128 - newH) / 2);
    return wxBitmap(padded);
}

// Initializes the LEV tools panel and wires canvas click/drag callbacks.
LevEditor::LevEditor(
    LevCanvas* canvas,
    wxListCtrl* browser,
    wxStatusBar* statusBar,
    ProjectManager* pm,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas), m_contentBrowser(browser), m_statusBar(statusBar),
    m_projectManager(pm), m_editorTitle(editorTitle), m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_toolsPanel = new P_LevToolsPage(m_toolsContainer);
        m_toolsPanel->SpnCtrl_XSizeBrush->SetRange(1, 10);
        m_toolsPanel->SpnCtrl_YSizeBrush->SetRange(1, 10);
        m_toolsPanel->SpnCtrl_XSizeBrush->SetValue(1);
        m_toolsPanel->SpnCtrl_YSizeBrush->SetValue(1);
        m_toolsPanel->SpnCtrl_XPos->SetRange(0, 37);
        m_toolsPanel->SpnCtrl_YPos->SetRange(0, 19);
        m_toolsPanel->Hide();
        BindPanelEvents();
    }
    if (m_canvas) {
        m_canvas->cb_OnCanvasAction = [this](int gX, int gY, bool isRight, bool isDrag) {
            OnCanvasAction(gX, gY, isRight, isDrag);
            };
        m_canvas->cb_OnCanvasMouseUp = [this](int gX, int gY) {
            OnCanvasMouseUp(gX, gY);
            };
    }
}

LevEditor::~LevEditor() {}

std::filesystem::path LevEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
    if (m_projectManager) {
        auto resolved = m_projectManager->ResolveGameFile(internalPath);
        if (!resolved.empty() && std::filesystem::exists(resolved)) return resolved;
    }
    std::string normalized = internalPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    std::filesystem::path tryDirect = editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;
    return std::filesystem::path();
}

// Resolves issue-specific cdromek_<issue>.ini if present, falling back to cdromek.ini.
std::string LevEditor::ResolveMasterIniRelPath() const {
    if (!m_projectManager) return "cdromek.ini";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    if (!cdrIssue.empty()) {
        std::string issueName = "cdromek_" + cdrIssue + ".ini";
        if (std::filesystem::exists(m_projectManager->ResolveGameFile(issueName))) {
            return issueName;
        }
    }
    return "cdromek.ini";
}

// Reads Bronze/Silver/Gold medal thresholds from the [flappy] section of cdromek.ini.
void LevEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
    if (!m_projectManager) return;
    std::filesystem::path p = m_projectManager->ResolveGameFile(ResolveMasterIniRelPath());
    if (!std::filesystem::exists(p)) return;

    std::ifstream in(p);
    std::string line, sec;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t f = line.find_first_not_of(" \t");
        if (f == std::string::npos) continue;
        line = line.substr(f);
        if (line.front() == '[' && line.back() == ']') {
            sec = line.substr(1, line.size() - 2); ToLowerLev(sec); continue;
        }
        if (sec == "flappy") {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string k = line.substr(0, eq); ToLowerLev(k);
                if (k == "medalsafter" || k == "med") {
                    std::stringstream ss(line.substr(eq + 1));
                    std::string tok; std::vector<int> v;
                    while (std::getline(ss, tok, ',')) { try { v.push_back(std::stoi(tok)); } catch (...) {} }
                    if (v.size() >= 3) { m_bronzeMedal = v[0]; m_silverMedal = v[1]; m_goldMedal = v[2]; }
                    break;
                }
            }
        }
    }
}

// Patches updated [flappy] medal thresholds into cdromek.ini in Edited/ and saves the INI modification to SQLite.
void LevEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;
    std::string iniName = ResolveMasterIniRelPath();
    std::filesystem::path origCdr = m_projectManager->ResolveGameFile(iniName);
    if (!std::filesystem::exists(origCdr)) return;

    std::ifstream in(origCdr);
    std::vector<std::string> lines;
    std::string line, sec;
    std::string medalsVal = std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = line;
        size_t f = trimmed.find_first_not_of(" \t");
        if (f != std::string::npos) trimmed = trimmed.substr(f);
        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            sec = trimmed.substr(1, trimmed.size() - 2); ToLowerLev(sec);
            lines.push_back(line); continue;
        }
        if (sec == "flappy") {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq); ToLowerLev(k);
                if (k == "medalsafter" || k == "med") { lines.push_back(k + "=" + medalsVal); continue; }
            }
        }
        lines.push_back(line);
    }
    in.close();

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath(iniName);
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        std::ostringstream full;
        for (const auto& l : lines) { out << l << "\r\n"; full << l << "\r\n"; }
        out.close();
        m_projectManager->SaveIniModification("Exported-" + m_projectManager->GetCurrentProject().primaryGameRes + "/" + iniName, full.str());
    }
}

// Populates the content browser with walls.gfx tiles (Layer 0) or interactive entity sprites (Layer 1).
void LevEditor::RebuildContentBrowser() {
    if (!m_contentBrowser) return;
    m_contentBrowser->DeleteAllItems();

    if (m_activeLayer == 0) {
        if (m_wallFrames.empty()) return;
        wxImageList* il = new wxImageList(128, 128, true);
        for (size_t i = 0; i < m_wallFrames.size(); ++i) il->Add(MakePaddedThumb128(m_wallFrames[i]));
        m_contentBrowser->AssignImageList(il, wxIMAGE_LIST_NORMAL);
        for (size_t i = 0; i < m_wallFrames.size(); ++i) {
            wxListItem item; item.SetId((long)i); item.SetImage((int)i);
            item.SetText(wxString::Format("ID %d (Fr %d)", (int)i + 1, (int)i));
            m_contentBrowser->InsertItem(item);
        }
    }
    else {
        struct Layer2Entry { wxString label; std::string gfx; int frame; };
        std::vector<Layer2Entry> items = {
            { L"100 - Houba", "houba.gfx", 0 },
            { L"101 - Skleněná koule", "koule.gfx", 11 },
            { L"103 - Žába", "zaba.gfx", 0 },
            { L"104 - Slepice", "slepice.gfx", 0 }
        };
        wxImageList* il = new wxImageList(128, 128, true);
        for (const auto& it : items) {
            wxImage img;
            if (m_extraGfxFrames.count(it.gfx) && it.frame < (int)m_extraGfxFrames[it.gfx].size()) {
                img = m_extraGfxFrames[it.gfx][it.frame];
            }
            il->Add(MakePaddedThumb128(img));
        }
        m_contentBrowser->AssignImageList(il, wxIMAGE_LIST_NORMAL);
        for (size_t i = 0; i < items.size(); ++i) {
            wxListItem item; item.SetId((long)i); item.SetImage((int)i);
            item.SetText(items[i].label);
            m_contentBrowser->InsertItem(item);
        }
    }
}

// Decodes the .lev file and loads walls.gfx, back2.gfx, and entity sprite sheets into the canvas.
void LevEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;
    std::filesystem::path fullPath = editRoot / relativePath;
    if (m_projectManager) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
        if (std::filesystem::exists(editedPath)) fullPath = editedPath;
    }
    m_fileName = fullPath.filename().string();
    m_isDirty = false; m_medalsDirty = false; m_activeLayer = 0;

    if (m_statusBar) m_statusBar->SetStatusText(L"Načítání LEV bludiště...");

    m_scene = LevDecoder::Decode(fullPath.string());
    std::filesystem::path levelDir = (editRoot / relativePath).parent_path();

    std::vector<wxImage> bgFrames;
    m_wallFrames.clear();
    m_extraGfxFrames.clear();

    std::filesystem::path wallsPath = levelDir.parent_path() / "walls.gfx";
    if (!std::filesystem::exists(wallsPath)) wallsPath = ResolveInternalPath(editRoot, "flappy/walls.gfx");
    if (!std::filesystem::exists(wallsPath)) wallsPath = ResolveInternalPath(editRoot, "walls.gfx");
    if (std::filesystem::exists(wallsPath)) m_wallFrames = GfxDecoder::DecodeInRAM(wallsPath);

    std::filesystem::path backPath = levelDir.parent_path() / "back2.gfx";
    if (!std::filesystem::exists(backPath)) backPath = ResolveInternalPath(editRoot, "flappy/back2.gfx");
    if (!std::filesystem::exists(backPath)) backPath = ResolveInternalPath(editRoot, "back2.gfx");
    if (std::filesystem::exists(backPath)) bgFrames = GfxDecoder::DecodeInRAM(backPath);

    std::vector<std::string> extraFiles = { "houba.gfx", "koule.gfx", "zaba.gfx", "slepice.gfx", "hero.gfx" };
    for (const auto& fName : extraFiles) {
        std::filesystem::path p = levelDir.parent_path() / fName;
        if (!std::filesystem::exists(p)) p = ResolveInternalPath(editRoot, "flappy/" + fName);
        if (!std::filesystem::exists(p)) p = ResolveInternalPath(editRoot, fName);
        if (std::filesystem::exists(p)) m_extraGfxFrames[fName] = GfxDecoder::DecodeInRAM(p);
    }

    m_canvas->LoadLevScene(m_scene, m_wallFrames, bgFrames, m_extraGfxFrames);
    LoadMedalsFromCdromekIni();
    RebuildContentBrowser();
    RefreshToolsUI();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"LEV načten: %s (Entit: %zu)", m_fileName, m_scene.entities.size()));
    }
}

void LevEditor::Clear() {
    if (m_canvas) {
        if (m_canvas->IsEditMode()) OnAction(EditorAction::ToggleEditMode);
        m_canvas->ClearCanvas();
    }
    m_wallFrames.clear();
    m_extraGfxFrames.clear();
    m_scene = LevScene();
    m_isDirty = false;
    m_medalsDirty = false;
    if (m_contentBrowser) m_contentBrowser->DeleteAllItems();
}

void LevEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        if (node->GetData() != m_toolsPanel) node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
    sizer->Clear(false);
    sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);
    m_toolsPanel->Show();
    m_toolsPanel->Enable(m_canvas && m_canvas->IsEditMode());
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
}

void LevEditor::HideTools() {
    if (m_toolsPanel) m_toolsPanel->Hide();
}

void LevEditor::SyncTabs() {
    if (!m_toolsContainer || !m_canvas) return;
    wxWindow* pagePanel = m_toolsContainer->GetParent();
    if (pagePanel) {
        if (auto* nb = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent())) {
            for (size_t i = 0; i < nb->GetPageCount(); ++i) {
                if (nb->GetPage(i) == pagePanel) {
                    nb->SetSelection(m_canvas->IsEditMode() ? i : 0);
                    break;
                }
            }
        }
    }
}

void LevEditor::OnAction(EditorAction action) {
    if (action == EditorAction::SaveMemory) {
        Save();
    }
    else if (action == EditorAction::ToggleEditMode) {
        if (!m_canvas) return;
        bool editing = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(editing);
        if (m_toolsPanel) m_toolsPanel->Enable(editing);
        if (m_statusBar) m_statusBar->SetStatusText(editing ? L"Režim úprav LEV AKTIVOVÁN." : L"Režim úprav LEV VYPNUT.");
        SyncTabs();
        RefreshToolsUI();
    }
    else if (action == EditorAction::DeleteSelected) {
        if (!m_canvas || !m_canvas->IsEditMode() || m_activeLayer != 1) return;
        int sel = m_canvas->GetSelectedEntityIndex();
        auto& ents = m_canvas->GetSceneMutable().entities;
        if (sel >= 0 && sel < (int)ents.size() && ents[sel].id >= 100) {
            LevSnapshot before = CaptureSnapshot();
            ents.erase(ents.begin() + sel);
            m_canvas->SetSelectedEntityIndex(-1);
            m_canvas->RebuildAndRefresh();
            m_scene = m_canvas->GetScene();
            PushHistory("Smazání entity LEV", before, CaptureSnapshot());
            RefreshEntityUI();
        }
    }
}

void LevEditor::SetToolMode(int mode) {
    if (m_canvas) m_canvas->SetToolMode(mode);
    if (mode == 6 && m_activeLayer != 1) {
        m_activeLayer = 1;
        if (m_toolsPanel) {
            m_isUpdatingUI = true;
            m_toolsPanel->ChC_LayerType->SetSelection(1);
            m_toolsPanel->SB_ToolsNotebook->SetSelection(1);
            m_isUpdatingUI = false;
        }
        RebuildContentBrowser();
        RefreshEntityUI();
    }
}

void LevEditor::ToggleGrid() {
    if (m_canvas) m_canvas->SetGridShown(!m_canvas->IsGridShown());
}

void LevEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetSnapEnabled(!m_canvas->IsSnapEnabled());
}

void LevEditor::OnListItemSelected(long itemIndex) {
    if (itemIndex < 0) return;
    if (m_activeLayer == 0) {
        m_selectedTileId = (int)itemIndex + 1;
        if (m_toolsPanel) m_toolsPanel->TxtCtrl_Ini->SetValue(wxString::Format("ID %d (walls.gfx Fr %ld)", m_selectedTileId, itemIndex));
    }
    else if (m_toolsPanel) {
        if (itemIndex >= 0 && itemIndex < (long)m_toolsPanel->ChC_Entit->GetCount()) {
            m_isUpdatingUI = true;
            m_toolsPanel->ChC_Entit->SetSelection((int)itemIndex);
            m_isUpdatingUI = false;
        }
    }
}

// Inspects the alpha/mask pixels of a multi-tile wall sprite to determine which 16x16 grid cells are solid.
std::vector<wxPoint> LevEditor::GetWallSolidCells(uint8_t wallId) const {
    std::vector<wxPoint> cells;
    int frameIdx = (int)wallId - 1;
    if (frameIdx < 0 || frameIdx >= (int)m_wallFrames.size() || !m_wallFrames[frameIdx].IsOk()) {
        cells.push_back(wxPoint(0, 0));
        return cells;
    }

    const wxImage& img = m_wallFrames[frameIdx];
    int ts = m_canvas ? std::max(1, m_canvas->GetTileSize()) : 16;
    int imgW = img.GetWidth(), imgH = img.GetHeight();
    int wTiles = std::max(1, (int)std::round(imgW / (float)ts));
    int hTiles = std::max(1, (int)std::round(imgH / (float)ts));

    bool hasAlpha = img.HasAlpha();
    bool hasMask = img.HasMask();
    unsigned char mr = hasMask ? img.GetMaskRed() : 0;
    unsigned char mg = hasMask ? img.GetMaskGreen() : 0;
    unsigned char mb = hasMask ? img.GetMaskBlue() : 0;

    for (int dy = 0; dy < hTiles; ++dy) {
        for (int dx = 0; dx < wTiles; ++dx) {
            int x0 = dx * ts, y0 = dy * ts;
            int x1 = std::min(imgW, x0 + ts), y1 = std::min(imgH, y0 + ts);
            int opaque = 0, total = 0;

            for (int py = y0; py < y1; ++py) {
                for (int px = x0; px < x1; ++px) {
                    total++;
                    if (hasAlpha) {
                        if (img.GetAlpha(px, py) > 128) opaque++;
                    }
                    else if (hasMask) {
                        if (img.GetRed(px, py) != mr || img.GetGreen(px, py) != mg || img.GetBlue(px, py) != mb) opaque++;
                    }
                    else {
                        if (img.GetRed(px, py) > 5 || img.GetGreen(px, py) > 5 || img.GetBlue(px, py) > 5) opaque++;
                    }
                }
            }

            if (total > 0 && opaque > (total / 8)) {
                cells.push_back(wxPoint(dx, dy));
            }
        }
    }

    if (cells.empty()) cells.push_back(wxPoint(0, 0));
    return cells;
}

// Validates that a wall sprite's solid cells stay within grid bounds and do not overlap existing walls.
bool LevEditor::CanPlaceWallAt(const LevScene& scn, int x, int y, uint8_t wallId) const {
    if (!m_canvas) return false;
    auto newCells = GetWallSolidCells(wallId);

    for (const auto& c : newCells) {
        int tx = x + c.x, ty = y + c.y;
        if (tx < 0 || ty < 0 || tx >= scn.gridW || ty >= scn.gridH) return false;
    }

    for (const auto& e : scn.entities) {
        if (e.id >= 100) continue;
        if ((wallId == 21 || wallId == 37) && e.id == wallId) continue;

        auto exCells = GetWallSolidCells(e.id);
        int ex = (int)e.x - 1, ey = (int)e.y - 1;

        for (const auto& nc : newCells) {
            int ntx = x + nc.x, nty = y + nc.y;
            for (const auto& ec : exCells) {
                if (ntx == ex + ec.x && nty == ey + ec.y) return false;
            }
        }
    }
    return true;
}

// Validates that an entity footprint stays within bounds, avoids logical walls (0), and does not overlap other entities.
bool LevEditor::CanPlaceEntityAt(const LevScene& scn, int x, int y, uint8_t entId) const {
    if (!m_canvas) return false;
    int wTiles = 1, hTiles = 1;
    m_canvas->GetEntityTileFootprint(entId, wTiles, hTiles);

    if (x < 0 || y < 0 || x + wTiles > scn.gridW || y + hTiles > scn.gridH) return false;

    for (int dy = 0; dy < hTiles; ++dy) {
        for (int dx = 0; dx < wTiles; ++dx) {
            size_t idx = (size_t)((y + dy) * scn.gridW + (x + dx));
            if (idx < scn.grid.size() && scn.grid[idx] == 0) return false;
        }
    }

    for (const auto& e : scn.entities) {
        if (e.id < 100) continue;
        int ew = 1, eh = 1;
        m_canvas->GetEntityTileFootprint(e.id, ew, eh);
        int ex = (int)e.x - 1, ey = (int)e.y - 1;
        if ((x < ex + ew) && (x + wTiles > ex) && (y < ey + eh) && (y + hTiles > ey)) return false;
    }
    return true;
}

// Places a wall sprite at (x, y), marks its solid cells as 0 in the logical grid, and enforces uniqueness for IDs 21 and 37.
void LevEditor::PlaceWallAt(LevScene& scn, int x, int y, uint8_t wallId) {
    if (!m_canvas || !CanPlaceWallAt(scn, x, y, wallId)) return;
    if (scn.grid.size() < (size_t)(scn.gridW * scn.gridH)) scn.grid.resize(scn.gridW * scn.gridH, 1);

    // Wall IDs 21 and 37 are unique per level; remove any previous instance first
    if (wallId == 21 || wallId == 37) {
        for (auto it = scn.entities.begin(); it != scn.entities.end(); ) {
            if (it->id == wallId) {
                auto oldCells = GetWallSolidCells(it->id);
                int ox = (int)it->x - 1, oy = (int)it->y - 1;
                for (const auto& oc : oldCells) {
                    int tx = ox + oc.x, ty = oy + oc.y;
                    if (tx >= 0 && ty >= 0 && tx < scn.gridW && ty < scn.gridH) {
                        scn.grid[ty * scn.gridW + tx] = 1;
                    }
                }
                it = scn.entities.erase(it);
            }
            else ++it;
        }
    }

    auto cells = GetWallSolidCells(wallId);
    for (const auto& c : cells) {
        scn.grid[(y + c.y) * scn.gridW + (x + c.x)] = 0;
    }

    scn.entities.push_back({ wallId, (uint8_t)(x + 1), (uint8_t)(y + 1) });
}

// Removes any wall covering (x, y) and restores its logical grid cells to walkable (1).
void LevEditor::EraseWallAt(LevScene& scn, int x, int y) {
    if (!m_canvas || x < 0 || y < 0 || x >= scn.gridW || y >= scn.gridH) return;
    if (scn.grid.size() < (size_t)(scn.gridW * scn.gridH)) scn.grid.resize(scn.gridW * scn.gridH, 1);

    bool removed = false;
    for (auto it = scn.entities.begin(); it != scn.entities.end(); ) {
        if (it->id < 100) {
            auto exCells = GetWallSolidCells(it->id);
            int ex = (int)it->x - 1, ey = (int)it->y - 1;
            bool hit = false;
            for (const auto& ec : exCells) {
                if (x == ex + ec.x && y == ey + ec.y) { hit = true; break; }
            }
            if (hit) {
                for (const auto& ec : exCells) {
                    int tx = ex + ec.x, ty = ey + ec.y;
                    if (tx >= 0 && ty >= 0 && tx < scn.gridW && ty < scn.gridH) {
                        scn.grid[ty * scn.gridW + tx] = 1;
                    }
                }
                it = scn.entities.erase(it);
                removed = true;
                continue;
            }
        }
        ++it;
    }
    if (!removed) scn.grid[y * scn.gridW + x] = 1;
}

LevEditor::LevSnapshot LevEditor::CaptureSnapshot() const {
    LevSnapshot snap;
    if (m_canvas) {
        snap.scene = m_canvas->GetScene();
        snap.selectedEntityIdx = m_canvas->GetSelectedEntityIndex();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void LevEditor::ApplySnapshot(const LevSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetSceneMutable() = snap.scene;
    m_scene = snap.scene;
    m_canvas->SetSelectedEntityIndex(snap.selectedEntityIdx);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    m_canvas->RebuildAndRefresh();
    MarkDirty();
    RefreshToolsUI();
}

void LevEditor::PushHistory(const std::string& desc, const LevSnapshot& before, const LevSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<LevEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void LevEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void LevEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// Dispatches canvas clicks/drags to Eyedropper, Wall Brush/Eraser/FloodFill (Layer 0), or Entity Select/Place/Erase (Layer 1).
void LevEditor::OnCanvasAction(int gX, int gY, bool isRightClick, bool isDrag) {
    if (!m_canvas || !m_canvas->IsEditMode()) return;
    auto& scn = m_canvas->GetSceneMutable();
    if (scn.isTextFormat) return;
    if (gX < 0 || gY < 0 || gX >= scn.gridW || gY >= scn.gridH) return;

    if (isRightClick) {
        m_canvas->SetSelectedEntityIndex(-1);
        RefreshEntityUI();
        return;
    }

    auto selectWallInCB = [this](uint8_t wallId) {
        if (wallId == 0 || wallId >= 100) return;
        m_selectedTileId = wallId;
        long cbIdx = (long)wallId - 1;
        if (m_toolsPanel) m_toolsPanel->TxtCtrl_Ini->SetValue(wxString::Format("ID %d (walls.gfx Fr %ld)", m_selectedTileId, cbIdx));
        if (m_activeLayer == 0 && m_contentBrowser && cbIdx >= 0 && cbIdx < m_contentBrowser->GetItemCount()) {
            long prev = m_contentBrowser->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
            if (prev != -1) m_contentBrowser->SetItemState(prev, 0, wxLIST_STATE_SELECTED);
            m_contentBrowser->SetItemState(cbIdx, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            m_contentBrowser->EnsureVisible(cbIdx);
        }
        };

    auto findWallAt = [&](int x, int y) -> uint8_t {
        for (int i = (int)scn.entities.size() - 1; i >= 0; --i) {
            if (scn.entities[i].id >= 100) continue;
            auto exCells = GetWallSolidCells(scn.entities[i].id);
            int ex = (int)scn.entities[i].x - 1, ey = (int)scn.entities[i].y - 1;
            for (const auto& ec : exCells) {
                if (x == ex + ec.x && y == ey + ec.y) return scn.entities[i].id;
            }
        }
        return 0;
        };

    int tool = m_canvas->GetToolMode();
    int bw = m_toolsPanel ? std::max(1, m_toolsPanel->SpnCtrl_XSizeBrush->GetValue()) : 1;
    int bh = m_toolsPanel ? std::max(1, m_toolsPanel->SpnCtrl_YSizeBrush->GetValue()) : 1;

    // Eyedropper or Select on Layer 0 samples the wall tile under the cursor
    if (tool == 5 || (tool == 0 && m_activeLayer == 0 && !isDrag)) {
        uint8_t hitId = findWallAt(gX, gY);
        if (hitId > 0) selectWallInCB(hitId);
        return;
    }

    if (!isDrag) {
        m_strokeBefore = CaptureSnapshot();
        m_hasStrokeSnapshot = true;
    }

    // Layer 0: Wall Brush, Eraser, and BFS Flood Fill
    if (m_activeLayer == 0 && (tool == 1 || tool == 2 || tool == 3)) {
        if (tool == 1) {
            if (!isDrag && bw == 1 && bh == 1 && !CanPlaceWallAt(scn, gX, gY, (uint8_t)m_selectedTileId)) {
                m_hasStrokeSnapshot = false;
                wxMessageBox(L"Tento blok zde nelze umístit (přesahuje hranice mapy nebo koliduje s jinou zdí)!", L"Nelze umístit blok", wxOK | wxICON_WARNING);
                return;
            }
            for (int dy = 0; dy < bh; ++dy)
                for (int dx = 0; dx < bw; ++dx)
                    PlaceWallAt(scn, gX + dx, gY + dy, (uint8_t)m_selectedTileId);
            m_canvas->RebuildAndRefresh();
        }
        else if (tool == 2) {
            for (int dy = 0; dy < bh; ++dy)
                for (int dx = 0; dx < bw; ++dx)
                    EraseWallAt(scn, gX + dx, gY + dy);
            m_canvas->RebuildAndRefresh();
        }
        else if (tool == 3 && !isDrag) {
            if (scn.grid.size() < (size_t)(scn.gridW * scn.gridH)) scn.grid.resize(scn.gridW * scn.gridH, 1);
            if (scn.grid[gY * scn.gridW + gX] == 1) {
                std::queue<wxPoint> q; q.push(wxPoint(gX, gY));
                PlaceWallAt(scn, gX, gY, (uint8_t)m_selectedTileId);
                while (!q.empty()) {
                    wxPoint p = q.front(); q.pop();
                    const int dxs[4] = { 1, -1, 0, 0 }, dys[4] = { 0, 0, 1, -1 };
                    for (int k = 0; k < 4; ++k) {
                        int nx = p.x + dxs[k], ny = p.y + dys[k];
                        if (nx >= 0 && ny >= 0 && nx < scn.gridW && ny < scn.gridH && scn.grid[ny * scn.gridW + nx] == 1) {
                            if (CanPlaceWallAt(scn, nx, ny, (uint8_t)m_selectedTileId)) {
                                PlaceWallAt(scn, nx, ny, (uint8_t)m_selectedTileId);
                                q.push(wxPoint(nx, ny));
                            }
                        }
                    }
                }
                m_canvas->RebuildAndRefresh();
            }
        }
        return;
    }

    auto findEntityAt = [&](int x, int y) -> int {
        for (int i = (int)scn.entities.size() - 1; i >= 0; --i) {
            if (scn.entities[i].id < 100) continue;
            int ew = 1, eh = 1;
            m_canvas->GetEntityTileFootprint(scn.entities[i].id, ew, eh);
            int ex = (int)scn.entities[i].x - 1, ey = (int)scn.entities[i].y - 1;
            if (x >= ex && x < ex + ew && y >= ey && y < ey + eh) return i;
        }
        return -1;
        };

    // Layer 1: Entity Select/Drag, Place, and Erase
    if (m_activeLayer == 1 && tool == 0) {
        if (!isDrag) {
            m_hasStrokeSnapshot = false;
            int found = findEntityAt(gX, gY);
            m_canvas->SetSelectedEntityIndex(found);
            RefreshEntityUI();
        }
        else {
            int sel = m_canvas->GetSelectedEntityIndex();
            if (sel >= 0 && sel < (int)scn.entities.size() && scn.entities[sel].id >= 100) {
                if (!m_hasStrokeSnapshot) {
                    m_strokeBefore = CaptureSnapshot();
                    m_hasStrokeSnapshot = true;
                }
                scn.entities[sel].x = (uint8_t)(gX + 1);
                scn.entities[sel].y = (uint8_t)(gY + 1);
                m_canvas->RebuildAndRefresh();
                RefreshEntityUI();
            }
        }
    }
    else if (m_activeLayer == 1 && tool == 6 && !isDrag) {
        int existing = findEntityAt(gX, gY);
        if (existing != -1) {
            m_hasStrokeSnapshot = false;
            m_canvas->SetSelectedEntityIndex(existing);
            RefreshEntityUI();
            return;
        }

        uint8_t entId = 100;
        if (m_toolsPanel && m_toolsPanel->ChC_Entit->GetSelection() != wxNOT_FOUND) {
            int idx = m_toolsPanel->ChC_Entit->GetSelection();
            if (idx >= 0 && idx < (int)m_entityPaletteIds.size()) entId = m_entityPaletteIds[idx];
        }

        if (!CanPlaceEntityAt(scn, gX, gY, entId)) {
            m_hasStrokeSnapshot = false;
            wxMessageBox(L"Tuto entitu zde nelze umístit (přesahuje hranice mapy nebo koliduje se zdí / jinou entitou)!", L"Nelze umístit entitu", wxOK | wxICON_WARNING);
            return;
        }

        scn.entities.push_back({ entId, (uint8_t)(gX + 1), (uint8_t)(gY + 1) });
        m_canvas->SetSelectedEntityIndex((int)scn.entities.size() - 1);
        m_canvas->RebuildAndRefresh();
        RefreshEntityUI();
    }
    else if (m_activeLayer == 1 && tool == 2) {
        for (auto it = scn.entities.begin(); it != scn.entities.end(); ) {
            if (it->id >= 100) {
                int ew = 1, eh = 1;
                m_canvas->GetEntityTileFootprint(it->id, ew, eh);
                int ex = (int)it->x - 1, ey = (int)it->y - 1;
                if (gX >= ex && gX < ex + ew && gY >= ey && gY < ey + eh) {
                    it = scn.entities.erase(it);
                    continue;
                }
            }
            ++it;
        }
        m_canvas->SetSelectedEntityIndex(-1);
        m_canvas->RebuildAndRefresh();
        RefreshEntityUI();
    }
}

// Finalizes rectangle-fill strokes and commits the completed edit stroke to undo history.
void LevEditor::OnCanvasMouseUp(int gX, int gY) {
    if (!m_canvas || !m_hasStrokeSnapshot) return;
    m_hasStrokeSnapshot = false;

    auto& scn = m_canvas->GetSceneMutable();
    if (m_canvas->GetToolMode() == 4 && m_activeLayer == 0) {
        wxPoint start = m_canvas->GetRectStart();
        if (start.x >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(scn.gridW - 1, std::max(start.x, gX)), y2 = std::min(scn.gridH - 1, std::max(start.y, gY));
            for (int y = y1; y <= y2; ++y)
                for (int x = x1; x <= x2; ++x)
                    PlaceWallAt(scn, x, y, (uint8_t)m_selectedTileId);
            m_canvas->RebuildAndRefresh();
        }
    }

    m_scene = scn;
    LevSnapshot after = CaptureSnapshot();
    PushHistory("Úprava LEV mapy", m_strokeBefore, after);
}

// Wires all sidebar controls (medal spinboxes, layer switcher, visibility toggles, entity inspector, header PG).
void LevEditor::BindPanelEvents() {
    if (!m_toolsPanel) return;

    m_toolsPanel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_canvas && m_canvas->IsEditMode()) OnAction(EditorAction::ToggleEditMode);
        });

    m_toolsPanel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        if (wxMessageBox(L"Vyčistit celou mřížku a smazat entity v tomto .lev souboru?", L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;
        LevSnapshot before = CaptureSnapshot();
        auto& scn = m_canvas->GetSceneMutable();
        scn.grid.assign(scn.gridW * scn.gridH, 1);
        scn.entities.clear();
        m_canvas->SetSelectedEntityIndex(-1);
        m_canvas->RebuildAndRefresh();
        m_scene = scn;
        PushHistory("Vyčištění LEV mapy", before, CaptureSnapshot());
        RefreshEntityUI();
        });

    auto onMedal = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        LevSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_toolsPanel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_toolsPanel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_toolsPanel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        PushHistory("Změna medailí Flappy", before, CaptureSnapshot());
        };
    m_toolsPanel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedal);
    m_toolsPanel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedal);
    m_toolsPanel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedal);

    m_toolsPanel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_toolsPanel->ChC_LayerType->GetSelection();
        m_toolsPanel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 1));
        if (m_canvas) m_canvas->SetToolMode(m_activeLayer == 1 ? 6 : 1);
        RebuildContentBrowser();
        RefreshEntityUI();
        });

    auto onBrush = [this](wxSpinEvent&) {
        if (!m_isUpdatingUI && m_canvas) {
            m_canvas->SetBrushSize(m_toolsPanel->SpnCtrl_XSizeBrush->GetValue(), m_toolsPanel->SpnCtrl_YSizeBrush->GetValue());
        }
        };
    m_toolsPanel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, onBrush);
    m_toolsPanel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, onBrush);

    m_toolsPanel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetShowBackground(e.IsChecked());
        });
    m_toolsPanel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetShowLogicalWalls(e.IsChecked());
        });
    m_toolsPanel->ChcB_ShowLinks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetShowEntities(e.IsChecked());
        });

    auto onEntPos = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;

        int sel = m_canvas->GetSelectedEntityIndex();
        auto& ents = m_canvas->GetSceneMutable().entities;
        if (sel < 0 || sel >= (int)ents.size()) return;
        LevSnapshot before = CaptureSnapshot();
        ents[sel].x = (uint8_t)(m_toolsPanel->SpnCtrl_XPos->GetValue() + 1);
        ents[sel].y = (uint8_t)(m_toolsPanel->SpnCtrl_YPos->GetValue() + 1);
        m_canvas->RebuildAndRefresh();
        m_scene = m_canvas->GetScene();
        PushHistory("Posun entity LEV", before, CaptureSnapshot());
        };
    m_toolsPanel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onEntPos);
    m_toolsPanel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onEntPos);

    m_toolsPanel->Btn_DeleteEntit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int sel = m_canvas->GetSelectedEntityIndex();
        auto& ents = m_canvas->GetSceneMutable().entities;
        if (sel < 0 || sel >= (int)ents.size()) return;
        LevSnapshot before = CaptureSnapshot();
        ents.erase(ents.begin() + sel);
        m_canvas->SetSelectedEntityIndex(-1);
        m_canvas->RebuildAndRefresh();
        m_scene = m_canvas->GetScene();
        PushHistory("Smazání entity LEV", before, CaptureSnapshot());
        RefreshEntityUI();
        });

    m_toolsPanel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* p = e.GetProperty();
        if (!p) return;
        wxString nm = p->GetName();
        if (nm.StartsWith("hdr_")) {
            long idx = -1;
            if (nm.Mid(4).ToLong(&idx) && idx >= 0 && idx < 6) {
                LevSnapshot before = CaptureSnapshot();
                m_canvas->GetSceneMutable().header[idx] = (uint8_t)std::clamp((int)p->GetValue().GetInteger(), 0, 255);
                m_canvas->RebuildAndRefresh();
                m_scene = m_canvas->GetScene();
                PushHistory("Úprava hlavičky LEV", before, CaptureSnapshot());
            }
        }
        });
}

void LevEditor::RefreshToolsUI() {
    if (!m_toolsPanel || !m_canvas) return;
    m_isUpdatingUI = true;

    m_toolsPanel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", m_fileName));
    m_toolsPanel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_toolsPanel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_toolsPanel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);
    m_toolsPanel->ChB_MainLayer->SetValue(m_canvas->GetShowBackground());
    m_toolsPanel->ChB_OnTopLayer->SetValue(m_canvas->GetShowLogicalWalls());
    m_toolsPanel->ChcB_ShowLinks->SetValue(m_canvas->GetShowEntities());
    m_toolsPanel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 1));
    m_toolsPanel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 1));

    int prevEntSel = m_toolsPanel->ChC_Entit->GetSelection();
    m_entityPaletteIds = { 100, 101, 103, 104 };
    m_toolsPanel->ChC_Entit->Clear();
    m_toolsPanel->ChC_Entit->Append(L"100 - Houba");
    m_toolsPanel->ChC_Entit->Append(L"101 - Skleněná koule");
    m_toolsPanel->ChC_Entit->Append(L"103 - Žába");
    m_toolsPanel->ChC_Entit->Append(L"104 - Slepice");
    if (prevEntSel < 0 || prevEntSel >= (int)m_toolsPanel->ChC_Entit->GetCount()) prevEntSel = 0;
    m_toolsPanel->ChC_Entit->SetSelection(prevEntSel);

    m_isUpdatingUI = false;
    RefreshEntityUI();
    RefreshHeaderPropertyGrid();
}

void LevEditor::RefreshEntityUI() {
    if (!m_toolsPanel || !m_canvas) return;
    m_isUpdatingUI = true;

    int sel = m_canvas->GetSelectedEntityIndex();
    const auto& ents = m_canvas->GetScene().entities;
    bool hasSel = (sel >= 0 && sel < (int)ents.size() && ents[sel].id >= 100);

    m_toolsPanel->ChC_Entit->Enable(true);
    m_toolsPanel->SpnCtrl_XPos->Enable(hasSel);
    m_toolsPanel->SpnCtrl_YPos->Enable(hasSel);
    m_toolsPanel->Btn_DeleteEntit->Enable(hasSel);

    if (hasSel) {
        m_toolsPanel->SpnCtrl_XPos->SetValue(std::max(0, (int)ents[sel].x - 1));
        m_toolsPanel->SpnCtrl_YPos->SetValue(std::max(0, (int)ents[sel].y - 1));
        for (size_t i = 0; i < m_entityPaletteIds.size(); ++i) {
            if (m_entityPaletteIds[i] == ents[sel].id) {
                m_toolsPanel->ChC_Entit->SetSelection((int)i);
                break;
            }
        }
    }
    m_isUpdatingUI = false;
}

void LevEditor::RefreshHeaderPropertyGrid() {
    if (!m_toolsPanel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_toolsPanel->PG_FilesAndProperties;
    pg->Clear();
    const auto& scn = m_canvas->GetScene();
    wxPGProperty* catHdr = pg->Append(new wxPropertyCategory(L"Hlavička .LEV (6 bytů)", "lev_hdr"));
    for (int i = 0; i < 6; ++i) {
        pg->AppendIn(catHdr, new wxIntProperty(wxString::Format("Byte %d", i), wxString::Format("hdr_%d", i), scn.header[i]));
    }
    pg->AppendIn(catHdr, new wxIntProperty(L"Počet entit", "lev_ent_cnt", (int)scn.entities.size()))->Enable(false);
    m_isUpdatingUI = false;
}

bool LevEditor::SilentSave() {
    if (!m_projectManager || !m_canvas || m_relativePath.empty()) return false;
    std::filesystem::path targetPath = m_projectManager->GetEditedFilePath(m_relativePath);
    if (LevEncoder::Encode(m_canvas->GetScene(), targetPath)) {
        if (m_medalsDirty) { SaveMedalsToCdromekIni(); m_medalsDirty = false; }
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool LevEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"LEV soubor uložen do složky Edited.");
        wxMessageBox(L"Změny v souboru .lev byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Chyba při ukládání .lev souboru!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void LevEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;
    if (wxMessageBox(L"Obnovit původní .lev soubor a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
    m_isDirty = false; m_medalsDirty = false;
    UpdateTitleDirtyState();
}

void LevEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas) return;
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti Levelu", "Cat_LEV_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "lev_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);

    if (!m_scene.isTextFormat) {
        pg->AppendIn(catBase, new wxIntProperty("Hráč Start X", "lev_p1_x", m_canvas->GetPlayerStartX()));
        pg->AppendIn(catBase, new wxIntProperty("Hráč Start Y", "lev_p1_y", m_canvas->GetPlayerStartY()));

        wxPGProperty* catTune = pg->Append(new wxPropertyCategory("Tuning Mapy", "Cat_LEV_Tune"));
        pg->SetPropertyAttribute(pg->AppendIn(catTune, new wxBoolProperty("Zobrazit logické zdi (Oranžová)", "lev_show_walls", m_canvas->GetShowLogicalWalls())), wxPG_BOOL_USE_CHECKBOX, true);
        pg->SetPropertyAttribute(pg->AppendIn(catTune, new wxBoolProperty("Zobrazit logické cesty (Zelená)", "lev_show_paths", m_canvas->GetShowLogicalPaths())), wxPG_BOOL_USE_CHECKBOX, true);

        if (m_canvas->GetBackgroundCount() > 0) {
            wxPGChoices bgChoices;
            for (size_t i = 0; i < m_canvas->GetBackgroundCount(); i++) bgChoices.Add(wxString::Format("Pozadí %d", (int)i), i);
            pg->AppendIn(catTune, new wxEnumProperty("Vybrat Pozadí (back2.gfx)", "lev_bg", bgChoices, m_canvas->GetBackgroundIndex()));
        }

        pg->AppendIn(catTune, new wxIntProperty("Šířka Mřížky", "lev_w", m_canvas->GetGridWidth()));
        pg->AppendIn(catTune, new wxIntProperty("Výška Mřížky", "lev_h", m_canvas->GetGridHeight()));
        pg->AppendIn(catTune, new wxIntProperty("Startovní offset dat", "lev_off", m_canvas->GetDataOffset()));
        pg->AppendIn(catTune, new wxIntProperty("Velikost Dlaždice (px)", "lev_tile", m_canvas->GetTileSize()));
        pg->AppendIn(catTune, new wxFloatProperty("X Posun Mřížky", "lev_ox", m_canvas->GetGridOffsetX()));
        pg->AppendIn(catTune, new wxFloatProperty("Y Posun Mřížky", "lev_oy", m_canvas->GetGridOffsetY()));
    }
}

void LevEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (!m_canvas) return;
    wxString name = event.GetProperty()->GetName();
    if (name == "lev_w") m_canvas->SetGridWidth(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_h") m_canvas->SetGridHeight(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_off") m_canvas->SetDataOffset(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_tile") m_canvas->SetTileSize(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_ox") m_canvas->SetGridOffsetX(event.GetProperty()->GetValue().GetDouble());
    else if (name == "lev_oy") m_canvas->SetGridOffsetY(event.GetProperty()->GetValue().GetDouble());
    else if (name == "lev_bg") m_canvas->SetBackgroundIndex(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_p1_x") m_canvas->SetPlayerStartX(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_p1_y") m_canvas->SetPlayerStartY(event.GetProperty()->GetValue().GetInteger());
    else if (name == "lev_show_walls") m_canvas->SetShowLogicalWalls(event.GetProperty()->GetValue().GetBool());
    else if (name == "lev_show_paths") m_canvas->SetShowLogicalPaths(event.GetProperty()->GetValue().GetBool());
}