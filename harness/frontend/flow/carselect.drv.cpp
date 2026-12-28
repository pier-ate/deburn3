// Harness driver for src/frontend/flow/carselect.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

CEventRequest g_eventRequest;

// 0x5EB90: no arguments, bool in AL, touches only EAX. esc396: the src body (eventrecords.cpp) verbatim;
// the old range-test stand-in also clobbered ECX (xmmclobber GP), which moved ShowCar's owner off ECX:EDX.
bool IsCrashEventRequested()
{
    if (g_eventRequest.m_mode == 0) {
        if (g_eventRequest.m_rules[0] == 3)
            return true;
    } else if (g_eventRequest.m_mode == 1) {
        if (g_eventRequest.m_rules[0] == 3)
            return true;
    } else if (g_eventRequest.m_mode == 2) {
        if (g_eventRequest.m_rules[1] == 2 || g_eventRequest.m_rules[1] == 3 || g_eventRequest.m_rules[1] == 4)
            return true;
    } else if (g_eventRequest.m_mode == 3) {
        if (g_eventRequest.m_rules[2] == 2 || g_eventRequest.m_rules[2] == 3 || g_eventRequest.m_rules[2] == 4)
            return true;
    } else if (g_eventRequest.m_mode == 4) {
        return true;
    }
    return false;
}

// 0x717B0 (CB3CarSelectPage::Show): this and nine arguments on the stack, ret 0x28.
// esc394: the header declares isTeam/flag/one as bool now (the old int declaration made our call site
// widen both with movzx; an alternatename to a bool-typed body could not undo that).
bool __stdcall OpenCarShow(CB3CarSelectPage *screen, int shade, CgsID owner, bool isTeam, bool flag, bool one,
                           CgsID car, int colour)
{
    CONV_STACK(screen); CONV_STACK(shade); CONV_STACK(owner); CONV_STACK(isTeam);
    CONV_STACK(flag); CONV_STACK(one); CONV_STACK(car); CONV_STACK(colour);
    g_clob();
    g_sink[0] = shade + isTeam + flag + one + colour + (int)owner + (int)car;
    return true;
}

CB3CarSelectState g_state120;
// esc329: re-escaped g_eventRequest.m_series (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape[] = { &g_eventRequest, &g_eventRequest.m_series };

extern "C" __declspec(dllexport) void HarnessEntry(int idx, int msg)
{
    // 0x66511: mov eax,[0x463b20]; ecx=[eax*4+0x463bb0]; edx,eax=[eax*8+0x463b70/74]; push ecx edx eax; call
    CEventRequest &ev = g_eventRequest;
    CgsID *cars = (CgsID *)ev.m_cars;
    g_state120.ShowCar(cars[ev.m_slot], ev.m_colours[ev.m_slot]);
    // 0x6672d: the first slot
    g_state120.ShowCar(cars[0], ev.m_colours[0]);
    g_state120.ShowCar(cars[idx], ev.m_colours[idx]);
}
// OnMessage 0x66490 is the real draft body now (src/frontend/flow/carselect.cpp, p563).
