// PC port: Widescreen Fill's 3D views (docs/research/pc-port.md "Ultrawide: Widescreen Fill").
//
// The game's views: CGraphicsManager::SetView 0x2F380 / SetSplitViews 0x2F480 write each view slot's (g_graphicsManager
// + 0x90 + n * 0xA0, a CViewCamera: 0x4D6200 / 0x4D62A0) ratio (+0x74, CViewCamera::m_aspect) and view-window scale
// (+0x70, m_windowScale). CViewCamera::Update 0x1C8A60 turns them into the RenderWare view window every frame:
// x = tan(fov / 2) * scale, y = x / ratio. 4:3 is (4/3, 1.0); the console's 16:9 (m_widescreen, On) is (16/9, 1.2),
// split screen top / bottom (32/9, 1.62) and side by side (8/9, 0.75). So On's view is 1.2x wider and 1.2 / 1.33 = 0.9x
// as tall as 4:3's (pc-port.md "Widescreen field of view").
//
// Fill multiplies both by k = aspect / (16/9): the vertical view stays On's (y = x / ratio unchanged), the horizontal
// one widens to the display's shape (Hor+ from On; at 16:9 k = 1 and Fill is On). The game's 640x480 back buffer holds
// the wider picture anamorphically (port/gfx/gfx.cpp widens the render targets by aspect / (4/3)).
//
// What else reads the shape (checked, pc-port.md): RenderWare's frustum (culling) comes from the view window, so it
// widens with it; the flare, the speed streaks (render/streaks), the front end's 3D (fe3d) and the reflections read the
// same view window. The level of detail does not: the views' +0x90 (g_invViewWidth = 1 / view window x, written after
// each Update) scales the car LOD switch distances (g_lodSwitchDistances 0x4D61D8: 15 / 30 / 60 m, DrawModel 0x18DE00)
// and the traffic ones (20 / 80 m, trafficmodels) by 1 / x, so a wider window would switch cars to lower detail k
// times nearer although they cover the same pixels. Fill multiplies those five distances by k as well. The boost blur
// (ComputeBoostFx 0x179C90) divides its x extent by the scale: in screen fractions, so the same blur in pixels.
//
// Applied in two places: SetView / SetSplitViews below (the real members; the originals are renamed in
// port/src/render/radialblur.cpp) and once per frame (PortWideViewsFrame, from D3DDevice_Swap through
// PortHudLayoutFrame), which also follows a window resize or a settings change and restores the game's values when
// Fill is left. Values are recognised by what they hold: the game's own pairs, or the ones this file wrote.
#include "render/graphicsmgr.h"

#include <port/settings.h>

#include "../gfx/gfx.h"

#include <stdio.h>

void PortSetViewXbox(CGraphicsManager *gm, int view);   // port/src/render/radialblur.cpp: the original bodies
void PortSetSplitViewsXbox(CGraphicsManager *gm);

namespace {

struct Shape { float ratio, scale; };
// the game's 16:9 shapes (SetView, SetSplitViews' top / bottom and side by side; 0.75 = g_k3A55F8)
const Shape kOn[] = {{16.0f / 9.0f, 1.2f}, {3.5555556f, 1.62f}, {0.8888889f, 0.75f}};
const int kSlots = 2;                 // the views SetView / SetSplitViews write (0x4D6200, 0x4D62A0)
Shape s_base[kSlots];                 // the game's pair a slot held before Fill widened it
float s_slotK[kSlots];                // the factor applied to it (0 = the game's own values)
const float kLod[5] = {15.0f, 30.0f, 60.0f, 20.0f, 80.0f};   // g_lodSwitchDistances (gameobj.cpp, InitViewsAndFonts)
float s_lodK;                         // the factor applied to them (0 = the game's own)

float *SlotField(int slot, int ofs) { return (float *)((char *)&g_graphicsManager + 0x90 + slot * 0xA0 + ofs); }

// The factor for Fill: the picture's aspect over 16:9 (1 when Fill is off or the game is at 4:3)
float FillFactor()
{
    if (PortSettingsGet().widescreen != WIDE_FILL || !g_graphicsManager.m_widescreen || gfx::IsHeadless())
        return 1.0f;
    float k = gfx::DisplayAspect() / (16.0f / 9.0f);
    return k > 1.0f ? k : 1.0f;
}

void ApplySlot(int slot, float k)
{
    float *scale = SlotField(slot, 0x70), *ratio = SlotField(slot, 0x74);
    if (s_slotK[slot] != 0.0f && *ratio == s_base[slot].ratio * s_slotK[slot] &&
        *scale == s_base[slot].scale * s_slotK[slot]) {   // ours: re-scaled for a new factor
        if (s_slotK[slot] != k) {
            *ratio = s_base[slot].ratio * k;
            *scale = s_base[slot].scale * k;
            s_slotK[slot] = k;
        }
        return;
    }
    s_slotK[slot] = 0.0f;
    for (const Shape &s : kOn)
        if (*ratio == s.ratio && *scale == s.scale) {   // the game's own 16:9 pair
            s_base[slot] = s;
            *ratio = s.ratio * k;
            *scale = s.scale * k;
            s_slotK[slot] = k;
            return;
        }
}

void ApplyLod(float k)
{
    float *d = (float *)((char *)&g_graphicsManager + 0x68);
    bool ours = s_lodK != 0.0f, game = true;
    for (int i = 0; i < 5; i++) {
        ours = ours && d[i] == kLod[i] * s_lodK;
        game = game && d[i] == kLod[i];
    }
    if (!ours && !game) {   // other values (not set yet, or changed by something else): leave them
        s_lodK = 0.0f;
        return;
    }
    if (ours && s_lodK == k)
        return;
    for (int i = 0; i < 5; i++)
        d[i] = kLod[i] * k;
    s_lodK = k;
}

// The Vehicle detail setting (pc-port.md "Graphics settings"): the same five distances times 1, 2 or 4, on top of
// Fill's factor
float VehicleFactor()
{
    int d = PortSettingsGet().vehicleDetail;
    return d == DETAIL_ULTRA ? 4.0f : d == DETAIL_HIGH ? 2.0f : 1.0f;
}

void Apply()
{
    float k = FillFactor();
    float before[kSlots + 1];
    for (int i = 0; i < kSlots; i++) {
        before[i] = s_slotK[i];
        ApplySlot(i, k);
    }
    before[kSlots] = s_lodK;
    ApplyLod(k * VehicleFactor());
    // one line whenever a factor changes (a load, a resize, a settings change)
    bool changed = s_lodK != before[kSlots];
    for (int i = 0; i < kSlots; i++)
        changed = changed || s_slotK[i] != before[i];
    if (changed && (k != 1.0f || s_lodK != 1.0f))
        fprintf(stderr, "deburn3: Widescreen Fill x%.4f / vehicle detail: views %.3f/%.3f %.3f/%.3f (ratio/scale), LOD x%g\n", k,
                *SlotField(0, 0x74), *SlotField(0, 0x70), *SlotField(1, 0x74), *SlotField(1, 0x70), s_lodK);
}

} // namespace

void PortWideViewsFrame() { Apply(); }

void CGraphicsManager::SetView(int view)
{
    PortSetViewXbox(this, view);
    Apply();
}

void CGraphicsManager::SetSplitViews()
{
    PortSetSplitViewsXbox(this);
    Apply();
}
