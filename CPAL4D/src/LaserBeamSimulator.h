#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <map>
#include <vector>
#include <queue>
#include <set>
#include <tuple>

/// Simulates and renders 2D grid-based laser beam propagation (emitters, lenses, mirrors,
/// colorizers, receivers, and obstacles) for the Laser and Soko minigames.
namespace LaserBeamSimulator {

    // Ray directions: 0 = Right (+X), 1 = Down (+Y), 2 = Left (-X), 3 = Up (-Y)
    // Port bitmasks matching ONTOPPARAM in soko.ini and laser.ini
    constexpr int PORT_TOP = 1;
    constexpr int PORT_LEFT = 2;
    constexpr int PORT_BOTTOM = 4;
    constexpr int PORT_RIGHT = 8;

    /// Converts an incoming ray direction (0..3) into the cell edge bit it enters through.
    inline int EntrySideBit(int dir) {
        if (dir == 0) return PORT_LEFT;   // Moving right -> enters from left
        if (dir == 1) return PORT_TOP;    // Moving down  -> enters from top
        if (dir == 2) return PORT_RIGHT;  // Moving left  -> enters from right
        return PORT_BOTTOM;               // Moving up    -> enters from bottom
    }

    /// Converts an outgoing cell edge bit into the corresponding ray direction (0..3).
    inline int ExitSideBitToDir(int sideBit) {
        if (sideBit == PORT_RIGHT)  return 0;
        if (sideBit == PORT_BOTTOM) return 1;
        if (sideBit == PORT_LEFT)   return 2;
        return 3;
    }

    /// Returns the open port bitmask for a lens tile (IDs 26..34) according to ONTOPPARAM.
    inline int GetLensPortMask(int tileId) {
        switch (tileId) {
        case 26: return PORT_BOTTOM | PORT_RIGHT;                         // 12: Bottom <-> Right
        case 27: return PORT_BOTTOM | PORT_LEFT | PORT_RIGHT;             // 14: T-junction Bottom / Left / Right
        case 28: return PORT_BOTTOM | PORT_TOP | PORT_RIGHT;              // 13: T-junction Bottom / Top / Right
        case 29: return PORT_TOP | PORT_LEFT | PORT_RIGHT;                // 11: T-junction Top / Left / Right
        case 30: return PORT_TOP | PORT_LEFT | PORT_BOTTOM | PORT_RIGHT;  // 15: 4-way cross
        case 31: return PORT_TOP | PORT_RIGHT;                            // 9:  Top <-> Right
        case 32: return PORT_TOP | PORT_LEFT;                             // 3:  Top <-> Left
        case 33: return PORT_LEFT | PORT_BOTTOM;                          // 6:  Left <-> Bottom
        case 34: return PORT_BOTTOM | PORT_TOP | PORT_LEFT;               // 7:  T-junction Bottom / Top / Left
        default: return 0;
        }
    }

    /// Returns the reflective port bitmask for a mirror tile (IDs 39..42) according to ONTOPPARAM.
    inline int GetMirrorPortMask(int tileId) {
        switch (tileId) {
        case 39: return PORT_BOTTOM | PORT_RIGHT; // 12: Bottom <-> Right (bend sprite +2)
        case 40: return PORT_BOTTOM | PORT_LEFT;  // 6:  Bottom <-> Left  (bend sprite +3)
        case 41: return PORT_TOP | PORT_RIGHT;    // 9:  Top <-> Right    (bend sprite +4)
        case 42: return PORT_TOP | PORT_LEFT;     // 3:  Top <-> Left     (bend sprite +5)
        default: return 0;
        }
    }

    /// Checks whether a tile ID is a laser emitter and outputs its emission direction and color ID (0=White, 1=Red, 2=Blue, 3=Green).
    inline bool IsEmitterTile(int tileId, int& outDir, int& outColor) {
        // White: 35=Right, 36=Left, 37=Bottom, 38=Top
        if (tileId >= 35 && tileId <= 38) {
            outColor = 0;
            int rem = tileId - 35;
            outDir = (rem == 0) ? 0 : (rem == 1 ? 2 : (rem == 2 ? 1 : 3));
            return true;
        }
        // Red: 133=Right, 134=Left, 135=Bottom, 136=Top
        if (tileId >= 133 && tileId <= 136) {
            outColor = 1;
            int rem = tileId - 133;
            outDir = (rem == 0) ? 0 : (rem == 1 ? 2 : (rem == 2 ? 1 : 3));
            return true;
        }
        // Blue: 137=Right, 138=Left, 139=Bottom, 140=Top
        if (tileId >= 137 && tileId <= 140) {
            outColor = 2;
            int rem = tileId - 137;
            outDir = (rem == 0) ? 0 : (rem == 1 ? 2 : (rem == 2 ? 1 : 3));
            return true;
        }
        // Green: 141=Right, 142=Left, 143=Bottom, 144=Top
        if (tileId >= 141 && tileId <= 144) {
            outColor = 3;
            int rem = tileId - 141;
            outDir = (rem == 0) ? 0 : (rem == 1 ? 2 : (rem == 2 ? 1 : 3));
            return true;
        }
        return false;
    }

