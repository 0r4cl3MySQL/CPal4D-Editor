#include "MiniMainMenu2.h"
#include <wx/brush.h>
#include <wx/pen.h>
#include <wx/tokenzr.h>

// Decodes MainMenu2 configuration and loads icons.gfx along with sub-screen background frames.
void MainMenu2Module::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	config = MainMenu2Decoder::Decode(editRoot / romName, editRoot, cdrIssue);

	m_iconsGfx.clear();
	m_bgBmps.clear();

	if (config.isMainMenu2) {
		std::filesystem::path iconsPath = editRoot / "Exported-cdromek.res" / "icons.gfx";
		if (!std::filesystem::exists(iconsPath)) iconsPath = editRoot / "icons.gfx";

		if (std::filesystem::exists(iconsPath)) {
			auto frames = GfxDecoder::DecodeInRAM(iconsPath.string());
			for (const auto& frame : frames) {
				if (frame.IsOk()) m_iconsGfx.push_back(wxBitmap(frame));
				else m_iconsGfx.push_back(wxNullBitmap);
			}
		}

		std::filesystem::path bgPath = editRoot / romName / (romName + ".gfx");
		if (!std::filesystem::exists(bgPath)) {
			bgPath = editRoot / "Exported-cdromek.res" / romName / (romName + ".gfx");
		}

		if (std::filesystem::exists(bgPath)) {
			auto frames = GfxDecoder::DecodeInRAM(bgPath.string());
			for (const auto& frame : frames) {
				if (frame.IsOk()) m_bgBmps.push_back(wxBitmap(frame));
				else m_bgBmps.push_back(wxNullBitmap);
			}
		}
	}
}

