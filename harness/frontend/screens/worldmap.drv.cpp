// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/worldmap.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_SETTEXT
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0                        // Update's CB3VSelectComponent::Setup (this=ESI, flag=CL; esc251, as ddc)
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/satnav.h"
#include "assets/events.h"
#include "camera/tracktables.h"
#include "core/textbank.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern const unsigned short g_feBlankText[];     // 0x38F358
void *volatile g_74750Escape[] = { &g_singleHelp };

// 0xE2840 IsSelectedLocked (this=ECX).
bool CB3SatNavComponent::IsSelectedLocked()
{
    g_ssSink[0] = (int)this;
    g_ssClob();
    return g_ssSink[1] != 0;
}
typedef bool (CB3SatNavComponent::*PFN_IsSelectedLocked)();
PIN_METHOD(CB3SatNavComponent, IsSelectedLocked, PFN_IsSelectedLocked);  // address taken: keeps this=ECX (ddc)
// 0x157C20 CrashEventHelpTextId (event=EAX).
int CrashEventHelpTextId(int event)
{
    g_ssSink[2] = event;
    g_ssClob();
    return g_ssSink[3];
}
// 0x1585F0 GetEventHelpTextId (type=EAX, title=CL).
int GetEventHelpTextId(int type, bool title)
{
    g_ssSink[4] = type;
    g_ssSink[5] = title;
    g_ssClob();
    return g_ssSink[6];
}
// 0xCAD00: this=EDI, text/a/b on the stack, width in XMM0 (ret 0xC).
void CB3HelpBarComponent::SetText(const unsigned short *text, bool a, bool b, float width)
{
    ALIGN_NEED();
    CONV_STACK(text);
    CONV_STACK(a);
    CONV_STACK(b);
    g_ssF[1] = width;
    g_ssClob();
    char *p = (char *)this;
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI (as the real body; ddc)
        g_ssClob();
        g_ssSink[10] += p[i];
    }
    g_ssSink[7] = (int)text + a + b;
    g_ssSink[8] = ((volatile int *)this)[1];
    g_ssSink[9] = ((volatile int *)this)[2];
}

CB3CrashNavPage g_screen;
static __declspec(noinline) void CallAligned(bool state, bool title)
{
    ALIGN_PROVIDER();
    g_screen.ShowTexts(state, title);
}
extern "C" __declspec(dllexport) void HarnessEntry(bool state, bool title)
{
    CScreen *s = &g_screen;
    s->Update();
    s->Release();
    CallAligned(state, title);
}

// 0x66C9A / 0x671E4 / 0x67242: 0x66C40 and its siblings call it with (a, mode, b).
extern "C" __declspec(dllexport) bool HarnessEntry74940(int a, int mode, int b)
{
    return g_screen.Prepare(a, mode, b);
}
