// HUD bar drawing TU (config/tu_split.csv tu 89, 0x48430-0x48680, .CRT$XCU segment 83).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include "core/consts/oldnames.h"
#include "render/hudbar.h"

// The file's own constants, in the game's order (row 96 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "render/texrect.h"
const float krBarTextureWidth  = 64.0f;
const float krBarTextureHeight = 32.0f;
const float krBarCapWidth      = 38.0f;
const float krBarCapHeight     = 19.0f;
const float krBarFirstPixel    = 0.0f;
const float krBarBorder        = 1.0f;

CVec2 kFrameOffset(1.0f, 1.5f);                                         // 0x003FC9E0 pixels of the same texture; nothing is known to read the rectangle made of these
CVec2 kFrameTextureSize(64.0f, 32.0f);                                  // 0x003FC9E8
CVec2 kFrameSize(62.0f, 28.0f);                                         // 0x003FC9F0
float g_hudGridLeft = krBarBorder / krBarTextureHeight;                 // 0x0054F394 0.03125 the bar's top; the HUD files read it too
float g_hudGridRight = (krBarTextureHeight - krBarBorder * 2.0f) / krBarTextureHeight; // 0x0054F374 0.9375 the bar's bottom; the HUD files read it too
const float krPieceFirstPieceEdgeU = krBarCapWidth / krBarTextureWidth; // 0x0054F39C 0.59375
const float krRightEdgeU = (krBarTextureWidth - krBarCapHeight) / krBarTextureWidth; // 0x0054F36C 0.703125
const float krMiddleLeft = krPieceFirstPieceEdgeU;                      // 0x0054F380 0.59375
const float krMiddleEnd = krRightEdgeU;                                 // 0x0054F37C 0.703125
const CTexRect kBarFrameTexRect = CTexRect::OfPicture(kFrameOffset, kFrameSize, kFrameTextureSize); // 0x0054F358 ? ? ? ?

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants96(float r) { return r * krBarFirstPixel; }

// Texture-atlas coordinates of the bar pieces. Dynamically initialised (seg 83, 0x2646F0-0x264790),
// so the two copies are initialised from the first two.
// b3x: the first two are the globals the other HUD files read as well (0x48443 / 0x4844B read 0x54F394 / 0x54F374).
#define kBarTop    g_hudGridLeft
#define kBarBottom g_hudGridRight

// FUNCTION: 0x00048430
// Draws a bar as up to three textured rectangles: a left part filled to fill[0], the middle,
// and a right part from 1 - fill[1]. Corners and UVs are pairs (top-left, bottom-right).
void DrawSplitBar(CHudSprite *spr, void *ctx)
{
    CHudElement *e = (CHudElement *)spr;
    const float *fill = (const float *)ctx;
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
        uvs[n - 1] = CVec2(krPieceFirstPieceEdgeU, kBarBottom);
        n += 2;
    }

    uvs[n - 2] = CVec2(krMiddleLeft, kBarTop);
    uvs[n - 1] = CVec2(krMiddleEnd, kBarBottom);

    if (fill[1] > 0.0f) {
        float x = (1.0f - fill[1]) * e->m_size.x;
        CVec2 &end = corners[n - 1];
        end.x = x;
        end.y = e->m_size.y;
        corners[n].x = x;
        corners[n].y = 0.0f;
        uvs[n] = CVec2(krRightEdgeU, kBarTop);
        uvs[n + 1] = CVec2(1.0f, kBarBottom);
        n += 2;
    }

    corners[n - 1].x = e->m_size.x;
    corners[n - 1].y = e->m_size.y;

    Set2DTexture(g_hudBarTexture);
    Draw2DRects(&e->m_colour, &e->m_pos, corners, n / 2, uvs);
}

// The difference with its result assigned to a local before the return. h15b: the extra copy is what lets the game's
// y add read a.y from memory after the copy-out (`return CVec2(..)` directly, as the header's operator-: 12).
static __forceinline CVec2 SubVec2(const CVec2 &p, const CVec2 &q)
{
    CVec2 out;
    out = CVec2(p.x - q.x, p.y - q.y);
    return out;
}

// FUNCTION: 0x000485f0 (MATCH h15b 12 -> 0: SubVec2 above, the step named, `a` added on the right. Earlier forms, all 12 or worse: esc278: named s = (b-a)*t then r.x = a.x + s.x / r.y = s.y + a.y in both operand orders (12; the compiler canonicalises the add operands), CVec2(..) of that (43), adding into the s copy (19); esc574: the game adds a.x + s.x but s.y + a.y (x loads a.x first, y loads the copied s.y first), so one header operator+ cannot give both; `CVec2(a) + ..` (50), `a + CVec2(b - a) * t`, `a + CVec2((b - a) * t)`, a named r (all 12); esc597: a repeated `r = a + (b - a) * t` / `s = (b - a) * t`, declared-then-assigned d and s, a float t copy, a const-ref alias of a, `CVec2 r; r = ..` (12), `r = a; r = r + ..` (50), `d = b - a; d = d * t` (29); permuter 310 variants: 12; same stall class as Draw2DPool 0x1C6500's scaled.x (x and y of one operator use take opposite orders); best score 12)
// `extern inline` (a COMDAT in the game): the callers keep nothing in a free register over the call (0xDB4E0).
extern inline __declspec(noinline) CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t)
{
    CVec2 step = SubVec2(b, a) * t;
    return step + a;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// ==== end datadefs ====
