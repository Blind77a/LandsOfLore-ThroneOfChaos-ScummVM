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
	kColCount
};

const uint8 kWantedColors[kColCount][3] = {
	{  22,  16,  10 },	// background
	{ 110,  80,  48 },	// frame
	{ 184, 156, 108 },	// explored floor
	{  52,  34,  20 },	// wall
	{ 210, 120,  40 },	// door / wall feature
	{ 230,  40,  30 },	// party marker
	{ 176, 150, 120 }	// carved line highlight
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

	for (int c = 0; c < kColCount; ++c) {
		int best = 0;
		int bestDist = 0x7FFFFFFF;
		for (int i = 0; i < numColors; ++i) {
			if (!candidate[i])
				continue;
			// Palette entries are 6-bit VGA values.
			int r = (pal[i * 3 + 0] * 255) / 63 - kWantedColors[c][0];
			int g = (pal[i * 3 + 1] * 255) / 63 - kWantedColors[c][1];
			int b = (pal[i * 3 + 2] * 255) / 63 - kWantedColors[c][2];
			int d = 3 * r * r + 4 * g * g + 2 * b * b;
			if (d < bestDist) {
				bestDist = d;
				best = i;
			}
		}
		_sidebarColors[c] = best;
	}
	_sidebarColorsPicked = true;
}

void LoLEngine::sidebarFill(uint8 *buf, int pitch, int x, int y, int w, int h, uint8 col) {
	for (int yy = MAX(y, 0); yy < MIN(y + h, (int)Screen::SCREEN_H); ++yy) {
		for (int xx = MAX(x, 0); xx < MIN(x + w, pitch); ++xx)
			buf[yy * pitch + xx] = col;
	}
}

void LoLEngine::sidebarDrawMap(uint8 *buf, int w) {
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
		// getLangString() decodes into a small ring of shared buffers that
		// dialogue buttons and texts keep pointing to (e.g. the Yes/No labels
		// of a shop prompt). The sidebar redraws at any time, so copy the name
		// out and give the slot and the ring position back untouched.
		const int slot = _lastUsedStringBuffer;
		char saved[sizeof(_stringBuffer[0])];
		memcpy(saved, _stringBuffer[slot], sizeof(saved));
		char name[sizeof(_stringBuffer[0])];
		const char *src = getLangString(_autoMapStrings[_currentLevel]);
		Common::strlcpy(name, src ? src : "", sizeof(name));
		memcpy(_stringBuffer[slot], saved, sizeof(saved));
		_lastUsedStringBuffer = slot;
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
