// Harness driver for src/vehicle/crashprops.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/crashprops.h"
#include "vehicle/entitytable.h"
#include "net/netsession_min.h"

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
static CVec4 g_vecOut;
static CCrashState g_stateOut;
void *volatile harness_escape[] = { &g_vecOut, &g_stateOut, g_netSessionStorage, &g_carMgr };

extern "C" __declspec(dllexport) void HarnessEntry(CCrashProp *p, CCrashRecords *recs, int idx, unsigned char b)
{
    CVec4 v = p->GetVec();
    g_vecOut = v;
    p->m_state.CopyTo(&g_stateOut);
    g_netSession.Func_10C5B0(b);
    ClearRecordSpeed(idx, recs);
}
