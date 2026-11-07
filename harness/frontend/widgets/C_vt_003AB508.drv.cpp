// Harness driver for src/frontend/widgets/C_vt_003AB508.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "net/fesprites.h"
#include "cg1/unicode.h"
#include "core/textbank.h"
#include "common/xmmparam.h"
#include "common/align.h"

void C_vt_003AB508::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
C_vt_003AB508 g_widget;

unsigned short *g_feTextHeap;
CFont *g_fontSmall;
CVec4 g_feColourSelected;
CVec2 g_fe_406850;
float g_fe_56FF78, g_fe_56FF00;
CFeTextBoxParams g_fe_56FF58;
CTextBank *g_textBank;
CFeFade g_feFade;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FF78, g_fe_56FF00
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape508[] = { &g_feTexDict.m_textureId, /* esc284: g_fe_406850 unescaped (game W0 A0) */ &g_fe_56FF58, &g_feColourSelected, &g_feTextHeap };

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
static volatile float g_tbF, g_tbF2;
static void *volatile g_tbEsc[4];
CFeSpriteDef *volatile g_tbSprite;
static __declspec(noinline) void TbClobLib()   // the game's library call: sets xmm0-5, eax, ecx, edx
{
    __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4 __asm xorps xmm5, xmm5 __asm xor eax, eax __asm xor ecx, ecx __asm xor edx, edx
}
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_tbF = height;
    XmmBusy6();
    g_tbF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_tbEsc[3] = (void *)pos;
    g_tbEsc[2] = (void *)pivot;
    char *p = (char *)this;
    g_feSink[10] = p[8];
    // esc431 tried `xor eax,eax` in this asm too (this=EAX -> ESI like the game): 0xBC4F0 310 -> 313, reverted.
    TbClobLib();   // esc609: the asm in its own noinline leaf (this then lives across a call: ESI as the game)
    // was: XmmBusy6(); __asm { xor ecx, ecx } __asm { xor edx, edx }   // esc418: the game's set xmm0-5,eax,ecx,edx (was g_feClob(); XMM7 live across it: 0xBC4F0 329 -> 310)
    g_feSink[14] = p[10];
    g_feSink[11] = p[9];
    g_tbEsc[0] = (void *)fade;
    g_tbEsc[1] = (void *)text;
    g_tbEsc[2] = (void *)params;
    g_feSink[12] = a;
    g_feSink[13] = b;
}

// 0xFAD30 SetupPanelEx: the real body.
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[5] = (int)spr; }
#include "../../../src/net/net_004.cpp"
// 0x1B2CE0 Utf8ToUnicodeChecked: the real body gives the real convention.
#define Utf8ToUnicode Utf8ToUnicode_Unused
#include "../../../src/cg1/string/unicode.cpp"

// The game's caller (0xAF7B0) holds an 8-aligned local.
static __declspec(noinline) void AlignedCaller(const char *a, const char *b, const char *c)
{
    FE_ALIGNED_FRAME();
    g_widget.Func_BC4F0(a, b, c);
}
const char *volatile g_msgA, *volatile g_msgB, *volatile g_msgC;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    AlignedCaller(g_msgA, g_msgB, g_msgC);
}
