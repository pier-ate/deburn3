// Stand-ins for the callees and data of 0xB9620 CB3BackgroundComponent::Open.
#include "core/inobject.h"
#include "frontend/widgets/widget_standins.h"
#include "app/feloader.h"
#include "frontend/feicons.h"

// 0x1C18A0 CFeSpriteDef::SetupRect: this on the stack, size=ECX, pivot=EDX, anchor=ESI, colour on
// the stack, ret 8. size/pivot go to a pinned __fastcall; anchor is used after the call (ESI).
static CVec4 *volatile g_openSetupRectAligned;
static void __fastcall OpenSinkPair(const CVec2 *a, const CVec2 *b) { g_feSink[12] = (int)a + (int)b; g_feClob(); }
PIN_FUNC(OpenSinkPair);
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    CVec4 av;
    av.x = 1.0f;
    g_openSetupRectAligned = &av;
    CONV_STACK_THIS();
    CONV_STACK(colour);
    g_feSink[11] = *(const int *)&size->x + *(const int *)&pivot->y;   // reads ECX and EDX, as 0x1C18A0
    OpenSinkPair(size, pivot);
    g_feSink[13] = *(const int *)&anchor->x;
    g_feClob();
    g_feSink[14] = *(const int *)&anchor->y + (int)colour + (int)this;
}

// 0x154A0 CB3FrontEnd::Func_154A0: this=EDI, calls out. esc77 (as flow_003's stand-in): a later-created
// callee-saved local takes ESI, so `this` keeps EDI.
void CB3FrontEnd::Func_154A0()
{
    int v = g_feSink[15];
    g_feClob();
    g_feSink[15] = (int)this;
    g_feSink[14] = v;
    g_feClob();
    g_feSink[15] = (int)this;
    g_feSink[13] = v;
}

#define g_fe_4D4248 IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248
CVec4 g_feListColour;                   // 0x00557980
CVec2 g_feUnitUV5576B0[2];              // 0x005576B0
#define g_feTexture464718 IN_OBJECT(g_carSlots, 0x700, CTexture **)  // 0x00464718
// esc312: re-escaped g_fe_4D4248 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_openEscape[] = { &g_feListColour, g_feUnitUV5576B0, &g_feTexture464718, &g_fe_4D4248 };
