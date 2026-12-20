#include "PthCanvas.h"
#include "GfxDecoder.h"
#include "SprDecoder.h"
#include "CanvasRenderUtils.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <fstream>
#include <cmath>
#include <algorithm>

static constexpr size_t MAX_PTH_PATHS = 20;
static constexpr size_t MAX_PTH_NODES_PER_CONTOUR = 64;

// Initializes the PTH viewport and binds paint, camera, mouse, and keyboard handlers.
PthCanvas::PthCanvas(wxWindow* parent)
	: wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
{
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	Bind(wxEVT_PAINT, &PthCanvas::OnPaint, this);
	Bind(wxEVT_SIZE, &PthCanvas::OnSize, this);
	Bind(wxEVT_MOUSEWHEEL, &PthCanvas::OnMouseWheel, this);
	Bind(wxEVT_MOTION, &PthCanvas::OnMouseDrag, this);
	Bind(wxEVT_LEFT_DOWN, &PthCanvas::OnMouseLeftDown, this);
	Bind(wxEVT_LEFT_UP, &PthCanvas::OnMouseLeftUp, this);
	Bind(wxEVT_RIGHT_DOWN, &PthCanvas::OnMouseRightDown, this);
	Bind(wxEVT_CHAR_HOOK, &PthCanvas::OnKeyDown, this);
}

PthCanvas::~PthCanvas() {}

// Resets loaded paths, selection, dummy-test state, editing flags, and camera offsets.
void PthCanvas::ClearCanvas() {
	m_paths.clear();
	m_selectedNodes.clear();
	m_drawingContour.clear();
	m_baseScene = PthScene();
	m_defaultBackground = wxNullBitmap;
	m_customBackground = wxNullBitmap;
	m_useWhiteBackground = false;
	m_zoom = 1.0f; m_camX = 0; m_camY = 0;
	m_roomWidth = 800; m_roomHeight = 600;
	m_isLoaded = false; m_needsAutoFit = false;

	m_showDummyTest = false;
	m_dummyPathId = -1;
	m_editMode = false;
	m_toolMode = 0;
	m_isDraggingNodes = false;
	m_isMarquee = false;

	Refresh();
}

PthPath* PthCanvas::GetPathById(int id) {
	for (auto& p : m_paths) {
		if (p.id == id) return &p;
	}
	return nullptr;
}

void PthCanvas::SetCustomBackground(const wxBitmap& bmp) { m_customBackground = bmp; m_needsAutoFit = true; AutoFit(); Refresh(); }
void PthCanvas::SetWhiteBackground(bool enable) { m_useWhiteBackground = enable; Refresh(); }

