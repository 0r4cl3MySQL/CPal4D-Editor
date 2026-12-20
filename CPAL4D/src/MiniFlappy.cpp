#include "MiniFlappy.h"
#include "GfxDecoder.h"
#include <wx/brush.h>
#include <wx/pen.h>

// Decodes Flappy config, discovers background variants and entity GFX sheets, and loads the first level.
void FlappyModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot) {
    config = FlappyDecoder::Decode(romName, editRoot);
    m_romName = romName;
    selectedInspectorItem = "none";
    selectedDifficulty = 0;
    selectedLevelIndex = 0;
    selectedBackground = 0;
    currentLevScene = LevScene();
    debugMessage = "Inicializace Flappy...";

    m_walls.clear();
    m_extraGfx.clear();
    m_backgrounds.clear();
    m_bgNames.clear();

    if (!config.isFlappy) return;

    std::vector<std::string> subDirs = {
        "Edited\\" + m_romName + "\\levels",
        "Edited\\flappy\\levels",
        "Edited\\" + m_romName,
        "Edited\\flappy",
        "Exported-cdromek.res\\" + m_romName + "\\levels",
        "Exported-cdromek.res\\flappy\\levels",
        "Exported-cdromek.res\\levels",
        "Exported-cdromek.res\\" + m_romName,
        "Exported-cdromek.res\\flappy",
        "Exported-cdromek.res",
        "levels",
        m_romName,
        "flappy",
        ""
    };

    std::vector<std::string> bgFiles = { "backs.gfx", "back2.gfx", m_romName + ".gfx" };

    for (const auto& bgf : bgFiles) {
        for (const auto& sd : subDirs) {
            std::filesystem::path p = sd.empty() ? editRoot / bgf : editRoot / sd / bgf;
            if (std::filesystem::exists(p)) {
                auto frames = GfxDecoder::DecodeInRAM(p.string());
                for (size_t f = 0; f < frames.size(); f++) {
                    if (frames[f].IsOk() && frames[f].GetWidth() >= 640 && frames[f].GetHeight() >= 480) {
                        m_backgrounds.push_back(wxBitmap(frames[f]));
                        m_bgNames.push_back(bgf + " [Snímek " + std::to_string(f) + "]");

                        if (bgf == "back2.gfx" && f == 0) {
                            selectedBackground = (int)m_backgrounds.size() - 1;
                        }
                    }
                }
                break;
            }
        }
    }

    std::vector<std::string> filesToFind = { "walls.gfx", "houba.gfx", "koule.gfx", "zaba.gfx", "slepice.gfx", "hero.gfx" };
    for (const auto& file : filesToFind) {
        for (const auto& sd : subDirs) {
            std::filesystem::path p = sd.empty() ? editRoot / file : editRoot / sd / file;
            if (std::filesystem::exists(p)) {
                auto frames = GfxDecoder::DecodeInRAM(p.string());
                if (file == "walls.gfx") {
                    for (const auto& f : frames) m_walls.push_back(f.IsOk() ? wxBitmap(f) : wxNullBitmap);
                }
                else {
                    std::vector<wxBitmap> bmps;
                    for (const auto& f : frames) bmps.push_back(f.IsOk() ? wxBitmap(f) : wxNullBitmap);
                    m_extraGfx[file] = bmps;
                }
                break;
            }
        }
    }

    if (!config.difficultyLevels.empty()) {
        selectedDifficulty = config.difficultyLevels.begin()->first;
        SetLevel(selectedDifficulty, 0, editRoot);
    }
}

