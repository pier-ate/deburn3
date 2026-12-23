// Stand-ins and data for src/frontend/widgets/C_vt_003AB4D0.cpp 0xD8530 (Func_D8530) and 0xDB4E0 (Func_DB4E0)
// (p539_fe): the CVec2 Lerp (0x485F0), GetTrackValue (0x158770), GetCourse (0x157A60), GetEventCourse
// (0x158120), the profile checks (0x1E050 / 0x1E1A0 / 0x1E2B0), the const tables and the dynamic-initialiser
// constants of the two functions. Everything else they call is real (src) or already stood in by the sibling files.
#include "frontend/C_vt_003AB4D0.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "camera/tracktables.h"
#include "assets/events.h"
#include "game/savegame.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/leafclob.h"

static void (*volatile g_dbClob)();
static volatile int g_dbSink[16];
static volatile float g_dbFSink[4];

// 0x485F0 Lerp (CVec2): a = ECX, b = EDX, result slot + t on the stack. The real body. i5w: a COMDAT here (`extern
// inline`), because Func_DB4E0 keeps no XMM register across its calls in the game (568 -> 527).
extern inline __declspec(noinline) CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t)
{
    return a + (b - a) * t;
}

// 0x158770 GetTrackValue (cdecl, id on the stack, result in XMM0).
__declspec(noinline) float GetTrackValue(CgsID id)
{
    g_dbSink[0] = (int)id;
    // esc346: the game's body (and its callee 0x158640) writes only XMM0/EAX/ECX/EDX (tools/xmmclobber.py);
    // Func_DB4E0 keeps a float in XMM6 across it, which the opaque g_dbClob() call forbade
    CLOB_ECX(); CLOB_EDX();
    return g_dbFSink[0];
}

// 0x157A60: region = EAX, entry = ECX.
int GetCourse(int region, int entry)
{
    g_dbSink[1] = region;
    g_dbSink[2] <<= entry;
    g_dbClob();
    return g_dbSink[3];
}
// 0x158120: event = ECX, region on the stack.
int GetEventCourse(int event, int region)
{
    CONV_STACK(region);
    g_dbSink[4] = region;
    g_dbSink[5] <<= event;
    g_dbClob();
    return g_dbSink[6];
}
// 0x1E050 (no arguments), 0x1E1A0 (best = ECX, callee-pop), 0x1E2B0 (three stack arguments, callee-pop).
int Func_1E050()
{
    g_dbClob();
    return g_dbSink[7];
}
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event)
{
    CONV_STACK(profile);
    CONV_STACK(event);
    g_dbSink[8] <<= best;
    g_dbClob();
    g_dbSink[9] = (int)profile + event;
    return g_dbSink[10] != 0;
}
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x)
{
    CONV_STACK(profile);
    CONV_STACK(entry);
    CONV_STACK(x);
    g_dbSink[11] = (int)profile + entry + x;
    g_dbClob();
    return g_dbSink[12] != 0;
}
PIN_FUNC(Func_1E2B0);

// Const tables of the game as raw storage (the lookups must stay loads).
// (g_pickKindIdx / g_pickKindMode live in CB3SatNavComponent.df960.cpp.)
extern "C" int g_pickBgIconsStorage[24];
extern "C" signed char g_eventRankStorage[96];
int g_pickBgIconsStorage[24] = { 1, 2, 3, 4, 5, 6 };
signed char g_eventRankStorage[96] = { 1, 2, 3 };
#pragma comment(linker, "/alternatename:?g_pickBgIcons@@3QBHB=_g_pickBgIconsStorage")
#pragma comment(linker, "/alternatename:?g_eventRank@@3QBCB=_g_eventRankStorage")
void *volatile g_dbEscTables[] = { g_pickBgIconsStorage, g_eventRankStorage };

// 0xF9650: draw callback, address taken only.
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx) { ASM_OPAQUE(); g_dbSink[13] = (int)quad + (int)ctx; }

// Dynamic-initialiser constants (0 in the .data image, set by the start-up code in the game).
float g_fe_57160C = 240.0f, g_fe_571580 = 416.0f, g_fe_5716C0 = 32.0f, g_fe_571628 = 8.0f, g_fe_5716A0 = 400.0f;
float g_fe_57157C = 0.0625f, g_fe_5716FC = 15.0f, g_fe_571774 = 26.0f, g_fe_57174C = 416.0f, g_fe_571634 = 240.0f;
float g_fe_5715F4 = 480.0f, g_fe_5716C4 = 640.0f;
float g_fe56FDB0[4] = { 0.1f, 0.2f, 0.3f, 0.4f };
float g_fe56FE08[4] = { 0.5f, 0.6f, 0.7f, 0.8f };
float g_fe4A1D60;
float g_fe_5715A4 = 1.5f, g_fe_5715C0 = 0.9f, g_fe_5715EC = 1.2f, g_fe_5715DC = 0.9f, g_fe_5715D0 = 1.1f, g_fe_571688 = 1.4f;
CVec2 g_fe5715C8(0.5f, 0.5f);
CVec2 g_fe4080D0(0.2f, 0.0015f), g_fe4080D8(1.0f, 0.0075f), g_fe4080E0(1.0f, 1.0f);
CVec2 g_fe4131C0(144.0f, 108.0f);
float g_fe41A4A8 = 0.5f;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_57174C, g_fe_571688, g_fe_5716A0, g_fe_5715D0, g_fe_5715A4, g_fe_5715DC, g_fe_5715F4, g_fe_5716FC, g_fe_57157C, g_fe_57160C, g_fe_571774, g_fe_571580, g_fe_5715C0, g_fe4A1D60, g_fe_5715EC, g_fe_5716C4, g_fe_5716C0, g_fe_571628, g_fe_571634
void *volatile g_dbEscData[] = {
    g_fe56FDB0, g_fe56FE08,
    &g_fe5715C8, &g_fe4080D0, &g_fe4080D8, &g_fe4080E0, /* esc284: g_fe4131C0/g_fe41A4A8 unescaped (game W0 A0) */
};
