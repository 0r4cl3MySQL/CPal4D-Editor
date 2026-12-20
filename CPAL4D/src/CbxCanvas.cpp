#include "CbxCanvas.h"
#include "GfxDecoder.h"
#include "SprDecoder.h"
#include "CanvasRenderUtils.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <fstream>
#include <algorithm>
#include <cmath>

// Initializes the CBX viewport and binds paint, camera, mouse, and keyboard events.
CbxCanvas::CbxCanvas(wxWindow* parent)
	: wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	Bind(wxEVT_PAINT, &CbxCanvas::OnPaint, this);
	Bind(wxEVT_SIZE, &CbxCanvas::OnSize, this);
	Bind(wxEVT_MOUSEWHEEL, &CbxCanvas::OnMouseWheel, this);

	Bind(wxEVT_LEFT_DOWN, &CbxCanvas::OnMouseLeftDown, this);
	Bind(wxEVT_LEFT_UP, &CbxCanvas::OnMouseLeftUp, this);
	Bind(wxEVT_MOTION, &CbxCanvas::OnMouseMove, this);
	Bind(wxEVT_RIGHT_DOWN, &CbxCanvas::OnMouseRightDown, this);
	Bind(wxEVT_KEY_DOWN, &CbxCanvas::OnKeyDown, this);
}

CbxCanvas::~CbxCanvas() {}

// Resets all polygons, room backgrounds, in-progress draw points, selection, and camera state.
void CbxCanvas::ClearCanvas() {
	m_polygons.clear();
	m_defaultBackground = wxNullBitmap;
	m_customBackground = wxNullBitmap;
	m_useWhiteBackground = false;
	m_zoom = 1.0f;
	m_camX = 0;
	m_camY = 0;
	m_lastCamX = -1;
	m_lastCamY = -1;
	m_roomWidth = 800;
	m_roomHeight = 600;
	m_isLoaded = false;
	m_needsAutoFit = false;
	m_hasUnsavedChanges = false;
	m_tempPoints.clear();
	m_selectedPolyId = -1;
	m_selectedPointIdx = -1;
	Refresh();
}

CbxScene CbxCanvas::GetScene() const {
	CbxScene scene;
	scene.polygons = m_polygons;
	return scene;
}

// Replaces the polygon list directly (used by undo/redo and PropertyGrid edits) and validates selection.
void CbxCanvas::SetSceneDirect(const CbxScene& scene) {
	m_polygons = scene.polygons;
	m_hasUnsavedChanges = true;

	bool found = false;
	for (const auto& p : m_polygons) {
		if (p.id == m_selectedPolyId) { found = true; break; }
	}
	if (!found) { m_selectedPolyId = -1; m_selectedPointIdx = -1; }

	Refresh();
}

void CbxCanvas::SetEditMode(bool enable) {
	m_isEditMode = enable;
	if (!enable) {
		m_toolMode = -1;
		m_tempPoints.clear();
		m_selectedPolyId = -1;
		m_selectedPointIdx = -1;
	}
	Refresh();
}

// Switches between Select/Move (0) and Draw Polygon (1), clearing any in-progress draft vertices.
void CbxCanvas::SetToolMode(int mode) {
	m_toolMode = mode;
	m_tempPoints.clear();
	if (mode == 1) {
		m_selectedPolyId = -1;
		m_selectedPointIdx = -1;
	}
	Refresh();
}

void CbxCanvas::SelectPolygon(int id) {
	m_selectedPolyId = id;
	m_selectedPointIdx = -1;
	if (cb_SelectionChanged) cb_SelectionChanged();
	Refresh();
}

CbxPolygon* CbxCanvas::GetPolygonById(int id) {
	for (auto& p : m_polygons) {
		if (p.id == id) return &p;
	}
	return nullptr;
}

int CbxCanvas::GenerateNextPolyId() {
	int maxId = 0;
	for (const auto& p : m_polygons) {
		if (p.id >= maxId) maxId = p.id + 1;
	}
	return maxId;
}