// Locates and decodes the .lev file for the requested difficulty tier and level index.
void FlappyModule::SetLevel(int difficulty, int levelIndex, const std::filesystem::path& editRoot) {
    selectedDifficulty = difficulty;
    selectedLevelIndex = levelIndex;
    currentLevScene = LevScene();
    debugMessage = "";

    if (config.difficultyLevels.count(difficulty) && levelIndex < (int)config.difficultyLevels[difficulty].size()) {
        int levelId = config.difficultyLevels[difficulty][levelIndex];

        std::string rawId = std::to_string(levelId);
        std::string paddedId = wxString::Format("%03d", levelId).ToStdString();

        std::vector<std::string> basenames = {
            paddedId + ".lev",
            rawId + ".lev",
            "flappy" + paddedId + ".lev",
            "flappy" + rawId + ".lev",
            "level" + paddedId + ".lev",
            "level" + rawId + ".lev"
        };

        std::vector<std::string> subDirs = {
            "Edited\\" + m_romName + "\\levels",
            "Edited\\flappy\\levels",
            "Edited\\" + m_romName,
            "Edited\\flappy",
            "Exported-cdromek.res\\" + m_romName + "\\levels",
            "Exported-cdromek.res\\flappy\\levels",
            "Exported-cdromek.res\\levels",
            "Exported-cdromek.res\\" + m_romName,
            "Exported-cdromek.res\\flappy",
            "Exported-cdromek.res",
            "levels",
            m_romName,
            "flappy",
            ""
        };

        bool found = false;
        for (const auto& sd : subDirs) {
            for (const auto& bn : basenames) {
                std::filesystem::path p = sd.empty() ? editRoot / bn : editRoot / sd / bn;
                if (std::filesystem::exists(p)) {
                    currentLevScene = LevDecoder::Decode(p.string());
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
    }
}

// Renders the selected background, 38x20 logical wall/path grid, level entities, and player spawn.
void FlappyModule::Draw(wxGraphicsContext* gc, const std::map<std::string, std::vector<wxBitmap>>& decodedGfx) {
    if (!config.isFlappy) return;

    // 0. Background
    if (!m_backgrounds.empty() && selectedBackground >= 0 && selectedBackground < (int)m_backgrounds.size()) {
        const wxBitmap& bg = m_backgrounds[selectedBackground];
        if (bg.IsOk()) gc->DrawBitmap(bg, 0, 0, bg.GetWidth(), bg.GetHeight());
    }

    if (currentLevScene.rawData.empty()) return;

    const int tileSize = 16;
    const int gridW = 38;
    const int gridH = 20;
    const int dataOffset = currentLevScene.isTextFormat ? 0 : 6;

    const int entStride = 3;
    const int entIdOffset = 1;
    const int entXOffset = -1;
    const int entYOffset = -1;

    int playerStartX = 1;
    int playerStartY = 1;

    float offsetX = (800.0f - (gridW * tileSize)) / 2.0f;
    float offsetY = (600.0f - (gridH * tileSize)) / 2.0f - 20.0f;

    // 1. Logical wall/path grid (batched into two paths)
    if (showLogicalWalls || showLogicalPaths) {
        wxGraphicsPath wallPath = gc->CreatePath();
        wxGraphicsPath pathPath = gc->CreatePath();

        for (int y = 0; y < gridH; y++) {
            for (int x = 0; x < gridW; x++) {
                size_t memIndex = dataOffset + (y * gridW) + x;
                if (memIndex >= currentLevScene.rawData.size()) break;

                uint8_t tileId = currentLevScene.rawData[memIndex];
                float tx = offsetX + x * tileSize;
                float ty = offsetY + y * tileSize;

                if (tileId == 0 && showLogicalWalls) wallPath.AddRectangle(tx, ty, tileSize, tileSize);
                else if (tileId == 1 && showLogicalPaths) pathPath.AddRectangle(tx, ty, tileSize, tileSize);
            }
        }

        if (showLogicalWalls) {
            gc->SetBrush(wxBrush(wxColour(255, 128, 0, 80)));
            gc->SetPen(wxPen(wxColour(255, 128, 0, 150), 1.0f));
            gc->DrawPath(wallPath);
        }
        if (showLogicalPaths) {
            gc->SetBrush(wxBrush(wxColour(50, 255, 50, 20)));
            gc->SetPen(wxPen(wxColour(50, 255, 50, 40), 1.0f));
            gc->DrawPath(pathPath);
        }
    }

    // 2. Trailing entity records (id, x, y)
    size_t gridSize = gridW * gridH;
    size_t endOfGridIndex = dataOffset + gridSize;

    if (entStride > 0 && endOfGridIndex < currentLevScene.rawData.size()) {
        for (size_t i = endOfGridIndex; i <= currentLevScene.rawData.size() - entStride; i += entStride) {
            uint8_t entId = currentLevScene.rawData[i];
            uint8_t entX = currentLevScene.rawData[i + 1];
            uint8_t entY = currentLevScene.rawData[i + 2];

            float tx = offsetX + (entX + entXOffset) * tileSize;
            float ty = offsetY + (entY + entYOffset) * tileSize;
            bool drawn = false;

            if (entId == 100 && m_extraGfx.count("houba.gfx") && !m_extraGfx["houba.gfx"].empty()) {
                const wxBitmap& bmp = m_extraGfx["houba.gfx"][0];
                if (bmp.IsOk()) { gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight()); drawn = true; }
            }
            else if (entId == 101 && m_extraGfx.count("koule.gfx") && m_extraGfx["koule.gfx"].size() > 11) {
                const wxBitmap& bmp = m_extraGfx["koule.gfx"][11];
                if (bmp.IsOk()) { gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight()); drawn = true; }
            }
            else if (entId == 102 && m_extraGfx.count("koule.gfx") && !m_extraGfx["koule.gfx"].empty()) {
                const wxBitmap& bmp = m_extraGfx["koule.gfx"][0];
                if (bmp.IsOk()) { gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight()); drawn = true; }
            }
            else if (entId == 103 && m_extraGfx.count("zaba.gfx") && !m_extraGfx["zaba.gfx"].empty()) {
                const wxBitmap& bmp = m_extraGfx["zaba.gfx"][0];
                if (bmp.IsOk()) { gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight()); drawn = true; }
            }
            else if (entId == 104 && m_extraGfx.count("slepice.gfx") && !m_extraGfx["slepice.gfx"].empty()) {
                const wxBitmap& bmp = m_extraGfx["slepice.gfx"][0];
                if (bmp.IsOk()) { gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight()); drawn = true; }
            }
            else {
                int frameIdx = entId - entIdOffset;
                if (frameIdx >= 0 && frameIdx < (int)m_walls.size()) {
                    const wxBitmap& bmp = m_walls[frameIdx];
                    if (bmp.IsOk()) { gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight()); drawn = true; }
                }
            }

            if (!drawn) {
                gc->SetBrush(wxBrush(wxColour(200, 50, 255, 150)));
                gc->SetPen(wxPen(*wxWHITE, 1.0f));
                gc->DrawRectangle(tx, ty, tileSize, tileSize);
                gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                gc->DrawText(wxString::Format("%d", entId), tx + 2, ty + 2);
            }
        }
    }

    // 3. Player spawn
    float ptx = offsetX + (playerStartX + entXOffset) * tileSize;
    float pty = offsetY + (playerStartY + entYOffset) * tileSize;

    if (m_extraGfx.count("hero.gfx") && m_extraGfx.at("hero.gfx").size() > 5) {
        const wxBitmap& bmp = m_extraGfx.at("hero.gfx")[5];
        if (bmp.IsOk()) gc->DrawBitmap(bmp, ptx, pty, bmp.GetWidth(), bmp.GetHeight());
    }
    else if (decodedGfx.count("hero.gfx") && decodedGfx.at("hero.gfx").size() > 5) {
        const wxBitmap& bmp = decodedGfx.at("hero.gfx")[5];
        if (bmp.IsOk()) gc->DrawBitmap(bmp, ptx, pty, bmp.GetWidth(), bmp.GetHeight());
    }
    else {
        gc->SetBrush(wxBrush(wxColour(255, 255, 0, 200)));
        gc->SetPen(wxPen(wxColour(255, 255, 255, 255), 2.0f));
        gc->DrawEllipse(ptx + 2, pty + 2, tileSize - 4, tileSize - 4);
        gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxBLACK);
        gc->DrawText("P1", ptx + 3, pty + 2);
    }
}