std::filesystem::path PthCanvas::ResolvePath(const std::string& internalPath) {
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

// Fits and centers the room backdrop and all path vertices within the viewport with a 50px margin.
void PthCanvas::AutoFit() {
	if (!m_isLoaded) return;
	wxSize size = GetClientSize();
	if (size.GetWidth() < 50 || size.GetHeight() < 50) return;

	m_needsAutoFit = false;

	float minX = 999999.0f;
	float minY = 999999.0f;
	float maxX = -999999.0f;
	float maxY = -999999.0f;

	bool hasBg = false;
	if (m_customBackground.IsOk()) {
		minX = 0; minY = 0;
		maxX = (float)m_customBackground.GetWidth(); maxY = (float)m_customBackground.GetHeight();
		hasBg = true;
	}
	else if (m_defaultBackground.IsOk()) {
		minX = 0; minY = 0;
		maxX = (float)m_defaultBackground.GetWidth(); maxY = (float)m_defaultBackground.GetHeight();
		hasBg = true;
	}

	bool hasPoints = false;
	for (const auto& path : m_paths) {
		for (const auto& contour : path.contours) {
			for (const auto& pt : contour) {
				if (pt.m_x < minX) minX = pt.m_x;
				if (pt.m_y < minY) minY = pt.m_y;
				if (pt.m_x > maxX) maxX = pt.m_x;
				if (pt.m_y > maxY) maxY = pt.m_y;
				hasPoints = true;
			}
		}
	}

	if (!hasBg && !hasPoints) {
		minX = 0; minY = 0; maxX = (float)m_roomWidth; maxY = (float)m_roomHeight;
	}

	float padding = 50.0f;
	minX -= padding; minY -= padding;
	maxX += padding; maxY += padding;

	float targetW = maxX - minX;
	float targetH = maxY - minY;

	if (targetW <= 0 || targetH <= 0) return;

	float zoomX = (float)size.GetWidth() / targetW;
	float zoomY = (float)size.GetHeight() / targetH;

	m_zoom = std::min(zoomX, zoomY);
	if (m_zoom < 0.05f) m_zoom = 0.05f;
	if (m_zoom > 5.0f) m_zoom = 5.0f;

	m_camX = ((float)size.GetWidth() / m_zoom - targetW) / 2.0f - minX;
	m_camY = ((float)size.GetHeight() / m_zoom - targetH) / 2.0f - minY;

	Refresh();
}

void PthCanvas::SetPathVisibility(int id, bool visible) {
	for (auto& path : m_paths) {
		if (path.id == id) { path.isVisible = visible; Refresh(); break; }
	}
}

// Loads a .pth file (searching sibling .lay/.spr files for a room backdrop) and auto-fits the viewport.
void PthCanvas::LoadPthFile(const std::filesystem::path& dataPath, const std::filesystem::path& originalPath, const std::filesystem::path& editRoot) {
	ClearCanvas();
	m_editRoot = editRoot;

	std::string baseName = originalPath.stem().string();
	std::filesystem::path tryLay = originalPath.parent_path() / (baseName + ".lay");
	std::filesystem::path trySpr = originalPath.parent_path() / (baseName + ".spr");

	if (std::filesystem::exists(tryLay)) {
		auto frames = GfxDecoder::DecodeInRAM(tryLay);
		if (!frames.empty() && frames[0].IsOk()) { m_defaultBackground = wxBitmap(frames[0]); m_roomWidth = m_defaultBackground.GetWidth(); m_roomHeight = m_defaultBackground.GetHeight(); }
	}
	if (!m_defaultBackground.IsOk() && std::filesystem::exists(trySpr)) {
		auto sprites = SprDecoder::GetGfxPaths(trySpr);
		for (const auto& spr : sprites) {
			std::filesystem::path realGfx = ResolvePath(spr.gfxPath);
			if (std::filesystem::exists(realGfx)) {
				auto frames = GfxDecoder::DecodeInRAM(realGfx);
				if (spr.frameIndex >= 0 && spr.frameIndex < frames.size()) {
					const wxImage& img = frames[spr.frameIndex];
					if (img.IsOk() && img.GetWidth() >= 640 && img.GetHeight() >= 480 && spr.x == 0 && spr.y == 0) {
						m_defaultBackground = wxBitmap(img); m_roomWidth = m_defaultBackground.GetWidth(); m_roomHeight = m_defaultBackground.GetHeight(); break;
					}
				}
			}
		}
	}

	PthScene scene = PthDecoder::Decode(dataPath);
	m_paths = scene.paths;
	m_baseScene = scene;

	if (!m_paths.empty() || m_defaultBackground.IsOk()) {
		m_isLoaded = true;
		m_needsAutoFit = true;
		AutoFit();
	}
}

void PthCanvas::OnSize(wxSizeEvent& event) { if (m_needsAutoFit) AutoFit(); Refresh(); event.Skip(); }

void PthCanvas::OnKeyDown(wxKeyEvent& event) {
	if (event.GetModifiers() == wxMOD_CONTROL && event.GetKeyCode() == 'D') {
		ToggleDummyTest();
	}
	else {
		event.Skip();
	}
}

// Toggles the interactive Myšpulín character scale/walkability preview (Ctrl+D).
void PthCanvas::ToggleDummyTest() {
	m_showDummyTest = !m_showDummyTest;

	if (m_showDummyTest) {
		m_selectedNodes.clear();
		m_drawingContour.clear();

		if (!m_dummySprite.IsOk()) {
			std::filesystem::path dummyPath = ResolvePath("adv/mys_stat.gfx");
			if (std::filesystem::exists(dummyPath)) {
				auto frames = GfxDecoder::DecodeInRAM(dummyPath);
				if (frames.size() > 9 && frames[9].IsOk()) {
					m_dummySprite = wxBitmap(frames[9]);
				}
			}
		}
	}
	else {
		m_dummyPathId = -1;
	}
	Refresh();
}

void PthCanvas::OnMouseWheel(wxMouseEvent& event) {
	float oldZoom = m_zoom;
	if (event.GetWheelRotation() > 0) m_zoom *= 1.1f; else m_zoom *= 0.9f;

	if (m_zoom < 0.1f) m_zoom = 0.1f;
	if (m_zoom > 5.0f) m_zoom = 5.0f;

	float mouseX = (float)event.GetX();
	float mouseY = (float)event.GetY();

	m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
	m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
	Refresh();
}

bool PthCanvas::HasSelectedPolygon() const {
	if (m_selectedNodes.empty()) return false;
	for (const auto& sel : m_selectedNodes) {
		for (const auto& path : m_paths) {
			if (path.id == sel.pathId) {
				if (sel.contourIdx < path.contours.size() && path.contours[sel.contourIdx].size() >= 3) return true;
			}
		}
	}
	return false;
}

// Finalizes the drawn polygon (CCW), NO-GO hole (CW), or line (preserving draw direction),
// clones nearest vertex flags, runs AutoBindPaths(), and pushes an undo command.
void PthCanvas::FinishDrawing() {
	if (m_drawingContour.empty()) return;

	PthScene oldScene = m_baseScene;
	oldScene.paths = m_paths;

	double area = 0;
	for (size_t i = 0; i < m_drawingContour.size(); i++) {
		auto p1 = m_drawingContour[i];
		auto p2 = m_drawingContour[(i + 1) % m_drawingContour.size()];
		area += (p2.m_x - p1.m_x) * (p2.m_y + p1.m_y);
	}
	bool isClockwise = (area <= 0);

	// Walkable floor polygons must be CCW; NO-GO holes must be CW
	if (m_toolMode == 1 && isClockwise) std::reverse(m_drawingContour.begin(), m_drawingContour.end());
	if (m_toolMode == 3 && !isClockwise) std::reverse(m_drawingContour.begin(), m_drawingContour.end());

	if (m_toolMode == 1 || m_toolMode == 3) {
		float minX = 999999, minY = 999999, maxX = -999999;
		for (const auto& pt : m_drawingContour) {
			if (pt.m_x < minX) minX = pt.m_x;
			if (pt.m_y < minY) minY = pt.m_y;
			if (pt.m_x > maxX) maxX = pt.m_x;
		}
		int bestIdx = 0;
		float minDist = 99999999;
		for (size_t i = 0; i < m_drawingContour.size(); i++) {
			float targetX = (m_toolMode == 1) ? minX : maxX;
			float dx = m_drawingContour[i].m_x - targetX;
			float dy = m_drawingContour[i].m_y - minY;
			float dist = (dx * dx) + (dy * dy);
			if (dist < minDist) { minDist = dist; bestIdx = (int)i; }
		}
		if (bestIdx != 0) {
			std::rotate(m_drawingContour.begin(), m_drawingContour.begin() + bestIdx, m_drawingContour.end());
		}
	}

	// Inherit vertex flags from the nearest existing vertex in the scene
	std::vector<std::array<int32_t, 4>> contourFlags;
	for (const auto& pt : m_drawingContour) {
		std::array<int32_t, 4> bestFlags = { 100, 0, 0, 0 };
		float minDist = 999999999.0f;

		for (const auto& path : m_paths) {
			for (size_t c = 0; c < path.contours.size(); c++) {
				if (c >= path.flags.size()) continue;
				for (size_t v = 0; v < path.contours[c].size(); v++) {
					if (v >= path.flags[c].size()) continue;
					float dx = path.contours[c][v].m_x - pt.m_x;
					float dy = path.contours[c][v].m_y - pt.m_y;
					float dist = (dx * dx) + (dy * dy);
					if (dist < minDist) {
						minDist = dist;
						bestFlags = path.flags[c][v];
					}
				}
			}
		}
		contourFlags.push_back(bestFlags);
	}

	if (m_toolMode == 3) {
		PthPath* targetPath = !m_selectedNodes.empty() ? GetPathById(m_selectedNodes[0].pathId) : nullptr;

		if (targetPath) {
			targetPath->contours.push_back(m_drawingContour);
			targetPath->flags.push_back(contourFlags);

			if (targetPath->pathHeader.size() >= 35) {
				targetPath->pathHeader[5] = targetPath->contours.size();
			}
		}
		else {
			wxMessageBox(L"Musíte nejprve vybrat polygon (kliknutím na jeho uzel), do kterého chcete díru přidat!", L"Chyba", wxOK | wxICON_WARNING);
			m_drawingContour.clear();
			m_toolMode = 0;
			Refresh();
			return;
		}
	}
	else {
		PthPath newPath;
		newPath.id = m_paths.empty() ? 0 : (m_paths.back().id + 1);
		newPath.hasSizePrefixes = true;

		newPath.contours.push_back(m_drawingContour);
		newPath.flags.push_back(contourFlags);

		if (!m_paths.empty() && m_paths[0].pathHeader.size() >= 35) {
			newPath.pathHeader = m_paths[0].pathHeader;
			for (int i = 7; i <= 26; i++) newPath.pathHeader[i] = -1;
			for (int i = 27; i <= 31; i++) newPath.pathHeader[i] = 0;
		}

		int pathType = (m_toolMode == 2) ? 1 : 5; // 1 = Line, 5 = Polygon
		newPath.pathHeader[0] = newPath.id + 1;
		newPath.pathHeader[1] = pathType;

		// Clone room scale for new polygons; use safe 1000/1000 defaults for lines
		if (pathType == 5 && !m_baseScene.paths.empty() && m_baseScene.paths[0].pathHeader.size() >= 5) {
			newPath.pathHeader[2] = m_baseScene.paths[0].pathHeader[2];
			newPath.pathHeader[3] = m_baseScene.paths[0].pathHeader[3];
			newPath.pathHeader[4] = m_baseScene.paths[0].pathHeader[4];
		}
		else {
			newPath.pathHeader[2] = 1000;
			newPath.pathHeader[3] = 1000;
			newPath.pathHeader[4] = 50;
		}

		newPath.pathHeader[5] = 1;
		newPath.pathHeader[7] = -1;
		newPath.pathHeader[34] = pathType;

		wxColour colors[] = { wxColour(50, 255, 100), wxColour(50, 255, 255), wxColour(255, 100, 255) };
		newPath.color = colors[newPath.id % 3];
		newPath.isVisible = true;

		m_paths.push_back(newPath);
		AutoBindPaths();
	}

	m_drawingContour.clear();
	m_toolMode = 0;

	m_hasUnsavedChanges = true;
	if (cb_PushHistory) {
		PthScene s = m_baseScene; s.paths = m_paths;
		cb_PushHistory(oldScene, s, "Nakreslen nový tvar");
	}

	if (cb_PathsChanged) cb_PathsChanged();
	Refresh();
}

// Handles dummy-test placement, vertex/contour selection and drag initiation, marquee start, and drawing clicks.
void PthCanvas::OnMouseLeftDown(wxMouseEvent& event) {
	SetFocus();
	if (!m_isLoaded || !m_editMode) return;

	float worldX = (event.GetX() / m_zoom) - m_camX;
	float worldY = (event.GetY() / m_zoom) - m_camY;

	if (m_showDummyTest) {
		auto hit = HitTestPath(worldX, worldY);
		if (hit.first != -1 && hit.second == 0) {
			m_dummyPos = wxPoint2DDouble(worldX, worldY);
			m_dummyPathId = hit.first;
		}
		else {
			m_dummyPathId = -1;
		}
		Refresh();
		return;
	}

	if (m_toolMode == 0) {
		float hitRadius = 10.0f / m_zoom;
		bool hitSomething = false;

		for (auto& path : m_paths) {
			if (!path.isVisible) continue;
			for (size_t c = 0; c < path.contours.size(); ++c) {
				for (size_t p = 0; p < path.contours[c].size(); ++p) {
					if (std::abs(path.contours[c][p].m_x - worldX) <= hitRadius &&
						std::abs(path.contours[c][p].m_y - worldY) <= hitRadius) {

						hitSomething = true;
						PthSelectedNode clickedNode = { path.id, (int)c, (int)p };

						auto it = std::find(m_selectedNodes.begin(), m_selectedNodes.end(), clickedNode);
						if (event.ShiftDown()) {
							if (it == m_selectedNodes.end()) m_selectedNodes.push_back(clickedNode);
						}
						else {
							if (it == m_selectedNodes.end()) {
								m_selectedNodes.clear();
								m_selectedNodes.push_back(clickedNode);
							}
						}

						m_isDraggingNodes = true;
						m_dragStartX = worldX;
						m_dragStartY = worldY;

						PthScene s = m_baseScene; s.paths = m_paths; m_preDragScene = s;
						if (cb_SelectionChanged) cb_SelectionChanged();
						Refresh();
						return;
					}
				}
			}
		}

		if (!hitSomething) {
			auto hit = HitTestPath(worldX, worldY);
			if (hit.first != -1) {
				SelectPathContour(hit.first, hit.second);

				m_isDraggingNodes = true;
				m_dragStartX = worldX;
				m_dragStartY = worldY;
				PthScene s = m_baseScene; s.paths = m_paths; m_preDragScene = s;
				return;
			}

			if (!event.ShiftDown()) m_selectedNodes.clear();
			m_isMarquee = true;
			m_marqueeStart = wxPoint2DDouble(worldX, worldY);
			m_marqueeEnd = m_marqueeStart;
			Refresh();
		}
	}
	else if (m_toolMode > 0) {
		if (m_snapGrid && m_gridSize > 0) {
			worldX = std::round(worldX / m_gridSize) * m_gridSize;
			worldY = std::round(worldY / m_gridSize) * m_gridSize;
		}

		float hitRadius = 10.0f / m_zoom;
		if (!m_drawingContour.empty()) {
			if (std::abs(m_drawingContour[0].m_x - worldX) <= hitRadius &&
				std::abs(m_drawingContour[0].m_y - worldY) <= hitRadius) {

				if ((m_toolMode == 1 || m_toolMode == 3) && m_drawingContour.size() >= 3) {
					FinishDrawing();
					return;
				}
			}
		}

		if ((m_toolMode == 1 || m_toolMode == 2) && m_drawingContour.empty() && m_paths.size() >= MAX_PTH_PATHS) {
			wxMessageBox(
				wxString::Format(L"Dosažen maximální limit enginu (%zu cest v jednom .pth souboru)!", MAX_PTH_PATHS),
				L"Limit enginu", wxOK | wxICON_WARNING);
			m_toolMode = 0;
			Refresh();
			return;
		}

		if (m_drawingContour.size() >= MAX_PTH_NODES_PER_CONTOUR) {
			wxMessageBox(
				wxString::Format(L"Dosažen maximální limit uzlů v jedné kontuře (%zu uzlů)!\nUzavřete tvar kliknutím na první bod.", MAX_PTH_NODES_PER_CONTOUR),
				L"Limit uzlů", wxOK | wxICON_WARNING);
			return;
		}

		m_drawingContour.push_back(wxPoint2DDouble(worldX, worldY));

		if (m_toolMode == 2 && m_drawingContour.size() == 2) {
			FinishDrawing();
		}
		else {
			Refresh();
		}
	}
}

void PthCanvas::OnMouseRightDown(wxMouseEvent& event) {
	if (!m_editMode) return;
	if (m_toolMode > 0 && !m_drawingContour.empty()) {
		m_drawingContour.clear();
		Refresh();
	}
}

// Handles dummy-test dragging (projecting onto lines), cursor updates, camera panning, marquee selection, and node dragging.
void PthCanvas::OnMouseDrag(wxMouseEvent& event) {
	static int lastX = -1, lastY = -1;

	if (m_showDummyTest && event.LeftIsDown()) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;

		auto hit = HitTestPath(worldX, worldY);
		m_dummyPathId = (hit.first != -1 && hit.second == 0) ? hit.first : -1;

		if (m_dummyPathId != -1) {
			PthPath* activePath = GetPathById(m_dummyPathId);
			if (activePath && activePath->pathHeader.size() >= 5) {
				if (activePath->pathHeader[1] == 1 && !activePath->contours.empty() && activePath->contours[0].size() == 2) {
					auto p1 = activePath->contours[0][0];
					auto p2 = activePath->contours[0][1];
					float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);

					if (l2 > 0.0f) {
						float t = std::max(0.0f, std::min(1.0f, static_cast<float>(((worldX - p1.m_x) * (p2.m_x - p1.m_x) + (worldY - p1.m_y) * (p2.m_y - p1.m_y)) / l2)));
						m_dummyPos = wxPoint2DDouble(p1.m_x + t * (p2.m_x - p1.m_x), p1.m_y + t * (p2.m_y - p1.m_y));
						Refresh();
					}
				}
				else if (hit.first != -1) {
					m_dummyPos = wxPoint2DDouble(worldX, worldY);
					Refresh();
				}
			}
		}
		return;
	}

	if (m_editMode && m_toolMode > 0) {
		if (!m_drawingContour.empty() && (m_toolMode == 1 || m_toolMode == 3)) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			float hitRadius = 10.0f / m_zoom;

			if (std::abs(m_drawingContour[0].m_x - worldX) <= hitRadius &&
				std::abs(m_drawingContour[0].m_y - worldY) <= hitRadius) {
				SetCursor(wxCursor(wxCURSOR_HAND));
			}
			else {
				SetCursor(wxCursor(wxCURSOR_CROSS));
			}
		}
		else {
			SetCursor(wxCursor(wxCURSOR_CROSS));
		}
	}
	else if (m_editMode && m_toolMode == 0) {
		SetCursor(wxCursor(wxCURSOR_ARROW));
	}
	else {
		SetCursor(wxCursor(wxCURSOR_DEFAULT));
	}

	if (event.MiddleIsDown() || event.RightIsDown()) {
		if (lastX != -1 && lastY != -1) {
			m_camX += (float)(event.GetX() - lastX) / m_zoom;
			m_camY += (float)(event.GetY() - lastY) / m_zoom;
			Refresh();
		}
	}
	else if (event.LeftIsDown() && m_editMode && m_toolMode == 0) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;

		if (m_isMarquee) {
			m_marqueeEnd = wxPoint2DDouble(worldX, worldY);
			Refresh();
		}
		else if (m_isDraggingNodes) {
			if (m_snapGrid && m_gridSize > 0) {
				worldX = std::round(worldX / m_gridSize) * m_gridSize;
				worldY = std::round(worldY / m_gridSize) * m_gridSize;
			}
			else {
				worldX = std::round(worldX);
				worldY = std::round(worldY);
			}

			float deltaX = worldX - m_dragStartX;
			float deltaY = worldY - m_dragStartY;

			if (deltaX != 0 || deltaY != 0) {
				for (const auto& sel : m_selectedNodes) {
					for (auto& path : m_paths) {
						if (path.id == sel.pathId) {
							path.contours[sel.contourIdx][sel.pointIdx].m_x += deltaX;
							path.contours[sel.contourIdx][sel.pointIdx].m_y += deltaY;
							break;
						}
					}
				}
				m_dragStartX = worldX;
				m_dragStartY = worldY;
				m_hasUnsavedChanges = true;
				Refresh();
			}
		}
	}
	lastX = event.GetX(); lastY = event.GetY();
}