int CbxCanvas::GenerateNextTrueId() {
	int maxId = 0;
	for (const auto& p : m_polygons) {
		if (p.cbxId >= maxId) maxId = p.cbxId + 1;
	}
	return maxId > 0 ? maxId : 1;
}

wxPoint2DDouble CbxCanvas::ScreenToWorld(const wxPoint& pt) {
	double wx = (pt.x / m_zoom) - m_camX;
	double wy = (pt.y / m_zoom) - m_camY;
	return wxPoint2DDouble(wx, wy);
}

wxPoint2DDouble CbxCanvas::SnapToGrid(wxPoint2DDouble pt) {
	if (!m_snapGrid || m_gridSize <= 0) return pt;
	double sx = std::round(pt.m_x / m_gridSize) * m_gridSize;
	double sy = std::round(pt.m_y / m_gridSize) * m_gridSize;
	return wxPoint2DDouble(sx, sy);
}

// Deletes the selected vertex (or entire polygon if no vertex is selected or < 3 vertices remain).
void CbxCanvas::DeleteSelectedNode() {
	if (m_selectedPolyId == -1) return;

	CbxScene oldScene = GetScene();
	bool modified = false;

	for (auto it = m_polygons.begin(); it != m_polygons.end(); ++it) {
		if (it->id == m_selectedPolyId) {
			if (m_selectedPointIdx == -1) {
				m_polygons.erase(it);
				modified = true;
				m_selectedPolyId = -1;
				m_selectedPointIdx = -1;
			}
			else if (m_selectedPointIdx >= 0 && m_selectedPointIdx < it->points.size()) {
				it->points.erase(it->points.begin() + m_selectedPointIdx);
				modified = true;

				// Drop degenerate polygons that fall below 3 vertices
				if (it->points.size() < 3) {
					m_polygons.erase(it);
					m_selectedPolyId = -1;
					m_selectedPointIdx = -1;
				}
				else {
					m_selectedPointIdx = -1;
				}
			}
			break;
		}
	}

	if (modified) {
		m_hasUnsavedChanges = true;
		if (cb_PushHistory) cb_PushHistory(oldScene, GetScene(), "Smazán uzel / polygon");
		if (cb_PathsChanged) cb_PathsChanged();
		if (cb_SelectionChanged) cb_SelectionChanged();
		Refresh();
	}
}

void CbxCanvas::SetCustomBackground(const wxBitmap& bmp) {
	m_customBackground = bmp;
	m_needsAutoFit = true;
	AutoFit();
	Refresh();
}

void CbxCanvas::SetWhiteBackground(bool enable) {
	m_useWhiteBackground = enable;
	Refresh();
}

// Resolves a game-internal asset path against exported archive folders inside m_editRoot.
std::filesystem::path CbxCanvas::ResolvePath(const std::string& internalPath) {
	if (internalPath.empty()) return std::filesystem::path();
	std::string normalized = internalPath;
	std::replace(normalized.begin(), normalized.end(), '\\', '/');

	std::filesystem::path tryCdromek = m_editRoot / "Exported-cdromek.res" / normalized;
	if (std::filesystem::exists(tryCdromek)) return tryCdromek;
	std::filesystem::path trySpeech = m_editRoot / "Exported-speech.res" / normalized;
	if (std::filesystem::exists(trySpeech)) return trySpeech;
	std::filesystem::path tryDirect = m_editRoot / normalized;
	if (std::filesystem::exists(tryDirect)) return tryDirect;

	return std::filesystem::path();
}

// Fits and centers the active background (or default room dimensions) within the viewport.
void CbxCanvas::AutoFit() {
	if (!m_isLoaded) return;
	wxSize size = GetClientSize();
	if (size.GetWidth() < 100 || size.GetHeight() < 100) return;

	m_needsAutoFit = false;
	float targetW = (float)m_roomWidth;
	float targetH = (float)m_roomHeight;

	if (m_customBackground.IsOk()) {
		targetW = (float)m_customBackground.GetWidth();
		targetH = (float)m_customBackground.GetHeight();
	}
	else if (m_defaultBackground.IsOk()) {
		targetW = (float)m_defaultBackground.GetWidth();
		targetH = (float)m_defaultBackground.GetHeight();
	}

	float zoomX = (float)size.GetWidth() / targetW;
	float zoomY = (float)size.GetHeight() / targetH;

	m_zoom = std::min(zoomX, zoomY) * 0.95f;
	if (m_zoom < 0.1f) m_zoom = 0.1f;
	if (m_zoom > 5.0f) m_zoom = 5.0f;

	m_camX = ((float)size.GetWidth() / m_zoom - targetW) / 2.0f;
	m_camY = ((float)size.GetHeight() / m_zoom - targetH) / 2.0f;

	Refresh();
}

