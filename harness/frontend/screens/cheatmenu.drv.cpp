// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/cheatmenu.cpp.
extern const float g_k3A2928 = 100.0f;      // 0x003A2928 (rdataconst.h)
#include "frontend/fescreen.h"
#include "cg1/unicode.h"
#include "track/series.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

extern bool g_debugSwitch_4A1D49;  extern bool g_debugSwitch_4A1D48;  extern bool g_debugSwitch_4A1D47;

// The shared empty slot (0x20CD0) for the entries' unused slots.
void CB3CheatFunctionItem::Decrease() {}
void CB3CheatFunctionItem::Increase() {}
void CB3CheatIntItem::Activate() {}
void CB3CheatBoolItem::Activate() {}
void CB3CheatTimeItem::Activate() {}
void CB3InGameCheatPage::Release() { g_feClob1(); }

// ---- CRT _snprintf (0x243816, outside LTCG): cdecl, lets its pointers escape and writes the buffer.
//      esc690: the body is in cheatmenu.snprintf.nogl.cpp (a /GL leaf is transparent to LTCG, esc689 rule 1).
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...);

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

CB3InGameCheatPage g_debugMenu;
CB3CheatFunctionItem g_e1;
CB3CheatIntItem g_e2;
CB3CheatBoolItem g_e3;
CB3CheatTimeItem g_e4;

extern "C" __declspec(dllexport) void HarnessEntry(UTF16 *buf)
{
    CScreen *s = &g_debugMenu;
    s->Update();
    g_debugMenu.Activate();
    g_debugMenu.BuildList();
    g_debugMenu.RefreshTexts();
    CScreenItemI15 *items[4] = { &g_e1, &g_e2, &g_e3, &g_e4 };
    for (int i = 0; i < 4; i++) {
        items[i]->Decrease();
        items[i]->Increase();
        items[i]->Activate();
        items[i]->FormatText((int)buf);
    }
}
