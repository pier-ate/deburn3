// Stand-ins and globals for CB3TrafficSystem::UpdateLoad (0x1A13F0, p512_mix).
#include "common/pin.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "game/memoryblock.h"
#include "game/b3game.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "physics/vehiclestats.h"

static void (*volatile g_ulFp)();
static volatile int g_ulSink;

// 0x18BB0 (game/memorymanager.cpp, matching): this=ECX id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

// 0x134AC0: this=EAX, the 64-bit id pushed, ret 8.
__declspec(noinline) void CVehicleStats::Register(CgsID id)
{
    g_ulSink = (int)this;
    g_ulFp();
    g_ulSink = (int)id;
}

CB3Game g_game;                                    // 0x004A71A0
const CVec4 g_vecX = CVec4(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f));    // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));    // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));    // 0x003F8130
CVec4 g_vecOrigin;                                  // 0x004A1F70
static int s_trackTable[4] = { 0, 0, 100, 0 };
const CgsID g_trackVariants[kNumTrackVariants] = { 3, 4 };       // 0x0039EBC0
// 0x0039EE90 (the extern `g_trackTrailerLoads[][3]` mangles as a pointer type, so alias its symbol to the data)
extern "C" const unsigned char g_variantLanesData[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
#pragma comment(linker, "/alternatename:?g_trackTrailerLoads@@3QAY02$$CBEA=_g_variantLanesData")
