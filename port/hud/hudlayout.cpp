// PC port: the race HUD at the widescreen edges (PC SETTINGS "HUD / MENUS" = Edges; docs/research/pc-port.md "HUD and
// menus at 4:3 in widescreen", "Ultrawide: Widescreen Fill").
//
// With widescreen on, port/xd3d/draw.cpp squeezes the 2D by (4/3) / aspect about the screen's centre (3/4 at 16:9), so
// the game's 640-wide layout becomes an unstretched 4:3 area in the middle of the picture. In that squeezed space the
// picture spans x = -w .. 640 + w with w = 320 * (aspect / (4/3) - 1): 106.7 at 16:9, 253.3 at 21.5:9 (3440x1440). The
// HUD places every widget at an anchor of its player's view rectangle (CB3HUD::GetAlignPos 0x53BE0: rectMin +
// g_hudAnchors[anchor] * (rectMax - rectMin), read by CB3HUDComponent::Init and by the slide-in / slide-out
// transition, which ends on that point), and CB3HUDManager::SetViews 0x53700 sets the rectangles to x = 30 ..
// krScreenRight (610). Widening a rectangle's screen-edge sides by w moves the left / right anchored widgets (POS,
// LAP, speed, boost bar) to the picture's edges with their 30-pixel margins and leaves the centre-anchored ones where
// they are; the widgets keep their shapes because the squeeze applies to them too.
//
// The rectangles are game data: this runs once per frame (D3DDevice_Swap) and widens the sides that still hold the
// game's own values (a race's SetViews writes them again) or the widening it applied last (the aspect can change with
// Fill when the window is resized), or puts them back when the setting is not Edges. A race sets its rectangles at
// load, and the widgets slide in later, so the whole HUD of a race follows. Widgets created before a change keep their
// place until their next transition; a change made in the pause menu (pc-port.md "PC SETTINGS in the pause menu") shows
// when the HUD slides back in on resume.
//
// The same per-frame pass gives Widescreen Fill's views their shape (port/render/wideviews.cpp).
#include "hud/hudwidget.h"

#include <port/settings.h>

#include "../gfx/gfx.h"

void PortWideViewsFrame();   // port/render/wideviews.cpp

namespace {

const float kLeft = 30.0f;   // SetViews' left margin (0x3A7964)
const float kRight = 610.0f; // its right edge (krScreenRight, core/consts/screen.h; 0x54FA98)
float s_applied;             // the widening the rectangles hold (0 = the game's own)

} // namespace

void PortHudLayoutFrame()
{
    PortWideViewsFrame();
    const PortSettings &st = PortSettingsGet();
    bool edges = st.widescreen != WIDE_OFF && st.hudLayout == HUD_EDGES;
    // half the picture's extra width in squeezed 4:3 units: 106.67 at 16:9
    float widen = edges ? 320.0f * (gfx::DisplayAspect() / (4.0f / 3.0f) - 1.0f) : 0.0f;
    if (widen < 0.0f)
        widen = 0.0f;
    int n = g_hudManager.numViews;
    if (n < 1 || n > 2)
        return;
    for (int i = 0; i < n; i++) {
        CB3HUD &p = g_hudManager.players[i];
        if (p.rectMin.x == kLeft || p.rectMin.x == kLeft - s_applied)
            p.rectMin.x = kLeft - widen;
        if (p.rectMax.x == kRight || p.rectMax.x == kRight + s_applied)
            p.rectMax.x = kRight + widen;
    }
    s_applied = widen;
}
