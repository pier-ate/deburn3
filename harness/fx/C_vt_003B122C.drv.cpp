// Harness driver for src/fx/C_vt_003B122C.cpp.
#include "fx/fxtypes.h"
#include "net/netsession_min.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A3360 = 3.2f;    // 0x003A3360
extern const float g_k3A3364 = 2.55f;   // 0x003A3364
extern const float g_k3A2928 = 100.0f;  // 0x003A2928
extern const float g_k3A3408 = 5000.0f;   // 0x003A3408
extern const float g_k3A340C = 10000.0f;  // 0x003A340C
extern const float g_k3A35E4 = 20000.0f;  // 0x003A35E4
#include "common/pin.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"

static void (*volatile g_opaque)();
static volatile int g_sink, g_sink2;

#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/netsnapshot.h"
CSnapSession *g_session;
C_vt_003B122C g_vtObj;
C_vt_003B122C *volatile g_vtp = &g_vtObj;
CEnvChannel g_envChannel;
extern CEnvSlot g_envSlot;              // defined in C_vt_003B122C.envslot.cpp
float g_envA, g_envB;
CBreakerState g_breakerState;
char g_netStorage[0x31000];
#define g_netSession (*(CNetSession *)g_netStorage)
char g_player[0x20000];
char g_car[0x2000];
void *volatile harness_escape[] = { &g_race, &g_raceState, &g_735524, g_laneKeys, g_laneValues, g_breakerIdBase, &g_breakerRandScale, &g_breakerState, g_netStorage, g_player, g_car, g_slotCars, g_envSlotValue, &g_envChannel, &g_envA, &g_envB, &g_session, &g_vtObj };

// 0x17DF50 BreakerId stand-in: state=EAX, car=ECX, caller-pop.
int BreakerId(CBreakerState *state, int car)
{
    g_sink = (int)state;
    g_sink2 = car;
    g_opaque();
    return g_sink;
}

// 0x17310 CRaceObj::IsShowingReplay stand-in: this=EAX, ret AL.
bool CRaceObj::IsShowingReplay()
{
    g_sink = (int)this;
    g_opaque();
    return g_sink != 0;
}

// p419_mix: CEnvChannel::Update (0x17D0F0) and its callee 0x125790 (flag=AL, ch=EDI, car=ESI, target on the stack).
CRacerSlotRec g_slotCars[5];
int g_envSlotValue[8];
void __stdcall EnvChannelApply(bool flag, CEnvChannel *ch, CSlotCar *car, void *target)
{
    ALIGN_NEED();
    CONV_STACK(target);
    g_sink = flag;
    g_opaque();
    g_sink2 += (int)ch + (int)car;
    ((int *)ch)[1] = (int)car;
    ((int *)car)[1] = (int)ch;
    g_opaque();
    ((int *)ch)[2] = (int)car;
    ((int *)car)[2] = (int)ch;
    g_sink2 += (int)target;
}

CRaceObj g_race;
CRaceState g_raceState;
CLapSource *g_735524;
SLaneKey g_laneKeys[128];
int g_laneValues[128];
int g_breakerIdBase[0x100];
float g_breakerRandScale;

int g_scaleMode, g_scaleA, g_scaleB;

static const char *volatile g_envRec;
#include "vehicle/vehiclemodelset.h"
static CModelFx1 g_modelFx;
static CModelFx2 g_modelFx2;
extern "C" __declspec(dllexport) void HarnessEntry(int i, unsigned char a, unsigned char b)
{
    g_modelFx.Update(i);        // 0x18C1FA: mov ebx,esi; mov ecx,[ebp+8]; push ecx; call 0x17CBB0
    g_modelFx2.Update(i);       // 0x18C237: mov ecx,[esi+0x454]; push ecx; call 0x17D1F0 (this=EDI)
    g_envSlot.Update(g_envA);   // 0x18BCE3: push time; push this (stack this, ret 8)
    // 0x18BBF0: mov eax,&channel; mov ecx,rec; call 0x17CE70
    g_envChannel.Setup(g_envRec);
    g_envChannel.Update(&g_envA, &g_envB, i);
    // 0x11214B: mov ecx,car; mov eax,&g_breakerState; push other; push b; push a; call
    g_breakerState.Func_17DD20(g_car + i, g_envA, g_envB, g_player);
    g_sink += g_vtp->Init();    // vtable slot 1 (this=ECX)
    NetPlayersFlag4D9A(&g_netSession);
    g_opaque();
    NetPlayersFlag4D9B(&g_netSession);
    // 0x112187: ebx = player, edi = car, esi = state
    BreakerHit(g_player, g_car + i, &g_breakerState);
    g_sink = g_breakerState.AwardTotal(i);
    g_sink += BreakerKind(&g_breakerState, a, b);
    g_sink += BreakerScale(g_scaleB, g_scaleA, g_scaleMode);
    g_breakerState.AddAward(i, g_sink);
    BreakerRefresh(&g_breakerState);
    g_sink += BreakerIdBody(&g_breakerState, (int)g_car);
    BreakerAddCar(&g_breakerState, g_car + i);
    BreakerAddTracked(&g_breakerState, g_car + i, g_player, a != 0);
    g_sink += BreakerSlotShare(&g_breakerState, i);
    g_sink += BreakerPlayedCount(&g_breakerState, i);
    g_sink += CrashBreakersLeft(i, &g_breakerState);
}
