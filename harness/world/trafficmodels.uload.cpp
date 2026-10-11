// Stand-ins and globals for CTrafficWorld::UpdateLoad (0x1A13F0, p512_mix).
#include "common/pin.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "game/locks.h"
#include "game/raceobj.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "physics/vehiclestats.h"

static void (*volatile g_ulFp)();
static volatile int g_ulSink;

// 0x18BB0 (game/locks.cpp, matching): this=ECX id=EDX.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}

// 0x134AC0: this=EAX, the 64-bit id pushed, ret 8.
__declspec(noinline) void CVehicleStats::Register(CgsID id)
{
    g_ulSink = (int)this;
    g_ulFp();
    g_ulSink = (int)id;
}

CRaceObj g_race;                                    // 0x004A71A0
CRaceSetup g_crashSetup2P;                          // 0x004D4798
const CVec4 g_vecX = CVec4(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f));    // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));    // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));    // 0x003F8130
CVec4 g_vecOrigin;                                  // 0x004A1F70
static int s_trackTable[4] = { 0, 0, 100, 0 };
int *g_trackTable73A164 = s_trackTable;             // 0x0073A164
const CgsID g_trackVariants[kNumTrackVariants] = { 3, 4 };       // 0x0039EBC0
// 0x0039EE90 (the extern `g_trackVariantLanes[][3]` mangles as a pointer type, so alias its symbol to the data)
extern "C" const unsigned char g_variantLanesData[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
#pragma comment(linker, "/alternatename:?g_trackVariantLanes@@3QAY02$$CBEA=_g_variantLanesData")