void PthCanvas::OnMouseLeftUp(wxMouseEvent& event) {
	if (m_isDraggingNodes) {
		m_isDraggingNodes = false;

		if (m_hasUnsavedChanges) {
			AutoBindPaths();
			if (cb_PushHistory) {
				PthScene s = m_baseScene; s.paths = m_paths;
				cb_PushHistory(m_preDragScene, s, "Přesun navigačních uzlů");
			}
			if (cb_PathsChanged) cb_PathsChanged();
		}
		if (cb_SelectionChanged) cb_SelectionChanged();
		Refresh();
	}
	else if (m_isMarquee) {
		m_isMarquee = false;

		float minX = std::min(m_marqueeStart.m_x, m_marqueeEnd.m_x);
		float maxX = std::max(m_marqueeStart.m_x, m_marqueeEnd.m_x);
		float minY = std::min(m_marqueeStart.m_y, m_marqueeEnd.m_y);
		float maxY = std::max(m_marqueeStart.m_y, m_marqueeEnd.m_y);

		for (auto& path : m_paths) {
			if (!path.isVisible) continue;
			for (size_t c = 0; c < path.contours.size(); ++c) {
				for (size_t p = 0; p < path.contours[c].size(); ++p) {
					auto pt = path.contours[c][p];
					if (pt.m_x >= minX && pt.m_x <= maxX && pt.m_y >= minY && pt.m_y <= maxY) {
						PthSelectedNode n = { path.id, (int)c, (int)p };
						if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), n) == m_selectedNodes.end()) {
							m_selectedNodes.push_back(n);
						}
					}
				}
			}
		}
		if (cb_SelectionChanged) cb_SelectionChanged();
		Refresh();
	}
}

