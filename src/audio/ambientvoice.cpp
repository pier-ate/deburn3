// The whoosh of a traffic car that passes the player (CAmbientVoice). That it is a file of its own shows in the order of its texts
// (0x3AE818-0x3AE83C, in front of trafficaudio.cpp's).
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "audio/trafficaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/carscrape.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"
// enginesoundcfg.h's curve record shares its name with trafficaudio.h's CSoundCurve: rename it here.
#define CSoundCurve CSoundCurveCfg
#include "audio/engineaudio.h"
#undef CSoundCurve
#include "fx/effectsmanager.h"
#include "cg1/audioengine.h"
#include "core/conv.h"
#include "core/assign.h"
#include "gamemodes/onlinemodeglobals.h"
#include "core/maths.h"
#include "cg1/raceclock.h"
#include "world/entitymgr.h"
#include "audio/musicplayerdata.h"
#include "game/b3game.h"
#include <stdio.h>
#include <stdlib.h>
#include "audio/engineemitter.h"
#include "cg1/cgsid.h"
#include "core/valuedb.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "vehicle/poolcar.h"
#include "game/gameobj.h"
#include <stdio.h>

// FUNCTION: 0x001464d0
bool CAmbientVoice::Reset(int kind, int racer)
{
    if (m_voice) {
        if (m_voice->IsPlaying()) {
            if (m_voice->m_id == m_voiceId)
                m_voice->Stop();
        }
        m_voice = 0;
    }
    m_voiceId = 0;
    m_voice = 0;
    m_count = 0;
    m_state = WHOOSH_WAITS;
    m_timer = 0;
    m_closing = -1.0f;
    m_prevClosing = -1.0f;
    m_kind = kind;
    m_racer = racer;
    return true;
}

// The closing-speed measurement of UpdateWhoosh. Must stay a helper that holds all of its vectors: FindSound
// (0x1C9E50) gets other registers when its caller has aligned objects of its own. inline_depth(2) expands the vector
// operators, Abs, ClampF and CRandom::Int; Dot goes through AmbDot, one level deeper, so that it stays a call (0x13C60).
#pragma inline_depth(2)
static __forceinline float AmbDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline void AmbSlotMeasure(CAmbientVoice *v, CVec4 *velocity, const CVec4 *playerPos, const CVec4 *trafficPos,
                                         const CVec4 *trafficDir, float &closingSpeed, float &t, float &centred, float &base)
{
    // heading: the player's; d: the traffic car's direction, then the way from v->m_pos to it (one place on the stack)
    CVec4 heading, d;
    heading.v = velocity->v;
    d.v = trafficDir->v;
    heading.NormaliseFast();
    d.NormaliseFast();
    t = Abs(AmbDot(heading, d));
    t *= t;
    float width = g_ambientAudio.m_planeWidth;
    width *= t;
    velocity->NormaliseFast();
    v->m_pos = Vec4Add(*playerPos, *velocity * v->m_lead);
    d = Vec4Sub(*trafficPos, v->m_pos);      // v->m_pos reloaded after the store, as in the game
    CVec4 offset;
    offset.v = d.v;                             // (`offset = d` is a memberwise integer copy)
    d.NormaliseFast();
    // How far to the player's side it passes: louder and higher the nearer.
    CCarEntity *car = g_slotCars[v->m_racer].car;
    float sideways = Abs(AmbDot(offset, car->m_matrix->row[0]));
    if (sideways > width)
        sideways = width;
    centred = (width - sideways) / width;
    float sidePitch = (g_ambientAudio.m_centrePitch - g_ambientAudio.m_edgePitch) * centred + g_ambientAudio.m_edgePitch;
    // How fast. Here the closing speed is always below -m_minSpeed (UpdateWhoosh returns otherwise), so this is always 1:
    // m_minVolume and m_minPitch are never heard. Probably a mistake of the game about the sign.
    float range = g_ambientAudio.m_maxSpeed - g_ambientAudio.m_minSpeed;
    float speedPart = ClampF((range - (closingSpeed - g_ambientAudio.m_minSpeed)) / range, 0.0f, 1.0f);
    // The volume by speed; the whoosh multiplies it by the kind's own level (0x146953).
    base = (g_ambientAudio.m_maxVolume - g_ambientAudio.m_minVolume) * speedPart + g_ambientAudio.m_minVolume;
    v->m_pitch = (g_ambientAudio.m_maxPitch - g_ambientAudio.m_minPitch) * speedPart + g_ambientAudio.m_minPitch;
    float newPitch = ((float)(g_trafficSoundRandom.Int() % 2000) * 0.0001f - 0.1f + v->m_pitch) * sidePitch;
    v->m_pitch = newPitch;
    v->m_lead = -(g_ambientAudio.m_sampleMidpoint / newPitch * closingSpeed) - g_ambientAudio.m_carLength * 0.5f;
    v->m_prevClosing = v->m_closing;
    v->m_closing = AmbDot(d, *velocity);
}

