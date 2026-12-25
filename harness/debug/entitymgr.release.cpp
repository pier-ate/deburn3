// Stand-ins and globals for EntityMgr_Release 0x1AA990 (src/debug/entitymgr.cpp), shaped to the
// registers the original call sites load (0x1AA9A9..0x1AABB7).
#include "core/inobject.h"
#include "debug/entitymgr.h"
#include "world/worldenv.h"
#include "world/worldstream.h"
#include "world/environment.h"
#include "world/trackbloom.h"
#include "hud/hudwidget.h"
#include "audio/audiogame.h"
#include "camera/cameratuning.h"
#include "vehicle/surfaces.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_rfp)();
static volatile int g_rs;
static volatile int g_rs2;

// Globals the body writes (0x3F9D14, 0x3FA4D4, 0x3FA014, 0x47A12C/0x47A134, 0x3FA644, 0x5B93A4..0x5E3D6C).
extern struct CLock g_lockOwner2;  // 0x003FA4D4
#define g_lock3FA4D4 IN_OBJECT(g_lockOwner2, 0, int *)  // 0x003FA4D4
extern struct CLock g_lockOther;  // 0x003FA014
#define g_lock3FA014 IN_OBJECT(g_lockOther, 0, int *)  // 0x003FA014
int g_raceCamStep;
int   g_localOwnerId;
void *volatile g_escOwnerId[] = { &g_localOwnerId };    // h13v: escapes in the whole program (0x1A9C50 47 -> 32)
int   g_5B93A4, g_5C74F4, g_5D5644, g_5E3794, g_5E38BC;
int   g_5E39AC, g_5E3A9C, g_5E3B8C, g_5E3C7C, g_5E3D6C;
extern "C" char g_hudStorage[0x400];
char g_hudStorage[0x400];
#pragma comment(linker, "/alternatename:?g_hudManager@@3UCB3HUDManager@@A=_g_hudStorage")
extern "C" char g_audioGameStorage[0x400];
char g_audioGameStorage[0x400];
#pragma comment(linker, "/alternatename:?g_audioGame40E120@@3UCAudioGame@@A=_g_audioGameStorage")

// 0x18BD60 CB3GameData::Shutdown: this=EAX.
__declspec(noinline) void CB3GameData::Shutdown() { g_rs = (int)this; g_rfp(); }

// 0x167AA0 CPlayerFlow_Stop: f=ESI (used after opaque calls).
struct CPlayerFlow;
// (Uses never modify the parameter: `f + 1` made LTCG pass it in EAX and copy it to ESI.)
__declspec(noinline) void CPlayerFlow_Stop(CPlayerFlow *f) { g_rfp(); g_rs = (int)f; g_rfp(); g_rs2 = (int)f; }

// 0x161990 UnregisterCamTuning: p=EAX.
// (Each stand-in writes its own sink: identical bodies are folded to one address and the diff then maps
// two original callees onto one.)
static volatile int g_r1, g_r2, g_r3, g_r4, g_r5;
__declspec(noinline) void UnregisterCamTuning(char *p) { g_r1 = (int)p; g_rfp(); }

// 0x19B110 ResetTrackBloom: bloom pushed, ret 4.
void __stdcall ResetTrackBloom(CTrackBloom *bloom) { CONV_STACK(bloom); g_rs = (int)bloom; g_rfp(); }
PIN_FUNC(ResetTrackBloom);

// 0x19CA30 CWorldStream::Stop: this pushed, ret 4.
__declspec(noinline) void CWorldStream::Stop() { CONV_STACK_THIS(); g_r2 = (int)this; g_rfp(); }

// 0x19D990 CStreamPool::Close: this=ESI.
__declspec(noinline) void CStreamPool::Close() { g_rfp(); g_r3 = (int)this; g_rfp(); g_rs2 = (int)this; }

// 0x111140 ReleasePools: table=EAX.
__declspec(noinline) void ReleasePools(CPoolTableView *table) { g_r4 = (int)table; g_rfp(); }

// 0x1A1E10: traffic pushed, ret 4.
void __stdcall TrafficReset_1A1E10(void *traffic) { CONV_STACK(traffic); g_r5 = (int)traffic; g_rfp(); }
PIN_FUNC(TrafficReset_1A1E10);

// 0x188CF0 CEnvironment::ResetLighting: this=EDI (a local with more uses takes ESI).
__declspec(noinline) void CEnvironment::ResetLighting()
{
    int a = g_rs2;
    g_rfp();
    g_rs = a; g_rs = (int)this;
    g_rfp();
    g_rs = a + 1; g_rs = a + 2;
    g_rs2 = (int)this;
}

// 0x53660 CB3HUDManager::Shutdown: this=EBX (two locals take ESI/EDI).
__declspec(noinline) void CB3HUDManager::Shutdown()
{
    int a = g_rs2, b = g_rs;
    g_rfp();
    g_rs = a; g_rs2 = b; g_rs = (int)this;
    g_rfp();
    g_rs = a + 1; g_rs2 = b + 1; g_rs = a + 2; g_rs2 = b + 2;
    g_rs2 = (int)this;
}

// 0x13F1D0 CAudioGame::Release: this=ESI.
__declspec(noinline) void CAudioGame::Release() { g_rfp(); g_r1 = (int)this; g_rfp(); g_rs2 = (int)this; }
