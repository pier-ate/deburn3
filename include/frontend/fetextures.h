// The icon textures the menus share with the race displays: one array inside g_carSlots (+0x63C, SCarSlotTextures::m_hud),
// filled by LoadHudSlotTextures (names: g_hudSlotTexNames) and indexed by icon number (kRowIcon in eventsummary.cpp, the
// title icons in heading.cpp, the goal marks in recordlist.cpp).
#ifndef FRONTEND_FETEXTURES_H
#define FRONTEND_FETEXTURES_H

#include "core/inobject.h"
class CGtTexture;
#ifndef OWN_g_feSharedIconTextures
#define g_feSharedIconTextures IN_OBJECT(g_carSlots, 0x63c, class CGtTexture *(*)[32])  // 0x00464654..0x004646D4
#else
extern class CGtTexture *g_feSharedIconTextures[32];  // 0x00464654
#endif

// [0] is "FE", the sheet of arrows and other small signs whose places are in g_iconRects (scrollbar.h).
#define g_backdropTexture   (g_feSharedIconTextures[1])      // 0x00464658 letterbox bars, picker panel image
#define g_feLogoTexture         (g_feSharedIconTextures[2])       // 0x0046465C "b3logo", the game's logo
#define g_gridTexture          (g_feSharedIconTextures[3])       // 0x00464660 picker panel image (second)
#define g_feTitleArcTexture (g_feSharedIconTextures[5])       // 0x00464668 the title's blue arc
#define g_circleTexture   (g_feSharedIconTextures[10])      // 0x0046467C
#define g_medalTextures   (g_feSharedIconTextures + 14)     // 0x0046468C gold, silver, bronze
#define g_lobbyIconsTexture   (g_feSharedIconTextures[18])      // 0x0046469C second icon of the buddy, table and award rows
#define g_feSelectArrowTexture (g_feSharedIconTextures[29])   // 0x004646C8 the options menu's left / right arrows

#endif
