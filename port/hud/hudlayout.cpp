// PC port: the race HUD at the 16:9 edges (PC SETTINGS "HUD / MENUS" = Edges; docs/research/pc-port.md "HUD and
// menus at 4:3 in widescreen").
//
// With widescreen on, port/xd3d/draw.cpp squeezes the 2D by 3/4 about the screen's centre, so the game's 640-wide
// layout becomes an unstretched 4:3 area in the middle of the 16:9 picture. In that squeezed space the 16:9 picture
// spans x = -106.7 .. 746.7. The HUD places every widget at an anchor of its player's view rectangle
// (CB3HUD::GetAlignPos 0x53BE0: rectMin + g_hudAnchors[anchor] * (rectMax - rectMin), read by CB3HUDComponent::Init
// and by the slide-in / slide-out transition, which ends on that point), and CB3HUDManager::SetViews 0x53700 sets the
// rectangles to x = 30 .. g_hudSafeRight (610). Widening a rectangle's screen-edge sides by 106.7 moves the left /
// right anchored widgets (POS, LAP, speed, boost bar) to the 16:9 edges with their 30-pixel margins and leaves the
// centre-anchored ones where they are; the widgets keep their shapes because the squeeze applies to them too.
//
// The rectangles are game data: this runs once per frame (D3DDevice_Swap) and widens the sides that still hold the
// game's own values (a race's SetViews writes them again), or puts them back when the setting is not Edges. A race
// sets its rectangles at load, and the widgets slide in later, so the whole HUD of a race follows. Widgets created
// before a change keep their place until their next transition; the setting is only reachable from the front end.
#include "hud/hudwidget.h"

#include <port/settings.h>

namespace {

const float kLeft = 30.0f;                       // SetViews' left margin (0x3A7964)
const float kWiden = 640.0f * (16.0f / 9.0f) / (4.0f / 3.0f) / 2.0f - 320.0f;   // 106.67: half the extra 16:9 width

} // namespace

void PortHudLayoutFrame()
{
    const PortSettings &st = PortSettingsGet();
    bool edges = st.widescreen && st.hudLayout == HUD_EDGES;
    int n = g_hudManager.layoutMode;
    if (n < 1 || n > 2)
        return;
    for (int i = 0; i < n; i++) {
        CB3HUD &p = g_hudManager.players[i];
        float right = g_hudSafeRight;
        if (edges) {
            if (p.rectMin.x == kLeft)
                p.rectMin.x = kLeft - kWiden;
            if (p.rectMax.x == right)
                p.rectMax.x = right + kWiden;
        } else {
            if (p.rectMin.x == kLeft - kWiden)
                p.rectMin.x = kLeft;
            if (p.rectMax.x == right + kWiden)
                p.rectMax.x = right;
        }
    }
}