// Deletes all selected vertices, prunes degenerate contours/paths, compacts dead nav-links, and pushes undo history.
void PthCanvas::DeleteSelectedNode() {
	if (m_selectedNodes.empty()) return;
	PthScene oldScene = m_baseScene; oldScene.paths = m_paths;

	std::sort(m_selectedNodes.begin(), m_selectedNodes.end(), [](const PthSelectedNode& a, const PthSelectedNode& b) {
		if (a.pathId != b.pathId) return a.pathId > b.pathId;
		if (a.contourIdx != b.contourIdx) return a.contourIdx > b.contourIdx;
		return a.pointIdx > b.pointIdx;
		});

	for (const auto& sel : m_selectedNodes) {
		for (auto it = m_paths.begin(); it != m_paths.end(); ++it) {
			if (it->id == sel.pathId) {
				if (sel.contourIdx < it->contours.size() && sel.pointIdx < it->contours[sel.contourIdx].size()) {
					it->contours[sel.contourIdx].erase(it->contours[sel.contourIdx].begin() + sel.pointIdx);
					it->flags[sel.contourIdx].erase(it->flags[sel.contourIdx].begin() + sel.pointIdx);
				}
				break;
			}
		}
	}

	for (auto it = m_paths.begin(); it != m_paths.end(); ) {
		auto cIt = it->contours.begin();
		auto rIt = it->flags.begin();
		while (cIt != it->contours.end()) {
			if (cIt->size() < 2) {
				cIt = it->contours.erase(cIt);
				rIt = it->flags.erase(rIt);
			}
			else {
				++cIt; ++rIt;
			}
		}

		if (it->pathHeader.size() >= 35) {
			it->pathHeader[5] = it->contours.size();
		}

		if (it->contours.empty()) it = m_paths.erase(it);
		else ++it;
	}

	CleanupDeadLinks();

	m_selectedNodes.clear();
	m_hasUnsavedChanges = true;
	if (cb_PushHistory) {
		PthScene newScene = m_baseScene; newScene.paths = m_paths;
		cb_PushHistory(oldScene, newScene, "Smazán výběr uzlů");
	}

	if (cb_PathsChanged) cb_PathsChanged();
	Refresh();
}

