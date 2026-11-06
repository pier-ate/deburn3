// Stand-ins for 0x97520 (COnlineScreen3ABF84::Refresh, p444_mix): the callees it calls and the
// globals it reads (all owned by other TUs).
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/fetextrecord.h"
#include "gamemodes/modec.h"
#include "gamemodes/modetext.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "hud/hudwidget.h"
#include "common/conv.h"
#include "common/pin.h"
#include <float.h>

static void (*volatile g_rfClob)();
static volatile int g_rfSink[32];
static void *volatile g_rfEsc[8];

int           g_feNextLayer;
CFeWidget    *g_feWidgets;
CFeTexDict    g_feTexDict;
void *volatile g_rfEscape[] = { &g_feTexDict.m_layers, &g_feNextLayer, &g_feWidgets };

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); the real body.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *b = list->heap->freeList;
    if (b) {
        list->heap->freeList = b->next;
        if (b->next)
            b->next->prev = 0;
        b->next = list->used;
        if (list->used)
            list->used->prev = b;
        list->used = b;
    }
    CFeSpriteDef *s = (CFeSpriteDef *)(b + 1);
    *(int *)((char *)s + 0x38) = parent;
    return s;
}

CFont *g_font;
char g_feCameraTarget[16];
CTextBank *g_textBank;
CPlayerKey g_localPlayerKey;
UTF16 g_minusSign = '-';
UTF16 g_thousandSep = ',';
unsigned short *g_feTextHeap;
CVec4 g_feCaptionColour;
CFeTextRecord g_fe_56D850;
CFeTextRecord g_fe_56D250;
UTF16 g_fe_4682E8[16];
struct SFeCellDraw { void *draw; void *xform; CFeTextRecord *record; } g_fe_4678E0;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_4678E0
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_rfEscape2[] = { &g_fe_56D850, &g_fe_56D250, g_fe_4682E8, &g_localPlayerKey, &g_feCaptionColour,
                                 &g_widgetMgr.m_w49D0.m_active, &g_widgetMgr.m_w4A30.m_layer, &g_widgetMgr.m_w4A30.Raw<void *>(0x30), &g_widgetMgr.m_w4A30.Raw<void *>(0x34), &g_feTextHeap };

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell) { g_rfSink[0] = 1; }
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell) { g_rfSink[1] = 2; }

