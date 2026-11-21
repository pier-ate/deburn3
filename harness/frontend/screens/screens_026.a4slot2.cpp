// Stand-ins for src/frontend/screens/screens_026.cpp's C_vt_003ABEA4::Slot2 (0x88CF0, p490_fe): the callees
// it calls and the board tables it fills (owned by other TUs).
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/onlinefe.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "frontend/fetext.h"
#include "cg1/wstring.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include <stdlib.h>

static void (*volatile g_a4Clob)();
static volatile int g_a4Sink[16];
static void *volatile g_a4Esc[8];

char g_fe_56D810[0x20];
CVec4 g_feColourSelected, g_feCaptionColour;
CFeTextRecord g_fe_56D850;
CFeTextRecord g_fe_56C850[9][5];
SFeStep g_fe_467760[9][5];              // esc491: the shared type (frontend/online/screens_C_vt_003ABF04.h)
UTF16 g_fe_467A28[9][5][35];
UTF16 g_minusSign = '-';
void *volatile g_a4Escape[] = { &g_widgetMgr.m_w49D0.m_active, g_fe_56D810, &g_feCaptionColour, &g_fe_56D850, g_fe_56C850, g_fe_467760,
                                g_fe_467A28, &g_feColourSelected };

// 0x1C3A80 DrawFeCellFitA (callback; only its address is stored).
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_a4Sink[0] = 3; }

// --- 0x89330 (Func_89330, p493_fe) callees and tables ---
// 0x1C3750 / 0x1C4750 / 0x1C4850 (callbacks; only their addresses are stored).
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_a4Sink[11] = 4; }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_a4Sink[12] = 5; }
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell) { g_a4Sink[13] = 6; }
// 0x8A0E0 InitBoardLayout: no arguments, an aligned frame, calls out.
void InitBoardLayout() { ASM_OPAQUE(); ALIGN_NEED(); CVec4 al; al.x = 1.0f; g_a4Esc[3] = &al; g_a4Sink[14] = 1; g_a4Clob(); }
// 0xECB60 CB3TableComponent::Func_ECB60: a=EAX, b=ECX, this and c,d,flag,e,f on the stack (ret 0x18).
bool CB3TableComponent::Func_ECB60(int a, void *c, void *b, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    ALIGN_NEED();
    CVec4 al; al.x = 1.0f; g_a4Esc[4] = &al;
    g_a4Sink[8] = a;
    g_a4Clob();
    g_a4Sink[9] = (int)b;
    g_a4Sink[10] = (int)b + (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
struct SFeCell026 { float a; float b; bool c; };
SFeCell026 g_fe_467980[14];
char g_fe_467738[16];
float g_fe_3EAFEC_tune[11] = { 0, 0, 15, 170, 100, 110, 115, 5, 5, 5, 5 };
float g_fe_56C570 = 1.0f, g_fe_56C59C = 2.0f, g_fe_56C5BC = 3.0f, g_fe_56C5C4 = 4.0f;
CRaceState g_raceState;

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_a4Esc[0] = base;
    g_a4Sink[1] = n + size;
    g_a4Sink[2] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x8A2B0: `this` unused, the argument on the stack (ret 4).
void COnlineScreen3ABF84::ApplyDecrease(int arg) { CONV_STACK(arg); g_a4Sink[3] = arg; g_a4Clob(); }

// 0xED140 CB3TableComponent::Func_ED140: this=ECX.
void CB3TableComponent::Func_ED140() { g_a4Sink[4] = 1 << (int)this; g_a4Clob(); }
// 0xED6C0: this on the stack (ret 4), calls out; realigns the frame.
void CB3TableComponent::Func_ED6C0()
{
    CONV_STACK_THIS();
    ALIGN_NEED();
    CVec4 al;
    al.x = 1.0f;
    g_a4Esc[1] = &al;
    g_a4Sink[5] = m_10;
    g_a4Clob();
}
// 0x63FD0 FormatTime: seconds=XMM0, out on the stack.
static volatile float g_a4F[2];
static __declspec(noinline) void XmmBusyHi()   // w49v/w49y: clobbers XMM1..XMM7 only, so a float held over it stays in XMM0
{
    __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3 __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5 __asm xorps xmm6, xmm6 __asm xorps xmm7, xmm7
}
void FormatTime(UTF16 *out, float seconds)
{
    CONV_STACK(out);
    g_a4F[0] = seconds;            // w49y: seconds held in XMM0 across XmmBusyHi (screens_030.drv.cpp recipe)
    XmmBusyHi();
    g_a4F[1] = seconds;
    g_a4Clob();
    out[0] = 0;
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_a4Sink[7] = (int)dst;
    g_a4Sink[8] = value;
    g_a4Clob();
    g_a4Sink[9] = minDigits + separator;
    return (UTF16 *)g_a4Sink[7];
}
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall A4Utf8Sink(int a, const char *src) { g_a4Sink[10] += *src + a; }
PIN_FUNC(A4Utf8Sink);
// esc416: cg1/string/utf8_real.h here changed no score in the TU: kept.
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_a4Esc[2] = dst;
    A4Utf8Sink(1, src);
    g_a4Clob();
    g_a4Sink[10] += size;
}