// Renders the room backdrop, optional grid, walkable polygons/lines, NO-GO holes, vertex handles,
// active drawing preview, marquee box, and the scaled Myšpulín dummy sprite.
void PthCanvas::OnPaint(wxPaintEvent& event) {
	wxPaintDC dc(this);
	wxSize size = GetClientSize();

	bool isDark = wxSystemSettings::GetAppearance().IsDark();
	dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

	if (!m_isLoaded) {
		dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
		wxString msg = L"Zvolte .pth soubor k zobrazení cest";
		wxSize textSize = dc.GetTextExtent(msg);
		dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
		return;
	}

	auto gc = CreateGpuContext(dc);
	if (!gc) return;

	gc->Scale(m_zoom, m_zoom);
	gc->Translate(m_camX, m_camY);

	// 1. Backdrop
	if (m_useWhiteBackground) {
		gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
		gc->SetPen(*wxTRANSPARENT_PEN);
		gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
	}
	else if (m_customBackground.IsOk()) gc->DrawBitmap(m_customBackground, 0, 0, m_customBackground.GetWidth(), m_customBackground.GetHeight());
	else if (m_defaultBackground.IsOk()) gc->DrawBitmap(m_defaultBackground, 0, 0, m_defaultBackground.GetWidth(), m_defaultBackground.GetHeight());
	else {
		gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH));
		gc->SetBrush(*wxTRANSPARENT_BRUSH);
		gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
	}

	// 2. Optional alignment grid (solid lines batched into a single GPU path)
	if (m_showGrid && m_gridSize > 0) {
		gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
		wxGraphicsPath gridPath = gc->CreatePath();
		for (float x = 0; x <= m_roomWidth; x += m_gridSize) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, m_roomHeight); }
		for (float y = 0; y <= m_roomHeight; y += m_gridSize) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(m_roomWidth, y); }
		gc->StrokePath(gridPath);
	}

	std::vector<wxPoint2DDouble> drawnLabels;

	// 3. Walkable paths, NO-GO holes, and vertex handles
	for (const auto& path : m_paths) {
		if (!path.isVisible || path.contours.empty()) continue;

		bool isPathSelected = (!m_isDraggingNodes && m_drawingContour.empty() && GetSelectedPathId() == path.id);
		bool isMainSelected = (isPathSelected && GetSelectedContourIdx() == 0);

		if (isMainSelected) {
			gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 255), 4, wxPENSTYLE_LONG_DASH));
			gc->SetBrush(wxBrush(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 128)));
		}
		else {
			gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 255), 3, wxPENSTYLE_LONG_DASH));
			gc->SetBrush(wxBrush(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 60)));
		}

		wxGraphicsPath gpath = gc->CreatePath();

		for (const auto& contour : path.contours) {
			if (contour.size() > 2) {
				gpath.MoveToPoint(contour[0]);
				for (size_t p = 1; p < contour.size(); ++p) gpath.AddLineToPoint(contour[p]);
				gpath.CloseSubpath();
			}
			else if (contour.size() == 2) {
				if (isMainSelected) gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 255), 6, wxPENSTYLE_LONG_DASH));
				else gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 255), 4, wxPENSTYLE_LONG_DASH));
				gc->StrokeLine(contour[0].m_x, contour[0].m_y, contour[1].m_x, contour[1].m_y);
			}
		}

		gc->FillPath(gpath, wxODDEVEN_RULE);
		gc->StrokePath(gpath);

		// Render NO-GO hole contours in red
		for (size_t cIdx = 1; cIdx < path.contours.size(); cIdx++) {
			const auto& contour = path.contours[cIdx];
			if (contour.size() > 2) {
				wxGraphicsPath holePath = gc->CreatePath();
				holePath.MoveToPoint(contour[0]);
				for (size_t i = 1; i < contour.size(); ++i) holePath.AddLineToPoint(contour[i]);
				holePath.CloseSubpath();

				bool isHoleSelected = (isPathSelected && GetSelectedContourIdx() == cIdx);

				if (isHoleSelected) {
					gc->SetBrush(wxBrush(wxColour(255, 0, 0, 90), wxBRUSHSTYLE_SOLID));
					gc->SetPen(wxPen(wxColour(255, 50, 50, 255), 2, wxPENSTYLE_SOLID));
				}
				else {
					gc->SetBrush(wxBrush(wxColour(255, 0, 0, 40), wxBRUSHSTYLE_SOLID));
					gc->SetPen(wxPen(wxColour(255, 50, 50, 160), 1, wxPENSTYLE_SOLID));
				}

				gc->FillPath(holePath);
				gc->StrokePath(holePath);
			}
		}

		gc->SetBrush(wxBrush(path.color));
		gc->SetPen(*wxTRANSPARENT_PEN);

		int displayId = (!path.pathHeader.empty()) ? path.pathHeader[0] : (path.id + 1);
		int contourIdx = 0;
		for (const auto& contour : path.contours) {
			for (size_t i = 0; i < contour.size(); ++i) {
				PthSelectedNode chkNode = { path.id, contourIdx, (int)i };
				if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), chkNode) != m_selectedNodes.end()) {
					gc->SetBrush(wxBrush(wxColour(255, 255, 0)));
				}
				else {
					gc->SetBrush(wxBrush(path.color));
				}

				gc->DrawRectangle(contour[i].m_x - 5, contour[i].m_y - 5, 10, 10);

				int overlap = 0;
				for (const auto& dl : drawnLabels) if (std::abs(dl.m_x - contour[i].m_x) < 15.0 && std::abs(dl.m_y - contour[i].m_y) < 15.0) overlap++;
				drawnLabels.push_back(contour[i]);

				gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
				gc->DrawText(wxString::Format("P%d.%d-%d", displayId, contourIdx, (int)i), contour[i].m_x + 6, contour[i].m_y + 6 + (overlap * 12));
			}
			contourIdx++;
		}
	}

	// 4. Active drawing contour preview
	if (!m_drawingContour.empty()) {
		wxColour drawColor = wxColour(50, 255, 100);
		if (m_toolMode == 2) drawColor = wxColour(50, 150, 255);
		if (m_toolMode == 3) drawColor = wxColour(255, 50, 50);

		gc->SetPen(wxPen(drawColor, 3, wxPENSTYLE_DOT));

		wxGraphicsPath drawPath = gc->CreatePath();
		drawPath.MoveToPoint(m_drawingContour[0]);
		for (size_t i = 1; i < m_drawingContour.size(); ++i) {
			drawPath.AddLineToPoint(m_drawingContour[i]);
		}

		if ((m_toolMode == 1 || m_toolMode == 3) && m_drawingContour.size() >= 3) {
			if (m_toolMode == 3) {
				gc->SetBrush(wxBrush(wxColour(255, 50, 50, 180), wxBRUSHSTYLE_BDIAGONAL_HATCH));
			}
			else {
				gc->SetBrush(wxBrush(wxColour(drawColor.Red(), drawColor.Green(), drawColor.Blue(), 60)));
			}
			gc->FillPath(drawPath);
		}
		else {
			gc->SetBrush(*wxTRANSPARENT_BRUSH);
		}

		gc->StrokePath(drawPath);

		gc->SetBrush(wxBrush(drawColor));
		gc->SetPen(*wxTRANSPARENT_PEN);
		for (size_t i = 0; i < m_drawingContour.size(); ++i) {
			gc->DrawEllipse(m_drawingContour[i].m_x - 4, m_drawingContour[i].m_y - 4, 8, 8);
		}
	}

	// 5. Marquee selection box
	if (m_isMarquee) {
		gc->SetPen(wxPen(wxColour(150, 150, 255, 200), 2, wxPENSTYLE_SHORT_DASH));
		gc->SetBrush(wxBrush(wxColour(100, 100, 255, 50)));
		float x = std::min(m_marqueeStart.m_x, m_marqueeEnd.m_x);
		float y = std::min(m_marqueeStart.m_y, m_marqueeEnd.m_y);
		float w = std::abs(m_marqueeStart.m_x - m_marqueeEnd.m_x);
		float h = std::abs(m_marqueeStart.m_y - m_marqueeEnd.m_y);
		gc->DrawRectangle(x, y, w, h);
	}

	// 6. Scaled Myšpulín dummy sprite (interpolated between Scale Far/Top and Scale Near/Bottom)
	if (m_showDummyTest && m_dummySprite.IsOk() && m_dummyPathId != -1) {
		PthPath* path = GetPathById(m_dummyPathId);

		if (path && path->pathHeader.size() >= 5) {
			float ptX = m_dummyPos.m_x;
			float ptY = m_dummyPos.m_y;

			float scaleFar = path->pathHeader[2] / 1000.0f;
			float scaleNear = path->pathHeader[3] / 1000.0f;
			float currentScale = scaleFar;

			if (path->pathHeader[1] == 1 && !path->contours.empty() && path->contours[0].size() == 2) {
				float y0 = path->contours[0][0].m_y;
				float y1 = path->contours[0][1].m_y;
				if (y1 != y0) {
					float t = (ptY - y0) / (y1 - y0);
					t = std::max(0.0f, std::min(1.0f, t));
					currentScale = scaleFar + t * (scaleNear - scaleFar);
				}
			}
			else {
				float minY = 999999, maxY = -999999;
				for (const auto& c : path->contours) {
					for (const auto& p : c) {
						if (p.m_y < minY) minY = p.m_y;
						if (p.m_y > maxY) maxY = p.m_y;
					}
				}
				if (maxY > minY) {
					float t = (ptY - minY) / (maxY - minY);
					t = std::max(0.0f, std::min(1.0f, t));
					currentScale = scaleFar + t * (scaleNear - scaleFar);
				}
			}

			double imgW = m_dummySprite.GetWidth() * currentScale;
			double imgH = m_dummySprite.GetHeight() * currentScale;

			gc->DrawBitmap(m_dummySprite, ptX - (imgW / 2.0), ptY - imgH, imgW, imgH);
			gc->SetPen(wxPen(wxColour(255, 0, 0), 2));
			gc->StrokeLine(ptX - 10, ptY, ptX + 10, ptY);
			gc->StrokeLine(ptX, ptY - 10, ptX, ptY + 10);
		}
	}

	if (m_isMarquee) {
		gc.reset();
		dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
		dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
		dc.DrawText(wxString::Format("Načteno %d cest.", (int)m_paths.size()), 10, 10);
	}
}

