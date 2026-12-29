// The dark bar behind the texts of the HUD and of some tables of the menus. Who wants one makes a sprite and gives it DrawSplitBar
// as its draw function.
#ifndef RENDER_HUDBAR_H
#define RENDER_HUDBAR_H

#include "cg1/twod.h"

struct CHudElement;
typedef void (*HudDrawFn)(CHudElement *e, const float *params);

// A sprite of the HUD (CHudSprite, hud/hudwidget.h) as the bar's draw function sees it.
struct CHudElement
{
    CVec2     m_pos;                    // +0x00
    CVec2     m_size;                   // +0x08
    C2DColour m_colour;                 // +0x10 (copied with movaps)
    char      m_pad[0x3C - 0x20];
    HudDrawFn m_draw;                   // +0x3C
};

extern C2DTexture *g_hudBarTexture;     // 0x0046093C

struct CHudSprite;                      // hud/hudwidget.h
// 0x48430. ctx = the sprite's own two floats (u and v): the shares of the bar's width that its left and right end take, 0 = none.
void DrawSplitBar(CHudSprite *spr, void *ctx);
// 0x485F0: a at t = 0, b at t = 1. Has nothing to do with the bar; its only caller out of line is the map of the menus
// (CB3SatNavComponent::UpdateEntryView 0xDB4E0).
CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t);

#endif
