// HUD element drawn through a callback (0x48430 is installed at +0x3C by the HUD set-up code
// 0x4F020, 0x50200, 0x51650, 0x51C70, 0x53ED0, 0x585B0, ...). Names are placeholders.
#ifndef RENDER_HUDBAR_H
#define RENDER_HUDBAR_H

#include "cg1/twod.h"

struct CHudElement;
typedef void (*HudDrawFn)(CHudElement *e, const float *params);

struct CHudElement
{
    CVec2     m_pos;                    // +0x00
    CVec2     m_size;                   // +0x08
    C2DColour m_colour;                 // +0x10 (copied with movaps)
    char      m_pad[0x3C - 0x20];
    HudDrawFn m_draw;                   // +0x3C
};

extern C2DTexture *g_hudBarTexture;     // 0x0046093C

struct CHudSprite;      // include/hud/hudwidget.h: every user installs DrawSplitBar as a CHudSprite callback
// (spr is a CHudElement, ctx the const float *fill[2] pair). One declaration for the whole tree: the
// mangled name has to agree with hudwidget.h's (0x48430).
void DrawSplitBar(CHudSprite *spr, void *ctx);
CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t);

#endif
