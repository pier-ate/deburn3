// Front-end sprite set-up helpers that the split filed under net/ (net_002 0xFA780, net_004
// 0xFAD30, net_005 0xFB810): each fills a CFeSpriteDef like CFeSpriteDef::SetupText (0xF9C00)
// and installs its own draw callback. Placeholder names.
// MERGE ITEM: these are CFeSpriteDef members (frontend/feicons.h); declared on a derived view here.
#ifndef NET_FESPRITES_H
#define NET_FESPRITES_H

#include "frontend/feicons.h"

struct CFeSpriteSetup : CFeSpriteDef
{
    // 0xFA780: this on the stack, size=ECX, pivot=EDX, anchor=ESI, ret 4.
    void SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size);
    // 0xFAD30: as SetupPanel plus two words at +0x28/+0x2C, ret 0xC.
    void SetupPanelEx(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a, int b);
    // 0xFB810: width in XMM1 (height g_barHeight), pivot=ECX, anchor=EDX, the rest on the stack.
    void SetupBar(const CVec2 *anchor, const CVec2 *pivot, float width, float a, float b, const CVec4 *colour);
    // 0xFA4E0 (net_001): this=ECX, d=EBX, pivot=ESI, anchor=EDI, a/b/c on the stack (ret 0xC).
    void SetupMeter(const CVec2 *anchor, const CVec2 *pivot, int a, int b, int c, int d);
};

void DrawFeMeter(CFeSpriteDef *spr, void *ctx);         // 0xFA5F0
void DrawFePanel(CFeSpriteDef *spr, void *ctx);         // 0xFA840
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx);       // 0xFAE00
void DrawFeBar(CFeSpriteDef *spr, void *ctx);           // 0xFB900
extern CVec2 g_barTipSize;              // 0x00409880: the size of the bar's arrow in pixels; the bar is as high as its arrow
#define g_barTipWidth g_barTipSize.x
#define g_barHeight   g_barTipSize.y

#endif
