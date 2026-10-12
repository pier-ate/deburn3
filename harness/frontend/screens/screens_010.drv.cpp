// Harness driver for src/frontend/screens/screens_010.cpp.
extern const float g_k3A2928 = 100.0f;      // 0x003A2928 (rdataconst.h)
#include "frontend/fescreen.h"
#include "cg1/unicode.h"
#include "track/series.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

volatile float g_timeNow;
bool g_debugSwitch_4A1D47, g_debugSwitch_4A1D48, g_debugSwitch_4A1D49;
char g_mode_4D4C28[0x50];
bool g_mode_4D4C74;
int  g_73B2A8;
int  g_seriesTable[8];

// The shared empty slot (0x20CD0) for the entries' unused slots.
void C_vt_003ABF24::Slot0() {}
void C_vt_003ABF24::Slot1() {}
void C_vt_003AC074::Slot2() {}
void C_vt_003AC01C::Slot2() {}
void C_vt_003ABF64::Slot2() {}
void C_vt_003ABF74::Slot1() { g_feClob1(); }

// ---- CRT _snprintf (0x243816, outside LTCG): cdecl, lets its pointers escape and writes the buffer.
static void *volatile g_snpEscape;
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_snpEscape = buf;
    g_snpEscape = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
PIN_FUNC(_snprintf);

// ---- 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack, caller-pop (hud_text_standins.h).
static volatile int g_u8Sink;
static UTF16 *volatile g_u8Dst;
static void __fastcall Utf8Sink(int a, const char *src) { g_u8Sink += *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_u8Dst = dst;
    Utf8Sink(1, src);
    g_feClob2();
    g_u8Sink += size;
}

C_vt_003ABF74 g_debugMenu;
C_vt_003ABF24 g_e1;
C_vt_003AC074 g_e2;
C_vt_003AC01C g_e3;
C_vt_003ABF64 g_e4;

extern "C" __declspec(dllexport) void HarnessEntry(UTF16 *buf)
{
    CScreen *s = &g_debugMenu;
    s->Slot0();
    g_debugMenu.Activate();
    g_debugMenu.BuildList();
    g_debugMenu.RefreshTexts();
    CScreenItemI15 *items[4] = { &g_e1, &g_e2, &g_e3, &g_e4 };
    for (int i = 0; i < 4; i++) {
        items[i]->Slot0();
        items[i]->Slot1();
        items[i]->Slot2();
        items[i]->Slot3((int)buf);
    }
}