// FUNCTION: 0x00146530 ?UpdateWhoosh@@YGXPAUCAmbientVoice@@MPBUCVec4@@PAU2@11M@Z
// Per-frame update of the whoosh of one passing traffic car. While the whoosh plays it is kept at the traffic car's
// position. While it waits, and the two cars come nearer fast enough, the function measures whether the car has just passed
// a point ahead of the player (m_pos, m_lead metres on; m_closing < 0 after being >= 0): from there the loudest moment of the
// sound falls together with the meeting. It then starts a one-shot "bstpsl0N" (big vehicles) or "bstpss0N". The volume comes
// from the angle between the two ways, from how far to the side it passes and from the boost, the pitch from the side too.
// boostLevel = the first player's (0..1: louder while boosting), playerPos = the position of the player's car, playerVelocity =
// its velocity (normalised in place), closingSpeed below 0 while the two cars come nearer.
// The products written as statements of their own, and the block around the whoosh, must stay.
void __stdcall UpdateWhoosh(CAmbientVoice *whoosh, float boostLevel, const CVec4 *playerPos, CVec4 *playerVelocity,
                                 const CVec4 *trafficPos, const CVec4 *trafficDir, float closingSpeed)
{
    CONV_STACK(whoosh); CONV_STACK(boostLevel); CONV_STACK(playerPos); CONV_STACK(playerVelocity);
    CONV_STACK(trafficPos); CONV_STACK(trafficDir); CONV_STACK(closingSpeed);
    CAmbientVoice *v = whoosh;
    CVec4 *velocity = playerVelocity;
    float t, centred, base;                 // from AmbSlotMeasure: how parallel the two ways are, squared; 1 = right beside, 0 = far
                                            // to the side; the volume by speed
    if (v->m_kind == TRAFFIC_SOUND_TRAIN)
        return;
    if (0.09f > boostLevel)                 // without boost the whoosh keeps 0.18 of its volume, with it twice
        boostLevel = 0.09f;
    boostLevel = boostLevel * 2.0f;
    unsigned char state = v->m_state;
    if (state == WHOOSH_WAITS && closingSpeed > 0.0f - g_ambientAudio.m_minSpeed)
        return;
    // At least a second between two sounds of one car.
    if (state != WHOOSH_PLAYS || v->m_voice == 0) {
        if (v->m_timer > 0x3C)
            v->m_timer = 0x3C;
        if (v->m_timer != 0) {
            v->m_timer--;
            return;
        }
    }
    // The sound that plays stays with the car, until it has come to its end.
    if (state == WHOOSH_PLAYS && v->m_voice != 0) {
        if (!v->m_voice->IsPlaying() || v->m_voice->m_id != v->m_voiceId) {
            v->m_timer = 0x3C;
            v->m_state = WHOOSH_WAITS;
            v->m_voice = 0;
            return;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString("cardry1");      // not the sound that plays: SetParams takes only the numbers
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = trafficPos->x;
        params.m_y = trafficPos->y;
        params.m_z = trafficPos->z;
        v->m_voice->SetParams(&params);
        v->m_count++;
    }
    // Has the car just passed the point ahead of the player?
    if (v->m_state == WHOOSH_WAITS)
        AmbSlotMeasure(v, velocity, playerPos, trafficPos, trafficDir, closingSpeed, t, centred, base);
    if (!(v->m_prevClosing >= 0.0f))
        return;
    if (!(0.0f > v->m_closing))
        return;
    // Must be a block, not an early return: `name` then shares its place on the stack with a vector of AmbSlotMeasure.
    if (v->m_state == WHOOSH_WAITS) {
        char name[12];
        float level;                                // the kind's level times the volume by speed
        if (v->m_kind == TRAFFIC_SOUND_VAN || v->m_kind == TRAFFIC_SOUND_CAR) {
            sprintf(name, "bstpss0%i", rand() % 4 + 1);
            level = g_ambientAudio.m_littlePassScalar * base;
        } else {
            sprintf(name, "bstpsl0%i", rand() % 4 + 1);
            level = g_ambientAudio.m_bigPassScalar * base;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString(name);
        CSound *sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = playerPos->x;
        params.m_y = playerPos->y;
        params.m_z = playerPos->z;
        float volume = level * centred;
        volume *= t;
        volume *= boostLevel;
        params.m_sound = sound;                     // must stay behind the reads of *playerPos
        params.m_volume = volume;
        v->m_volume = volume;
        params.m_looped = false;
        params.m_group = 10;
        CgsID id2 = CgsIDFromString("bstpss01");
        CSound *whoosh = g_soundMgr.m_banks.FindSound(&id2, 0);
        params.m_frequency = (float)whoosh->m_data->m_sampleRate * v->m_pitch;
        CVoice *nv = g_soundMgr.m_player.Play(&params);
        v->m_voice = nv;
        v->m_count = 0;
        if (nv) {
            nv->m_rwSound->m_priority = 0xFF;
            v->m_voiceId = v->m_voice->m_id;
            v->m_state = WHOOSH_PLAYS;
        }
    }
}
#pragma inline_depth()
