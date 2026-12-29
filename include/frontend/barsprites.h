// Panels, bars and meters of the menus (src/frontend/render/medalpilesprite.cpp to barsprite.cpp):
// each function fills a CFeSpriteDef like CFeSpriteDef::SetupText (0xF9C00) and installs its own draw callback.
// They are really members of CFeSpriteDef (frontend/feicons.h).
#ifndef FRONTEND_BARSPRITES_H
#define FRONTEND_BARSPRITES_H

#include "frontend/feicons.h"

// SetupPanelEx's `flags`: how the framed panel is drawn (DrawFePanelEx, render/panelexdraw.cpp).
enum
{
    FEPANEL_OPEN_START  = 0x001,        // the first corner is pulled out by the edge width
    FEPANEL_OPEN_END    = 0x002,        // the last one
    FEPANEL_SMALL       = 0x004,        // 16-pixel corners
    FEPANEL_LINE_LEFT   = 0x008,
    FEPANEL_LINE_RIGHT  = 0x010,
    FEPANEL_GRADIENT_A  = 0x020,        // direction of the top and bottom lines' gradient
    FEPANEL_GRADIENT_B  = 0x040,
    FEPANEL_PLAIN       = 0x080,        // filled with black (m_black) instead of the dark frame colour; no call sets it
    FEPANEL_OTHER_TEX   = 0x100,        // the other corner textures

    FEPANEL_LINES       = 0x018,        // left and right
    FEPANEL_BOX         = 0x01B,        // both corners and both lines, as most panels have it
    FEPANEL_SMALL_BOX   = 0x01F
};

// The flags of a bar behind a row (FeDrawListBar, render/listbar.cpp).
enum
{
    FELISTBAR_END    = 1,               // with its right end, else the middle goes on
    FELISTBAR_BRIGHT = 2,               // the middle is brighter than the ends
    FELISTBAR_LARGE  = 4
};

struct CFeSpriteSetup : CFeSpriteDef
{
    // 0xFA780: this on the stack, size=ECX, pivot=EDX, anchor=ESI, ret 4.
    void SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size);
    // 0xFAD30: as SetupPanel, with `flags` (FEPANEL_) and `wideFrame` (not 0 = the frame in one blue) at +0x28/+0x2C, ret 0xC.
    void SetupPanelEx(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int flags, int wideFrame);
    // 0xFB810: width in XMM1 (height g_barHeight), pivot=ECX, anchor=EDX, the rest on the stack. Two arrows: `a` = the end of
    // the left one, `b` = the gap between their tips.
    void SetupBar(const CVec2 *anchor, const CVec2 *pivot, float width, float a, float b, const CVec4 *colour);
    // 0xFA4E0: this=ECX, missing=EBX, pivot=ESI, anchor=EDI, gold/silver/bronze on the stack (ret 0xC).
    void SetupMedalPile(const CVec2 *anchor, const CVec2 *pivot, int gold, int silver, int bronze, int missing);
};

void DrawFeMedalPile(CFeSpriteDef *spr, void *ctx);         // 0xFA5F0
void DrawFePanel(CFeSpriteDef *spr, void *ctx);         // 0xFA840
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx);       // 0xFAE00
void DrawFeBar(CFeSpriteDef *spr, void *ctx);           // 0xFB900
extern CVec2 g_barTipSize;              // 0x00409880: the size of the bar's arrow in pixels; the bar is as high as its arrow
#define g_barTipWidth g_barTipSize.x
#define g_barHeight   g_barTipSize.y

#endif
