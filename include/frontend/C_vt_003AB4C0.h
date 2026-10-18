// Widget CB3HelpBarComponent (g_widgetMgr+0x0D08, size 0x78). Only the fields the decompiled
// functions use are named. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB4C0_H
#define FRONTEND_C_VT_003AB4C0_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/felist.h"            // CFeListPos

// A one-entry pick list: the text and its cursor/count pair (0x46889C).
struct CFeHelpText
{
    const unsigned short *text;         // +0x0
    CFeListPos            list;         // +0x4
};

class CB3HelpBarComponent : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xCA8F0
    void Release();                     // 0xCAD90
    bool Func_C9F50();                  // 0xC9F50 (this=ECX; EBP frame with `and esp`)
    void Func_CA700(int pos, bool last);  // 0xCA700 (this on the stack, ret 0xC)
    void SetText(const unsigned short *text, bool a, bool b, float width);   // 0xCAD00 (this EDI, width XMM0, ret 0xC) (W4C: added)
    // 0xCA090 (this=EAX, help=EBX, width=XMM0, `a` and `b` on the stack, ret 8): lays out a help box.
    bool SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b);
    // 0xC9F10 (p33_fe): a one-entry help (text=EAX, b=CL, width=XMM0, this on the stack, ret 4).
    void SetHelpOne(const unsigned short *text, bool b, float width);
    // 0xCAE20 (p33_fe): this=EAX; takes the edges of the four sprites as the hit rectangle.
    void UpdateBounds();
    // 0xCA200 (p244_fe; this=ESI, text on the stack, ret 4): the one-line prompt box.
    bool Func_CA200(const unsigned short *text);
    // 0xCA3A0 (this=EBX, two texts on the stack, ret 8): the two-line prompt box (second text optional).
    bool Func_CA3A0(const unsigned short *text, const unsigned short *text2);

    char          m_0C[0x14 - 0x0C];
    CFeSpriteDef *m_sprites[4];         // +0x14 on layer m_layer (freed 0, 1, 3, 2)
    CFeSpriteDef *m_root;               // +0x24 root node (layer m_layer's m_0C)
    char          m_28[0x78 - 0x28];
};


// p220_fe: the help box sprite's draw callback (0x000C9990) and what it uses.
// The draw context of the help box sprite (+0x20 of the sprite: text, offset, width).
struct CFeHelpCtx
{
    const unsigned short *text;
    float                 offset;
    float                 width;
};
// 0x000C9B00 (not decompiled): lays out one line of the help text from `text` at `pos`, advancing
// both, and fills g_2dCorners/g_2dUVs; returns the rectangle count. Five stack arguments, caller-pop.
int FeHelpLayoutLine(CVec2 *scale, CVec2 *pos, const unsigned short **text, CFeSpriteDef *spr, CFeHelpCtx *ctx);
void DrawHelpBox(CFeSpriteDef *spr, void *ctx);     // 0x000C9990

#endif