void CbxCanvas::SetPolygonVisibility(int id, bool visible) {
	for (auto& poly : m_polygons) {
		if (poly.id == id) {
			poly.isVisible = visible;
			Refresh();
			break;
		}
	}
}

// Decodes the .cbx file and attempts to load a matching room background from sibling .lay or .spr files.
void CbxCanvas::LoadCbxFile(const std::filesystem::path& filepath, const std::filesystem::path& originalPath, const std::filesystem::path& editRoot) {
	ClearCanvas();
	m_editRoot = editRoot;

	std::string baseName = originalPath.stem().string();
	std::filesystem::path tryLay = originalPath.parent_path() / (baseName + ".lay");
	std::filesystem::path trySpr = originalPath.parent_path() / (baseName + ".spr");

	// 1. Try sibling .lay background first
	if (std::filesystem::exists(tryLay)) {
		auto frames = GfxDecoder::DecodeInRAM(tryLay);
		if (!frames.empty() && frames[0].IsOk()) {
			m_defaultBackground = wxBitmap(frames[0]);
			m_roomWidth = m_defaultBackground.GetWidth();
			m_roomHeight = m_defaultBackground.GetHeight();
		}
	}

	// 2. Fallback: scan sibling .spr for a full-screen (>= 640x480) sprite anchored at (0,0)
	if (!m_defaultBackground.IsOk() && std::filesystem::exists(trySpr)) {
		auto sprites = SprDecoder::GetGfxPaths(trySpr);
		for (const auto& spr : sprites) {
			std::filesystem::path realGfx = ResolvePath(spr.gfxPath);
			if (std::filesystem::exists(realGfx)) {
				auto frames = GfxDecoder::DecodeInRAM(realGfx);
				if (spr.frameIndex >= 0 && spr.frameIndex < frames.size()) {
					const wxImage& img = frames[spr.frameIndex];
					if (img.IsOk() && img.GetWidth() >= 640 && img.GetHeight() >= 480 && spr.x == 0 && spr.y == 0) {
						m_defaultBackground = wxBitmap(img);
						m_roomWidth = m_defaultBackground.GetWidth();
						m_roomHeight = m_defaultBackground.GetHeight();
						break;
					}
				}
			}
		}
	}

	CbxScene scene = CbxDecoder::Decode(filepath);
	m_polygons = scene.polygons;

	if (!m_polygons.empty() || m_defaultBackground.IsOk()) {
		m_isLoaded = true;
		m_needsAutoFit = true;
		AutoFit();
	}
}

void CbxCanvas::OnSize(wxSizeEvent& event) {
	if (m_needsAutoFit) AutoFit();
	Refresh();
	event.Skip();
}

// Zooms toward/away from the mouse cursor while keeping the world point under the cursor stationary.
void CbxCanvas::OnMouseWheel(wxMouseEvent& event) {
	float oldZoom = m_zoom;
	if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
	else m_zoom *= 0.9f;

	if (m_zoom < 0.1f) m_zoom = 0.1f;
	if (m_zoom > 5.0f) m_zoom = 5.0f;

	float mouseX = (float)event.GetX();
	float mouseY = (float)event.GetY();

	m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
	m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);

	Refresh();
}

