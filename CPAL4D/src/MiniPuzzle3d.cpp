#include "MiniPuzzle3d.h"
#include <wx/pen.h>
#include <wx/brush.h>

// Resolves and decodes a relative GFX file (preferring Edited/ overrides) into wxBitmaps and optional wxImages.
void Puzzle3dModule::LoadGfxFile(const std::filesystem::path& editRoot, const std::string& relativePath, std::vector<wxBitmap>& outBitmaps, std::vector<wxImage>* outImages) {
	outBitmaps.clear();
	if (outImages) outImages->clear();

	std::filesystem::path paths[] = {
		editRoot / "Edited" / relativePath,
		editRoot / relativePath,
		editRoot / "Exported-cdromek.res" / relativePath
	};

	for (const auto& p : paths) {
		if (std::filesystem::exists(p)) {
			std::vector<wxImage> images = GfxDecoder::DecodeInRAM(p.string());
			for (auto& img : images) {
				if (img.IsOk()) {
					outBitmaps.push_back(wxBitmap(img));
					if (outImages) outImages->push_back(img);
				}
			}
			break;
		}
	}
}

void Puzzle3dModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
	config = Puzzle3dDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
	LoadGfxFile(editRoot, "puzzle3d/main.gfx", m_mainGfx);

	if (!config.screenOrder.empty()) {
		SetScreen(config.screenOrder[0], editRoot);
	}
}

void Puzzle3dModule::SetScreen(const std::string& screenId, const std::filesystem::path& editRoot) {
	if (config.screens.count(screenId)) {
		selectedScreen = screenId;
		LoadGfxFile(editRoot, config.screens[screenId].gfxFile, m_puzzleGfx, &m_puzzleGfxImages);
	}
}

// Draws an isometric voxel wireframe matching the module's stepX/stepY/stepZ basis vectors.
void Puzzle3dModule::DrawIsoWireframeBox(wxGraphicsContext* gc, double cx, double cy, const wxColour& strokeCol, const wxColour& fillCol, double lineWidth) const {
	double hx = std::abs(stepX_X);
	double hy = std::abs(stepX_Y);
	double hz = std::abs(stepZ_Y);

	// Bottom diamond (centered around cx, cy - hy)
	double bCy = cy - hy;
	wxPoint2DDouble bFront(cx, bCy + hy);
	wxPoint2DDouble bRight(cx + hx, bCy);
	wxPoint2DDouble bBack(cx, bCy - hy);
	wxPoint2DDouble bLeft(cx - hx, bCy);

	// Top diamond (shifted upward by hz)
	wxPoint2DDouble tFront(bFront.m_x, bFront.m_y - hz);
	wxPoint2DDouble tRight(bRight.m_x, bRight.m_y - hz);
	wxPoint2DDouble tBack(bBack.m_x, bBack.m_y - hz);
	wxPoint2DDouble tLeft(bLeft.m_x, bLeft.m_y - hz);

	// Outer hexagonal silhouette fill
	if (fillCol.Alpha() > 0) {
		wxGraphicsPath sil = gc->CreatePath();
		sil.MoveToPoint(tBack);
		sil.AddLineToPoint(tRight);
		sil.AddLineToPoint(bRight);
		sil.AddLineToPoint(bFront);
		sil.AddLineToPoint(bLeft);
		sil.AddLineToPoint(tLeft);
		sil.CloseSubpath();
		gc->SetBrush(wxBrush(fillCol));
		gc->SetPen(*wxTRANSPARENT_PEN);
		gc->FillPath(sil);
	}

	gc->SetPen(wxPen(strokeCol, lineWidth));
	gc->SetBrush(*wxTRANSPARENT_BRUSH);

	wxGraphicsPath edges = gc->CreatePath();
	edges.MoveToPoint(tBack); edges.AddLineToPoint(tRight);
	edges.AddLineToPoint(tFront); edges.AddLineToPoint(tLeft); edges.CloseSubpath();
	edges.MoveToPoint(bLeft); edges.AddLineToPoint(bFront); edges.AddLineToPoint(bRight);
	edges.MoveToPoint(tLeft); edges.AddLineToPoint(bLeft);
	edges.MoveToPoint(tFront); edges.AddLineToPoint(bFront);
	edges.MoveToPoint(tRight); edges.AddLineToPoint(bRight);
	gc->StrokePath(edges);
}