    /// Draws a single centered beam sprite for the given color and shape offset (0=H, 1=V, 2..5=bends).
    inline void DrawBeamSprite(
        wxGraphicsContext* gc,
        const std::vector<wxBitmap>& beamBmps,
        int colorId,
        int shapeOffset,
        int cellX,
        int cellY,
        int tileSize)
    {
        int frameId = colorId * 6 + shapeOffset;
        float px = (float)(cellX * tileSize);
        float py = (float)(cellY * tileSize);

        if (frameId >= 0 && frameId < (int)beamBmps.size() && beamBmps[frameId].IsOk()) {
            float bw = (float)beamBmps[frameId].GetWidth();
            float bh = (float)beamBmps[frameId].GetHeight();
            float drawX = px + (tileSize - bw) * 0.5f;
            float drawY = py + (tileSize - bh) * 0.5f;
            gc->DrawBitmap(beamBmps[frameId], drawX, drawY, bw, bh);
        }
    }

    /// Traces all laser beams from every emitter in the level using BFS and renders their sprites.
    inline void DrawBeams(
        wxGraphicsContext* gc,
        const std::map<int, std::string>& lines,
        const std::map<int, std::string>& ontop,
        const std::vector<int>& ontopMap,
        const std::vector<wxBitmap>& beamBmps,
        int tileSize,
        bool isSoko,
        int gfxWall0,
        int gfxWall1)
    {
        if (beamBmps.empty()) return;

        auto getOntopTileId = [&](int x, int y, int& outRawId) -> int {
            outRawId = -1;
            auto it = ontop.find(y);
            if (it == ontop.end() || x < 0 || x >= (int)it->second.length()) return -1;
            char c = it->second[x];
            if (c <= '0') return -1;
            int rawId = (c == '~' || c == ';') ? 10 : (c - '1');
            outRawId = rawId;
            if (rawId >= 0 && rawId < (int)ontopMap.size()) return ontopMap[rawId];
            return -1;
            };

        auto isGroundPassableForLaser = [&](int x, int y) -> bool {
            auto it = lines.find(y);
            if (it == lines.end() || x < 0 || x >= (int)it->second.length()) return false;
            char c = it->second[x];
            if (c == '0' || c == ' ') return false;
            if (c == '1' || (unsigned char)c < '0') return true;

            if (isSoko) {
                int tid = (c == '~') ? gfxWall1 : (c - '2') + gfxWall0;
                return (tid >= 0 && tid <= 27) || (tid >= 50 && tid <= 53);
            }
            else {
                if (c >= '=' && c <= '@') return true;
                return (c == '1');
            }
            };

        struct RayState {
            int x;
            int y;
            int dir;     // 0=R, 1=D, 2=L, 3=U
            int color;   // 0=White, 1=Red, 2=Blue, 3=Green
        };

        std::queue<RayState> rayQueue;
        std::set<std::tuple<int, int, int, int>> visitedRays;

        const int dx[4] = { 1, 0, -1, 0 };
        const int dy[4] = { 0, 1, 0, -1 };

        // 1. Seed rays from all emitters (beam starts in the adjacent cell, not inside the emitter)
        for (const auto& [y, rowStr] : ontop) {
            for (int x = 0; x < (int)rowStr.length(); ++x) {
                int rawId = -1;
                int tid = getOntopTileId(x, y, rawId);
                int emitDir = 0, emitColor = 0;
                if (tid >= 0 && IsEmitterTile(tid, emitDir, emitColor)) {
                    int nx = x + dx[emitDir];
                    int ny = y + dy[emitDir];
                    if (nx >= 0 && nx < 100 && ny >= 0 && ny < 80) {
                        auto key = std::make_tuple(nx, ny, emitDir, emitColor);
                        if (!visitedRays.count(key)) {
                            visitedRays.insert(key);
                            rayQueue.push({ nx, ny, emitDir, emitColor });
                        }
                    }
                }
            }
        }

        // 2. Ray propagation loop (capped to prevent infinite cycles)
        int safetySteps = 0;
        while (!rayQueue.empty() && safetySteps < 6000) {
            RayState ray = rayQueue.front();
            rayQueue.pop();
            safetySteps++;

            if (ray.x < 0 || ray.x >= 100 || ray.y < 0 || ray.y >= 80) continue;
            if (!isGroundPassableForLaser(ray.x, ray.y)) continue;

            int rawId = -1;
            int tid = getOntopTileId(ray.x, ray.y, rawId);
            int inBit = EntrySideBit(ray.dir);
            int straightShape = (ray.dir == 0 || ray.dir == 2) ? 0 : 1;

            // Lenses (frames 26..34): split/redirect through open ports; blocked sides stop the beam
            if (tid >= 26 && tid <= 34) {
                int mask = GetLensPortMask(tid);
                if ((mask & inBit) == 0) {
                    continue;
                }

                for (int bit : { PORT_TOP, PORT_LEFT, PORT_BOTTOM, PORT_RIGHT }) {
                    if (bit == inBit) continue;
                    if (mask & bit) {
                        int newDir = ExitSideBitToDir(bit);
                        int nx = ray.x + dx[newDir];
                        int ny = ray.y + dy[newDir];
                        auto key = std::make_tuple(nx, ny, newDir, ray.color);
                        if (!visitedRays.count(key)) {
                            visitedRays.insert(key);
                            rayQueue.push({ nx, ny, newDir, ray.color });
                        }
                    }
                }
                continue;
            }

            // Mirrors (frames 39..42): reflect and draw bent beam over the mirror; back side stops the beam
            if (tid >= 39 && tid <= 42) {
                int mask = GetMirrorPortMask(tid);
                if ((mask & inBit) == 0) {
                    continue;
                }

                int bendShape = (tid - 39) + 2; // 2=Right-Bottom, 3=Left-Bottom, 4=Top-Right, 5=Top-Left
                DrawBeamSprite(gc, beamBmps, ray.color, bendShape, ray.x, ray.y, tileSize);

                int reflectedBit = mask ^ inBit;
                int newDir = ExitSideBitToDir(reflectedBit);
                int nx = ray.x + dx[newDir];
                int ny = ray.y + dy[newDir];
                auto key = std::make_tuple(nx, ny, newDir, ray.color);
                if (!visitedRays.count(key)) {
                    visitedRays.insert(key);
                    rayQueue.push({ nx, ny, newDir, ray.color });
                }
                continue;
            }

            // Colorizers (frames 43..78): recolor aligned beams without drawing over the colorizer tile
            if (tid >= 43 && tid <= 78) {
                bool isHorizBeam = (ray.dir == 0 || ray.dir == 2);
                bool isVertBeam = (ray.dir == 1 || ray.dir == 3);
                int newColor = ray.color;

                if (tid >= 43 && tid <= 48 && isHorizBeam) newColor = 1;      // Red horizontal
                else if (tid >= 49 && tid <= 54 && isVertBeam) newColor = 1;  // Red vertical
                else if (tid >= 55 && tid <= 60 && isHorizBeam) newColor = 2; // Blue horizontal
                else if (tid >= 61 && tid <= 66 && isVertBeam) newColor = 2;  // Blue vertical
                else if (tid >= 67 && tid <= 72 && isHorizBeam) newColor = 3; // Green horizontal
                else if (tid >= 73 && tid <= 78 && isVertBeam) newColor = 3;  // Green vertical
                else {
                    continue; // Perpendicular hit against the side of the colorizer
                }

                int nx = ray.x + dx[ray.dir];
                int ny = ray.y + dy[ray.dir];
                auto key = std::make_tuple(nx, ny, ray.dir, newColor);
                if (!visitedRays.count(key)) {
                    visitedRays.insert(key);
                    rayQueue.push({ nx, ny, ray.dir, newColor });
                }
                continue;
            }

            // Receivers (frames 2..25): terminate the beam on impact
            if (tid >= 2 && tid <= 25) {
                continue;
            }

            // Solid obstacles (crate 127, closed doors 79..126, emitters 35..38 / 133..144)
            bool isOpenDoor = (isSoko && rawId >= 41 && rawId <= 48);
            if (tid == 127 || (tid >= 79 && tid <= 126 && !isOpenDoor) || (tid >= 35 && tid <= 38) || (tid >= 133 && tid <= 144)) {
                continue;
            }

            // Passable cell (empty floor, target 128..131, button 0..1, or AND gate 132)
            DrawBeamSprite(gc, beamBmps, ray.color, straightShape, ray.x, ray.y, tileSize);

            int nx = ray.x + dx[ray.dir];
            int ny = ray.y + dy[ray.dir];
            auto key = std::make_tuple(nx, ny, ray.dir, ray.color);
            if (!visitedRays.count(key)) {
                visitedRays.insert(key);
                rayQueue.push({ nx, ny, ray.dir, ray.color });
            }
        }
    }

} // namespace LaserBeamSimulator