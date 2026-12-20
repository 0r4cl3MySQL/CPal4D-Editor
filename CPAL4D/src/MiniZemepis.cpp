#include "MiniZemepis.h"
#include <wx/pen.h>
#include <wx/brush.h>
#include <algorithm>
#include <fstream>

// Decodes Zemepis geography quiz config, loads map GFX frames with their pivot offsets,
// and loads localized region labels from texts.txf / zemepis.txf.
void ZemepisModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	config = ZemepisDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
	m_gfxFrames.clear();
	m_mapTexts.clear();

	if (!config.geoPartNames.empty()) {
		selectedGeoPart = config.geoPartNames[0];
	}

	// 1. Load map GFX frames and preserve native pivot offsets
	if (config.isZemepis && !config.gfxFile.empty()) {
		std::string normalizedGfx = config.gfxFile;
		std::replace(normalizedGfx.begin(), normalizedGfx.end(), '\\', '/');

		std::filesystem::path gfxPaths[] = {
			editRoot / "Edited" / normalizedGfx,
			editRoot / normalizedGfx,
			editRoot / "Exported-cdromek.res" / normalizedGfx
		};

		for (const auto& p : gfxPaths) {
			if (std::filesystem::exists(p)) {
				std::vector<wxImage> images = GfxDecoder::DecodeInRAM(p.string());
				for (auto& img : images) {
					if (img.IsOk()) {
						ZemepisGfxFrame frame;
						frame.bmp = wxBitmap(img);
						frame.offsetX = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
						frame.offsetY = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;
						m_gfxFrames.push_back(frame);
					}
				}
				break;
			}
		}
	}

	// 2. Load region labels from texts.txf or zemepis.txf
	if (config.isZemepis) {
		std::filesystem::path txfPaths[] = {
			editRoot / "Edited" / "texts.txf",
			editRoot / "texts.txf",
			editRoot / "Exported-cdromek.res" / "texts.txf",
			editRoot / "Edited" / "zemepis.txf",
			editRoot / "zemepis.txf",
			editRoot / "Exported-cdromek.res" / "zemepis.txf"
		};

		for (const auto& p : txfPaths) {
			if (std::filesystem::exists(p)) {
				TxfScene txtScene = TxfDecoder::Decode(p);
				m_isTxfV42 = txtScene.isV42;

				for (const auto& entry : txtScene.entries) {
					m_mapTexts[entry.id] += entry.rawText;
				}
				break;
			}
		}
	}
}

// Renders the active geography map bitmap and overlays red target markers with TXF labels.
void ZemepisModule::Draw(wxGraphicsContext* gc) {
	if (!config.isZemepis || selectedGeoPart.empty()) return;
	if (config.geoPartsData.find(selectedGeoPart) == config.geoPartsData.end()) return;

	const ZemepisGeoPart& activePart = config.geoPartsData[selectedGeoPart];

	double globalOffsetX = 0.0;
	double globalOffsetY = 0.0;

	// 1. Map bitmap (native GFX offset + manual correction)
	if (activePart.gfxFrame >= 0 && activePart.gfxFrame < m_gfxFrames.size()) {
		ZemepisGfxFrame& frame = m_gfxFrames[activePart.gfxFrame];
		double drawX = globalOffsetX + frame.offsetX + customGfxOffsetX;
		double drawY = globalOffsetY + frame.offsetY + customGfxOffsetY;
		gc->DrawBitmap(frame.bmp, drawX, drawY, frame.bmp.GetWidth(), frame.bmp.GetHeight());
	}

	// 2. Target markers and cleaned TXF labels
	for (const auto& [id, dataArr] : activePart.dataPoints) {
		if (dataArr.size() >= 3) {
			int stringId = dataArr[0];
			int ptX = dataArr[1];
			int ptY = dataArr[2];

			double drawX = globalOffsetX + ptX;
			double drawY = globalOffsetY + ptY;

			gc->SetPen(wxPen(wxColour(255, 50, 50), 2));
			gc->SetBrush(wxBrush(wxColour(255, 50, 50, 100)));
			gc->DrawRectangle(drawX - 5, drawY - 5, 10, 10);

			wxString label;
			if (m_mapTexts.count(stringId)) {
				std::string raw = m_mapTexts[stringId];

				// Strip inline [ESC_...] control tags and non-printable bytes
				size_t escPos;
				while ((escPos = raw.find("[ESC_")) != std::string::npos) {
					size_t endPos = raw.find("]", escPos);
					if (endPos != std::string::npos) {
						raw.erase(escPos, endPos - escPos + 1);
					}
					else break;
				}

				std::string cleanRaw = "";
				for (unsigned char c : raw) {
					if (c >= 32) cleanRaw += c;
				}

				if (m_isTxfV42) {
					label = wxString::FromUTF8(cleanRaw.c_str());
				}
				else {
					wxCSConv conv1250(wxFONTENCODING_CP1250);
					label = wxString(cleanRaw.c_str(), conv1250);
					if (label.IsEmpty()) label = wxString::From8BitData(cleanRaw.c_str());
				}
			}

			if (label.Trim(false).Trim(true).IsEmpty()) {
				label = wxString::Format("[ MISSING ID: %d ]", stringId);
			}

			wxFont mainFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);

			gc->SetFont(mainFont, *wxWHITE);
			double textW, textH;
			gc->GetTextExtent(label, &textW, &textH);
			if (textH < 5) textH = 15;

			double textPosX = drawX + 8.0;
			double textPosY = drawY - (textH / 2.0) - 10.0;

			gc->SetFont(mainFont, *wxBLACK);
			gc->DrawText(label, textPosX + 1, textPosY + 1);

			gc->SetFont(mainFont, *wxWHITE);
			gc->DrawText(label, textPosX, textPosY);
		}
	}
}
