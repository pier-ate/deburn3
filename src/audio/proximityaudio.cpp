// The whoosh when a fast car drives in under a bridge or a roof (CProximityAudio).
#include "core/consts/barrier.h"
#include "core/consts/frametime.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "audio/soundmgr.h"
#include "audio/proximityaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/sound3d.h"
#include "world/worldstream.h"
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "debug/entitymgr.h"
#include "core/conv.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const CgsID kStaticPassSound = 0xB9268EAB393CD7C0ui64;                  // "STATICPASS"
const float krWhooshPitchLow   = 0.8f;
const float krWhooshPitchHigh  = 1.2f;
const float krWhooshInterval   = 0.5f;                                  // seconds
const float krWhooshRepeatTime = 0.5f;
const float krWhooshMinSpeed   = 25.0f;

const float krWhooshPitchSpread = krWhooshPitchHigh - krWhooshPitchLow; // 0x005A8A40 0.4


// FUNCTION: 0x00155fd0 ?Update@CProximityAudio@@QAEXXZ
// Per-frame proximity whoosh: for every local racer fast enough (25+) it casts a short ray from above the car
// upwards into the world, moved to the side a little by the steering: is it under something? Then the whoosh plays
// once (m_nextTime keeps it from repeating) and the time is remembered; when the roof ends it plays once more if
// the last hit is more than half a second old.
void CProximityAudio::Update()
{
    CONV_STACK_THIS();
    struct SQueryHit { char pad00[0x60]; const unsigned short *surface; char pad64[0x70 - 0x64]; };
    struct SRacerView
    {
        char  pad00[0x10];
        CVec4 dirB;                     // +0x10
        char  pad20[0x10];
        CVec4 dirA;                     // +0x30 velocity
        CVec4 pos;                      // +0x40
        char  pad50[0x11EE - 0x50];
        bool  active;                   // +0x11EE
        char  pad11EF[0x19BC - 0x11EF];
        signed char slot;               // +0x19BC
        char  pad19BD[0x2440 - 0x19BD];
        const char *car;                // +0x2440
    };
    const CRacer *racer = g_raceState.racerPool;    // must be walked, not indexed
    for (int i = 0; i < g_raceState.numLocal; i++, racer++) {
        CWorldStream *ws = &g_worldStreams[i];
        const SRacerView *rv = (const SRacerView *)racer;
        const CVec4 *pos = &rv->pos;
        if (!rv->car || !rv->active)
            continue;
        float speed = ((const CVec4 *)(rv->car + 0xB0))->Length();
        if (krWhooshMinSpeed > speed)
            continue;
        int section = WorldSectionAt(ws, pos);
        CVec4 seg[2];
        seg[0].v = _mm_load_ps(&pos->x);
        const CVec4 &reach = rv->dirA * 20.0f;      // must be a reference; the sum below is overwritten, in the game too
        seg[1].v = _mm_add_ps(pos->v, reach.v);
        const char *slotCar = (const char *)g_slotCars[rv->slot].car;
        seg[1].v = _mm_add_ps(pos->v,(rv->dirB * (*(const float *)(slotCar + 0x1164) * 0.1f)).v);
        seg[0].y += 5.0f;
        seg[1].y += 15.0f;
        SQueryHit hit;
        if (ws->QueryB(section, seg, &hit)) {
            unsigned short flags = hit.surface[2];
            if (flags & 0x100)
                continue;
            if ((flags & 0xFF) == 0x21 || (flags & 0xFF) == 0x20)
                continue;
            if (g_worldTime > m_nextTime && m_lastTime == 0.0f) {
                CVec4 p;
                p = *pos;
                p += rv->dirA * 10.0f;
                PlaySound(p, 1.0f, ((const float *)((char *)&g_vehicleAudioMgr + 0x1F0))[i] + 1.0f);
                m_nextTime = g_worldTime + krWhooshInterval;
                m_lastTime = g_worldTime;
            }
        } else {
            if (m_lastTime != 0.0f && g_worldTime - m_lastTime > krWhooshRepeatTime) {
                CVec4 p;
                p = *pos;
                p += rv->dirA * 10.0f;
                PlaySound(p, 1.0f, *(const float *)((char *)&g_vehicleAudioMgr + 0x1F0) + 1.0f);
            }
            m_lastTime = 0.0f;
        }
    }
}

// FUNCTION: 0x00156300
// Plays the whoosh at `pos`; `pitch` runs over the pitch range. Must stay `inline`; the store of m_looped (already
// false from the constructor) must stay too.
inline void CProximityAudio::PlaySound(const CVec4 &pos, float volume, float pitch)
{
    CSoundParams params;
    params.m_volume = volume;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    params.m_looped = false;
    params.m_priority = 10;
    params.m_maxDistance = 64.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&kStaticPassSound, 1);
    params.m_frequency = (pitch * krWhooshPitchSpread + 0.8f) * params.m_sound->m_data->m_sampleRate;
    g_soundMgr.m_player.Play(&params);
}