// Handles vertex/polygon selection (Select tool) and vertex placement / loop closing (Draw tool).
void CbxCanvas::OnMouseLeftDown(wxMouseEvent& event) {
	SetFocus();
	if (!m_isLoaded || !m_isEditMode) { event.Skip(); return; }

	wxPoint2DDouble worldPt = ScreenToWorld(event.GetPosition());
	wxPoint2DDouble snappedPt = SnapToGrid(worldPt);

	if (m_toolMode == 0) { // Select / Move
		double hitRadius = 10.0 / m_zoom;
		int hitPoly = -1;
		int hitNode = -1;
		double bestDist = hitRadius * hitRadius;

		// 1. Prioritize individual vertex handles within hitRadius
		for (auto& poly : m_polygons) {
			if (!poly.isVisible) continue;
			for (size_t i = 0; i < poly.points.size(); ++i) {
				double dx = poly.points[i].m_x - worldPt.m_x;
				double dy = poly.points[i].m_y - worldPt.m_y;
				double distSq = dx * dx + dy * dy;

				if (distSq < bestDist) {
					bestDist = distSq;
					hitPoly = poly.id;
					hitNode = (int)i;
				}
			}
		}

		// 2. Fallback to point-in-polygon raycasting (top-most polygon first)
		if (hitPoly == -1) {
			for (auto it = m_polygons.rbegin(); it != m_polygons.rend(); ++it) {
				if (!it->isVisible) continue;
				bool inside = false;
				for (size_t i = 0, j = it->points.size() - 1; i < it->points.size(); j = i++) {
					if (((it->points[i].m_y > worldPt.m_y) != (it->points[j].m_y > worldPt.m_y)) &&
						(worldPt.m_x < (it->points[j].m_x - it->points[i].m_x) * (worldPt.m_y - it->points[i].m_y) / (it->points[j].m_y - it->points[i].m_y) + it->points[i].m_x)) {
						inside = !inside;
					}
				}
				if (inside) {
					hitPoly = it->id;
					hitNode = -1;
					break;
				}
			}
		}

		if (hitPoly != -1) {
			m_selectedPolyId = hitPoly;
			m_selectedPointIdx = hitNode;
			m_isDragging = true;
			m_lastDragPos = worldPt;
			m_preDragScene = GetScene();
			if (cb_SelectionChanged) cb_SelectionChanged();
			Refresh();
		}
		else {
			if (m_selectedPolyId != -1) {
				m_selectedPolyId = -1;
				m_selectedPointIdx = -1;
				if (cb_SelectionChanged) cb_SelectionChanged();
				Refresh();
			}
		}
	}
	else if (m_toolMode == 1) { // Draw Polygon
		// Clicking near the starting vertex with >= 3 points closes and commits the polygon
		if (m_tempPoints.size() >= 3) {
			double dx = m_tempPoints[0].m_x - worldPt.m_x;
			double dy = m_tempPoints[0].m_y - worldPt.m_y;
			if (dx * dx + dy * dy < (15.0 / m_zoom) * (15.0 / m_zoom)) {
				wxMouseEvent fakeEvent(wxEVT_RIGHT_DOWN);
				OnMouseRightDown(fakeEvent);
				return;
			}
		}
		m_tempPoints.push_back(snappedPt);
		Refresh();
	}
}

// Commits a completed vertex or polygon drag to undo history.
void CbxCanvas::OnMouseLeftUp(wxMouseEvent& event) {
	if (!m_isLoaded || !m_isEditMode) { event.Skip(); return; }

	if (m_isDragging && m_toolMode == 0) {
		m_isDragging = false;
		m_hasUnsavedChanges = true;
		if (cb_PushHistory) cb_PushHistory(m_preDragScene, GetScene(), "Posun uzlu / polygonu");
		if (cb_PathsChanged) cb_PathsChanged();
		Refresh();
	}
}

