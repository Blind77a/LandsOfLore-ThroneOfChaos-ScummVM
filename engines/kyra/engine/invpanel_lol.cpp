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


// Widescreen mod: expandable inventory. A button left of the inventory bar
// opens three more rows of inventory slots above the bar; the combat pause
// button (combatpause_lol.cpp) sits below it. They are drawn as
// an overlay, so the game's own screen below is never changed. With the
// sidebar visible the rows reach into it and show the whole inventory.

#ifdef ENABLE_LOL

#include "kyra/engine/lol.h"
#include "kyra/graphics/screen_lol.h"
#include "kyra/gui/gui_lol.h"

namespace Kyra {

namespace {

const int kInvSize = 48;
const int kSlotStep = 21;			// slots are 22x22 shapes, overlapping by one pixel
const int kSlotShape = 22;
const int kBarX = 106;				// first slot of the inventory bar
const int kBarY = 179;
const int kBarSlots = 9;
const int kRows = 3;
const int kPanelX = 85;				// left edge of the bar's scroll arrow
const int kPanelTop = kBarY - kRows * kSlotStep - 2;
const int kPanelRight43 = 317;		// right edge of the bar's other scroll arrow

// Two small buttons stacked against the left end of the inventory bar,
// sharing its black frame: expand / collapse on top, combat pause below.
const int kBtnX = 73;				// left frame line
const int kBtnY = 179;				// top frame line, level with the bar's
const int kBtnW = 12;				// up to the bar's own frame at x 85
const int kBtnH = Screen::SCREEN_H - kBtnY;
const int kBtnSplit = 189;			// frame line between the two buttons

// 9x7 arrow: 1 rim, 2 fill.
const char *const kArrow[] = {
	"....1....",
	"...121...",
	"..12221..",
	".1222221.",
	"111222111",
	"..12221..",
	"..11111.."
};

} // End of anonymous namespace

void LoLEngine::initInventoryPanel() {
	if (_flags.use16ColorMode || _flags.useHiRes || _flags.useHiColorMode)
		return;

	_invPanelCanvasW = Screen::SCREEN_W + _screen->getSidebarWidth();
	_invPanelCanvas = new uint8[_invPanelCanvasW * Screen::SCREEN_H]();
	_invPanelScratch = new uint8[Screen::SCREEN_W * Screen::SCREEN_H]();
}

bool LoLEngine::invPanelLoadGfx() {
	if (_invPanelGfxLoaded)
		return true;

	uint8 *pf = _invPanelScratch;
	const int pw = Screen::SCREEN_W;
	if (!_screen->loadBitmapToBuffer("PLAYFLD.CPS", pf, pw * Screen::SCREEN_H))
		return false;

	// Colors of the movement pad's "forward" arrow: gold rim, light gold,
	// dark blue fill, black, darkest red.
	_invPanelColArrow[0] = pf[141 * pw + 37];
	_invPanelColArrow[1] = pf[143 * pw + 38];
	_invPanelColArrow[2] = pf[140 * pw + 40];
	_invPanelColArrow[3] = pf[131 * pw + 40];
	_invPanelColArrow[4] = pf[148 * pw + 40];

	_invPanelGapRef = new uint8[kBtnW * kBtnH];
	for (int y = 0; y < kBtnH; ++y)
		memcpy(_invPanelGapRef + y * kBtnW, pf + (kBtnY + y) * pw + kBtnX, kBtnW);

	// The message box fill and the dark line framing the inventory bar.
	_invPanelColBg = pf[130 * pw + 200];
	_invPanelColFrame = pf[178 * pw + 200];
	_invPanelColLine = pf[kBarY * pw + 200];

	_invPanelGfxLoaded = true;
	return true;
}

bool LoLEngine::invPanelUiVisible() {
	// Not checked: _dialogueField. Talk scenes such as Marina's shop keep it
	// set the whole time while the inventory stays usable; prompt buttons
	// close the panel themselves (setupDialogueButtons).
	if (!_invPanelCanvas || !_sidebarActive || _sidebarFrozen || _currentControlMode)
		return false;
	if (!_gameShapes || !_gui || _gui->_displayMenu)
		return false;
	if (!invPanelLoadGfx())
		return false;

	// Only while the normal play screen is up: the stone where the button
	// goes must still be the one from PLAYFLD.CPS (not a cutscene etc.).
	const uint8 *page0 = _screen->getCPagePtr(0);
	for (int y = 0; y < kBtnH; ++y) {
		if (memcmp(page0 + (kBtnY + y) * Screen::SCREEN_W + kBtnX, _invPanelGapRef + y * kBtnW, kBtnW))
			return false;
	}
	return true;
}

// In 16:9 the slots beyond the bar are split evenly over the rows (3 x 13
// for the 39 slots), as long as that fits the screen.
int LoLEngine::invPanelColumns(bool wide) const {
	if (!wide)
		return kBarSlots;
	const int fit = (_invPanelCanvasW - kBarX - 1) / kSlotStep;
	return MIN<int>(fit, (kInvSize - kBarSlots + kRows - 1) / kRows);
}

// The panel ends with the same margin after its last column as in 4:3.
int LoLEngine::invPanelRight(bool wide) const {
	const int margin = kPanelRight43 - (kBarX + kBarSlots * kSlotStep);
	return MIN<int>(_invPanelCanvasW, kBarX + invPanelColumns(wide) * kSlotStep + margin);
}

// Top of the panel part inside the sidebar: rows that do not reach into the
// sidebar leave the map visible there.
int LoLEngine::invPanelSidebarTop() const {
	const int cols = invPanelColumns(true);
	int top = kBarY;
	for (int r = 1; r <= kRows; ++r) {
		const int n = CLIP<int>(kInvSize - kBarSlots - (r - 1) * cols, 0, cols);
		if (kBarX + n * kSlotStep + 1 > Screen::SCREEN_W)
			top = kBarY - r * kSlotStep - 2;
	}
	return top;
}

void LoLEngine::invPanelUpdate() {
	if (!_invPanelCanvas)
		return;

	const bool ui = invPanelUiVisible();
	const bool wide = ui && _screen->isSidebarVisible();
	const bool open = ui && _invPanelOpen;

	uint32 sig = (ui ? 1 : 0) | (wide ? 2 : 0) | (open ? 4 : 0) | (combatPauseButtonState() << 3) | (_inventoryCurItem << 5);
	if (open) {
		for (int i = 0; i < kInvSize; ++i)
			sig = sig * 31 + _inventory[i];
	}

	if (sig != _invPanelSig || ui != _invPanelButtonShown || open != _invPanelShown || wide != _invPanelWide) {
		_invPanelSig = sig;
		if (ui)
			invPanelDraw(open, wide);
		_screen->markGameOverlayDirty();
		_sidebarNextUpdate = 0;	// update the part in the sidebar right away
	}

	_invPanelButtonShown = ui;
	_invPanelShown = open;
	_invPanelWide = wide;

	Common::Rect rects[Screen::kMaxOverlayRects];
	int n = 0;
	if (ui)
		rects[n++] = Common::Rect(kBtnX, kBtnY, kBtnX + kBtnW, kBtnY + kBtnH);
	if (open)
		rects[n++] = Common::Rect(kPanelX, kPanelTop, MIN<int>(invPanelRight(wide), Screen::SCREEN_W), kBarY);
	if (open && wide)
		rects[n++] = Common::Rect(kPanelRight43, kBarY, Screen::SCREEN_W, kBarY + 1);
	_screen->setGameOverlay(_invPanelCanvas, _invPanelCanvasW, rects, n);
}

void LoLEngine::invPanelDrawSlot(int x, int y, int slot) {
	uint8 *s = _invPanelScratch;
	const int pw = Screen::SCREEN_W;
	for (int i = 0; i < kSlotShape; ++i)
		memset(s + i * pw, _invPanelColBg, kSlotShape);

	// Same look as the bar: every other slot is mirrored.
	_screen->drawShapeToBuffer(s, _gameShapes[4], 0, 0, (slot & 1) ? 0 : 1);
	if (_inventory[slot])
		_screen->drawShapeToBuffer(s, getItemIconShapePtr(_inventory[slot]), 1, 1, 0);

	const int w = MIN<int>(kSlotShape, _invPanelCanvasW - x);
	const int h = MIN<int>(kSlotShape, kBarY - y);
	for (int i = 0; i < h; ++i)
		memcpy(_invPanelCanvas + (y + i) * _invPanelCanvasW + x, s + i * pw, w);
}

void LoLEngine::invPanelDrawButtons(bool open) {
	const int cw = _invPanelCanvasW;
	const uint8 *c = _invPanelColArrow;

	// Red stone from an inventory slot shape, framed in black.
	uint8 *s = _invPanelScratch;
	const int pw = Screen::SCREEN_W;
	for (int i = 0; i < kSlotShape; ++i)
		memset(s + i * pw, _invPanelColBg, kSlotShape);
	_screen->drawShapeToBuffer(s, _gameShapes[4], 0, 0, 0);
	for (int y = 0; y < kBtnH; ++y) {
		uint8 *row = _invPanelCanvas + (kBtnY + y) * cw + kBtnX;
		const int sy = (kBtnY + y < kBtnSplit) ? y : y - (kBtnSplit - kBtnY);
		memcpy(row, s + MIN(sy, kSlotShape - 1) * pw, kBtnW);
		row[0] = c[3];
		if (y == 0 || kBtnY + y == kBtnSplit)
			memset(row, c[3], kBtnW);
	}

	// Expand: up arrow, collapse: down arrow.
	for (int y = 0; y < 7; ++y) {
		const char *line = kArrow[open ? 6 - y : y];
		uint8 *row = _invPanelCanvas + (kBtnY + 2 + y) * cw + kBtnX + 2;
		for (int x = 0; x < 9; ++x) {
			if (line[x] != '.')
				row[x] = (line[x] == '1') ? c[0] : c[2];
		}
	}

	// Combat pause bars: dark when off, blue with a gold rim when on, gold
	// while the game is held.
	const int state = combatPauseButtonState();
	const uint8 rim = state ? c[0] : c[3];
	const uint8 fill = (state == 2) ? c[1] : (state ? c[2] : c[4]);
	const int top = kBtnSplit + 2, bottom = Screen::SCREEN_H - 2;
	for (int b = 0; b < 2; ++b) {
		const int l = kBtnX + (b ? 7 : 3), r = l + 2;
		for (int y = top; y <= bottom; ++y) {
			uint8 *row = _invPanelCanvas + y * cw;
			for (int x = l; x <= r; ++x)
				row[x] = (x == l || x == r || y == top || y == bottom) ? rim : fill;
			row[r + 1] = c[3];
		}
		memset(_invPanelCanvas + (bottom + 1) * cw + l + 1, c[3], 3);
	}
}

void LoLEngine::invPanelDraw(bool open, bool wide) {
	const int cw = _invPanelCanvasW;
	invPanelDrawButtons(open);

	if (!open)
		return;

	const int right = invPanelRight(wide);
	for (int y = kPanelTop; y < kBarY; ++y) {
		uint8 *row = _invPanelCanvas + y * cw;
		memset(row + kPanelX, _invPanelColBg, right - kPanelX);
		row[kPanelX] = row[right - 1] = _invPanelColFrame;
	}
	memset(_invPanelCanvas + kPanelTop * cw + kPanelX, _invPanelColFrame, right - kPanelX);

	if (wide) {
		// Step down where the upper rows end, so the map stays visible.
		const int top = invPanelSidebarTop();
		const int edge = Screen::SCREEN_W - 1;
		for (int y = kPanelTop; y < top; ++y)
			_invPanelCanvas[y * cw + edge] = _invPanelColFrame;
		if (top < kBarY)
			memset(_invPanelCanvas + top * cw + edge, _invPanelColFrame, right - edge);
		// Close the bottom row where there is no inventory bar below it,
		// with the same line the bar has along its top.
		uint8 *line = _invPanelCanvas + kBarY * cw;
		const int slotsEnd = kBarX + invPanelColumns(true) * kSlotStep + 1;
		for (int x = kPanelRight43; x < right; ++x)
			line[x] = (x < slotsEnd) ? _invPanelColLine : _invPanelColFrame;
	}

	// Rows grow upwards from the bar and continue where the bar ends. Upper
	// rows are drawn first so each row's frame overlaps the one above, as in
	// the bar.
	const int cols = invPanelColumns(wide);
	for (int r = kRows; r >= 1; --r) {
		for (int c = 0; c < cols; ++c) {
			const int idx = kBarSlots + (r - 1) * cols + c;
			if (idx >= kInvSize)
				break;
			invPanelDrawSlot(kBarX + c * kSlotStep, kBarY - r * kSlotStep, (_inventoryCurItem + idx) % kInvSize);
		}
	}
}

void LoLEngine::invPanelPasteToSidebar(uint8 *buf, int w) {
	if (!_invPanelShown || !_invPanelWide)
		return;
	for (int y = invPanelSidebarTop(); y <= kBarY; ++y)
		memcpy(buf + y * w, _invPanelCanvas + y * _invPanelCanvasW + Screen::SCREEN_W, CLIP<int>(invPanelRight(true) - Screen::SCREEN_W, 0, w));
}

bool LoLEngine::interceptMouseDown(int x, int y, bool rightButton) {
	// The sidebar map's zoom button.
	if (!_sidebarZoomBtn.isEmpty() && _screen->isSidebarVisible()) {
		const int sx = x - _screen->getGameOffsetX() - Screen::SCREEN_W;
		if (_sidebarZoomBtn.contains(sx, y)) {
			if (!rightButton) {
				_sidebarZoomed = !_sidebarZoomed;
				_sidebarNextUpdate = 0;
			}
			return true;
		}
	}

	if (!_invPanelButtonShown)
		return false;

	if (_screen->getSidebarWidth())
		x -= _screen->getGameOffsetX();

	if (x >= kBtnX && x < kBtnX + kBtnW && y >= kBtnY && y < kBtnY + kBtnH) {
		if (!rightButton) {
			if (y < kBtnSplit)
				_invPanelOpen = !_invPanelOpen;
			else
				combatPauseToggle();
		}
		return true;
	}

	if (!_invPanelShown || x < kPanelX || x >= invPanelRight(_invPanelWide) || y < kPanelTop || y >= kBarY)
		return false;
	if (_invPanelWide && x >= Screen::SCREEN_W && y < invPanelSidebarTop())
		return false;

	// Inside the panel: never let the click reach the game below.
	if (rightButton || x < kBarX)
		return true;

	const int cols = invPanelColumns(_invPanelWide);
	const int c = (x - kBarX) / kSlotStep;
	const int r = (kBarY - y + kSlotStep - 1) / kSlotStep;
	if (c < cols && r >= 1 && r <= kRows) {
		const int idx = kBarSlots + (r - 1) * cols + c;
		if (idx < kInvSize)
			invPanelClickSlot((_inventoryCurItem + idx) % kInvSize);
	}
	return true;
}

void LoLEngine::invPanelClickSlot(int slot) {
	const Item slotItem = _inventory[slot];
	const Item hItem = _itemInHand;
	if (!slotItem && !hItem)
		return;

	if ((_itemsInPlay[hItem].itemPropertyIndex == 281 || _itemsInPlay[slotItem].itemPropertyIndex == 281) &&
	        (_itemsInPlay[hItem].itemPropertyIndex == 220 || _itemsInPlay[slotItem].itemPropertyIndex == 220)) {
		// Merge the ruby of truth, as clickedInventorySlot() does (without
		// its animation, which is made for the bar).
		_inventory[slot] = 0;
		KyraEngine_v1::snd_playSoundEffect(99);
		deleteItem(slotItem);
		deleteItem(hItem);
		setHandItem(0);
		_inventory[slot] = makeItem(280, 0, 0);
	} else {
		setHandItem(slotItem);
		_inventory[slot] = hItem;
	}
}

} // End of namespace Kyra

#endif // ENABLE_LOL
