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
    return (char)(g_p290Fp(), (int)stream + (int)pos);
}

// 0x19D360 CWorldStream::QueryB (this=ECX, slot=ESI, a and b on the stack, ret 8); writes the hit.
bool CWorldStream::QueryB(int slot, const void *a, void *b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    g_p290Sink = (int)this;
    g_p290Fp();
    ((int *)b)[0] = slot;
    g_p290Fp();
    ((int *)b)[0x18] = slot + (int)a;
    return slot != 0;
}
