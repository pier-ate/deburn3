// Harness driver for src/frontend/screens/screens_030.cpp.
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_R7B
#include "screen_standins.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "cg1/wstring.h"
#include "frontend/fetext.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"

CRaceState g_raceState;
char g_fe_56D810[0x20];
char g_fe_467738[16];
struct SFeCell { float a; float b; bool c; };
// SFeStep: frontend/online/screens_C_vt_003ABF04.h (esc491)
SFeCell g_fe_467980[14];
SFeStep g_fe_467760[9][5];
CFeTextRecord g_fe_56D850;
CFeTextRecord g_fe_56C850[9];
char g_fe_56C880[0x1000], g_fe_56C884[0x1000], g_fe_56C898[0x1000];
const char *g_fe_56C988, *g_fe_56C9D8;
float g_fe_56E008, g_fe_56DFA0, g_fe_56DDE4, g_fe_56E000;
void *volatile g_p30Escape[] = { g_fe_56D810, g_fe_467980, g_fe_467760, &g_fe_56D850, g_fe_56C850, &g_raceState,
                                 &g_textBank };

// 0x8A0E0 InitBoardLayout, 0x8B440, 0x8BFF0: leaves that call out.
void InitBoardLayout() { SS_ALIGNED_FRAME(); g_ssClob(); }
void BoardRowText() { g_ssClob(); g_ssSink[1] = 1; }
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_ssClob(); }
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_ssClob2(); g_ssSink[12] = 2; }
// BoardApply's data and callees.
struct CTexture;
SOnlineBoardRow g_onlineBoard[8];
UTF16 g_fe_467A28[9][5][35];
CVec4 g_feCaptionColour[2];
CVec4 g_feColourSelected;
CTexture *g_fe_4608F4;
UTF16 g_minusSign = '-';
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_4608F4
void *volatile g_p30Escape2[] = { g_fe_467A28, g_feCaptionColour, &g_feColourSelected };
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
// w49q: the real 0x1B2C60 body, plain (not COMDAT): LTCG then knows it writes only EAX/ECX/EDX and memory through dst,
// as the game's callers do (0x8BFF0 keeps the template colour in XMM0 across it).
static const UTF8 kTrail30[256] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
};
static const unsigned long kOffs30[6] = { 0x00000000UL, 0x00003080UL, 0x000E2080UL, 0x03C82080UL, 0xFA082080UL, 0x82082080UL };
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    while (*src != 0 && size > 1) {
        unsigned long ch = 0;
        int extra = kTrail30[(UTF8)*src];
        switch (extra) {
        case 3: ch += (UTF8)*src++; ch <<= 6;
        case 2: ch += (UTF8)*src++; ch <<= 6;
        case 1: ch += (UTF8)*src++; ch <<= 6;
        case 0: ch += (UTF8)*src++;
        }
        *dst++ = (UTF16)(ch - kOffs30[extra]);
        size--;
    }
    *dst = 0;
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
// w49q: IntToWStr / FormatTime / Min keep the opaque clobber stand-ins: with exact callee write sets (leafclob.h)
// the second and third loops hoist their CVec2 constants into XMM2-5, which the game's loops do not (622 vs 615).
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_ssSink[15] = (int)dst;
    g_ssSink[16] = value;
    g_ssClob();
    g_ssSink[17] = minDigits + separator;
    return (UTF16 *)g_ssSink[15];
}
// 0x114E0 Min (cdecl, both on the stack), called out of line by BoardApply. The real 0x114E0 is the
// out-of-line COMDAT copy of maths.h's asm Min, so callers assume the full clobber set (R8, esc172/esc174).
extern "C" int __cdecl Min_114E0(int a, int b) { g_ssSink[19] = a; g_ssClob(); return b; }
PIN_FUNC(Min_114E0);
// 0x63FD0 FormatTime: seconds=XMM0, out on the stack.
static volatile float g_ftF[2];
static __declspec(noinline) void XmmBusyHi()   // w49v: clobbers XMM1..XMM7 only, so a float held over it stays in XMM0
{
    __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3 __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5 __asm xorps xmm6, xmm6 __asm xorps xmm7, xmm7
}
void FormatTime(UTF16 *out, float seconds)
{
    CONV_STACK(out);
    g_ftF[0] = seconds;            // esc352 had it on the stack (game XMM0); (int)(seconds * seconds) for XMM0 scored 0x8BFF0 741 -> 747
    XmmBusyHi();
    g_ftF[1] = seconds;
    g_ssClob();
    out[0] = 0;
}
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell) { g_ssClob2(); }
// 0xED6C0 (this on the stack, ret 4), 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18).
void CB3TableComponent::Func_ED6C0() { CONV_STACK_THIS(); SS_ALIGNED_FRAME(); g_ssSink[7] = m_10; g_ssClob(); }
bool CB3TableComponent::Func_ECB60(int a, void *c, void *b, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    SS_ALIGNED_FRAME();
    g_ssSink[8] = a;
    g_ssClob();
    g_ssSink[10] = (int)b;
    g_ssSink[11] = (int)b + 1;
    g_ssSink[9] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
void C_vt_003ABF04::Slot0() {}
void C_vt_003ABF04::Slot1() {}
void C_vt_003ABF04::Slot2(int) {}
void C_vt_003ABF04::Slot3(int) {}
static C_vt_003ABF04 g_screen;

// 0x1C1930 Draw2DSprite (the draw callback SetImage stores), 0x1C19A0 SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { ASM_OPAQUE(); g_ssSink[26] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

struct SBoardIconCtx { char raw[0x50]; };       // the layouts are in the source file
SBoardIconCtx g_fe_56DB60[8];
void *volatile g_p30Escape3[] = { g_fe_56DB60 };
struct SBoardTint { char raw[0x40]; };
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const SBoardTint *tint,
                            const SBoardIconCtx *ctx);
void *volatile g_stripPin = (void *)&BoardIconStrip;      // a callback: keeps the declared convention
static CVec2 g_stripOrigin, g_stripScale;
static SBoardTint g_stripTint;
static SBoardIconCtx g_stripCtx;
void *volatile g_stripEscape[] = { &g_stripOrigin, &g_stripScale, &g_stripTint, &g_stripCtx };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // 0x8B210 realign16, 0x8B300 realign8
    BoardShow(&g_screen);
    SBoardFlag f;
    f.on = (unsigned char)g_ssSink[19];
    BoardApply(f);
    BoardIconStrip(&g_stripOrigin, &g_stripScale, 0, &g_stripTint, &g_stripCtx);
}