// Hit-tests lines first, then polygons (and their NO-GO holes) in reverse draw order; returns {pathId, contourIdx} or {-1, -1}.
std::pair<int, int> PthCanvas::HitTestPath(float x, float y) const {
	float hitThreshold = 10.0f / m_zoom;
	float hitThresholdSq = hitThreshold * hitThreshold;

	// 1. Check line paths
	for (auto it = m_paths.rbegin(); it != m_paths.rend(); ++it) {
		if (!it->isVisible || it->pathHeader.empty()) continue;
		if (it->pathHeader[1] == 1 && !it->contours.empty()) {
			for (const auto& contour : it->contours) {
				if (contour.size() < 2) continue;
				for (size_t i = 0; i < contour.size() - 1; ++i) {
					auto p1 = contour[i]; auto p2 = contour[i + 1];
					float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
					if (l2 == 0.0) continue;
					float t = std::max(0.0f, std::min(1.0f, static_cast<float>(((x - p1.m_x) * (p2.m_x - p1.m_x) + (y - p1.m_y) * (p2.m_y - p1.m_y)) / l2)));
					float projX = p1.m_x + t * (p2.m_x - p1.m_x); float projY = p1.m_y + t * (p2.m_y - p1.m_y);
					float dist2 = (x - projX) * (x - projX) + (y - projY) * (y - projY);
					if (dist2 < hitThresholdSq) return { it->id, 0 };
				}
			}
		}
	}

	// 2. Check polygon paths and their NO-GO hole contours
	for (auto it = m_paths.rbegin(); it != m_paths.rend(); ++it) {
		if (!it->isVisible || it->pathHeader.empty()) continue;
		if (it->pathHeader[1] != 1 && !it->contours.empty()) {
			bool insideMain = false;
			const auto& mainContour = it->contours[0];
			for (size_t i = 0, j = mainContour.size() - 1; i < mainContour.size(); j = i++) {
				if (((mainContour[i].m_y > y) != (mainContour[j].m_y > y)) &&
					(x < (mainContour[j].m_x - mainContour[i].m_x) * (y - mainContour[i].m_y) / (mainContour[j].m_y - mainContour[i].m_y) + mainContour[i].m_x)) {
					insideMain = !insideMain;
				}
			}

			// Fallback: allow clicking directly on the polygon perimeter
			if (!insideMain) {
				for (size_t i = 0, j = mainContour.size() - 1; i < mainContour.size(); j = i++) {
					auto p1 = mainContour[j]; auto p2 = mainContour[i];
					float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
					if (l2 == 0.0) continue;
					float t = std::max(0.0f, std::min(1.0f, static_cast<float>(((x - p1.m_x) * (p2.m_x - p1.m_x) + (y - p1.m_y) * (p2.m_y - p1.m_y)) / l2)));
					float projX = p1.m_x + t * (p2.m_x - p1.m_x); float projY = p1.m_y + t * (p2.m_y - p1.m_y);
					if ((x - projX) * (x - projX) + (y - projY) * (y - projY) < hitThresholdSq) {
						insideMain = true; break;
					}
				}
			}

			if (insideMain) {
				for (size_t c = 1; c < it->contours.size(); ++c) {
					bool insideHole = false;
					const auto& holeContour = it->contours[c];
					for (size_t i = 0, j = holeContour.size() - 1; i < holeContour.size(); j = i++) {
						if (((holeContour[i].m_y > y) != (holeContour[j].m_y > y)) &&
							(x < (holeContour[j].m_x - holeContour[i].m_x) * (y - holeContour[i].m_y) / (holeContour[j].m_y - holeContour[i].m_y) + holeContour[i].m_x)) {
							insideHole = !insideHole;
						}
					}

					if (!insideHole) {
						for (size_t i = 0, j = holeContour.size() - 1; i < holeContour.size(); j = i++) {
							auto p1 = holeContour[j]; auto p2 = holeContour[i];
							float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
							if (l2 == 0.0) continue;
							float t = std::max(0.0f, std::min(1.0f, static_cast<float>(((x - p1.m_x) * (p2.m_x - p1.m_x) + (y - p1.m_y) * (p2.m_y - p1.m_y)) / l2)));
							float projX = p1.m_x + t * (p2.m_x - p1.m_x); float projY = p1.m_y + t * (p2.m_y - p1.m_y);
							if ((x - projX) * (x - projX) + (y - projY) * (y - projY) < hitThresholdSq) {
								insideHole = true; break;
							}
						}
					}
					if (insideHole) return { it->id, (int)c };
				}
				return { it->id, 0 };
			}
		}
	}
	return { -1, -1 };
}