// Handles camera panning, active vertex/polygon dragging (with optional grid snap), and draw-tool preview.
void CbxCanvas::OnMouseMove(wxMouseEvent& event) {
	if (!m_isLoaded) { event.Skip(); return; }

	wxPoint2DDouble worldPt = ScreenToWorld(event.GetPosition());
	m_mousePos = SnapToGrid(worldPt);

	// Middle-mouse (or right-mouse in Select mode) pans the camera
	if (event.MiddleIsDown() || (event.RightIsDown() && m_toolMode == 0)) {
		if (m_lastCamX != -1 && m_lastCamY != -1) {
			m_camX += (float)(event.GetX() - m_lastCamX) / m_zoom;
			m_camY += (float)(event.GetY() - m_lastCamY) / m_zoom;
			Refresh();
		}
	}
	m_lastCamX = event.GetX();
	m_lastCamY = event.GetY();

	if (!m_isEditMode) return;

	// Dragging selected vertex or whole polygon
	if (m_isDragging && m_toolMode == 0 && m_selectedPolyId != -1) {
		CbxPolygon* poly = GetPolygonById(m_selectedPolyId);
		if (poly) {
			if (m_selectedPointIdx == -1) {
				// Move entire polygon (snapping relative to vertex 0 when grid snap is enabled)
				double dx = worldPt.m_x - m_lastDragPos.m_x;
				double dy = worldPt.m_y - m_lastDragPos.m_y;

				if (m_snapGrid && m_gridSize > 0) {
					wxPoint2DDouble newPt0 = SnapToGrid(wxPoint2DDouble(poly->points[0].m_x + dx, poly->points[0].m_y + dy));
					double snapDx = newPt0.m_x - poly->points[0].m_x;
					double snapDy = newPt0.m_y - poly->points[0].m_y;

					if (snapDx != 0 || snapDy != 0) {
						for (auto& pt : poly->points) { pt.m_x += snapDx; pt.m_y += snapDy; }
						m_lastDragPos.m_x += snapDx;
						m_lastDragPos.m_y += snapDy;
						Refresh();
					}
				}
				else {
					for (auto& pt : poly->points) { pt.m_x += dx; pt.m_y += dy; }
					m_lastDragPos = worldPt;
					Refresh();
				}
			}
			else if (m_selectedPointIdx < poly->points.size()) {
				poly->points[m_selectedPointIdx] = m_mousePos;
				Refresh();
			}
		}
	}

	// Snap preview cursor to the first vertex when close enough to close the polygon loop
	if (m_toolMode == 1) {
		if (m_tempPoints.size() >= 3) {
			double dx = m_tempPoints[0].m_x - worldPt.m_x;
			double dy = m_tempPoints[0].m_y - worldPt.m_y;
			if (dx * dx + dy * dy < (15.0 / m_zoom) * (15.0 / m_zoom)) {
				m_mousePos = m_tempPoints[0];
			}
		}
		if (!m_tempPoints.empty()) Refresh();
	}
}

// Nudges the selected vertex or polygon using arrow keys (by grid size when snapping is enabled).
void CbxCanvas::OnKeyDown(wxKeyEvent& event) {
	if (!m_isEditMode || m_toolMode != 0 || m_selectedPolyId == -1) {
		event.Skip();
		return;
	}

	int key = event.GetKeyCode();
	double dx = 0, dy = 0;
	double step = (m_snapGrid && m_gridSize > 0) ? m_gridSize : 1.0;

	if (key == WXK_UP) dy = -step;
	else if (key == WXK_DOWN) dy = step;
	else if (key == WXK_LEFT) dx = -step;
	else if (key == WXK_RIGHT) dx = step;
	else {
		event.Skip();
		return;
	}

	CbxPolygon* poly = GetPolygonById(m_selectedPolyId);
	if (poly) {
		CbxScene oldScene = GetScene();
		if (m_selectedPointIdx == -1) {
			for (auto& pt : poly->points) { pt.m_x += dx; pt.m_y += dy; }
		}
		else if (m_selectedPointIdx >= 0 && m_selectedPointIdx < poly->points.size()) {
			poly->points[m_selectedPointIdx].m_x += dx;
			poly->points[m_selectedPointIdx].m_y += dy;
		}

		m_hasUnsavedChanges = true;
		if (cb_PushHistory) cb_PushHistory(oldScene, GetScene(), "Klávesový posun");
		if (cb_PathsChanged) cb_PathsChanged();
		Refresh();
	}
}