// Renders either the Hub screen (radial floating icons around CBX zones) or a sub-menu item list.
void MainMenu2Module::Draw(wxGraphicsContext* gc, const TxfScene& txf, const CbxScene& cbx) {
	if (!config.isMainMenu2) return;

	auto getTxfText = [&](int id) -> wxString {
		for (const auto& entry : txf.entries) {
			if (entry.id == id) {
				wxString res = txf.isV42 ? wxString::FromUTF8(entry.rawText.c_str()) : wxString(entry.rawText.c_str(), wxCSConv(wxFONTENCODING_CP1250));
				if (res.IsEmpty()) res = wxString::From8BitData(entry.rawText.c_str());
				res.Replace("\n", " "); res.Replace("\r", "");
				return res;
			}
		}
		return "Neznámý text";
		};

	std::map<int, std::string> cbxToGrp = { { 6, "kn" },{ 4, "ku" },{ 5, "la" },{ 3, "sk" } };
	std::map<int, std::string> screenToGrp = { { 1, "kn" },{ 2, "ku" },{ 3, "la" },{ 4, "sk" } };

	// Screen 0: Main Hub with floating icons arranged radially around each CBX polygon centroid
	if (selectedScreenIndex == 0) {
		for (const auto& poly : cbx.polygons) {
			if (cbxToGrp.count(poly.cbxId)) {
				std::string grpKey = cbxToGrp[poly.cbxId];

				double cx = 0, cy = 0;
				for (const auto& pt : poly.points) { cx += pt.m_x; cy += pt.m_y; }
				if (!poly.points.empty()) { cx /= poly.points.size(); cy /= poly.points.size(); }

				const auto& icons = config.groups[grpKey].icons;
				int numIcons = icons.size();
				int idx = 0;
				double radius = 55.0;

				for (const auto& [id, icon] : icons) {
					if (icon.gfxFrame >= 0 && icon.gfxFrame < m_iconsGfx.size()) {
						const wxBitmap& bmp = m_iconsGfx[icon.gfxFrame];
						if (bmp.IsOk()) {
							double angle = idx * (2.0 * 3.14159265359 / numIcons);
							double drawX = cx + radius * std::cos(angle) - (bmp.GetWidth() / 2);
							double drawY = cy + radius * std::sin(angle) - (bmp.GetHeight() / 2);

							gc->DrawBitmap(bmp, drawX, drawY, bmp.GetWidth(), bmp.GetHeight());

							if (selectedInspectorItem == grpKey + "_" + std::to_string(id)) {
								gc->SetPen(wxPen(wxColour(255, 255, 0), 3, wxPENSTYLE_DOT));
								gc->SetBrush(*wxTRANSPARENT_BRUSH);
								gc->DrawRectangle(drawX - 4, drawY - 4, bmp.GetWidth() + 8, bmp.GetHeight() + 8);
							}
						}
					}
					idx++;
				}

				// Draw group label on top of the icons
				wxString hintTxt = config.groups[grpKey].displayName;
				gc->SetFont(wxFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
				double tw, th;
				gc->GetTextExtent(hintTxt, &tw, &th);

				gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
				gc->SetPen(wxPen(wxColour(150, 150, 150), 1));
				gc->DrawRectangle(cx - (tw / 2) - 5, cy - 25, tw + 10, th + 6);
				gc->DrawText(hintTxt, cx - (tw / 2), cy - 22);
			}
		}
	}
	// Screens 1-4: Vertical sub-menu list with word-wrapped TXF titles and descriptions
	else if (screenToGrp.count(selectedScreenIndex)) {
		m_rowRects.clear();
		std::string grpKey = screenToGrp[selectedScreenIndex];
		const auto& grp = config.groups[grpKey];

		double iconStartX = 80;
		double textStartX = 200;
		double currentY = 50;
		double maxTextWidth = 500;

		auto wrapText = [&](const wxString& text, double maxWidth) -> std::vector<wxString> {
			std::vector<wxString> lines;
			wxStringTokenizer tokenizer(text, " ");
			wxString currentLine = "";

			while (tokenizer.HasMoreTokens()) {
				wxString word = tokenizer.GetNextToken();
				wxString testLine = currentLine.IsEmpty() ? word : currentLine + " " + word;
				double tw, th;
				gc->GetTextExtent(testLine, &tw, &th);

				if (tw > maxWidth && !currentLine.IsEmpty()) {
					lines.push_back(currentLine);
					currentLine = word;
				}
				else {
					currentLine = testLine;
				}
			}
			if (!currentLine.IsEmpty()) {
				lines.push_back(currentLine);
			}
			return lines;
			};

		for (const auto& [id, icon] : grp.icons) {
			double iconW = 0, iconH = 0;
			const wxBitmap* pBmp = nullptr;

			if (icon.gfxFrame >= 0 && icon.gfxFrame < m_iconsGfx.size() && m_iconsGfx[icon.gfxFrame].IsOk()) {
				pBmp = &m_iconsGfx[icon.gfxFrame];
				iconW = pBmp->GetWidth();
				iconH = pBmp->GetHeight();
			}

			wxString titleTxt = icon.titleId >= 0 ? getTxfText(icon.titleId) : wxString("");
			wxString descTxt = icon.textId >= 0 ? getTxfText(icon.textId) : wxString("");

			wxFont titleFont(14, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
			wxFont descFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);

			gc->SetFont(titleFont, *wxWHITE);
			std::vector<wxString> titleLines = wrapText(titleTxt, maxTextWidth);
			double titleLineH = 0;
			if (!titleLines.empty()) gc->GetTextExtent(titleLines[0], nullptr, &titleLineH);

			gc->SetFont(descFont, *wxWHITE);
			std::vector<wxString> descLines = wrapText(descTxt, maxTextWidth);
			double descLineH = 0;
			if (!descLines.empty()) gc->GetTextExtent(descLines[0], nullptr, &descLineH);

			double totalTextH = (titleLines.size() * (titleLineH + 2)) + 8 + (descLines.size() * (descLineH + 2));
			double contentH = std::max(iconH, totalTextH);
			double padY = 6.0;
			double rowGap = 18.0;

			wxRect2DDouble rowRect(
				iconStartX - 10.0,
				currentY - padY,
				(textStartX - iconStartX) + maxTextWidth + 20.0,
				contentH + padY * 2.0
			);
			m_rowRects[id] = rowRect;

			if (selectedInspectorItem == grpKey + "_" + std::to_string(id)) {
				gc->SetPen(wxPen(wxColour(255, 255, 0), 3, wxPENSTYLE_DOT));
				gc->SetBrush(wxBrush(wxColour(255, 255, 0, 40)));
				gc->DrawRectangle(rowRect.m_x, rowRect.m_y, rowRect.m_width, rowRect.m_height);
			}

			if (pBmp) {
				gc->DrawBitmap(*pBmp, iconStartX, currentY, iconW, iconH);
			}

			double drawTextY = currentY;

			gc->SetFont(titleFont, wxColour(255, 215, 0));
			for (const wxString& line : titleLines) {
				gc->SetBrush(wxBrush(wxColour(0, 0, 0, 150)));
				gc->SetPen(*wxTRANSPARENT_PEN);
				double tw, th; gc->GetTextExtent(line, &tw, &th);
				gc->DrawRectangle(textStartX - 4, drawTextY - 2, tw + 8, th + 4);

				gc->DrawText(line, textStartX, drawTextY);
				drawTextY += titleLineH + 2;
			}

			drawTextY += 8;

			gc->SetFont(descFont, wxColour(220, 220, 220));
			for (const wxString& line : descLines) {
				gc->SetBrush(wxBrush(wxColour(0, 0, 0, 150)));
				gc->SetPen(*wxTRANSPARENT_PEN);
				double tw, th; gc->GetTextExtent(line, &tw, &th);
				gc->DrawRectangle(textStartX - 4, drawTextY - 2, tw + 8, th + 4);

				gc->DrawText(line, textStartX, drawTextY);
				drawTextY += descLineH + 2;
			}

			currentY += contentH + rowGap;
		}
	}
}

void MainMenu2Module::DrawBackground(wxGraphicsContext* gc) {
	if (!config.isMainMenu2) return;

	int bgIndex = selectedScreenIndex;
	if (bgIndex >= m_bgBmps.size() || !m_bgBmps[bgIndex].IsOk()) {
		bgIndex = 0;
	}

	if (bgIndex >= 0 && bgIndex < m_bgBmps.size() && m_bgBmps[bgIndex].IsOk()) {
		const wxBitmap& bg = m_bgBmps[bgIndex];
		gc->DrawBitmap(bg, 0, 0, bg.GetWidth(), bg.GetHeight());
	}
}

int MainMenu2Module::HitTestRow(float worldX, float worldY) const {
	for (const auto& [id, rect] : m_rowRects) {
		if (rect.Contains(wxPoint2DDouble(worldX, worldY))) {
			return id;
		}
	}
	return -1;
}
