#include "MiniTapper.h"
#include <wx/pen.h>
#include <wx/brush.h>
#include <set>

// Resolves and decodes a relative GFX file into wxBitmaps.
void TapperModule::LoadGfxFile(const std::filesystem::path& editRoot, const std::string& relativePath, std::vector<wxBitmap>& outBitmaps) {
	std::filesystem::path paths[] = {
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

void TapperModule::EnsureBackgroundLoaded(const std::string& bgPath, const std::filesystem::path& editRoot) {
	if (bgPath.empty() || m_loadedBackgrounds.count(bgPath)) return;
	std::vector<wxBitmap> frames;
	LoadGfxFile(editRoot, bgPath, frames);
	if (!frames.empty()) m_loadedBackgrounds[bgPath] = frames;
}

// Decodes Tapper level definitions and preloads all unique pub background GFX sheets.
void TapperModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	config = TapperDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
	selectedLevel = config.startLevel > 0 ? config.startLevel : 1;

	m_loadedBackgrounds.clear();

	if (config.isTapper) {
		std::set<std::string> uniqueBackgrounds;
		for (const auto& [id, lvl] : config.levels) {
			if (!lvl.backGfx.empty()) uniqueBackgrounds.insert(lvl.backGfx);
		}

		for (const auto& bgPath : uniqueBackgrounds) {
			std::vector<wxBitmap> frames;
			LoadGfxFile(editRoot, bgPath, frames);
			if (!frames.empty()) {
				m_loadedBackgrounds[bgPath] = frames;
			}
		}
	}
}

// Renders the pub background (frame 0) and the 4 rows of long/short bar tables (frames 1 and 2).
void TapperModule::Draw(wxGraphicsContext* gc) {
	if (!config.isTapper || config.levels.find(selectedLevel) == config.levels.end()) return;

	const auto& lvl = config.levels.at(selectedLevel);
	double startX = 0.0;
	double startY = 0.0;

	if (!lvl.backGfx.empty() && m_loadedBackgrounds.count(lvl.backGfx)) {
		const auto& frames = m_loadedBackgrounds.at(lvl.backGfx);
		if (!frames.empty()) {
			gc->DrawBitmap(frames[0], startX, startY, 1040, 780);

			if (frames.size() >= 3 && lvl.tables.size() == 4) {
				int startY_tbl = 275;
				int spaceY_tbl = 125;

				// Horizontal alignment offsets for long (frame 2) and short (frame 1) tables
				int longTableLeftX = -50;
				int longTableRightX = 50;
				int shortTableLeftX = -10;
				int shortTableRightX = 21;

				for (size_t i = 0; i < lvl.tables.size(); ++i) {
					double barY = startY + startY_tbl + (i * spaceY_tbl);
					int tblType = lvl.tables[i];

					// 0 = Long left (2), Short right (1); 1 = Short left (1), Long right (2)
					int leftFrameIdx = (tblType == 0) ? 2 : 1;
					int rightFrameIdx = (tblType == 0) ? 1 : 2;

					const wxBitmap& leftBmp = frames[leftFrameIdx];
					if (leftBmp.IsOk()) {
						double offX = (leftFrameIdx == 2) ? longTableLeftX : shortTableLeftX;
						gc->DrawBitmap(leftBmp, startX + offX, barY, leftBmp.GetWidth(), leftBmp.GetHeight());
					}

					const wxBitmap& rightBmp = frames[rightFrameIdx];
					if (rightBmp.IsOk()) {
						double offX = (rightFrameIdx == 2) ? longTableRightX : shortTableRightX;
						double rightX = startX + 1040.0 - rightBmp.GetWidth() + offX;
						gc->DrawBitmap(rightBmp, rightX, barY, rightBmp.GetWidth(), rightBmp.GetHeight());
					}
				}
			}
		}
	}
	else {
		gc->SetPen(*wxTRANSPARENT_PEN);
		gc->SetBrush(wxBrush(wxColour(20, 20, 30)));
		gc->DrawRectangle(startX, startY, 1040, 780);
	}
}
