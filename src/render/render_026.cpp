// HUD bar drawing TU (config/tu_split.csv tu 89, 0x48430-0x48680, .CRT$XCU segment 83).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "render/hudbar.h"

// Texture-atlas coordinates of the bar pieces. Dynamically initialised (seg 83, 0x2646F0-0x264790),
// so the two copies are initialised from the first two.
static const float kBarTop     = 0.03125f;     // 0x0054F394
static const float kBarBottom  = 0.9375f;      // 0x0054F374
static const float kLeftEnd    = 0.59375f;     // 0x0054F39C
static const float kRightStart = 0.703125f;    // 0x0054F36C
static const float kMidLeft    = kLeftEnd;     // 0x0054F380
static const float kMidRight   = kRightStart;  // 0x0054F37C

// FUNCTION: 0x00048430
// Draws a bar as up to three textured rectangles: a left part filled to fill[0], the middle,
// and a right part from 1 - fill[1]. Corners and UVs are pairs (top-left, bottom-right).
void DrawSplitBar(CHudElement *e, const float *fill)
{
    CVec2 uvs[6];
    CVec2 corners[6];
    int n = 2;

    corners[0].x = 0.0f;
    corners[0].y = 0.0f;

    if (fill[0] > 0.0f) {
        float x = e->m_size.x * fill[0];
        CVec2 &end = corners[n - 1];
        end.x = x;
        end.y = e->m_size.y;
        corners[n].x = x;
        corners[n].y = 0.0f;
        uvs[n - 2] = CVec2(0.0f, kBarTop);
        uvs[n - 1] = CVec2(kLeftEnd, kBarBottom);
        n += 2;
    }

    uvs[n - 2] = CVec2(kMidLeft, kBarTop);
    uvs[n - 1] = CVec2(kMidRight, kBarBottom);

    if (fill[1] > 0.0f) {
        float x = (1.0f - fill[1]) * e->m_size.x;
        CVec2 &end = corners[n - 1];
        end.x = x;
        end.y = e->m_size.y;
        corners[n].x = x;
        corners[n].y = 0.0f;
        uvs[n] = CVec2(kRightStart, kBarTop);
        uvs[n + 1] = CVec2(1.0f, kBarBottom);
        n += 2;
    }

    corners[n - 1].x = e->m_size.x;
    corners[n - 1].y = e->m_size.y;

    Set2DTexture(g_hudBarTexture);
    Draw2DRects(corners, &e->m_colour, &e->m_pos, n / 2, uvs);
}

// FUNCTION: 0x000485f0 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: the last add loads a.y before storing the temporary's y (4 instructions swapped);
// ~20 operator/statement shapes tried (docs/research/pilot-render.md).
CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t)
{
    return a + (b - a) * t;
}