int PthCanvas::GetSelectedPathId() const {
	if (m_selectedNodes.empty()) return -1;
	return m_selectedNodes[0].pathId;
}

int PthCanvas::GetSelectedContourIdx() const {
	if (m_selectedNodes.empty()) return -1;
	return m_selectedNodes[0].contourIdx;
}

void PthCanvas::SelectPathContour(int pathId, int contourIdx) {
	m_selectedNodes.clear();
	for (size_t c = 0; c < m_paths.size(); ++c) {
		if (m_paths[c].id == pathId) {
			if (contourIdx < m_paths[c].contours.size()) {
				for (size_t p = 0; p < m_paths[c].contours[contourIdx].size(); p++) {
					m_selectedNodes.push_back({ pathId, contourIdx, (int)p });
				}
			}
			break;
		}
	}
	if (cb_SelectionChanged) cb_SelectionChanged();
	Refresh();
}

void PthCanvas::SelectPath(int pathId) {
	m_selectedNodes.clear();
	for (size_t c = 0; c < m_paths.size(); ++c) {
		if (m_paths[c].id == pathId && !m_paths[c].contours.empty()) {
			m_selectedNodes.push_back({ pathId, 0, 0 });
			break;
		}
	}
	if (cb_SelectionChanged) cb_SelectionChanged();
	Refresh();
}

static void AddLinkIfMissing(PthPath& src, int targetRealId, int flagVal) {
	if (src.pathHeader.size() < 35) return;

	// Never overwrite an existing link (protects manual SpinCtrl edits)
	for (int i = 0; i < 20; ++i) {
		if (src.pathHeader[7 + i] == targetRealId) return;
	}

	for (int i = 0; i < 20; ++i) {
		if (src.pathHeader[7 + i] == -1) {
			src.pathHeader[7 + i] = targetRealId;
			int intIdx = 27 + (i / 4);
			int byteOffset = (i % 4) * 8;
			src.pathHeader[intIdx] &= ~(0xFFU << byteOffset);
			src.pathHeader[intIdx] |= ((static_cast<uint32_t>(flagVal) & 0xFFU) << byteOffset);
			return;
		}
	}
}