// Finalizes and commits a newly drawn polygon (if >= 3 vertices), or cancels the draft otherwise.
void CbxCanvas::OnMouseRightDown(wxMouseEvent& event) {
	if (!m_isLoaded || !m_isEditMode) { event.Skip(); return; }

	if (m_toolMode == 1) {
		if (m_tempPoints.size() >= 3) {
			CbxScene oldScene = GetScene();

			CbxPolygon newPoly;
			newPoly.id = GenerateNextPolyId();
			newPoly.cbxId = GenerateNextTrueId();
			newPoly.flag = 63;
			newPoly.points = m_tempPoints;
			newPoly.color = wxColour(255, 50, 50);
			newPoly.isVisible = true;

			m_polygons.push_back(newPoly);
			m_tempPoints.clear();
			m_hasUnsavedChanges = true;

			if (cb_PushHistory) cb_PushHistory(oldScene, GetScene(), "Vytvořen kolizní polygon");
			if (cb_PathsChanged) cb_PathsChanged();
		}
		else {
			m_tempPoints.clear();
		}
		Refresh();
	}
}

// Renders a single collision polygon with vertex handles, non-overlapping vertex indices, and centered cbxId label.
void CbxCanvas::DrawCleanPolygon(wxGraphicsContext* gc, const std::vector<wxPoint2DDouble>& pts, const wxColour& color, int id, std::vector<wxPoint2DDouble>& drawnLabels, bool isSelected) {
	if (pts.size() < 3) return;

	// Compute centroid for the polygon ID label
	double cx = 0, cy = 0;
	for (const auto& p : pts) { cx += p.m_x; cy += p.m_y; }
	cx /= pts.size();
	cy /= pts.size();

	if (isSelected) {
		gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 4));
		gc->SetBrush(wxBrush(wxColour(color.Red(), color.Green(), color.Blue(), 80)));
	}
	else {
		gc->SetPen(wxPen(wxColour(color.Red(), color.Green(), color.Blue(), 255), 3));
		gc->SetBrush(wxBrush(wxColour(color.Red(), color.Green(), color.Blue(), 40)));
	}

	wxGraphicsPath path = gc->CreatePath();
	path.MoveToPoint(pts[0]);
	for (size_t p = 1; p < pts.size(); ++p) {
		path.AddLineToPoint(pts[p]);
	}
	path.CloseSubpath();
	gc->FillPath(path);
	gc->StrokePath(path);

	// Draw vertex handles and offset overlapping index labels vertically
	for (size_t i = 0; i < pts.size(); ++i) {
		bool isNodeSelected = (isSelected && m_selectedPointIdx == (int)i);
		if (isNodeSelected) {
			gc->SetBrush(wxBrush(wxColour(255, 255, 0, 255)));
			gc->DrawEllipse(pts[i].m_x - 5, pts[i].m_y - 5, 10, 10);
		}
		else {
			gc->SetBrush(wxBrush(wxColour(255, 255, 255, 200)));
			gc->DrawEllipse(pts[i].m_x - 3, pts[i].m_y - 3, 6, 6);
		}

		int overlap = 0;
		for (const auto& dl : drawnLabels) {
			if (std::abs(dl.m_x - pts[i].m_x) < 15.0 && std::abs(dl.m_y - pts[i].m_y) < 15.0) overlap++;
		}
		drawnLabels.push_back(pts[i]);

		gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(200, 200, 200));
		gc->DrawText(std::to_string(i), pts[i].m_x + 5, pts[i].m_y + 5 + (overlap * 12));
	}

	int centerOverlap = 0;
	for (const auto& dl : drawnLabels) {
		if (std::abs(dl.m_x - cx) < 15.0 && std::abs(dl.m_y - cy) < 15.0) centerOverlap++;
	}
	drawnLabels.push_back(wxPoint2DDouble(cx, cy));

	gc->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
	gc->DrawText(wxString::Format("[%d]", GetPolygonById(id)->cbxId), cx - 10, cy - 10 + (centerOverlap * 14));
}

