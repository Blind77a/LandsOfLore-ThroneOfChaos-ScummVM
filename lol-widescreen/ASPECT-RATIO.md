# Aspect ratio and the live automap — notes from another LoL port

These notes come from a different *Lands of Lore* port
(<https://github.com/vaskes/LOL>, public, GPLv3, derived from ScummVM
2026.4.0). We took the **idea** of a live automap sidebar and an expandable
backpack from this fork; no code from this repository was copied, both
features were written from scratch. This document is offered as feedback on
two aspect-ratio problems we see in the current implementation
(`lol-widescreen` at `2833a35c`), with our solution as a reference. Feel free
to take whatever is useful.

## 1. `428x200` is not a 16:9 pixel grid

`engines/kyra/engine/lol.h:1300` defines `kSidebarWidth = 108`, so the output
surface is `320 + 108 = 428` by `200` cells. In square pixels that is
`428 / 200 = 2.14:1`, not 16:9. The README says the result is 16:9 "with
aspect ratio correction (the original's tall pixels)", and that is the crux:
the geometry is only right if the output path stretches the 200 rows to 240
(the legacy 1.2 pixel-aspect ratio of 320x200). Even then `428 x 240 = 1.7833`,
not `1.7778`; an exact 16:9 at 240 rows needs 426.67 columns.

So the 16:9 claim is backend-dependent:

* on a path that applies the 1.2 vertical stretch it is ~16:9;
* on a square-pixel path (integer scaling, screenshots, video capture, GL/SDL
  backends that do not apply the legacy correction) the same frame is 2.14:1,
  and the 4:3 game field ends up either squeezed horizontally by ~17% or
  letterboxed, depending on how the window is filled.

**What we do instead.** The frame is a true square-pixel 16:9 surface:
`416 x 234 = (16 x 26) x (9 x 26)` cells. The original `320 x 200` field is
placed in it untouched — neither rescaled nor stretched — with a stone band
of 17 cells above and below it (`200 + 17 + 17 = 234`) and a 96-cell panel on
the right (`320 + 96 = 416`; the panel is `96 / 416 = 23 %` of the width). At
content scale 4 the frame is `1664 x 936`. No non-square-pixel arithmetic is
needed anywhere: the frame is 16:9 by construction, and the field keeps its
native cell grid. See `lolcore/game/graphics/screen.h` (`kPanelWidth = 96`,
`kPadY = 17`, `kFrameWidth`, `kFrameHeight`) and
`docs/port/notes/W42.55-THE-FRAME-OF-416x234.md`.

## 2. The automap is cropped to an arbitrary window, not fitted

In `engines/kyra/engine/sidebar_lol.cpp`:

* the map is drawn on a scratch page with fixed cells `7 x 6`
  (`kAtlasCellW = 7`, `kAtlasCellH = 6`, origin `(5, 4)`);
* the visible card is `cardW = w - 9 = 99` px wide, and its height is
  `nearY - 4 - cardY` (normal) or `h - 3 - cardY` (zoomed) — i.e. the height
  is whatever is left over after the level name, the legend and ";NEAR" line;
* then `cropX`/`cropY` pick a window of that size and copy pixels 1:1. There
  is no scaling step at all; the magnifier button only *enlarges the crop
  window* ("more of the level at the same scale").

Consequences:

* any explored area larger than the card is cut at the card edge (e.g. on
  the widescreen screenshot a 15-cell-wide map is `15 * 7 = 105 px` wide in a
  99 px card, so columns are simply lost);
* the aspect ratio of the visible map window is set by the legend layout
  (99 x variable height), not by the map; small maps sit at a fixed 7x6 scale
  with no fitting;
* when the expanded backpack hides the legend, the card suddenly becomes much
  taller while the map stays at fixed scale in a corner (visible in
  `lol-widescreen/screenshots/inventory-16x9.png`: a small map in a tall
  yellow card with most of the card blank).

**What we do instead** (`lolcore/game/engine/lol.cpp`, `updatePanelOverlay`):
the map is rendered into an offscreen buffer (`71 x 62` cell viewport of the
panel plus a 4-cell pad for markers), the explored bounding box is measured,
and then:

* if the map fits a `9 x 9` block viewport, it is scaled by one uniform factor
  `zoom = min(fitW / bw, fitH / bh)`, clamped to `[1.0, 2.0]`, resampled
  nearest-neighbour on both axes with the same factor, and centred in the
  window (the fit field is `55 x 46` cells, leaving 8-cell margins);
* if the map is larger than the viewport, it is drawn 1:1 and scrolled around
  the party, clipped to the window.

Measured on our build: save 89 (explored bbox `34 x 23` cells) -> zoom 1.606
-> `55 x 37`, margins 8/8/12/12; save 93 (`50 x 31`) -> zoom 1.094 -> `55 x 34`,
margins 8/8/14/14. Aspect ratio is preserved in every case because both axes
always use the same factor.

The core of our fitting code:

```cpp
if (mapFit) {
    const int fitW = (kAtlasW - 16) * scale;
    const int fitH = (kAtlasH - 16) * scale;
    double zoom = (double)fitW / (double)bw;
    const double zoomH = (double)fitH / (double)bh;
    if (zoomH < zoom) zoom = zoomH;
    if (zoom > 2.0) zoom = 2.0;
    dw = (int)(bw * zoom + 0.5);
    dh = (int)(bh * zoom + 0.5);
    dx = clipX0 + (clipX1 - clipX0 - dw) / 2;
    dy = clipY0 + (clipY1 - clipY0 - dh) / 2;
} else {
    dx = bx0 + (kAtlasX - kMapPad) * scale;
    dy = by0 + (kAtlasY - kMapPad) * scale;
}
for (int y = 0; y < dh; y++) {
    const int py = dy + y;
    if (py < clipY0 || py >= clipY1 || py < 0 || py >= ch)
        continue;
    const int sy = by0 + (int)((long long)y * bh / dh);
    for (int x = 0; x < dw; x++) {
        const int px = dx + x;
        if (px < clipX0 || px >= clipX1 || px < 0 || px >= cw)
            continue;
        const int sx = bx0 + (int)((long long)x * bw / dw);
        const uint8 *s = &mapPic[((size_t)sy * mapPicW + sx) * 4];
        uint8 *d = &canvas[((size_t)py * cw + px) * 4];
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255;
    }
}
```

(The map is drawn into `mapPic` first and then composited into the panel
canvas; `kAtlasX/Y = SCREEN_W + 13, 33`, `kAtlasW/H = 71, 62`, `kMapPad = 4`.)

## 3. Where our implementation lives

* Port repository: <https://github.com/vaskes/LOL> (GPLv3, derived from
  ScummVM 2026.4.0).
* Map fitting:
  [`lolcore/game/engine/lol.cpp`](https://github.com/vaskes/LOL/blob/d4d389144/lolcore/game/engine/lol.cpp)
  (`LoLEngine::updatePanelOverlay`).
* Frame geometry:
  [`lolcore/game/graphics/screen.h`](https://github.com/vaskes/LOL/blob/d4d389144/lolcore/game/graphics/screen.h)
  (`kPanelWidth`, `kPadY`, `kFrameWidth`, `kFrameHeight`).
* Wave notes:
  [`W42.55-THE-FRAME-OF-416x234.md`](https://github.com/vaskes/LOL/blob/d4d389144/docs/port/notes/W42.55-THE-FRAME-OF-416x234.md),
  [`W42.60-THE-BIG-SQUARE.md`](https://github.com/vaskes/LOL/blob/d4d389144/docs/port/notes/W42.60-THE-BIG-SQUARE.md),
  [`W42.61-THE-FIELD.md`](https://github.com/vaskes/LOL/blob/d4d389144/docs/port/notes/W42.61-THE-FIELD.md).

The expandable backpack was also written from scratch on our side; the
aspect-ratio issues above are about the 16:9 frame and the map card, which is
where the current fork's geometry is most visible.
