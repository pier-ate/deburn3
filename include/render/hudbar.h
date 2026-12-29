// The dark bar behind the texts of the HUD and of some tables of the menus. Who wants one makes a sprite and gives it DrawSplitBar
// as its draw function.
#ifndef RENDER_HUDBAR_H
#define RENDER_HUDBAR_H

#include "cg1/twod.h"

extern C2DTexture *g_hudBarTexture;     // 0x0046093C

struct CHudSprite;                      // hud/hudwidget.h
// 0x48430. ctx = the sprite's own two floats (u and v): the shares of the bar's width that its left and right end take, 0 = none.
void DrawSplitBar(CHudSprite *spr, void *ctx);
// 0x485F0: a at t = 0, b at t = 1. Has nothing to do with the bar; its only caller out of line is the map of the menus
// (CB3SatNavComponent::UpdateEntryView 0xDB4E0).
CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t);

#endif
