// Stand-ins for the peer-announcement callees of 0x6A130 / 0x6A480 (src/frontend/flow/C_vt_003AC150.cpp).
#include "frontend/C_vt_003AC150.h"
#include "frontend/screens_026.h"
#include "frontend/loadscreen.h"
#include "frontend/widgetmgr.h"
#include "gamemodes/modec.h"
#include "game/racers.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_peerClob)();
static void *volatile g_peerSink;

CSnapSession *g_session;                // 0x004D5370
int g_73B8A8;
SBlock200 g_block73B8A0;
CPlayerKey g_localPlayerKey;
signed char g_localSlotIdx;
extern "C" char g_peerWmStorage[sizeof(CWidgetMgr)];
char g_peerWmStorage[sizeof(CWidgetMgr)];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_peerWmStorage")
extern const char g_cpuNames[8][10];
const char g_cpuNames[8][10] = { "CPU 1", "CPU 2" };
signed char g_fe_463D57;
CFrontEndRequest g_frontEndRequest;
CRaceState g_raceState;
void *volatile g_peerEsc[] = { &g_session, &g_73B8A8, &g_block73B8A0, &g_localPlayerKey, &g_localSlotIdx, &g_fe_463D57, &g_frontEndRequest, &g_raceState, &g_peerWmStorage };

// 0x102B80: msg=EAX, rec=ECX (leaf).
struct SPeerMsg { int d[12]; };
struct SPeerRec { int d[0x30]; };
void PackPeer(SPeerMsg *m, const SPeerRec *r)
{
    m->d[0] = 1;
    m->d[1] = r->d[2];
    m->d[2] = r->d[3];
    m->d[11] = r->d[0x26];
}
// 0x87830 (no args).
void Func_87830() { g_peerClob(); }
// 0xE9C50: this on the stack, ret 4.
void __stdcall Func_E9C50(C_vt_003AB500 *w)
{
    CONV_STACK(w);
    g_peerSink = w;
    g_peerClob();
}
// 0x61F20: table=EBX.
void Func_61F20(char *table)
{
    g_peerClob();
    table[0] = 1;
    table[1] = 2;
}
// 0xC8A60: value=EBX, this=ESI.
void Func_C8A60(int value, C_vt_003AB490 *w)
{
    g_peerClob();
    g_peerSink = (void *)(value + (int)w);
    g_peerSink = (void *)(value - (int)w);
    ((int *)w)[0] = value;
    ((int *)w)[1] = value;
}
