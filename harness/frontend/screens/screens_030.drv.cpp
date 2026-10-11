// Harness driver for src/frontend/screens/screens_030.cpp.
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_R7B
#include "screen_standins.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"

CRaceState g_raceState;
char g_fe_56D810[16];
char g_fe_467738[16];
struct SFeCell { float a; float b; bool c; };
struct SFeStep { int a; int b; int c; };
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
void __stdcall BoardApply(SBoardFlag flag) { CONV_STACK(flag); SS_ALIGNED_FRAME(); g_ssSink[4] = *(int *)&flag; g_ssClob(); }
void DrawFeCellFitA() { g_ssClob(); }
void FeDrawCellTextA() { g_ssClob2(); }
// 0xED6C0 (this on the stack, ret 4), 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18).
void C_vt_003AB4A8::Func_ED6C0() { CONV_STACK_THIS(); SS_ALIGNED_FRAME(); g_ssSink[7] = m_10; g_ssClob(); }
bool C_vt_003AB4A8::Func_ECB60(int a, void *b, void *c, void *d, bool flag, const void *e, const void *f)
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

struct SBoardIconCtx { char raw[0x44]; };       // the layouts are in the source file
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
    BoardIconStrip(&g_stripOrigin, &g_stripScale, 0, &g_stripTint, &g_stripCtx);
}