static bool PointInContour(const std::vector<wxPoint2DDouble>& contour, const wxPoint2DDouble& pt) {
	bool inside = false;
	for (size_t i = 0, j = contour.size() - 1; i < contour.size(); j = i++) {
		if (((contour[i].m_y > pt.m_y) != (contour[j].m_y > pt.m_y)) &&
			(pt.m_x < (contour[j].m_x - contour[i].m_x) * (pt.m_y - contour[i].m_y) / (contour[j].m_y - contour[i].m_y) + contour[i].m_x)) {
			inside = !inside;
		}
	}
	return inside;
}

static float DistToSegmentSq(const wxPoint2DDouble& pt, const wxPoint2DDouble& p1, const wxPoint2DDouble& p2) {
	float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
	if (l2 == 0.0f) return (pt.m_x - p1.m_x) * (pt.m_x - p1.m_x) + (pt.m_y - p1.m_y) * (pt.m_y - p1.m_y);
	float t = std::clamp(static_cast<float>(((pt.m_x - p1.m_x) * (p2.m_x - p1.m_x) + (pt.m_y - p1.m_y) * (p2.m_y - p1.m_y)) / l2), 0.0f, 1.0f);
	float px = p1.m_x + t * (p2.m_x - p1.m_x);
	float py = p1.m_y + t * (p2.m_y - p1.m_y);
	return (pt.m_x - px) * (pt.m_x - px) + (pt.m_y - py) * (pt.m_y - py);
}

bool PthCanvas::PointInsidePolygonWalkable(const PthPath& poly, const wxPoint2DDouble& pt, float edgeTolerance) const {
	if (poly.contours.empty() || poly.contours[0].size() < 3) return false;

	const auto& mainC = poly.contours[0];
	bool insideMain = PointInContour(mainC, pt);

	if (!insideMain) {
		float tolSq = edgeTolerance * edgeTolerance;
		for (size_t i = 0, j = mainC.size() - 1; i < mainC.size(); j = i++) {
			if (DistToSegmentSq(pt, mainC[j], mainC[i]) <= tolSq) {
				insideMain = true;
				break;
			}
		}
	}
	if (!insideMain) return false;

	for (size_t c = 1; c < poly.contours.size(); ++c) {
		if (poly.contours[c].size() >= 3 && PointInContour(poly.contours[c], pt)) {
			return false;
		}
	}
	return true;
}

// Automatically creates bidirectional nav-links between touching line endpoints and walkable polygons.
void PthCanvas::AutoBindPaths() {
	if (!m_autoBind) return;
	constexpr float SNAP_TOLERANCE = 12.0f;
	constexpr float SNAP_TOL_SQ = SNAP_TOLERANCE * SNAP_TOLERANCE;

	for (size_t i = 0; i < m_paths.size(); ++i) {
		auto& A = m_paths[i];
		if (A.contours.empty() || A.pathHeader.size() < 35) continue;
		bool aIsLine = (A.contours[0].size() == 2);
		int idA = A.pathHeader[0];

		for (size_t j = i + 1; j < m_paths.size(); ++j) {
			auto& B = m_paths[j];
			if (B.contours.empty() || B.pathHeader.size() < 35) continue;
			bool bIsLine = (B.contours[0].size() == 2);
			int idB = B.pathHeader[0];

			// Case 1: Line <-> Line
			if (aIsLine && bIsLine) {
				for (int endA = 0; endA < 2; ++endA) {
					for (int endB = 0; endB < 2; ++endB) {
						float dx = A.contours[0][endA].m_x - B.contours[0][endB].m_x;
						float dy = A.contours[0][endA].m_y - B.contours[0][endB].m_y;
						if ((dx * dx + dy * dy) <= SNAP_TOL_SQ) {
							int flagAB = (endA == 0 ? 1 : 0) | (endB == 0 ? 2 : 0);
							int flagBA = (endB == 0 ? 1 : 0) | (endA == 0 ? 2 : 0);
							AddLinkIfMissing(A, idB, flagAB);
							AddLinkIfMissing(B, idA, flagBA);
						}
					}
				}
			}
			// Case 2: Line A <-> Polygon B
			else if (aIsLine && !bIsLine) {
				for (int endA = 0; endA < 2; ++endA) {
					if (PointInsidePolygonWalkable(B, A.contours[0][endA], SNAP_TOLERANCE)) {
						int flagAB = (endA == 0 ? 1 : 0);
						int flagBA = (endA == 0 ? 2 : 0);
						AddLinkIfMissing(A, idB, flagAB);
						AddLinkIfMissing(B, idA, flagBA);
					}
				}
			}
			// Case 3: Polygon A <-> Line B
			else if (!aIsLine && bIsLine) {
				for (int endB = 0; endB < 2; ++endB) {
					if (PointInsidePolygonWalkable(A, B.contours[0][endB], SNAP_TOLERANCE)) {
						int flagAB = (endB == 0 ? 2 : 0);
						int flagBA = (endB == 0 ? 1 : 0);
						AddLinkIfMissing(A, idB, flagAB);
						AddLinkIfMissing(B, idA, flagBA);
					}
				}
			}
		}
	}
}

// Removes nav-links pointing to deleted path IDs and compacts remaining links so no -1 gaps remain.
void PthCanvas::CleanupDeadLinks() {
	auto existsId = [this](int realId) {
		for (const auto& p : m_paths) {
			if (!p.pathHeader.empty() && p.pathHeader[0] == realId) return true;
		}
		return false;
		};

	for (auto& p : m_paths) {
		if (p.pathHeader.size() < 35) continue;

		std::vector<std::pair<int, int>> kept;
		for (int i = 0; i < 20; ++i) {
			int targetId = p.pathHeader[7 + i];
			if (targetId != -1 && existsId(targetId)) {
				int intIdx = 27 + (i / 4);
				int byteOffset = (i % 4) * 8;
				int flagVal = (p.pathHeader[intIdx] >> byteOffset) & 0xFF;
				kept.push_back({ targetId, flagVal });
			}
		}

		for (int i = 0; i < 20; ++i) p.pathHeader[7 + i] = -1;
		for (int i = 27; i <= 31; ++i) p.pathHeader[i] = 0;

		for (size_t i = 0; i < kept.size(); ++i) {
			p.pathHeader[7 + i] = kept[i].first;
			int intIdx = 27 + (i / 4);
			int byteOffset = (i % 4) * 8;
			p.pathHeader[intIdx] |= ((static_cast<uint32_t>(kept[i].second) & 0xFFU) << byteOffset);
		}
	}
}