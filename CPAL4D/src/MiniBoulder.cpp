#include "MiniBoulder.h"
#include <wx/pen.h>
#include <wx/brush.h>
#include <cmath>

// Resolves and decodes a relative GFX file (preferring Edited/ overrides) into wxBitmaps.
void BoulderModule::LoadGfxFile(const std::filesystem::path& editRoot, const std::string& relativePath, std::vector<wxBitmap>& outBitmaps) {
	std::filesystem::path paths[] = {
		editRoot / "Edited" / relativePath,
		editRoot / relativePath,
		editRoot / "Exported-cdromek.res" / relativePath
	};

	for (const auto& p : paths) {
		if (std::filesystem::exists(p)) {
			std::vector<wxImage> images = GfxDecoder::DecodeInRAM(p.string());
			for (auto& img : images) {
				if (img.IsOk()) outBitmaps.push_back(wxBitmap(img));
			}
			break;
		}
	}
}

void BoulderModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	config = BoulderDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
	selectedLevel = config.startLevel > 0 ? config.startLevel : 1;

	m_boulderGfx.clear();
	m_backGfx.clear();
	m_heroGfx.clear();

	if (config.isBoulder) {
		LoadGfxFile(editRoot, "boulder\\boulder.gfx", m_boulderGfx);
		LoadGfxFile(editRoot, "boulder\\back.gfx", m_backGfx);
		LoadGfxFile(editRoot, "boulder\\hero.gfx", m_heroGfx);
	}
}

// Renders the 32x24 Boulder cave level (background, tiles, hero sprite, and optional grid).
void BoulderModule::Draw(wxGraphicsContext* gc) {
	if (!config.isBoulder || config.levels.find(selectedLevel) == config.levels.end()) return;

	gc->SetInterpolationQuality(wxINTERPOLATION_NONE);
	gc->SetAntialiasMode(wxANTIALIAS_NONE);

	const auto& lvl = config.levels.at(selectedLevel);
	const double startX = 0.0;
	const double startY = 0.0;
	const double tileSize = 32.5;

	// 1. Background (back.gfx)
	int bgFrame = lvl.customBackGfx;
	if (bgFrame < 0) bgFrame = 0;

	if (showBackground && !m_backGfx.empty() && bgFrame < (int)m_backGfx.size()) {
		gc->DrawBitmap(m_backGfx[bgFrame], startX, startY, 1040, 780);
	}
	else {
		gc->SetPen(*wxTRANSPARENT_PEN);
		gc->SetBrush(wxBrush(wxColour(15, 15, 15)));
		gc->DrawRectangle(startX, startY, 1040, 780);
	}

	// 2. Map tiles (boulder.gfx)
	if (showTiles) {
		gc->SetFont(wxFontInfo(8).Family(wxFONTFAMILY_SWISS), *wxWHITE);
		for (int y = 0; y < 24; ++y) {
			if (lvl.lines.count(y)) {
				const auto& line = lvl.lines.at(y);
				for (size_t x = 0; x < line.size() && x < 32; ++x) {
					double drawX = startX + (x * tileSize);
					double drawY = startY + (y * tileSize);
					int tileId = line[x];

					if (tileId >= 0) {
						if (tileId < (int)m_boulderGfx.size()) {
							gc->DrawBitmap(m_boulderGfx[tileId], drawX, drawY, tileSize, tileSize);
						}
						else {
							gc->SetPen(wxPen(wxColour(255, 0, 0, 100), 2));
							gc->SetBrush(*wxTRANSPARENT_BRUSH);
							gc->DrawRectangle(drawX, drawY, tileSize, tileSize);

							wxString tileStr = wxString::Format("%d", tileId);
							double tw, th;
							gc->GetTextExtent(tileStr, &tw, &th);
							gc->DrawText(tileStr, drawX + (tileSize / 2) - (tw / 2), drawY + (tileSize / 2) - (th / 2));
						}
					}
				}
			}
		}
	}

	// 3. Hero spawn (hero.gfx)
	if (lvl.heroPos.size() >= 2) {
		double heroX = startX + (lvl.heroPos[0] * tileSize);
		double heroY = startY + (lvl.heroPos[1] * tileSize);

		if (!m_heroGfx.empty()) {
			int heroFrame = 0;
			if (lvl.heroPos.size() >= 3 && lvl.heroPos[2] >= 0 && lvl.heroPos[2] < (int)m_heroGfx.size()) {
				heroFrame = lvl.heroPos[2];
			}
			gc->DrawBitmap(m_heroGfx[heroFrame], std::round(heroX), std::round(heroY), std::round(tileSize), std::round(tileSize));
		}
		else {
			gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2));
			gc->SetBrush(*wxTRANSPARENT_BRUSH);
			gc->DrawRectangle(heroX, heroY, tileSize, tileSize);
		}
	}

	// 4. 32x24 grid overlay
	if (showGrid) {
		gc->SetPen(wxPen(wxColour(255, 255, 255, 55), 1, wxPENSTYLE_SHORT_DASH));
		for (int x = 0; x <= 32; ++x) gc->StrokeLine(x * tileSize, 0, x * tileSize, 24 * tileSize);
		for (int y = 0; y <= 24; ++y) gc->StrokeLine(0, y * tileSize, 32 * tileSize, y * tileSize);
	}
}