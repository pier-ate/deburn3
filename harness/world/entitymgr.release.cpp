// Stand-ins and globals for ReleaseWorld 0x1AA990 (src/world/entitymgr.cpp), shaped to the
// registers the original call sites load (0x1AA9A9..0x1AABB7).
#include "core/inobject.h"
#include "world/entitymgr.h"
#include "world/eventdata.h"
#include "world/worldstream.h"
#include "world/environment.h"
#include "world/statictrack.h"
#include "hud/hudwidget.h"
#include "audio/audiogame.h"
#include "camera/cameratuning.h"
#include "vehicle/entitycontacts.h"
#include "common/conv.h"
#include "common/pin.h"
#include "gamemodes/memorymanagerxbox.h"

static void (*volatile g_rfp)();
static volatile int g_rs;
static volatile int g_rs2;

// Globals the body writes (0x3F9D14, 0x3FA4D4, 0x3FA014, 0x47A12C/0x47A134, 0x3FA644, 0x5B93A4..0x5E3D6C).
int g_cameraLoadStep;
#include "race/playerflow.h"
char *CB3PlayerCameraManager::mgpCameraBuffer;
void *volatile g_escOwnerId[] = { &g_memoryManager.mode };    // h13v: escapes in the whole program (0x1A9C50 47 -> 32)
extern "C" char g_hudStorage[0x400];
char g_hudStorage[0x400];
#pragma comment(linker, "/alternatename:?g_hudManager@@3UCB3HUDManager@@A=_g_hudStorage")
extern "C" char g_audioGameStorage[0x400];
char g_audioGameStorage[0x400];
#pragma comment(linker, "/alternatename:?g_worldAudioMgr@@3UCAudioGame@@A=_g_audioGameStorage")

// 0x18BD60 CB3GameData::Shutdown: this=EAX.
__declspec(noinline) void CB3GameData::Shutdown() { g_rs = (int)this; g_rfp(); }

// 0x167AA0 CPlayerFlow_Stop: f=ESI (used after opaque calls).
struct CB3PlayerCameraManager;
// (Uses never modify the parameter: `f + 1` made LTCG pass it in EAX and copy it to ESI.)
__declspec(noinline) void CPlayerFlow_Stop(CB3PlayerCameraManager *f) { g_rfp(); g_rs = (int)f; g_rfp(); g_rs2 = (int)f; }

// 0x161990 UnregisterCamTuning: p=EAX.
// (Each stand-in writes its own sink: identical bodies are folded to one address and the diff then maps
// two original callees onto one.)
static volatile int g_r1, g_r2, g_r3, g_r4, g_r5;
__declspec(noinline) void UnregisterCamTuning(char *p) { g_r1 = (int)p; g_rfp(); }

// 0x19B110 ReleaseStaticTrack: bloom pushed, ret 4.
void __stdcall ReleaseStaticTrack(CB3StaticTrack *bloom) { CONV_STACK(bloom); g_rs = (int)bloom; g_rfp(); }
PIN_FUNC(ReleaseStaticTrack);

// 0x19CA30 CWorldStream::Stop: this pushed, ret 4.
__declspec(noinline) void CWorldStream::Stop() { CONV_STACK_THIS(); g_r2 = (int)this; g_rfp(); }

// 0x19D990 CStreamPool::Close: this=ESI.
__declspec(noinline) void CStreamPool::Close() { g_rfp(); g_r3 = (int)this; g_rfp(); g_rs2 = (int)this; }

// 0x111140 ReleasePools: table=EAX.
__declspec(noinline) void ReleasePools(CVehicleBank *table) { g_r4 = (int)table; g_rfp(); }

// 0x1A1E10: traffic pushed, ret 4.
void __stdcall ReleaseTrafficSystem(void *traffic) { CONV_STACK(traffic); g_r5 = (int)traffic; g_rfp(); }
PIN_FUNC(ReleaseTrafficSystem);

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
