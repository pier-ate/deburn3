// Harness driver for src/frontend/flow/C_vt_003AC1B8.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

CEventRequest g_eventRequest;
CLobbySlot *g_fe_463C08;
bool g_fe_463C64;

// 0x5EB90: no arguments, bool in AL, touches only EAX.
bool IsTeamEvent()
{
    int m = g_eventRequest.m_mode;
    if (m == 0 || m == 1)
        return g_eventRequest.m_rules[0] == 3;
    if (m == 2)
        return g_eventRequest.m_rules[1] >= 2 && g_eventRequest.m_rules[1] <= 4;
    if (m == 3)
        return g_eventRequest.m_rules[2] >= 2 && g_eventRequest.m_rules[2] <= 4;
    return m == 4;
}

// 0x717B0 (C_vt_003AC044::Show): this and nine arguments on the stack, ret 0x28.
// Defined with bool isTeam/flag (the real one only passes them on as bools) and bound to the int-typed
// name the unit calls, so LTCG sees byte arguments.
void __stdcall OpenCarShowBool(CCarShowView *screen, int shade, CgsID owner, bool isTeam, bool flag, int one,
                               CgsID car, int colour)
{
    CONV_STACK(screen); CONV_STACK(shade); CONV_STACK(owner); CONV_STACK(isTeam);
    CONV_STACK(flag); CONV_STACK(one); CONV_STACK(car); CONV_STACK(colour);
    g_clob();
    g_sink[0] = shade + isTeam + flag + one + colour + (int)owner + (int)car;
}
#pragma comment(linker, "/alternatename:?OpenCarShow@@YGXPAUCCarShowView@@H_KHHH1H@Z=?OpenCarShowBool@@YGXPAUCCarShowView@@H_K_N2H1H@Z")

C_vt_003AC1B8 g_state120;
// esc329: re-escaped g_fe_463C08 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape[] = { &g_eventRequest, &g_fe_463C08 };

extern "C" __declspec(dllexport) void HarnessEntry(int idx, int msg)
{
    // 0x66511: mov eax,[0x463b20]; ecx=[eax*4+0x463bb0]; edx,eax=[eax*8+0x463b70/74]; push ecx edx eax; call
    CEventView &ev = EventView();
    g_state120.ShowCar(ev.m_cars[ev.m_slot], ev.m_colours[ev.m_slot]);
    // 0x6672d: the first slot
    g_state120.ShowCar(ev.m_cars[0], ev.m_colours[0]);
    g_state120.ShowCar(ev.m_cars[idx], ev.m_colours[idx]);
}
// OnMessage 0x66490 is the real draft body now (src/frontend/flow/C_vt_003AC1B8.cpp, p563).
