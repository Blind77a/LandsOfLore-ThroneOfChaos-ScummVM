/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

// Widescreen mod: live automap in the sidebar to the right of the
// original 320x200 game screen.

#ifdef ENABLE_LOL

#include "kyra/engine/lol.h"
#include "kyra/graphics/screen_lol.h"
#include "kyra/resource/resource.h"

#include "common/config-manager.h"

namespace Kyra {

namespace {

// Map cell size in sidebar pixels. The game's pixels are 1.2x taller than
// wide on a 4:3 display, so 6x5 cells look square with aspect correction.
const int kCellW = 6;
const int kCellH = 5;
const int kMapTop = 20;

// The 3D view inside PLAYFLD.CPS; everything else is interface.
const int kViewX = 112;
const int kViewW = 176;
const int kViewH = 120;

// Colors we want, as 8-bit RGB. Palette indices are picked once, only among
// the entries the game's interface image uses: cutscenes and dialogue scenes
// replace other parts of the palette, but the interface colors stay the same.
// The sidebar still fades together with the game.
enum {
	kColBackground = 0,
	kColFrame,
	kColFloor,
	kColWall,
	kColFeature,
	kColParty,
	kColHighlight,
	kColYellow,
	kColCount
};

const uint8 kWantedColors[kColCount][3] = {
	{  22,  16,  10 },	// background
	{ 110,  80,  48 },	// frame
	{ 184, 156, 108 },	// explored floor
	{  52,  34,  20 },	// wall
	{ 210, 120,  40 },	// door / wall feature
	{ 230,  40,  30 },	// party marker
	{ 176, 150, 120 },	// carved line highlight
	{ 227, 202,  56 }	// "near" landmark text
};

// Sidebar background, built from pieces of the plain stone area under the
// message line in PLAYFLD.CPS, joined with a dithered crossfade. The offsets
// stay left of a distinctive carving at x ~258 so it is never repeated.
const int kBgFadeRows = 12;
const int kStoneY = 143;
const int kStoneH = 34;
const int kStoneOffsets[] = { 86, 140, 104, 148, 92, 124, 112, 132, 98 };

// Deterministic per-pixel noise in [0, 65536) for the crossfade dither.
uint32 sidebarNoise(int x, int y) {
	uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return (h ^ (h >> 16)) & 0xFFFF;
}

// Party marker, kCellW x kCellH, one bitmap per direction (N, E, S, W).
const char *const kPartyArrow[4][kCellH] = {
	{ "..XX..", ".XXXX.", "XXXXXX", "..XX..", "..XX.." },
	{ "...X..", "...XX.", "XXXXXX", "...XX.", "...X.." },
	{ "..XX..", "..XX..", "XXXXXX", ".XXXX.", "..XX.." },
	{ "..X...", ".XX...", "XXXXXX", ".XX...", "..X..." }
};

// Atlas style. The map is drawn as the Magic Atlas draws it (drawMapPage):
// 7x6 cells on PARCH.CPS with the AUTOBUT.SHP symbols, in the parchment's
// palette, then mapped to the interface colors of the game palette.
const int kAtlasCellW = 7;
const int kAtlasCellH = 6;
const int kAtlasOrgX = 5;	// block (0, 0) in the 320x200 scratch page
const int kAtlasOrgY = 4;
const int kAtlasCardTop = 20;	// card frame row
const int kLegendStep = 8;	// as the atlas legend
const int kLegendTextX = 17;
const int kLegendMinCardH = 56;
// Plain parchment in PARCH.CPS (no burnt edges, legend or buttons), mirrored
// to cover the whole scratch page.
const int kParchX = 20;
const int kParchY = 15;
const int kParchW = 200;
const int kParchH = 170;

int mirrorCoord(int v, int n) {
	v %= 2 * n;
	if (v < 0)
		v += 2 * n;
	return v < n ? v : 2 * n - 1 - v;
}

} // End of anonymous namespace

bool LoLEngine::sidebarWallSolid(uint8 wall) const {
	return (_wllAutomapData[wall] & 0xC0) != 0;
}

bool LoLEngine::sidebarWallFeature(uint8 wall) const {
	return (_wllAutomapData[wall] & 0x1F) != 0x1F;
}

void LoLEngine::sidebarPickColors(const uint8 *uiImage) {
	const Palette &pal = _screen->getPalette(0);
	const int numColors = MIN(pal.getNumColors(), 256);

	// Candidate entries: those used by the interface outside the 3D view.
	bool candidate[256];
	memset(candidate, uiImage ? 0 : 1, sizeof(candidate));
	if (uiImage) {
		for (int y = 0; y < Screen::SCREEN_H; ++y) {
			for (int x = 0; x < Screen::SCREEN_W; ++x) {
				if (y < kViewH && x >= kViewX && x < kViewX + kViewW)
					continue;
				candidate[uiImage[y * Screen::SCREEN_W + x]] = true;
			}
		}
		// The message line colors (TextDisplayer_LoL::printMessage) are
		// interface colors too, and give a proper red for the party marker.
		static const uint8 kMessageColors[] = { 0xFE, 0xA2, 0x84, 0x97, 0x9F };
		for (int i = 0; i < ARRAYSIZE(kMessageColors); ++i)
			candidate[kMessageColors[i]] = true;
	}

	for (int i = 0; i < 256; ++i)
		_sidebarCandidates[i] = candidate[i] && i < numColors;

	for (int c = 0; c < kColCount; ++c)
		_sidebarColors[c] = sidebarNearestColor(kWantedColors[c][0], kWantedColors[c][1], kWantedColors[c][2]);
	_sidebarColorsPicked = true;
}

uint8 LoLEngine::sidebarNearestColor(int r, int g, int b, bool keepHue) const {
	const Palette &pal = _screen->getPalette(0);
	const int numColors = MIN(pal.getNumColors(), 256);
	int best = 0;
	int bestDist = 0x7FFFFFFF;
	for (int i = 0; i < numColors; ++i) {
		if (!_sidebarCandidates[i])
			continue;
		// Palette entries are 6-bit VGA values.
		const int dr = (pal[i * 3 + 0] * 255) / 63 - r;
		const int dg = (pal[i * 3 + 1] * 255) / 63 - g;
		const int db = (pal[i * 3 + 2] * 255) / 63 - b;
		int d = 3 * dr * dr + 4 * dg * dg + 2 * db * db;
		if (keepHue) {
			// Weigh the hue (red-green, green-blue) more than the brightness.
			const int h1 = dr - dg, h2 = dg - db;
			d = (dr + dg + db) * (dr + dg + db) / 3 + 4 * (h1 * h1 + h2 * h2);
		}
		if (d < bestDist) {
			bestDist = d;
			best = i;
		}
	}
	return best;
}

void LoLEngine::sidebarLangString(uint16 id, char *dst, uint dstSize) {
	// getLangString() decodes into a small ring of shared buffers that
	// dialogue buttons and texts keep pointing to (e.g. the Yes/No labels
	// of a shop prompt). The sidebar redraws at any time, so copy the string
	// out and give the slot and the ring position back untouched.
	const int slot = _lastUsedStringBuffer;
	char saved[sizeof(_stringBuffer[0])];
	memcpy(saved, _stringBuffer[slot], sizeof(saved));
	const char *src = getLangString(id);
	Common::strlcpy(dst, src ? src : "", dstSize);
	memcpy(_stringBuffer[slot], saved, sizeof(saved));
	_lastUsedStringBuffer = slot;
}

void LoLEngine::sidebarFill(uint8 *buf, int pitch, int x, int y, int w, int h, uint8 col) {
	for (int yy = MAX(y, 0); yy < MIN(y + h, (int)Screen::SCREEN_H); ++yy) {
		for (int xx = MAX(x, 0); xx < MIN(x + w, pitch); ++xx)
			buf[yy * pitch + xx] = col;
	}
}

void LoLEngine::sidebarDrawHeader(uint8 *buf, int w) {
	const uint8 *col = _sidebarColors;
	const int h = Screen::SCREEN_H;

	// Stone background taken from the play field, with carved lines.
	if (_sidebarBg)
		memcpy(buf, _sidebarBg, w * h);
	sidebarFill(buf, w, 0, 0, 1, h, col[kColWall]);
	sidebarFill(buf, w, 1, 0, 1, h, col[kColHighlight]);
	sidebarFill(buf, w, 4, kMapTop - 4, w - 7, 1, col[kColWall]);
	sidebarFill(buf, w, 4, kMapTop - 3, w - 7, 1, col[kColHighlight]);

	// Level name, as on the automap page.
	if (_autoMapStrings && _flags.lang != Common::Language::ZH_TWN && _flags.lang != Common::JA_JPN) {
		char name[sizeof(_stringBuffer[0])];
		sidebarLangString(_autoMapStrings[_currentLevel], name, sizeof(name));
		Screen::FontId fid = Screen::FID_9_FNT;
		int tw = _screen->getTextWidthForFont(name, fid);
		if (tw > w - 6) {
			fid = Screen::FID_6_FNT;
			tw = _screen->getTextWidthForFont(name, fid);
		}
		const int tx = 2 + MAX(0, (w - 2 - tw) / 2);
		_screen->drawTextToBuffer(name, fid, buf, w, h, tx + 1, 5, col[kColWall]);
		_screen->drawTextToBuffer(name, fid, buf, w, h, tx, 4, col[kColFloor]);
	}
}

void LoLEngine::sidebarDrawMap(uint8 *buf, int w) {
	const uint8 *col = _sidebarColors;
	const int h = Screen::SCREEN_H;

	sidebarDrawHeader(buf, w);

	// Nothing to show until the party owns the Magic Atlas (same rule the
	// original uses before it records explored blocks).
	if (!(_flagsTable[31] & 0x10))
		return;

	const int partyX = _currentBlock & 0x1F;
	const int partyY = _currentBlock >> 5;

	// Bounding box of the explored area (always including the party).
	int minX = partyX, maxX = partyX, minY = partyY, maxY = partyY;
	for (int i = 0; i < 1024; ++i) {
		if ((_levelBlockProperties[i].flags & 7) != 7)
			continue;
		minX = MIN(minX, i & 0x1F);
		maxX = MAX(maxX, i & 0x1F);
		minY = MIN(minY, i >> 5);
		maxY = MAX(maxY, i >> 5);
	}
	const int bw = maxX - minX + 1;
	const int bh = maxY - minY + 1;

	const int areaX = 3, areaY = kMapTop, areaW = w - 5, areaH = h - kMapTop - 3;

	// Zoom in while the explored area is small enough.
	const int zoom = (bw * kCellW * 2 <= areaW && bh * kCellH * 2 <= areaH) ? 2 : 1;
	const int cw = kCellW * zoom;
	const int ch = kCellH * zoom;
	const int viewCols = MIN(32, areaW / cw);
	const int viewRows = MIN(32, areaH / ch);

	// Center the explored area, or follow the party if it does not fit.
	const int firstCol = (bw <= viewCols) ? minX - (viewCols - bw) / 2 : CLIP(partyX - viewCols / 2, minX, maxX - viewCols + 1);
	const int firstRow = (bh <= viewRows) ? minY - (viewRows - bh) / 2 : CLIP(partyY - viewRows / 2, minY, maxY - viewRows + 1);
	const int mapLeft = areaX + (areaW - viewCols * cw) / 2;
	const int mapTop = areaY + (areaH - viewRows * ch) / 2;

	for (int r = 0; r < viewRows; ++r) {
		const int by = firstRow + r;
		if (by < 0 || by > 31)
			continue;
		const int sy = mapTop + r * ch;
		for (int c = 0; c < viewCols; ++c) {
			const int bx = firstCol + c;
			if (bx < 0 || bx > 31)
				continue;
			const int sx = mapLeft + c * cw;
			const uint16 bl = (by << 5) | bx;
			const LevelBlockProperty &p = _levelBlockProperties[bl];

			if ((p.flags & 7) != 7)
				continue;
			if (sidebarWallSolid(p.walls[0]) || sidebarWallSolid(p.walls[1]) || sidebarWallSolid(p.walls[2]) || sidebarWallSolid(p.walls[3]))
				continue;

			sidebarFill(buf, w, sx, sy, cw, ch, col[kColFloor]);

			// Faces of the neighbouring blocks that point at this block.
			const uint8 wN = _levelBlockProperties[calcNewBlockPosition(bl, 0)].walls[2];
			const uint8 wE = _levelBlockProperties[calcNewBlockPosition(bl, 1)].walls[3];
			const uint8 wS = _levelBlockProperties[calcNewBlockPosition(bl, 2)].walls[0];
			const uint8 wW = _levelBlockProperties[calcNewBlockPosition(bl, 3)].walls[1];

			if (sidebarWallSolid(wN))
				sidebarFill(buf, w, sx, sy, cw, zoom, col[kColWall]);
			if (sidebarWallSolid(wS))
				sidebarFill(buf, w, sx, sy + ch - zoom, cw, zoom, col[kColWall]);
			if (sidebarWallSolid(wW))
				sidebarFill(buf, w, sx, sy, zoom, ch, col[kColWall]);
			if (sidebarWallSolid(wE))
				sidebarFill(buf, w, sx + cw - zoom, sy, zoom, ch, col[kColWall]);

			// Doors, switches, stairs and other wall decorations.
			if (sidebarWallFeature(wN))
				sidebarFill(buf, w, sx + zoom, sy, cw - 2 * zoom, zoom, col[kColFeature]);
			if (sidebarWallFeature(wS))
				sidebarFill(buf, w, sx + zoom, sy + ch - zoom, cw - 2 * zoom, zoom, col[kColFeature]);
			if (sidebarWallFeature(wW))
				sidebarFill(buf, w, sx, sy + zoom, zoom, ch - 2 * zoom, col[kColFeature]);
			if (sidebarWallFeature(wE))
				sidebarFill(buf, w, sx + cw - zoom, sy + zoom, zoom, ch - 2 * zoom, col[kColFeature]);
		}
	}

	// Party position and facing.
	const int pc = partyX - firstCol;
	const int pr = partyY - firstRow;
	if (pc >= 0 && pc < viewCols && pr >= 0 && pr < viewRows) {
		const int sx = mapLeft + pc * cw;
		const int sy = mapTop + pr * ch;
		const char *const *arrow = kPartyArrow[_currentDirection & 3];
		for (int y = 0; y < kCellH; ++y) {
			for (int x = 0; x < kCellW; ++x) {
				if (arrow[y][x] == 'X')
					sidebarFill(buf, w, sx + x * zoom, sy + y * zoom, zoom, zoom, col[kColParty]);
			}
		}
	}
}

bool LoLEngine::sidebarLoadAtlasGfx() {
	if (_sidebarAtlasState)
		return _sidebarAtlasState > 0;
	// The interface colors must be known first (see sidebarBuildBackground).
	if (!_sidebarBg)
		return false;
	_sidebarAtlasState = -1;

	uint8 pal[768];
	_sidebarParch = new uint8[Screen::SCREEN_PAGE_SIZE];
	if (!_screen->loadBitmapToBuffer("PARCH.CPS", _sidebarParch, Screen::SCREEN_PAGE_SIZE, pal))
		return false;
	// AUTOBUT.SHP is loaded as a bitmap page holding the shape table.
	_sidebarAtlasShp = new uint8[Screen::SCREEN_PAGE_SIZE];
	if (!_screen->loadBitmapToBuffer("AUTOBUT.SHP", _sidebarAtlasShp, Screen::SCREEN_PAGE_SIZE))
		return false;
	for (int i = 0; i < ARRAYSIZE(_sidebarAtlasShapes); ++i)
		_sidebarAtlasShapes[i] = _screen->getPtrToShape((const uint8 *)_sidebarAtlasShp, i + 11);

	// The atlas' darkening table, computed the same way as _mapOverlay.
	Palette parchPal(256);
	parchPal.copy(pal, 0, 256);
	_screen->generateGrayOverlay(parchPal, _sidebarAtlasOverlay, 52, 0, 0, 0, 256, false);
	sidebarBuildParchRemap(pal);

	// The atlas legend font. The game uses FONT6P.FNT for its 6 pixel font,
	// so the narrower atlas font gets a slot LoL does not use.
	_screen->loadFont(Screen::FID_CRED6_FNT, "FONT6PN.FNT");

	_sidebarScratch = new uint8[Screen::SCREEN_PAGE_SIZE];
	_sidebarAtlasState = 1;
	return true;
}

// The interface palette has no parchment yellow and dithering looks noisy, so
// the map is drawn in flat colors: paper, explored floor and wall lines each
// become one solid interface color (flat yellow paper, without the texture's
// creases). Other colors (the place markers) use the nearest interface color
// with the same hue.
void LoLEngine::sidebarBuildParchRemap(const uint8 *pal) {
	int c8[256][3];
	for (int i = 0; i < 256; ++i) {
		for (int k = 0; k < 3; ++k)
			c8[i][k] = (pal[i * 3 + k] * 255) / 63;
	}

	// Average paper, explored floor (paper under the overlay) and floor edge
	// (overlay applied twice, the atlas' wall lines).
	const int kTones = 3;
	int mean[kTones][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
	for (int y = 0; y < kParchH; y += 2) {
		for (int x = 0; x < kParchW; x += 2) {
			const uint8 c = _sidebarParch[(kParchY + y) * Screen::SCREEN_W + kParchX + x];
			for (int k = 0; k < 3; ++k) {
				mean[0][k] += c8[c][k];
				mean[1][k] += c8[_sidebarAtlasOverlay[c]][k];
				mean[2][k] += c8[_sidebarAtlasOverlay[_sidebarAtlasOverlay[c]]][k];
			}
		}
	}
	for (int m = 0; m < kTones; ++m) {
		for (int k = 0; k < 3; ++k)
			mean[m][k] /= (kParchH / 2) * (kParchW / 2);
	}

	// The paper gets a light yellow; the darker tones the closest match.
	static const int kPaper[3] = { 224, 184, 96 };
	uint8 tone[kTones];
	tone[0] = sidebarNearestColor(kPaper[0], kPaper[1], kPaper[2]);
	for (int m = 1; m < kTones; ++m)
		tone[m] = sidebarNearestColor(mean[m][0], mean[m][1], mean[m][2], true);

	for (int i = 0; i < 256; ++i) {
		int dist[kTones] = { 0, 0, 0 };
		for (int k = 0; k < 3; ++k) {
			for (int t = 0; t < kTones; ++t)
				dist[t] += (c8[i][k] - mean[t][k]) * (c8[i][k] - mean[t][k]);
		}
		int m = 0;
		for (int t = 1; t < kTones; ++t) {
			if (dist[t] < dist[m])
				m = t;
		}
		_sidebarParchRemap[i] = (dist[m] < 24 * 24) ? tone[m] : sidebarNearestColor(c8[i][0], c8[i][1], c8[i][2], true);
	}
}

void LoLEngine::sidebarLoadLegend() {
	if (_sidebarLegendLevel == _currentLevel)
		return;
	delete[] _sidebarLegend;
	_sidebarLegend = nullptr;
	_sidebarLegendCount = 0;
	_sidebarLegendLevel = _currentLevel;

	Common::String file = Common::String::format("level%d.xxx", _currentLevel);
	if (!_res->exists(file.c_str()))
		return;
	uint32 size = 0;
	_sidebarLegend = _res->fileData(file.c_str(), &size);
	if (_sidebarLegend)
		_sidebarLegendCount = MIN<uint32>(size / 12, 32);
}

uint8 LoLEngine::sidebarParchAt(int x, int y) const {
	return _sidebarParch[(kParchY + mirrorCoord(y, kParchH)) * Screen::SCREEN_W + kParchX + mirrorCoord(x, kParchW)];
}

void LoLEngine::sidebarParchFill(int x, int y, int w, int h) {
	for (int yy = MAX(y, 0); yy < MIN(y + h, (int)Screen::SCREEN_H); ++yy) {
		for (int xx = MAX(x, 0); xx < MIN(x + w, (int)Screen::SCREEN_W); ++xx)
			_sidebarScratch[yy * Screen::SCREEN_W + xx] = sidebarParchAt(xx, yy);
	}
}

void LoLEngine::sidebarAtlasOverlay(int x, int y, int w, int h) {
	for (int yy = MAX(y, 0); yy < MIN(y + h, (int)Screen::SCREEN_H); ++yy) {
		uint8 *p = _sidebarScratch + yy * Screen::SCREEN_W;
		for (int xx = MAX(x, 0); xx < MIN(x + w, (int)Screen::SCREEN_W); ++xx)
			p[xx] = _sidebarAtlasOverlay[p[xx]];
	}
}

// As drawMapBlockWall().
void LoLEngine::sidebarAtlasWall(uint16 block, uint8 wall, int x, int y, int direction) {
	if (((1 << direction) & _levelBlockProperties[block].flags) || ((_wllAutomapData[wall] & 0x1F) != 13))
		return;
	sidebarAtlasOverlay(x + _mapCoords[0][direction], y + _mapCoords[1][direction], _mapCoords[2][direction], _mapCoords[3][direction]);
	sidebarAtlasOverlay(x + _mapCoords[4][direction], y + _mapCoords[5][direction], _mapCoords[8][direction], _mapCoords[9][direction]);
	sidebarAtlasOverlay(x + _mapCoords[6][direction], y + _mapCoords[7][direction], _mapCoords[8][direction], _mapCoords[9][direction]);
}

// As drawMapShape(), noting which legend symbols are on the map instead of
// touching _defaultLegendData.
void LoLEngine::sidebarAtlasShape(uint8 wall, int x, int y, int direction, bool *usedSymbols) {
	const int l = _wllAutomapData[wall] & 0x1F;
	if (l == 0x1F)
		return;
	_screen->drawShapeToBuffer(_sidebarScratch, _sidebarAtlasShapes[(l << 2) + direction], x + _mapCoords[10][direction] - 2, y + _mapCoords[11][direction] - 2, 0);
	for (int i = 0; i < 11; ++i) {
		if (_defaultLegendData[i].shapeIndex == (l & 0x7F)) {
			usedSymbols[i] = true;
			break;
		}
	}
}

void LoLEngine::sidebarDrawAtlas(uint8 *buf, int w) {
	const uint8 *col = _sidebarColors;
	const int h = Screen::SCREEN_H;
	const int sw = Screen::SCREEN_W;
	uint8 *s = _sidebarScratch;

	sidebarDrawHeader(buf, w);
	sidebarLoadLegend();

	// LEVELn.XXX entries: marker x, y, shape, block x, y, string.
	const uint8 *lg = _sidebarLegend;
	auto field = [lg](int entry, int f) { return READ_LE_UINT16(lg + entry * 12 + f * 2); };

	bool explored[1024];
	for (int i = 0; i < 1024; ++i)
		explored[i] = (_levelBlockProperties[i].flags & 7) == 7;

	// Place legend entries whose block is explored. The atlas also shows the
	// marker's own block (it sets its flags; here it is only drawn).
	struct LegendLine {
		uint16 stringId;
		uint16 shape;	// place marker, or 0xFFFF
		int symbol;	// _defaultLegendData index, or -1
		int x, y;	// marker block
	};
	LegendLine lines[32 + 11];
	int numLines = 0;
	for (int i = 0; i < _sidebarLegendCount; ++i) {
		if (field(i, 3) == 0xFFFF)
			break;
		const uint16 cbl = field(i, 3) + (field(i, 4) << 5);
		if (cbl >= 1024 || !explored[cbl] || field(i, 5) == 0xFFFF)
			continue;
		LegendLine &ln = lines[numLines++];
		ln.stringId = field(i, 5);
		ln.shape = field(i, 2);
		ln.symbol = -1;
		ln.x = field(i, 0);
		ln.y = field(i, 1);
		if (ln.shape != 0xFFFF && ln.x < 32 && ln.y < 32)
			explored[(ln.y << 5) + ln.x] = true;
	}

	// The map, on a whole scratch page.
	sidebarParchFill(0, 0, sw, h);
	bool usedSymbols[11];
	memset(usedSymbols, 0, sizeof(usedSymbols));
	const int partyX = _currentBlock & 0x1F;
	const int partyY = _currentBlock >> 5;
	int minX = partyX, maxX = partyX, minY = partyY, maxY = partyY;

	for (int bl = 0; bl < 1024; ++bl) {
		const uint8 *wl = _levelBlockProperties[bl].walls;
		if (!explored[bl] || sidebarWallSolid(wl[0]) || sidebarWallSolid(wl[1]) || sidebarWallSolid(wl[2]) || sidebarWallSolid(wl[3]))
			continue;

		const int bx = bl & 0x1F;
		const int by = bl >> 5;
		minX = MIN(minX, bx);
		maxX = MAX(maxX, bx);
		minY = MIN(minY, by);
		maxY = MAX(maxY, by);

		const uint16 b0 = calcNewBlockPosition(bl, 0);
		const uint16 b2 = calcNewBlockPosition(bl, 2);
		const uint16 b1 = calcNewBlockPosition(bl, 1);
		const uint16 b3 = calcNewBlockPosition(bl, 3);
		const uint8 w02 = _levelBlockProperties[b0].walls[2];
		const uint8 w20 = _levelBlockProperties[b2].walls[0];
		const uint8 w13 = _levelBlockProperties[b1].walls[3];
		const uint8 w31 = _levelBlockProperties[b3].walls[1];
		const int sx = kAtlasOrgX + bx * kAtlasCellW;
		const int sy = kAtlasOrgY + by * kAtlasCellH;

		sidebarAtlasOverlay(sx, sy, 7, 6);

		sidebarAtlasWall(b3, w31, sx, sy, 3);
		sidebarAtlasShape(w31, sx, sy, 3, usedSymbols);
		if (sidebarWallSolid(w31))
			sidebarAtlasOverlay(sx, sy, 1, 6);

		sidebarAtlasWall(b1, w13, sx, sy, 1);
		sidebarAtlasShape(w13, sx, sy, 1, usedSymbols);
		if (sidebarWallSolid(w13))
			sidebarAtlasOverlay(sx + 6, sy, 1, 6);

		sidebarAtlasWall(b0, w02, sx, sy, 0);
		sidebarAtlasShape(w02, sx, sy, 0, usedSymbols);
		if (sidebarWallSolid(w02))
			sidebarAtlasOverlay(sx, sy, 7, 1);

		sidebarAtlasWall(b2, w20, sx, sy, 2);
		sidebarAtlasShape(w20, sx, sy, 2, usedSymbols);
		if (sidebarWallSolid(w20))
			sidebarAtlasOverlay(sx, sy + 5, 7, 1);
	}

	for (int i = 0; i < numLines; ++i) {
		if (lines[i].shape != 0xFFFF)
			_screen->drawShapeToBuffer(s, _sidebarAtlasShapes[lines[i].shape << 2], kAtlasOrgX + lines[i].x * kAtlasCellW - 3, kAtlasOrgY + lines[i].y * kAtlasCellH - 3, 0);
	}

	for (int i = 0; i < 11; ++i) {
		if (!usedSymbols[i])
			continue;
		LegendLine &ln = lines[numLines++];
		ln.stringId = _defaultLegendData[i].stringId;
		ln.shape = 0xFFFF;
		ln.symbol = i;
		ln.x = ln.y = 0;
	}

	// Layout, from the bottom: legend, separator, "near" line, map card.
	const int maxLines = (h - 3 - 5 - 9 - 4 - (kAtlasCardTop + 1) - kLegendMinCardH) / kLegendStep;
	numLines = MIN(numLines, maxLines);
	const int legendTop = h - 3 - numLines * kLegendStep;
	const int sepY = legendTop - 5;
	const int nearY = sepY - 9;
	const int cardX = 5, cardY = kAtlasCardTop + 1;
	const int cardW = w - 9;
	const int cardH = nearY - 4 - cardY;

	// Window into the map: the explored area, or around the party if it is larger.
	const int px0 = kAtlasOrgX + minX * kAtlasCellW - 4, px1 = kAtlasOrgX + (maxX + 1) * kAtlasCellW + 4;
	const int py0 = kAtlasOrgY + minY * kAtlasCellH - 4, py1 = kAtlasOrgY + (maxY + 1) * kAtlasCellH + 4;
	const int pcx = kAtlasOrgX + partyX * kAtlasCellW + kAtlasCellW / 2;
	const int pcy = kAtlasOrgY + partyY * kAtlasCellH + kAtlasCellH / 2;
	int cropX = (px1 - px0 <= cardW) ? (px0 + px1 - cardW) / 2 : CLIP(pcx - cardW / 2, px0, px1 - cardW);
	int cropY = (py1 - py0 <= cardH) ? (py0 + py1 - cardH) / 2 : CLIP(pcy - cardH / 2, py0, py1 - cardH);
	cropX = CLIP(cropX, 0, sw - cardW);
	cropY = CLIP(cropY, 0, h - cardH);

	for (int y = 0; y < cardH; ++y) {
		const uint8 *src = s + (cropY + y) * sw + cropX;
		uint8 *dst = buf + (cardY + y) * w + cardX;
		for (int x = 0; x < cardW; ++x)
			dst[x] = _sidebarParchRemap[src[x]];
	}
	sidebarFill(buf, w, cardX - 1, cardY - 1, cardW + 2, 1, col[kColWall]);
	sidebarFill(buf, w, cardX - 1, cardY + cardH, cardW + 2, 1, col[kColWall]);
	sidebarFill(buf, w, cardX - 1, cardY, 1, cardH, col[kColWall]);
	sidebarFill(buf, w, cardX + cardW, cardY, 1, cardH, col[kColWall]);

	// Party: the atlas cursor shape, in a solid color (the atlas cycles it).
	memset(s, 0, sw * 20);
	_screen->drawShapeToBuffer(s, _sidebarAtlasShapes[48 + (_currentDirection & 3)], 2, 2, 0);
	const int curX = kAtlasOrgX + partyX * kAtlasCellW - 3 - cropX + cardX - 2;
	const int curY = kAtlasOrgY + partyY * kAtlasCellH - 2 - cropY + cardY - 2;
	for (int y = 0; y < 20; ++y) {
		for (int x = 0; x < 20; ++x) {
			const int dx = curX + x, dy = curY + y;
			if (s[y * sw + x] && dx >= cardX && dx < cardX + cardW && dy >= cardY && dy < cardY + cardH)
				buf[dy * w + dx] = col[kColBackground];
		}
	}

	// The wide inventory panel covers the area below the card: leave plain
	// stone there instead of pieces of the legend.
	if (_invPanelShown && _invPanelWide)
		return;

	const Screen::FontId font = _screen->getTextWidthForFont("A", Screen::FID_CRED6_FNT) ? Screen::FID_CRED6_FNT : Screen::FID_6_FNT;
	const int maxTextW = w - kLegendTextX - 2;
	char str[sizeof(_stringBuffer[0])];

	// The place behind a door next to the party (the one faced first), else
	// the closest place marker within three blocks.
	int nearest = -1;
	static const int kDirX[4] = { 0, 1, 0, -1 };
	static const int kDirY[4] = { -1, 0, 1, 0 };
	// Automap type 13 is what the atlas draws as a door. Entering a shop
	// puts the party on the door block itself: then look where it faces.
	bool inDoorway = false;
	for (int i = 0; i < 4; ++i)
		inDoorway |= (_wllAutomapData[_levelBlockProperties[_currentBlock].walls[i]] & 0x1F) == 13;
	for (int n = 0; n < 4 && nearest < 0; ++n) {
		const int d = (_currentDirection + n) & 3;
		const uint16 nb = calcNewBlockPosition(_currentBlock, d);
		const bool door = (n == 0 && inDoorway) || (_wllAutomapData[_levelBlockProperties[nb].walls[d ^ 2]] & 0x1F) == 13 || (_wllAutomapData[_levelBlockProperties[_currentBlock].walls[d]] & 0x1F) == 13;
		if (!door)
			continue;
		int best = 4;
		for (int i = 0; i < numLines; ++i) {
			if (lines[i].shape == 0xFFFF)
				continue;
			const int dx = lines[i].x - partyX, dy = lines[i].y - partyY;
			const int ahead = dx * kDirX[d] + dy * kDirY[d];		// blocks in direction d
			const int side = ABS(dx * kDirY[d] - dy * kDirX[d]);	// blocks off that line
			if (ahead >= 1 && ahead < best && side <= 1) {
				best = ahead;
				nearest = i;
			}
		}
	}
	if (nearest < 0) {
		int nearestDist = 4;
		for (int i = 0; i < numLines; ++i) {
			if (lines[i].shape == 0xFFFF)
				continue;
			const int d = MAX(ABS(lines[i].x - partyX), ABS(lines[i].y - partyY));
			if (d < nearestDist) {
				nearestDist = d;
				nearest = i;
			}
		}
	}
	if (nearest >= 0) {
		char name[sizeof(_stringBuffer[0])];
		sidebarLangString(lines[nearest].stringId, name, sizeof(name));
		Common::sprintf_s(str, "NEAR: %s", name);
		if (_screen->getTextWidthForFont(str, font) > w - 6)
			Common::strlcpy(str, name, sizeof(str));
		const int tx = 2 + MAX(0, (w - 2 - _screen->getTextWidthForFont(str, font)) / 2);
		_screen->drawTextToBuffer(str, font, buf, w, h, tx + 1, nearY + 1, col[kColWall]);
		_screen->drawTextToBuffer(str, font, buf, w, h, tx, nearY, col[kColYellow]);
	}

	if (numLines) {
		sidebarFill(buf, w, 8, sepY, w - 15, 1, col[kColWall]);
		sidebarFill(buf, w, 8, sepY + 1, w - 15, 1, col[kColHighlight]);
	}

	// Legend: symbols drawn as the atlas draws them, relative to the text
	// position, on a parchment patch of the scratch page; only the pixels
	// that differ from the parchment are copied.
	const int vx = 40, vy = 40;
	for (int i = 0; i < numLines; ++i) {
		const LegendLine &ln = lines[i];
		const int ty = legendTop + i * kLegendStep;
		sidebarParchFill(vx - 16, vy - 6, 16, 16);
		if (ln.symbol >= 0) {
			sidebarAtlasOverlay(vx - 9, vy - 1, 7, 6);
			_screen->drawShapeToBuffer(s, _sidebarAtlasShapes[_defaultLegendData[ln.symbol].shapeIndex << 2], vx - 12, vy - 4 + _defaultLegendData[ln.symbol].y, 0);
		} else if (ln.shape != 0xFFFF) {
			_screen->drawShapeToBuffer(s, _sidebarAtlasShapes[ln.shape << 2], vx - 13, vy - 3, 0);
		}
		for (int y = vy - 6; y < vy + 10; ++y) {
			for (int x = vx - 16; x < vx; ++x) {
				const uint8 c = s[y * sw + x];
				const int dx = kLegendTextX + x - vx, dy = ty + y - vy;
				if (c != sidebarParchAt(x, y) && dx >= 2 && dx < w && dy >= sepY + 2 && dy < h)
					buf[dy * w + dx] = _sidebarParchRemap[c];
			}
		}

		sidebarLangString(ln.stringId, str, sizeof(str));
		for (int len = strlen(str); len > 0 && _screen->getTextWidthForFont(str, font) > maxTextW; )
			str[--len] = 0;
		_screen->drawTextToBuffer(str, font, buf, w, h, kLegendTextX + 1, ty + 1, col[kColWall]);
		_screen->drawTextToBuffer(str, font, buf, w, h, kLegendTextX, ty, col[kColFloor]);
	}
}

void LoLEngine::updateSidebar() {
	if (!_screen)
		return;
	invPanelUpdate();
	const int w = _screen->getSidebarWidth();
	uint8 *dst = _screen->getSidebarBuffer();
	if (!w || !dst || !_sidebarTmp || _sidebarFrozen)
		return;

	const uint32 now = _system->getMillis();
	if (now < _sidebarNextUpdate)
		return;
	_sidebarNextUpdate = now + 30;

	// The game screen stays centered until the party owns the Magic Atlas,
	// and while the side map is switched off in the game options.
	const bool visible = _sidebarMapEnabled && _sidebarActive && _levelBlockProperties && _wllAutomapData && (_flagsTable[31] & 0x10);
	_screen->setSidebarVisible(visible);
	if (!visible)
		return;

	if (!_sidebarBg)
		sidebarBuildBackground(w);

	if (!_sidebarColorsPicked)
		sidebarPickColors(nullptr);
	memset(_sidebarTmp, _sidebarColors[kColBackground], w * Screen::SCREEN_H);
	if (_sidebarAtlasStyle && sidebarLoadAtlasGfx())
		sidebarDrawAtlas(_sidebarTmp, w);
	else
		sidebarDrawMap(_sidebarTmp, w);
	invPanelPasteToSidebar(_sidebarTmp, w);

	if (memcmp(_sidebarTmp, dst, w * Screen::SCREEN_H)) {
		memcpy(dst, _sidebarTmp, w * Screen::SCREEN_H);
		_screen->markSidebarDirty();
	}
}

void LoLEngine::sidebarBuildBackground(int w) {
	const int pw = Screen::SCREEN_W;
	const int h = Screen::SCREEN_H;
	uint8 *pf = new uint8[pw * h];
	if (!_screen->loadBitmapToBuffer("PLAYFLD.CPS", pf, pw * h) || kStoneOffsets[3] + w > pw) {
		delete[] pf;
		return;
	}

	sidebarPickColors(pf);
	_sidebarBg = new uint8[w * h]();

	const int step = kStoneH - kBgFadeRows;
	for (int i = 0, y0 = 0; y0 < h; ++i, y0 += step) {
		const int xo = kStoneOffsets[i % ARRAYSIZE(kStoneOffsets)];
		const bool mirror = (i & 1) != 0;
		const bool hflip = (i % 3) == 1;
		for (int r = 0; r < kStoneH && y0 + r < h; ++r) {
			const int y = y0 + r;
			const uint8 *src = pf + (kStoneY + (mirror ? kStoneH - 1 - r : r)) * pw + xo;
			uint8 *dst = _sidebarBg + y * w;
			// Fade in over the previous rows by picking pixels at random.
			const uint32 threshold = (i > 0 && r < kBgFadeRows) ? ((2 * r + 1) << 16) / (2 * kBgFadeRows) : 0x10000;
			for (int x = 0; x < w; ++x) {
				if (sidebarNoise(x, y) < threshold)
					dst[x] = src[hflip ? w - 1 - x : x];
			}
		}
	}

	delete[] pf;
}

void LoLEngine::initSidebar() {
	_sidebarActive = false;
	_sidebarFrozen = false;
	_sidebarNextUpdate = 0;
	_sidebarColorsPicked = false;
	memset(_sidebarColors, 0, sizeof(_sidebarColors));
	delete[] _sidebarTmp;
	_sidebarTmp = nullptr;

	// Only the plain 256 color VGA versions get the widescreen sidebar.
	const bool enabled = !ConfMan.hasKey("lol_widescreen") || ConfMan.getBool("lol_widescreen");
	if (!enabled || _flags.use16ColorMode || _flags.useHiRes || _flags.useHiColorMode)
		return;

	_screen->setSidebarWidth(kSidebarWidth);
	_sidebarTmp = new uint8[kSidebarWidth * Screen::SCREEN_H]();
}

} // End of namespace Kyra

#endif // ENABLE_LOL