// Renders the 3x3x3 isometric cube puzzle in painter's order (back-to-front, bottom-to-top)
// with view rotation, floor filtering, ghost grid wireframes, and floating slot labels.
void Puzzle3dModule::Draw(wxGraphicsContext* gc) {
	if (!config.isPuzzle3d || selectedScreen.empty()) return;

	if (!m_mainGfx.empty()) {
		gc->DrawBitmap(m_mainGfx[0], 0, 0, m_mainGfx[0].GetWidth(), m_mainGfx[0].GetHeight());
	}

	if (!config.screens.count(selectedScreen)) return;
	const auto& scr = config.screens.at(selectedScreen);
	static const int RingToIni1D[8] = { 0, 1, 2, 5, 8, 7, 6, 3 };

	struct LabelItem { double x, y; int idx, val; bool isSel; };
	std::vector<LabelItem> labels;

	int zMin = (floorFilter >= 1 && floorFilter <= 3) ? (floorFilter - 1) : 0;
	int zMax = (floorFilter >= 1 && floorFilter <= 3) ? (floorFilter - 1) : 2;

	for (int z = zMin; z <= zMax; ++z) {
		for (int y = 0; y < 3; ++y) {
			for (int x = 0; x < 3; ++x) {
				int screenRing = -1;
				int sourceRing = 0;

				if (viewRotation == 0 || viewRotation == 2) {
					if (x == 2 && y == 2) screenRing = 0;
					else if (x == 1 && y == 2) screenRing = 1;
					else if (x == 0 && y == 2) screenRing = 2;
					else if (x == 0 && y == 1) screenRing = 3;
					else if (x == 0 && y == 0) screenRing = 4;
					else if (x == 1 && y == 0) screenRing = 5;
					else if (x == 2 && y == 0) screenRing = 6;
					else if (x == 2 && y == 1) screenRing = 7;

					if (screenRing != -1) sourceRing = (screenRing + 8 - (viewRotation * 2)) % 8;
				}
				else {
					if (x == 2 && y == 2) screenRing = 0;
					else if (x == 1 && y == 2) screenRing = 1;
					else if (x == 0 && y == 2) screenRing = 2;
					else if (x == 0 && y == 1) screenRing = 3;
					else if (x == 0 && y == 0) screenRing = 4;
					else if (x == 1 && y == 0) screenRing = 5;
					else if (x == 2 && y == 0) screenRing = 6;
					else if (x == 2 && y == 1) screenRing = 7;

					if (screenRing != -1) sourceRing = (screenRing + (viewRotation * 2)) % 8;
				}

				int array_idx = (screenRing == -1) ? 4 : RingToIni1D[sourceRing];
				array_idx += (z * 9);
				if (array_idx < 0 || array_idx >= static_cast<int>(scr.sequence.size())) continue;

				int originalId = scr.sequence[array_idx];
				double drawX = basePosX + (x * stepX_X) + (y * stepY_X) + customOffsetX;
				double drawY = basePosY + (x * stepX_Y) + (y * stepY_Y) + (z * stepZ_Y) + customOffsetY;
				bool isSel = (array_idx == selectedSlotIndex);
				bool isSwap = (array_idx == swapFirstSlot);

				if (originalId >= 0) {
					int baseId = originalId - (originalId % 4);
					int finalFrameId = baseId + ((originalId % 4 + viewRotation) % 4);

					if (finalFrameId >= 0 && finalFrameId < static_cast<int>(m_puzzleGfx.size())) {
						const wxBitmap& piece = m_puzzleGfx[finalFrameId];
						if (piece.IsOk()) {
							gc->DrawBitmap(piece, drawX - (piece.GetWidth() / 2.0), drawY - piece.GetHeight(), piece.GetWidth(), piece.GetHeight());
						}
					}
				}
				else if (showGhostGrid) {
					DrawIsoWireframeBox(gc, drawX, drawY, wxColour(180, 210, 255, 75), wxColour(100, 160, 255, 18), 1.0);
				}

				if (isSwap) {
					DrawIsoWireframeBox(gc, drawX, drawY, wxColour(255, 200, 0, 255), wxColour(255, 200, 0, 45), 2.5);
				}
				else if (isSel) {
					DrawIsoWireframeBox(gc, drawX, drawY, wxColour(0, 230, 255, 255), wxColour(0, 230, 255, 40), 2.5);
				}
				else if (array_idx == hoveredSlotIndex) {
					DrawIsoWireframeBox(gc, drawX, drawY, wxColour(80, 255, 140, 230), wxColour(80, 255, 140, 35), 2.0);
				}
				if (showSlotLabels) {
					labels.push_back({ drawX, drawY - 56.0, array_idx, originalId, isSel || isSwap });
				}
			}
		}
	}

	// Second pass: draw slot ID pills on top of all 3D blocks
	if (showSlotLabels && !labels.empty()) {
		gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(235, 240, 248));
		for (const auto& it : labels) {
			wxString lbl = wxString::Format("#%d:%d", it.idx, it.val);
			double tw = 0, th = 0;
			gc->GetTextExtent(lbl, &tw, &th);
			double padX = 5.0, padY = 2.0;
			gc->SetBrush(wxBrush(it.isSel ? wxColour(12, 55, 85, 230) : wxColour(22, 25, 32, 205)));
			gc->SetPen(wxPen(it.isSel ? wxColour(0, 220, 255, 255) : wxColour(95, 115, 145, 180), 1));
			gc->DrawRoundedRectangle(it.x - tw * 0.5 - padX, it.y - th * 0.5 - padY, tw + padX * 2.0, th + padY * 2.0, 4.0);
			gc->DrawText(lbl, it.x - tw * 0.5, it.y - th * 0.5);
		}
	}
}