// Main paint entry point: renders background, edit grid, visible polygons, draft draw-tool lines, and HUD text.
void CbxCanvas::OnPaint(wxPaintEvent& event) {
	wxPaintDC dc(this);
	wxSize size = GetClientSize();

	bool isDark = wxSystemSettings::GetAppearance().IsDark();
	dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

	if (!m_isLoaded) {
		dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
		wxString msg = L"Zvolte .cbx soubor k zobrazení kolizí";
		wxSize textSize = dc.GetTextExtent(msg);
		dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
		return;
	}

	auto gc = CreateGpuContext(dc);
	if (!gc) return;

	gc->Scale(m_zoom, m_zoom);
	gc->Translate(m_camX, m_camY);

	// 1. Background (white test fill, custom bitmap, auto-detected room bitmap, or fallback outline)
	if (m_useWhiteBackground) {
		gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
		gc->SetPen(*wxTRANSPARENT_PEN);
		gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
	}
	else if (m_customBackground.IsOk()) {
		gc->DrawBitmap(m_customBackground, 0, 0, m_customBackground.GetWidth(), m_customBackground.GetHeight());
	}
	else if (m_defaultBackground.IsOk()) {
		gc->DrawBitmap(m_defaultBackground, 0, 0, m_defaultBackground.GetWidth(), m_defaultBackground.GetHeight());
	}
	else {
		gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH));
		gc->SetBrush(*wxTRANSPARENT_BRUSH);
		gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
	}

	// 2. Solid alignment grid in Edit Mode
	if (m_isEditMode && m_showGrid && m_gridSize > 0) {
		gc->SetPen(wxPen(wxColour(255, 255, 255, 50), 1, wxPENSTYLE_SOLID));
		wxGraphicsPath gridPath = gc->CreatePath();
		for (int x = 0; x < m_roomWidth; x += m_gridSize) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, m_roomHeight); }
		for (int y = 0; y < m_roomHeight; y += m_gridSize) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(m_roomWidth, y); }
		gc->StrokePath(gridPath);
	}

	// 3. Visible collision polygons
	std::vector< wxPoint2DDouble > drawnLabels;

	for (const auto& poly : m_polygons) {
		if (poly.isVisible) {
			bool isSelected = (m_isEditMode && m_selectedPolyId == poly.id);
			DrawCleanPolygon(gc.get(), poly.points, poly.color, poly.id, drawnLabels, isSelected);
		}
	}

	// 4. In-progress polygon preview and loop-close snap ring for the Draw tool
	if (m_isEditMode && m_toolMode == 1 && !m_tempPoints.empty()) {
		gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 2, wxPENSTYLE_SHORT_DASH));
		for (size_t i = 0; i < m_tempPoints.size() - 1; ++i) {
			gc->StrokeLine(m_tempPoints[i].m_x, m_tempPoints[i].m_y, m_tempPoints[i + 1].m_x, m_tempPoints[i + 1].m_y);
		}
		gc->StrokeLine(m_tempPoints.back().m_x, m_tempPoints.back().m_y, m_mousePos.m_x, m_mousePos.m_y);

		gc->SetBrush(wxBrush(wxColour(0, 255, 255, 200)));
		gc->SetPen(*wxTRANSPARENT_PEN);
		for (const auto& pt : m_tempPoints) {
			gc->DrawEllipse(pt.m_x - 3, pt.m_y - 3, 6, 6);
		}

		if (m_tempPoints.size() >= 3) {
			double dx = m_tempPoints[0].m_x - m_mousePos.m_x;
			double dy = m_tempPoints[0].m_y - m_mousePos.m_y;
			if (dx * dx + dy * dy <= (15.0 / m_zoom) * (15.0 / m_zoom)) {
				gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 2));
				gc->SetBrush(*wxTRANSPARENT_BRUSH);
				gc->DrawEllipse(m_tempPoints[0].m_x - 8, m_tempPoints[0].m_y - 8, 16, 16);
			}
		}
	}

	gc.reset();

	// 5. Screen-space HUD status text
	dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
	dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
	dc.DrawText(wxString::Format("Načteno %d kolizních boxů.", (int)m_polygons.size()), 10, 10);

	if (m_isEditMode && m_toolMode == 1) {
		dc.SetTextForeground(isDark ? wxColour(0, 255, 255) : wxColour(0, 115, 185));
		dc.DrawText("Kreslení: Levý klik pro bod | Pravý klik pro uzavření a uložení", 10, 30);
	}
}