// 0xED140 CB3TableComponent::Func_ED140: this=ECX.
void CB3TableComponent::Func_ED140() { g_rfSink[2] = 1 << (int)this; g_rfClob(); }
// 0xED6C0: this on the stack (ret 4), calls out; realigns the frame.
void CB3TableComponent::Func_ED6C0()
{
    CONV_STACK_THIS();
    CVec4 al;
    al.x = 1.0f;
    g_rfEsc[1] = &al;
    g_rfSink[3] = m_10;
    g_rfClob();
}
// 0x96FE0: stdcall (ret 4), realigns the frame; takes the row in EAX. (0x96BA0 is real source now.)
// 0x8A0E0 InitBoardLayout: no arguments, realigns the frame, calls out.
void InitBoardLayout()
{
    CVec4 al;
    al.x = 1.0f;
    g_rfEsc[2] = &al;
    g_rfClob();
}
// 0xECB60 Func_ECB60: this and c, d, flag, e, f on the stack (ret 0x18), a=EAX, b=ECX; realigns the frame.
bool CB3TableComponent::Func_ECB60(int a, void *c, void *b, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    CVec4 al;
    al.x = 1.0f;
    g_rfEsc[7] = &al;
    g_rfSink[11] = a;
    g_rfClob();
    g_rfSink[12] = (int)b;
    g_rfSink[13] = (int)b + 1;
    g_rfSink[14] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
// 0x1C3A80 DrawFeCellFitA (callback; only its address is stored).
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_rfSink[15] = 3; }
// The board tables 0x96BA0 fills (owned by other TUs).
struct SFeCell { float a; float b; bool c; };
// SFeStep: frontend/online/screens_C_vt_003ABF04.h (esc491)
SFeCell g_fe_467980[14];
SFeStep g_fe_467760[9][5];
CFeTextRecord g_fe_56C850[9][5];
CVec4 g_feColourSelected;
char g_fe_56D810[0x20];
char g_fe_467738[16];
static volatile float g_rfSeed = 3.0f;
float g_fe_56E774 = g_rfSeed + 1.0f, g_fe_56E6B8 = g_rfSeed + 2.0f, g_fe_56E6BC = g_rfSeed + 3.0f, g_fe_56E6E0 = g_rfSeed + 4.0f;
float g_fe_56E6EC = g_rfSeed + 5.0f, g_fe_56E6F0 = g_rfSeed + 6.0f, g_fe_56E6FC = g_rfSeed + 7.0f, g_fe_56E710 = g_rfSeed + 8.0f;
float g_fe_56E750 = g_rfSeed + 9.0f;
void *volatile g_rfEscape3[] = { g_fe_467980, g_fe_467760, g_fe_56C850, g_fe_56D810, &g_feColourSelected };
// 0x96FE0 is real source now; its data and callees (p474_mix):
UTF16 g_fe_467A28[9][5][35];
SBoardStyle g_fe_56D6B0[5];
SBoardStyle g_fe_56D660;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56D660
void *volatile g_rfEscape4[] = { g_fe_467A28, g_fe_56D6B0 };
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall RfUtf8Sink(int a, const char *src) { g_rfSink[16] += *src + a; }
PIN_FUNC(RfUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_rfEsc[3] = dst;
    RfUtf8Sink(1, src);
    g_rfClob();
    g_rfSink[16] += size;
}
// 0x75950 CFeTextRecord::operator= (this=EAX, o=ECX): the real body (src/frontend/screens/screens_008.cpp).
CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_00 = o.m_00;
    m_10 = o.m_10;
    m_14 = o.m_14;
    m_18 = o.m_18;
    m_1c = o.m_1c;
    m_20 = o.m_20;
    m_30 = o.m_30;
    m_34 = o.m_34;
    m_38 = o.m_38;
    m_3c = o.m_3c;
    m_40 = o.m_40;
    m_44 = o.m_44;
    m_text = o.m_text;
    m_4c = o.m_4c;
    return *this;
}
// 0x8A340 / 0x8A610 (callbacks; only their addresses are stored).
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *, const CVec2 *, unsigned short *, const SPromptOwner *, const SPromptText *) { g_rfSink[17] = 4; }
void FeTextBoxSize(CVec2 *, int, SFeTextBox *) { g_rfSink[18] = 5; }
// 0x2C080 FormatWithText: name=ECX, dst and fmt on the stack, cdecl.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_rfSink[6] = 1 << (int)&name;
    g_rfEsc[4] = dst;
    g_rfEsc[5] = (void *)fmt;
    g_rfEsc[6] = (void *)name.text;
    g_rfClob();
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_rfSink[7] = (int)dst;
    g_rfSink[8] = value;
    __asm { xorps xmm0, xmm0 }  // esc186: the game's 0x1B2EF0 is a leaf: asm clobbers, no call
    __asm { xorps xmm1, xmm1 }
    __asm { xorps xmm2, xmm2 }
    __asm { xorps xmm3, xmm3 }
    __asm { xorps xmm4, xmm4 }
    __asm { xorps xmm5, xmm5 }
    __asm { xorps xmm6, xmm6 }
    __asm { xorps xmm7, xmm7 }
    __asm { xor ecx, ecx }
    __asm { xor edx, edx }
    g_rfSink[9] = minDigits + separator;
    return (UTF16 *)g_rfSink[7];
}
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_rfSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_rfSink[10] = (int)font->baseline;
    g_rfSink[10] += *text;
    g_rfClob();
    g_rfSinkF = font->baseline;
    g_rfSinkF = font->baseline + 1.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_rfSink[10]; i++)
        g_rfClob();
}
