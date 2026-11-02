// p290_audi: callees and globals of CProximityAudio::Update (0x155FD0).
#include "common/conv.h"
#include "common/align.h"
#include "audio/proximityaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/sound3d.h"
#include "world/worldstream.h"
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "debug/entitymgr.h"

static void (*volatile g_p290Fp)();
static volatile int g_p290Sink;

CRaceState g_raceState;
CWorldStream g_worldStreams[4];         // 0x007397C8
CRacerSlotRec g_slotCars[8];
float g_worldTime;
extern "C" char g_vehicleAudioMgrStorage[0x3500];
char g_vehicleAudioMgrStorage[0x3500];
#pragma comment(linker, "/alternatename:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=_g_vehicleAudioMgrStorage")
void *volatile harness_escape_p290[] = {&g_raceState, g_worldStreams, g_slotCars, &g_worldTime, g_vehicleAudioMgrStorage};

// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    // esc370: read-only like the game's (no stores, no calls that write).
    if (!((const char *)stream)[0x44])
        return -1;
    int slot = ((const int *)stream)[0x4C / 4];
    const float *b = ((const float *const *)stream)[0x17C / 4 + slot];
    if (pos->x < b[0] && b[2] < pos->z)
        return (char)slot;
    return -1;
}

// 0x1AF980 (math_001, placeholder): x in EDI, a and b on the stack (QueryB's call site).
// (x=EAX here; __stdcall + CONV_STACK(a, b) put x on the stack too: neutral, 170 both)
static __declspec(noinline) int Query1AF980(int x, const void *a, void *b)
{
    g_p290Sink = (int)a;
    g_p290Fp();
    *(int *)b = x;
    return g_p290Sink;
}
// 0x19D360 CWorldStream::QueryB (this=ECX, slot=ESI, a and b on the stack, ret 8); writes the hit.
bool CWorldStream::QueryB(int slot, const void *a, void *b)
{
    // esc362: the game body's shape (slot tests against members, the slot entry's state, a query call whose
    // first arg is entry+0xA0; this is a leaf up to that call); the store-and-call form had this=EAX.
    CONV_STACK(a);
    CONV_STACK(b);
    const int *p = (const int *)this;
    if (p[0x24 / 4] != p[0x2C / 4] && slot == p[0x24 / 4] % p[0x0C / 4])
        return false;
    if (slot < 0 || slot >= p[0x0C / 4])
        return false;
    const int *e = (const int *)p[0x17C / 4 + slot];
    if (*e != 2 || !e)
        return false;
    return Query1AF980(e[0xA0 / 4], a, b) == 1;
}
