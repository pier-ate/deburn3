// Harness driver for src/vehicle/crashprops.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/crashprops.h"
#include "vehicle/entitytable.h"
#include "net/netsession_min.h"
#include "gamemodes/modes007.h"
#include "audio/sound3d.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "vehicle/netsnapshot.h"

CEntityTable g_carMgr;                  // 0x0064B310
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];      // g_netSession (0x572980): CLobbyClient is polymorphic
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
static int g_s;
void __stdcall Func_114D10(CEntityTable *table, int index)
{
    CONV_STACK(table); CONV_STACK(index);
    g_s += (int)table + index;
}
CRaceObj g_race;
char g_modeA[0x74];
CSnapSession *g_session;                // 0x004D5370
static void (*volatile g_fp)();
static int g_sink, g_sink2;
// 0x10DD20 (this=EBX, zeroA=EAX, slot=ECX, table and zeroB on the stack, ret 8).
void CSlotCar::Func_10DD20(int zeroA, int slot, void *table, int zeroB)
{
    CONV_STACK(table); CONV_STACK(zeroB);
    g_sink = zeroA;
    g_sink2 = slot;
    __asm xor esi, esi
    __asm xor edi, edi
    g_fp();
    g_sink = (int)this + zeroB;
    g_fp();
    g_sink2 = (int)this + (int)table;
}
int g_zeroA, g_zeroB;
CSlotCar *volatile g_car;
static CVec4 g_vecOut;
static CCrashState g_stateOut;
void *volatile harness_escape[] = { &g_vecOut, &g_stateOut, g_netSessionStorage, &g_carMgr, &g_race, g_modeA, &g_session };

extern "C" __declspec(dllexport) void HarnessEntry(CCrashProp *p, CCrashRecords *recs, int idx, unsigned char b)
{
    CVec4 v = p->GetVec();
    g_vecOut = v;
    p->m_state.CopyTo(&g_stateOut);
    g_netSession.Func_10C5B0(b);
    ClearRecordSpeed(idx, recs);
    Func_10DCA0(g_zeroA, g_zeroB, recs, g_car, idx);
}