// Returns the frontmost visible slot index (0-26) whose bounding box contains (worldX, worldY).
int Puzzle3dModule::HitTestSlot(float worldX, float worldY) const {
	if (!config.isPuzzle3d || selectedScreen.empty() || !config.screens.count(selectedScreen)) return -1;
	const auto& scr = config.screens.at(selectedScreen);
	static const int RingToIni1D[8] = { 0, 1, 2, 5, 8, 7, 6, 3 };

	int zMin = (floorFilter >= 1 && floorFilter <= 3) ? (floorFilter - 1) : 0;
	int zMax = (floorFilter >= 1 && floorFilter <= 3) ? (floorFilter - 1) : 2;

	int hitSlot = -1;
	for (int z = zMin; z <= zMax; ++z) {
		for (int y = 0; y < 3; ++y) {
			for (int x = 0; x < 3; ++x) {
				int screenRing = -1;
				if (x == 2 && y == 2) screenRing = 0;
				else if (x == 1 && y == 2) screenRing = 1;
				else if (x == 0 && y == 2) screenRing = 2;
				else if (x == 0 && y == 1) screenRing = 3;
				else if (x == 0 && y == 0) screenRing = 4;
				else if (x == 1 && y == 0) screenRing = 5;
				else if (x == 2 && y == 0) screenRing = 6;
				else if (x == 2 && y == 1) screenRing = 7;

				int sourceRing = 0;
				if (screenRing != -1) {
					if (viewRotation == 0 || viewRotation == 2)
						sourceRing = (screenRing + 8 - (viewRotation * 2)) % 8;
					else
						sourceRing = (screenRing + (viewRotation * 2)) % 8;
				}

				int array_idx = (screenRing == -1) ? 4 : RingToIni1D[sourceRing];
				array_idx += (z * 9);
				if (array_idx < 0 || array_idx >= static_cast<int>(scr.sequence.size())) continue;

				int originalId = scr.sequence[array_idx];
				if (originalId < 0 && !showGhostGrid) continue;

				double drawX = basePosX + (x * stepX_X) + (y * stepY_X) + customOffsetX;
				double drawY = basePosY + (x * stepX_Y) + (y * stepY_Y) + (z * stepZ_Y) + customOffsetY;

				double halfW = std::abs(stepX_X);
				double topY = drawY - std::abs(stepZ_Y) - std::abs(stepX_Y) * 2.0;
				if (worldX >= drawX - halfW && worldX <= drawX + halfW &&
					worldY >= topY && worldY <= drawY) {
					hitSlot = array_idx;
				}
			}
		}
	}
	return hitSlot;
}
