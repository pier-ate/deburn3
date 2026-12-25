// Ambient and vehicle sound banks (provisional; config/tu_split.csv tu 408, 0x142550-0x14A4E0,
// .CRT$XCU segment 389; header blocks H1 H2 H3 H5 H4). Only the small functions are decompiled so far.
#include "core/inobject.h"
#include "core/hconst/h1.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "audio/audio014.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/ambientaudio.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"
// enginesoundcfg.h's curve record shares its name with audio014.h's CSoundCurve: rename it here.
#define CSoundCurve CSoundCurveCfg
#include "audio/engineaudio.h"
#undef CSoundCurve
#include "physics/corona.h"
#include "cg1/audioengine.h"
#include "core/conv.h"
#include "core/assign.h"
#include "gamemodes/modec.h"
#include "core/maths.h"
#include "cg1/raceclock.h"
#include "debug/entitymgr.h"
#include "audio/musicplayerdata.h"
#include "game/raceobj.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include <stdio.h>
#include <stdlib.h>
#include "camera/emitterspec.h"
#include "cg1/cgsid.h"
#include "core/valuedb.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8 (ai/aiavoidance.h)
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36

// FUNCTION: 0x00143190
float CSoundCurve::Eval(float a, float b)
{
    float x = a > m_0c ? 0.0f : 1.0f - a / m_0c;
    float p1 = x;
    for (int i = 0; i < m_24; i++)
        p1 = p1 * p1;
    float p2 = x;
    for (int i = 0; i < m_28; i++)
        p2 = p2 * p2;
    float t = b / m_10;
    float hi = m_08;
    hi = hi * p2;
    hi = hi * m_20;
    hi = hi * t;
    float mid = m_18 * x;
    float u = 1.0f - t;
    mid = mid * u;
    float lo = m_1c * p1;
    lo = lo * t;
    return hi + mid + lo;
}

// Tuning tables of CSoundCurve::EvalPitch (0x0047A034, 0x0047A044, 0x0047A054; unnamed, next to g_boostInVolume).
extern float g_pitchCurveGainA[4];      // 0x0047A034
extern float g_pitchCurveGainB[4];      // 0x0047A044
extern float g_pitchCurveSpeed[4];      // 0x0047A054 (descending thresholds)

// FUNCTION: 0x001432A0
// Pitch-side response: blends the A/B gain pairs of the two table segments that bracket |b|.
float CSoundCurve::EvalPitch(float a, float b)
{
    float x = a < 0.0f ? -b : b;
    float t = a / m_14;
    float s = (g_k39C514 - a) * 0.000735294132f;
    if (x >= g_pitchCurveSpeed[0])
    {
        float v = (m_08 * m_00 + m_04 * t) * 0.5f;
        return ClampF(v * g_pitchCurveGainA[0] + g_pitchCurveGainB[0] * s, g_k3A7ED8, 2.0f);
    }
    if (g_pitchCurveSpeed[3] >= x)
    {
        float v = (m_08 * m_00 + m_04 * t) * 0.5f;
        return ClampF(v * g_pitchCurveGainA[3] + g_pitchCurveGainB[3] * s, g_k3A7ED8, 2.0f);
    }
    int k, i;
    for (int j = 1; j < 4; j++) {
        if (x >= g_pitchCurveSpeed[j]) {
            k = j - 1;
            i = j;
            break;
        }
    }
    float d = g_pitchCurveSpeed[k] - g_pitchCurveSpeed[i];
    float f = (d - (x - g_pitchCurveSpeed[i])) / d;
    float v = (m_08 * m_00 + m_04 * t) * 0.5f;
    float r = (v * g_pitchCurveGainA[k] + g_pitchCurveGainB[k] * s) * (1.0f - f)
            + (v * g_pitchCurveGainA[i] + g_pitchCurveGainB[i] * s) * f;
    return ClampF(r, g_k3A7ED8, 2.0f);
}

// The field reset at the top of Init. It holds Init's deleted CVec2 (the game's `and esp,-8` frame): an aligned object
// in a forceinline helper realigns the caller, but the calls Init writes itself carry no aligned context, so
// CSoundBankList::Load 0x1C9C80 -> 0x1C9660 keeps its EBX parameter in the whole-program link (esc570; esc73/esc500).
static __forceinline void AmbientLoopResetFields(CAmbientLoop *loop)
{
    CVec2 alignNeed(0.0f, 0.0f);        // deleted: the game's `and esp,-8` frame
    loop->m_04 = 0;
    loop->m_00 = loop->m_04;
    *(float *)&((char *)loop)[0x20] = 1.0f;
    *(float *)&((char *)loop)[0x24] = 0.0f;
    *(float *)&((char *)loop)[0x34] = *(float *)&((char *)loop)[0x30] = 1.0f;
}

// FUNCTION: 0x00142550 (matched: a deleted CVec2 local gives the `and esp,-8` frame, and the driver reaches Init only through CAmbientSlots::Reset via an unaligned caller; nested if/else shape with one shared fail return)
// Resets the loop's fields, loads the menu bank and the generic bank, and looks up the crash and
// traffic-skid sounds. Returns false when a bank fails to load.
bool CAmbientLoop::Init()
{
    struct Raw
    {
        char    pad00[0x08];
        void   *m_bankA;                // +0x08
        CSound *m_skidSmall1;           // +0x0C
        CSound *m_skidSmall2;           // +0x10
        CSound *m_skidLarge;            // +0x14
        char    pad18[0x44 - 0x18];
        void   *m_bankGeneric;          // +0x44
        CSound *m_crash;                // +0x48
    };
    AmbientLoopResetFields(this);
    Raw *self = (Raw *)this;
    if (self->m_bankA == 0) {
        self->m_bankA = g_soundMgr.m_banks.Load(g_menuBankPath, 1, 0x2000);
        if (!self->m_bankA) {
            return false;
        }
    }
    if (!self->m_bankGeneric) {
        self->m_bankGeneric = g_soundMgr.m_banks.Load("sound\\generic.awd", 1, 0x2000);
    }
    if (self->m_bankGeneric) {
        CgsID crashId = CgsIDFromString("crashescap");
        self->m_crash = FindBankSound(self->m_bankGeneric, &crashId, 0);
        if (self->m_bankA) {
            CgsID skidSmall1Id = CgsIDFromString("smltrafskd12");
            self->m_skidSmall1 = FindBankSound(self->m_bankA, &skidSmall1Id, 0);
            CgsID skidSmall2Id = CgsIDFromString("smltrafskd22");
            self->m_skidSmall2 = FindBankSound(self->m_bankA, &skidSmall2Id, 0);
            CgsID skidLargeId = CgsIDFromString("lrgtrafskd");
            self->m_skidLarge = FindBankSound(self->m_bankA, &skidLargeId, 0);
        }
        StopVoice();
        StopVoices();
        return !self->m_bankA;
    } else {
        return false;
    }
}

#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (field of the first racer record; records are 0x27E0 apart)

// FUNCTION: 0x00142690
// Per-frame step of an ambient loop. While its life counter (+0x04) runs down, the owner's wheels on
// the ground (four flags, 0xC0 apart from +0x8D3) decide whether the fade level (+0x20) rises (more
// than two) or falls; with none on the ground and the HUD hidden for some local racer the voices
// run (started on the first frame, updated afterwards), otherwise they stop. The skid voice is
// started or updated, and the two random countdowns (+0x28, +0x2C) re-arm each other with 30..59.
// When the life counter has run out the loop stops its skid voice and its two voices.
void CAmbientLoop::Update()
{
    struct Raw { const char *owner; int m_04; char pad08[0x10]; CSfxVoice *voice; int m_1c; float m_20; char pad24[4]; int m_28; int m_2c; char pad30[8]; int m_38; char pad3c[0x10]; CVoice *voiceA; };
    Raw *r = (Raw *)this;
    bool hidden = false;
    if (r->m_04) {
        r->m_04--;
        const char *car = r->owner;
        int n = 0;
        if (car[0x8D3]) n++;
        if (car[0x993]) n++;
        if (car[0xA53]) n++;
        if (car[0xB13]) n++;
        if (n > 2)
            r->m_20 += g_k3A69BC;
        else
            r->m_20 -= g_k3A69B4;
        r->m_20 = ClampF(r->m_20, 0.0f, 1.0f);
        for (int i = 0; i < g_numLocalRacers; i++)
            hidden = hidden || *((const char *)&g_hudHidden + i * 0x27E0);
        if (n == 0 && hidden) {
            r->m_38++;
            if (r->voiceA == 0)
                AmbientLoopStart(this);
            else
                UpdateVoices();
        } else {
            r->m_38 = 0;
            StopVoices();
        }
        if (r->voice == 0)
            AmbientLoopStartSkid(this);
        else
            UpdateSkid();
        if (r->m_28) {
            r->m_28--;
            if (r->m_28 == 0)
                r->m_2c = g_random40FBB8.Int() % 30 + 30;
        }
        if (r->m_2c) {
            r->m_2c--;
            if (r->m_2c == 0)
                r->m_28 = g_random40FBB8.Int() % 30 + 30;
        }
    } else {
        // StopVoice (0x142C80), expanded here
        CSfxVoice *v = r->voice;
        if (v) {
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
            r->voice = 0;
            r->m_1c = 0;
        }
        r->m_04 = 0;
        StopVoices();
    }
}

// FUNCTION: 0x00142990 (NONMATCHING w21b 50 -> 48: `CSound *snd = r->sound` read before the max/min distance stores (the game loads [ebp+0x48] right after the z load); with snd before the z store 59; the twin 0x135C80 (StartIdle, MATCH) has the same kept-default ctor stores but no position copy, so it does not show the store/push interleave; left: the game's `push ebx` sits after the first 6 default stores and the rest (volume/min/max/zero stores, `xor ebx,ebx`) after `mov eax,[ebp]`, ours puts all of them before the pushes, and the z store follows the sound load in the game; instruction set and registers match; the game emits the CSoundParams default stores interleaved with `push ebx`/the stack-arg load (pan/max/min/volume first, then velocity/sound/flags through EBX), ours schedules most of them before the push; tried: local sound, pos pointer before params, CVec3f copy, field-store order, volume before/after flags; esc405: the real cause is esc21's dead stores: the game KEEPS every overwritten ctor default (xyz = FLT_MIN, sound 0 via an EBX zero, looped 0, volume/min/max) because params escapes; with the Play stand-in storing params (g_abEscapeParams = params) this function goes 150 -> 50, but 0x147EA0/0x147F90 (same TU, same Play) lose their MATCH (they need the drop), so it was reverted; a `CSoundParams *p = &params` access path is folded (150); next: find what escapes params only here (both Play calls are 0x1CD8D0); esc419: CONV_EXPOSE(params) (exposed in this function only, Play stand-in unchanged) 150 -> 50 with 0x147EA0/0x147F90 kept; left: the game emits push ebx/push ebp between the pan/max/min stores and the zero stores, ours after all of them (store scheduling vs the pushes))
// Starts the two pitched voices of an ambient loop (the same sound at 2x and 2.05x its rate), at the owner's position.
void __stdcall AmbientLoopStart(CAmbientLoop *loop)
{
    struct Raw { char *owner; char pad04[0x44]; CSound *sound; CVoice *voiceA; CVoice *voiceB; int idA; int idB; };
    CONV_STACK_ASM(loop);               // t3: not CONV_STACK (address-taken in the link: params' dead ctor stores 0x142990)
    Raw *r = (Raw *)loop;
    CSoundParams params;
    CONV_EXPOSE(params);
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    CSound *snd = r->sound;
    params.m_maxDistance = 25.0f;
    params.m_minDistance = 5.0f;
    params.m_looped = true;
    params.m_volume = 0.0f;
    params.m_sound = snd;
    params.m_frequency = (float)snd->m_data->m_sampleRate * 2.0f;
    r->voiceA = g_soundMgr.m_player.Play(&params);
    snd = r->sound;
    params.m_sound = snd;
    params.m_frequency = (float)snd->m_data->m_sampleRate * 2.05f;
    r->voiceB = g_soundMgr.m_player.Play(&params);
    if (r->voiceA)
        r->idA = r->voiceA->m_id;
    if (r->voiceB)
        r->idB = r->voiceB->m_id;
}


// Sound/*.cfg curve values of the skid loop (g_soundMgr + 0x4918, 0x0040FC28..0x0040FC57): the speed
// range, volume range and pitch range of the ground-contact loop (A) and of the airborne/crash cases (B).
struct SSkidCurves
{
    float speedLoA, speedHiA, volLoA, volHiA, pitchLoA, pitchHiA;
    float speedLoB, speedHiB, volLoB, volHiB, pitchLoB, pitchHiB;
};

// FUNCTION: 0x00142e70 ?UpdateSkid@CAmbientLoop@@QAEXXZ (matched: each arm computes only the volume lerp into `volume` and the pitch/frequency chain; the m_volume store is one shared tail after the if/else)
// Per-frame update of an ambient loop's skid voice (+0x18): the level (+0x34) drifts by 0.05 up or down
// and is clamped to 0..1, then the voice gets the owner's position and velocity, a volume and a
// pitch that follow the owner's speed through the curves of the owner's state (3-5 use set B).
void CAmbientLoop::UpdateSkid()
{
    struct Raw { char *owner; char pad04[8]; CSound *soundA; char pad10[4]; CSound *soundB; CVoice *voice; char pad1c[4]; float m_20; float m_24; char pad28[4]; int m_2c; float m_30; float m_34; };
    Raw *r = (Raw *)this;
    const SSkidCurves *c = (const SSkidCurves *)((char *)&g_soundMgr + 0x4918);
    CSoundParams params;
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    g_random40FBB8.Int();
    float level = r->m_34;
    if (r->m_2c)
        level -= g_k3A69BC;
    else
        level += g_k3A69BC;
    r->m_34 = level;
    level = ClampF(level, 0.0f, 1.0f);
    r->m_34 = level;
    r->m_30 = level * 0.25f + 1.0f;
    int state = *(int *)(r->owner + 0x2420);
    float volume;
    if (state == 3 || state == 4 || state == 5) {
        float t = ClampF((*(float *)(r->owner + 0xBC) - c->speedLoB) / (c->speedHiB - c->speedLoB), 0.0f, 1.0f);
        volume = (c->volHiB - c->volLoB) * t + c->volLoB;
        params.m_frequency = (float)r->soundB->m_data->m_sampleRate *
                             (((c->pitchHiB - c->pitchLoB) * t + c->pitchLoB) * (r->m_24 + 1.0f) * r->m_30);
    } else {
        float t = ClampF((*(float *)(r->owner + 0xBC) - c->speedLoA) / (c->speedHiA - c->speedLoA), 0.0f, 1.0f);
        volume = (c->volHiA - c->volLoA) * t + c->volLoA;
        params.m_frequency = (float)r->soundA->m_data->m_sampleRate *
                             (((c->pitchHiA - c->pitchLoA) * t + c->pitchLoA) * (r->m_24 + 1.0f) * r->m_30);
    }
    params.m_volume = r->m_20 * r->m_34 * volume;
    CVec4 vel;
    vel = *(CVec4 *)(r->owner + 0xB0);
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    r->voice->SetParams(&params);
}

// FUNCTION: 0x00142b00
// Per-frame update of an ambient loop's two pitched voices: while the fade counter (+0x38) is
// positive both voices get the owner's position and velocity and a volume that follows the
// counter; otherwise they are stopped.
void CAmbientLoop::UpdateVoices()
{
    struct Raw { char *owner; char pad04[0x34]; int m_38; char pad3c[0x10]; CVoice *voiceA; CVoice *voiceB; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    if (r->m_38 > 0) {
        params.m_volume = (float)r->m_38 * 0.0166666667f;
        params.m_volume = ClampF(params.m_volume, 0.0f, g_k39CC00);
        CVec4 vel;
        vel = *(CVec4 *)(r->owner + 0xB0);
        params.m_vx = vel.x;
        params.m_vy = vel.y;
        params.m_vz = vel.z;
        r->voiceA->SetParams(&params);
        r->voiceB->SetParams(&params);
    } else {
        StopVoices();
    }
}

// FUNCTION: 0x00142cd0 (NONMATCHING instruction set, sound pick and call match; esc163: CONV_ALIGN_NEED() (callsiteaudit alignfix `callee`) 201 -> 191, the frame total now agrees (game sub 0x48 + 4 pushes, ours sub 0x4c + 3 pushes). Left: the game keeps the CSoundParams ctor's dead stores (x/y/z = FLT_MIN, volume = -1, looped = 0, all later overwritten) with a zero in EBX (4th push) for the byte/dword zero stores, and pushes EBX/EBP between those stores and ESI/EDI after the CRandom division; ours drops the dead stores (no EBX); suspect: params' address escapes earlier in the original (an out-of-line/visible use before the position loads) so its DSE is blocked; tried: store order x4 variants, CVec3f copy, m_24/m_2c before the params, params address taken early via CSoundParams* (191, kept), pos stores after the random step (238), owner kind load before the random step (217); best score 191; esc417: the dead stores come back when params is address-exposed in THIS function only (an escaping Play stand-in gives 129 but costs 0x147EA0/0x147F90): `if (0) { __asm lea eax, params }` + the sound/frequency tail written per arm = 75 (not kept: the TU had no __asm, needs a conv.h CONV_EXPOSE macro, merge item); CONV_STACK_ASM(params.m_20) + per-arm tail kept = 161; mov-form on m_x also 161; esc419: landed as CONV_EXPOSE(params) (core/conv.h), 161 -> 75)
// Starts one skid voice of an ambient loop at the owner's position: picks a small or large skid
// sound by the owner's kind and a random length of 30..59 frames (loop on the stack, ret 4).
void __stdcall AmbientLoopStartSkid(CAmbientLoop *loop)
{
    struct Raw { char *owner; char pad04[8]; CSound *smallA; CSound *smallB; CSound *large; CVoice *voice; int id; char pad20[4]; float m_24; int m_28; int m_2c; };
    CONV_STACK_ASM(loop);               // t3: not CONV_STACK (address-taken in the link, 0x142CD0)
    CONV_ALIGN_NEED();
    Raw *r = (Raw *)loop;
    CSoundParams params;
    CONV_EXPOSE(params);            // esc417/esc419: params address-exposed here only (the game keeps the ctor's dead stores)
    // f10c: an `owner` local read before params pulls the pushes and the loop load ahead of the ctor stores
    // as in the game, but the zero register then comes last (85; kept at 75).
    const float *pos = (const float *)(*(char **)(r->owner + 0x204) + 0x30);
    params.m_x = pos[0];
    params.m_y = pos[1];
    params.m_z = pos[2];
    params.m_looped = true;
    params.m_volume = 0.0f;
    r->m_24 = 0.0f;
    r->m_28 = g_random40FBB8.Int() % 30 + 30;
    r->m_2c = 0;
    int kind = *(int *)(r->owner + 0x2420);
    CSound *snd;
    if (kind == 3 || kind == 4 || kind == 5) {
        snd = r->large;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    } else if (r->m_28 % 2 == 0) {
        snd = r->smallA;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    } else {
        snd = r->smallB;
        params.m_sound = snd;
        params.m_frequency = (float)snd->m_data->m_sampleRate;
    }
    r->voice = g_soundMgr.m_player.Play(&params);
    if (r->voice)
        r->id = r->voice->m_id;
}

// FUNCTION: 0x00142c80
void CAmbientLoop::StopVoice()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_1c = 0;
    }
    m_04 = 0;
}

// FUNCTION: 0x00142910
void CAmbientLoop::StopVoices()
{
    struct Raw { char pad00[0x38]; int m_38; char pad3c[0x10]; CSfxVoice *a; CSfxVoice *b; int m_54; int m_58; };
    Raw *r = (Raw *)this;
    CSfxVoice *v = r->a;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        r->a = 0;
        r->m_54 = 0;
    }
    v = r->b;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        r->b = 0;
        r->m_58 = 0;
    }
    r->m_38 = 0;
}

// FUNCTION: 0x00142890
void CAmbientLoop::Release()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_1c = 0;
    }
    m_04 = 0;
    StopVoices();
    struct Raw { char pad00[8]; void *m_08; char pad0c[0x44 - 0x0c]; void *m_44; };
    Raw *r = (Raw *)this;
    if (r->m_44) {
        g_soundMgr.m_banks.Unload(r->m_44);
        r->m_44 = 0;
    }
    if (r->m_08) {
        g_soundMgr.m_banks.Unload(r->m_08);
        r->m_08 = 0;
    }
}

// The part of a CAmbientSlot (0x130 bytes) that the game-side update reads.
struct SAmbientSlotRaw
{
    char pad00[0xC8];
    int  m_c8;                          // +0xC8 voice
    char padCC[0x110 - 0xCC];
    int  carId;                         // +0x110 near traffic car index (-1 = free)
    char pad114[0x12C - 0x114];
    signed char racer;                  // +0x12C racer slot it follows (-1 = free)
    char pad12D[3];
};

// Slot lookup of CAudioGame1A90::Func_145F60: the first slot following `carId` for `racer`.
static __forceinline int FindAmbientSlot(const CAmbientSlot *slots, int carId, signed char racer)
{
    for (int i = 0; i < 16; i++) {
        const SAmbientSlotRaw *s = (const SAmbientSlotRaw *)&slots[i];
        if (s->carId == carId && s->racer == racer)
            return i;
    }
    return -1;
}


// ---- CAudioGame1A90::Init (0x1434E0): the traffic/ambient sound tuning, registered with the ValueDB. ----
// ValueDB group and cfg path strings of Sound/Traffic.cfg (.data pointers, never written by the game).
extern const char *g_trafficCfgPath;        // 0x003EC274 "../export/ValueDB/Sound/Traffic.cfg"
extern const char *g_trafficGroup;          // 0x003EC278 "Sound/Traffic"
extern const char *g_trafficGroupLarge;     // 0x003EC27C "Sound/CrashingTraffic/Skids/Large"
extern const char *g_trafficGroupSmall;     // 0x003EC280 "Sound/CrashingTraffic/Skids/Small"
extern const char *g_boostCfgPath;          // 0x003EC284 "../export/ValueDB/Sound/Boost.cfg"
extern const char *g_boostGroup;            // 0x003EC288 "Sound/Boost"
extern const char *g_pitchCurveGroup;      // 0x003EC28C "Sound/Doppler" (group of the pitch curve tables)
extern int         g_trafficInit290;        // 0x003EC290 (-1 until Init has run)

// One looping ambient sound (0x5C bytes, sixteen at +0x13F0): the fields Init clears.
struct SAmbientLoopInit
{
    int   m00, m04, m08, m0c, m10, m14;
    void *voice;                            // +0x18
    int   m1c;
    float m20, m24;
    char  pad28[8];
    float m30, m34;
    char  pad38[0x44 - 0x38];
    int   m44;
    char  pad48[0x5C - 0x48];
};
typedef char CheckSize_SAmbientLoopInit[sizeof(SAmbientLoopInit) == 0x5C ? 1 : -1];

// The part of CAudioGame1A90 up to the loops (offsets from the object, +0x1A90 in CAudioGame).
struct SAudioTuningView
{
    char     pad00[8];
    unsigned m_08, m_0c;
    float    busVolume, lorryVolume, vanVolume, carVolume;                  // +0x10
    float    busPitch, lorryPitch, vanPitch, carPitch;                      // +0x20
    float    busEnginePitch, busEngineVolume, lorryEnginePitch, lorryEngineVolume;   // +0x30
    float    minSpeed, maxSpeed, minPitch, maxPitch, sampleMidpoint, carLength;      // +0x40
    int      dampTime;                                                      // +0x58
    float    minVolume, maxVolume, planeWidth, centrePitch, edgePitch, bigPassScalar, littlePassScalar;   // +0x5C
    float    crashSmall[6];                                                 // +0x78 (min/max speed, volume, pitch)
    float    crashLarge[6];                                                 // +0x90
    float    hornSpeedOfSound, hornMaxDistance, hornPitchVariance, carHornVolume, truckHornVolume, hornLinearScalar;   // +0xA8
    int      hornMinOnTime, hornMinOffTime, hornMaxOnTime, hornMaxOffTime;  // +0xC0
    char     padD0[0xF0 - 0xD0];
    CAmbientSlot slots[16];                                                 // +0xF0
    SAmbientLoopInit loops[16];                                             // +0x13F0
};
typedef char CheckSize_SAudioTuningView[sizeof(SAudioTuningView) == 0x19B0 ? 1 : -1];

// CValueRegistry::RegisterFloat / the int variant as the game's compiler inlined them into Init
// (as RegisterFloatInline in vehicleaudio.cpp): no range, count 0, flags 0.
static __forceinline void RegisterTuningInline(char *tag, const char *name, const char *group, void *var, const char *cfg, int type)
{
    CValueDB *db = g_valueDB;
    CValueRegistry *r = &db->m_registry;
    unsigned hash = ValueDBMakeKey(name, group, cfg);
    int slot = r->m_cursor;
    while (r->m_entries[slot].type != VALUE_FREE) {
        if (++slot >= r->m_capacity)
            slot = 0;
    }
    r->m_cursor = slot;
    sprintf(tag, "GtCommVa%04d", slot);
    CValueEntry *e = &r->m_entries[slot];
    e->name  = name;
    e->group = group;
    e->cfg   = cfg;
    e->hash  = hash;
    e->flags = 0;
    r->m_count++;
    e->type  = (unsigned char)type;
    e->var   = var;
    e->count = 0;
    if (type == VALUE_INT) {
        *(int *)&e->min = 0;            // the int variant clears the range as integers
        *(int *)&e->max = 0;
    } else {
        e->min = 0.0f;
        e->max = 0.0f;
    }
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

#define TUNE_F(name, group, field) RegisterTuningInline(tag, name, group, &v->field, g_trafficCfgPath, VALUE_FLOAT)
#define TUNE_I(name, group, field) RegisterTuningInline(tag, name, group, &v->field, g_trafficCfgPath, VALUE_INT)
#define TUNE_BF(name, field) RegisterTuningInline(tag, name, g_boostGroup, &v->field, g_boostCfgPath, VALUE_FLOAT)
#define TUNE_BI(name, field) RegisterTuningInline(tag, name, g_boostGroup, &v->field, g_boostCfgPath, VALUE_INT)
#define TUNE_OUT(name, group, field) \
    g_valueDB->m_registry.RegisterFloat(name, group, &v->field, g_trafficCfgPath, 0.0f, 0.0f, 0, 0)

// FUNCTION: 0x001434e0 ?Init@CAudioGame1A90@@QAEXXZ (i3a 6 -> 0 without a source change: the harness links the real registry
// (valuedb.cpp) and a native g_valueDB, which LTCG cannot see through. Before that, f2a 6 (docs/research/batches/f2a.md): the db load is anchored to the lea/spill stream (always right after `mov [esp+0x40],eax`), whatever the stores do: an extra int store before the Small group, after crashSmall[5] or after the horn ints leaves it there (82 = the extra row), 0.8 moved from crashSmall[5] to [4] moves the XMM4 store in front of the GROUP load instead (16); g_valueDB defined in a non-/GL object (harness .nogl.cpp) = 6, same code as unescaped; escaped in the driver 135 and no other function of the TU changes. vehicleaudio's twin 0x13B480 needs the g_valueDB escape to MATCH while this function's first two blocks need it unescaped: one rule for the global does not fit both TUs. f1a 6 -> 6 (docs/research/batches/f1a.md): the residue is a scheduler choice no source form reaches: the load is always right after `mov [esp+0x40],eax`, the 0x8C store is what sits one row late; only a harness probe matched the block (g_valueDB address-taken in the driver + the db read as a local after crashSmall[5]: exact block, but then the first two blocks need their loads above the stores, and the game never takes g_valueDB's address: 992 memory operands, 0 immediates), so not kept; no effect (6): helper parameter order (32 orders; cfg before group 412), registry/db as a parameter first/last, two-level helper as the real RegisterFloat -> Register, AssignV/pointer-returning store helpers on crashSmall[5] (6/8), chained 0.6f stores, object order, function position in the TU, /G5 and /GB (same code; /G7 2209); int default stores moved earlier 12-14, group order 31-182. w8a 6 -> 6, nothing moved the load without moving a store: 900 s permuter (1031 variants, restart-orig 0.5) 6; AssignRef(crashSmall[5]) + each other block store 8-50; crashSmall[5] (plain or AssignRef) moved after each later store of the block 14-30; the first horn registration with `db` read by the caller as a local (explicit load position after each store, plain or AssignRef) 6/8: the position of the local does not matter; `&AssignRef(v->crashSmall[k], c)` as the registration's variable pointer (store folded into the call) 41/900+; w7b 22 -> 6:AssignRef (core/assign.h, esc631/633) on the m_0c/m_08 id stores pulls them before the first push, as in the game (22 -> 6); left: `mov edi,[g_valueDB]` of the first horn registration sits one store earlier than the game's (before `movss [esi+0x8c]`, game after); tried w7b: AssignRef on every single store of the crash/horn default block (crashSmall[5] 8, crashLarge[0] 8 = edi right but a store lands 4 rows early; none below 6), 15 pairs (best 8-10), source order crashSmall[5] before [4] (20), 400 s permuter (6). w6b 3480 -> 24: the old draft lacked the game's default-value stores (boost block +0x40..+0x6C, crash arrays +0x78..+0xA4, horns +0xA8..+0xCC) and registered +0x40..+0x74 against Sound/Traffic instead of Sound/Boost (cfg 0x3EC284, group 0x3EC288); with them `this` is ESI (copied from EAX) as in the game, the stack arrival was register pressure, not a convention heuristic. Also: IsFileEnabled(cfg) with the cfg param (spilled), one shared `char tag[16]` (a per-expansion local gave two alternating buffers and frame 0x5c vs 0x4c), int registrations clear min/max as ints, the loop as an index loop (IV base +8 as the game; the pointer walk gave +0), 8 ascending 1.0f stores. Left (24): `lea edi,[loops]` before `lea ebp,[slots]` (game: slots first), the m_0c/m_08 immediate stores after the first push/arg set-up (game: before), `mov edi,[g_valueDB]` after `movss [this+0x8c]` (game: before); tried: m_08 before m_0c, stores after the 1.0f block (24 both), slot pointer local (24))
// Resets the sixteen ambient slots and loops, then registers the Sound/Traffic.cfg tuning values (volumes,
// pitches, crash skids, horns) and the pitch curve tables with the ValueDB (this=EAX).
void CAudioGame1A90::Init()
{
    SAudioTuningView *v = (SAudioTuningView *)this;
    char tag[16];
    for (int i = 0; i < 16; i++) {
        v->slots[i].InitTuning();
        SAmbientLoopInit *loop = &v->loops[i];
        loop->m04 = 0;
        loop->m00 = 0;
        loop->m08 = 0;
        loop->m0c = 0;
        loop->m10 = 0;
        loop->m14 = 0;
        loop->voice = 0;
        loop->m44 = 0;
        loop->m1c = 0;
        loop->m20 = 1.0f;
        loop->m24 = 0.0f;
        loop->m30 = 1.0f;
        loop->m34 = 1.0f;
    }
    AssignRef(v->m_0c, 0x2B9D6F8);
    AssignRef(v->m_08, 0xFD462907);
    v->busVolume = 1.0f;
    v->lorryVolume = 1.0f;
    v->vanVolume = 1.0f;
    v->carVolume = 1.0f;
    v->busPitch = 1.0f;
    v->lorryPitch = 1.0f;
    v->vanPitch = 1.0f;
    v->carPitch = 1.0f;

    TUNE_F("Bus volume", g_trafficGroup, busVolume);
    TUNE_F("Lorry volume", g_trafficGroup, lorryVolume);
    TUNE_F("Van volume", g_trafficGroup, vanVolume);
    TUNE_F("Car volume", g_trafficGroup, carVolume);
    TUNE_F("Bus Pitch", g_trafficGroup, busPitch);
    TUNE_F("Lorry Pitch", g_trafficGroup, lorryPitch);
    TUNE_F("Van Pitch", g_trafficGroup, vanPitch);
    TUNE_F("Car Pitch", g_trafficGroup, carPitch);
    TUNE_F("Bus Engine Pitch", g_trafficGroup, busEnginePitch);
    TUNE_F("Bus Engine Volume", g_trafficGroup, busEngineVolume);
    TUNE_F("Lorry Engine Pitch", g_trafficGroup, lorryEnginePitch);
    TUNE_F("Lorry Engine Volume", g_trafficGroup, lorryEngineVolume);
    // The pass-by sound of the boost (Sound/Boost.cfg): defaults, then the registrations.
    v->minSpeed = 40.0f;
    v->maxSpeed = 200.0f;
    v->minPitch = 0.3f;
    v->maxPitch = 1.0f;
    v->sampleMidpoint = 0.25f;
    v->carLength = 4.5f;
    v->dampTime = 120;
    v->minVolume = 0.0f;
    v->maxVolume = 0.75f;
    v->planeWidth = 18.0f;
    v->centrePitch = 1.0f;
    v->edgePitch = 0.9f;
    TUNE_BF("Min Speed", minSpeed);
    TUNE_BF("Max Speed", maxSpeed);
    TUNE_BF("Min Pitch", minPitch);
    TUNE_BF("Max Pitch", maxPitch);
    TUNE_BF("Sample Midpoint", sampleMidpoint);
    TUNE_BF("Car Length", carLength);
    TUNE_BI("DampTime", dampTime);
    TUNE_BF("Min Volume", minVolume);
    TUNE_BF("Max Volume", maxVolume);
    TUNE_BF("Plane Width", planeWidth);
    TUNE_BF("Centre Pitch", centrePitch);
    TUNE_BF("Edge Pitch", edgePitch);
    TUNE_BF("Little Pass Scalar", littlePassScalar);
    TUNE_BF("Big Pass Scalar", bigPassScalar);

    v->crashSmall[0] = 2.0f;
    v->crashSmall[1] = 20.0f;
    v->crashSmall[2] = 0.0f;
    v->crashSmall[3] = 0.6f;
    v->crashSmall[4] = 0.6f;
    v->crashSmall[5] = 0.8f;
    v->crashLarge[0] = 2.0f;
    v->crashLarge[1] = 20.0f;
    v->crashLarge[2] = 0.0f;
    v->crashLarge[3] = 0.6f;
    v->crashLarge[4] = 0.4f;
    v->crashLarge[5] = 0.7f;
    v->hornSpeedOfSound = 850.0f;
    v->hornMaxDistance = 150.0f;
    v->carHornVolume = 1.0f;
    v->truckHornVolume = 1.0f;
    v->hornPitchVariance = 0.2f;
    v->hornMinOnTime = 4;
    v->hornMinOffTime = 4;
    v->hornMaxOnTime = 5;
    v->hornMaxOffTime = 5;
    TUNE_I("Horn Min On Time", g_trafficGroup, hornMinOnTime);
    TUNE_I("Horn Min Off Time", g_trafficGroup, hornMinOffTime);
    TUNE_I("Horn Max On Time", g_trafficGroup, hornMaxOnTime);
    TUNE_I("Horn Max Off Time", g_trafficGroup, hornMaxOffTime);
    TUNE_F("Horn Speed of Sound", g_trafficGroup, hornSpeedOfSound);
    TUNE_F("Horn Max Distance", g_trafficGroup, hornMaxDistance);
    TUNE_F("Horn Pitch Variance", g_trafficGroup, hornPitchVariance);
    TUNE_F("Truck Horn Volume", g_trafficGroup, truckHornVolume);
    TUNE_F("Car Horn Volume", g_trafficGroup, carHornVolume);
    TUNE_F("Horn Linear Scalar", g_trafficGroup, hornLinearScalar);
    TUNE_F("Large Crashing Traffic Min Speed", g_trafficGroupLarge, crashLarge[0]);
    TUNE_F("Large Crashing Traffic Max Speed", g_trafficGroupLarge, crashLarge[1]);
    TUNE_F("Large Crashing Traffic Min Vol", g_trafficGroupLarge, crashLarge[2]);
    TUNE_F("Large Crashing Traffic Max Vol", g_trafficGroupLarge, crashLarge[3]);
    TUNE_F("Large Crashing Traffic Min Pitch", g_trafficGroupLarge, crashLarge[4]);
    TUNE_F("Large Crashing Traffic Max Pitch", g_trafficGroupLarge, crashLarge[5]);
    TUNE_F("Small Crashing Traffic Min Speed", g_trafficGroupSmall, crashSmall[0]);
    TUNE_OUT("Small Crashing Traffic Max Speed", g_trafficGroupSmall, crashSmall[1]);
    TUNE_OUT("Small Crashing Traffic Min Vol", g_trafficGroupSmall, crashSmall[2]);
    TUNE_OUT("Small Crashing Traffic Max Vol", g_trafficGroupSmall, crashSmall[3]);
    TUNE_OUT("Small Crashing Traffic Min Pitch", g_trafficGroupSmall, crashSmall[4]);
    TUNE_OUT("Small Crashing Traffic Max Pitch", g_trafficGroupSmall, crashSmall[5]);

    // The pitch curve of CSoundCurve::EvalPitch: speed thresholds and two gain sets.
    g_pitchCurveSpeed[0] = 50.0f;
    g_pitchCurveSpeed[1] = 2.5f;
    g_pitchCurveSpeed[2] = -2.5f;
    g_pitchCurveSpeed[3] = -50.0f;
    g_pitchCurveGainA[0] = 0.0f;
    g_pitchCurveGainA[1] = 0.0f;
    g_pitchCurveGainA[2] = 0.0f;
    g_pitchCurveGainA[3] = 0.0f;
    g_pitchCurveGainB[0] = 0.95f;
    g_pitchCurveGainB[1] = 1.0f;
    g_pitchCurveGainB[2] = 1.1f;
    g_pitchCurveGainB[3] = 1.05f;
    g_valueDB->m_registry.RegisterFloat("Point Distances", g_pitchCurveGroup, g_pitchCurveSpeed, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    g_valueDB->m_registry.RegisterFloat("Point Scalar", g_pitchCurveGroup, g_pitchCurveGainA, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    g_valueDB->m_registry.RegisterFloat("Base Pitch", g_pitchCurveGroup, g_pitchCurveGainB, g_trafficCfgPath, 0.0f, 0.0f, 4, 0);
    if (g_trafficInit290 == -1)
        g_trafficInit290 = 0;
}

// j1a: the slot is the first parameter (a slot member in all but name): it is worked out last, so the free-slot index stays
// alive across the driver address in EAX and takes EDX, as in the game (0x145F60 32 -> 2).
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);

// FUNCTION: 0x00145f60 ?Func_145F60@CAudioGame1A90@@QAEXXZ
// (history: m11s 2 -> MATCH: the car loop's counter gets its first 0 at the top of the racer loop, before `count`, so the compiler numbers
// it first and reloads count before the counter after the call; before that j1a 32 -> 2, AssignAmbientSlot's parameter order. Older: i3a unchanged, 176 generated forms; h12a unchanged, 69 forms (FindFree helper as for / do-while, one index variable for both searches): 32; h9a 34 -> 32: no `raw` pointer local, the count
// loop casts r->slots in place (every other one-step edit is neutral or worse); h2h: 34 holds over 42 forms (build/agent_h2h/fs.py); h1h 40 -> 34: the racer's fade level through one `level` pointer (the lea ebp / mov edi order at the loop head). Neutral h1h: driver / slot locals before AssignAmbientSlot, continue instead of nested ifs, `r->slots + freeIdx`; the id list in a named pointer 147; f10c 65 -> 40: FindAmbientSlot takes `r->slots` (CAmbientSlot *) and casts per element, so the walk pointer is one `lea ebp,[this+0x21c]` (53); `found` exposed by a byte read, CONV_EXPOSE_BYTE, sits at [esp+0x13] (46; `volatile` puts it there too); `found` declared before `r->m_e0 = 0` gets the immediate 0 store (40). Left: the free-slot search's index/pointer in EAX/EDX where the game has EDX/EAX (one index variable for both searches: same code; a FindFree helper with a pointer walk: 254), two scheduling swaps (lea ebp / mov edi at the racer loop head, the j reload after AssignAmbientSlot). esc675: 142 -> 65 by the harness alone: the FindBankSound 0x1C99D0 stand-in carried an ALIGN_NEED the game's function does not have, which made AssignAmbientSlot NEED (its 0x1c frame) and this function pad to 0x20 and push EBX/EBP at entry; the frame, the late pushes and the early-out now agree. Left: `found` at [esp+0x13] set with an immediate 0 (ours [esp+0x10] from AL), the id search's slot pointer as `lea ebp,[this+0x21c]` (ours add edx,0xf0 first), index/pointer in EDX/EAX in the free-slot search (ours EAX/EDX). Tried esc675: `(const SAmbientSlotRaw *)r->slots` at the FindAmbientSlot calls 251, no CONV_EXPOSE 160, raw after found 251. Older notes, partly against the old harness: structure, loops, callees and the dead `found |= active` stack byte follow the game; the game keeps `this` in EDX (loaded from the stack arg, reloaded after the calls) with the racer slot index in EBX, rec pointer EDI, count ESI, d8 pointer EBP, ours homes `this` in EBX and the slot index in EAX/stack so every later instruction shifts; tried: shared `found` variable, FindSlot as forceinline helper; not tried: volatile this, pointer-walk forms for r->m_d8; esc437 318 -> 291: CONV_EXPOSE(found) (the dead `found |= active` byte at [esp+0x13] is back, 309), active read as a bool (no setne, 304), `break` after `found = true` in the retire scan (291); tried esc437: CONV_EXPOSE(this) 371; left: the game's `this` is EDX reloaded from the arg slot after each call with EBX/EBP pushed only after the m_d0 early-out, ours homes this in EDI and pushes all four at entry; esc558 291 -> 142: the retire scan reads carId/racer and calls Retire through ONE `slot = &r->slots[s]` pointer (with `raw[s]` + `r->slots[s]` VC strength-reduced two pointers and spilled one; this is EDX now, every register agrees), `raw` defined after the m_d0 early-out (144 -> 142); left: frame 0x20 vs 0x1c (a dead dword at [esp+0x10], found at 0x14 where the game packs it at byte 0x13), all four pushes at entry where the game pushes EBX/EBP after the early-out and pops them after the retire scan, `found = false` stored from AL; tried esc558: numLocal read into a local at the top of the s loop (no change), FindAmbientSlot on `(const SAmbientSlotRaw *)r->slots` (272), m_c8 count through r->slots (269), CONV_STACK(found) instead of CONV_EXPOSE (142, same), CONV_STACK_THIS removed (142, conv still SAME))
// Per-frame update of the ambient traffic sounds (this on the stack, ret 4): fades the per-racer levels
// (+0xD8) towards 1 while the racer is active and towards 0 otherwise, gives every near traffic car of
// each racer a slot (+0xF0, sixteen), retires the slots whose car is no longer near, counts the slots in
// use (+0xD4) and updates the slots and loops (+0x13F0, sixteen).
void CAudioGame1A90::Func_145F60()
{
    CONV_STACK_THIS();
    struct Raw
    {
        char pad00[0xD0];
        bool m_d0;
        char padD1[3];
        int m_d4;
        float m_d8[2];
        int m_e0;
        char padE4[0xF0 - 0xE4];
        CAmbientSlot slots[16];
        CAmbientLoop loops[16];
    };
    Raw *r = (Raw *)this;
    if (r->m_d0) {
        for (int i = 0; i < 16; i++) {
            if (r->slots[i].m_00)
                r->slots[i].Retire();
        }
        return;
    }
    bool found = false;
    CONV_EXPOSE_BYTE(found);
    r->m_e0 = 0;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        int j = 0;
        const char *racer = (const char *)&g_raceState.racerPool[0] + i * 0x27E0;
        float *level = &r->m_d8[i];
        int ri = (signed char)racer[0x19BC];
        int count = g_aiNearCarCount[ri];
        r->m_e0 += count;
        bool active = *(const bool *)(racer + 0x11EE);
        found |= active;
        if (active) {
            if (*level < 1.0f) {
                *level += 0.01f;
                if (*level > 1.0f)
                    *level = 1.0f;
            }
        } else {
            if (*level > 0.0f) {
                *level -= 0.1f;
                if (*level < 0.0f)
                    *level = 0.0f;
            }
        }
        for (j = 0; j < count; j++) {
            int id = g_aiNearCarIds[ri][j];
            if (FindAmbientSlot(r->slots, id, (signed char)ri) == -1) {
                int freeIdx = FindAmbientSlot(r->slots, -1, -1);
                if (freeIdx != -1)
                    AssignAmbientSlot(&r->slots[freeIdx], &g_trafficDrivers[id], id, ri);
            }
        }
    }
    for (int s = 0; s < 16; s++) {
        // esc558: one pointer for the reads and the Retire `this` (the game walks EDI only)
        CAmbientSlot *slot = &r->slots[s];
        const SAmbientSlotRaw *rs = (const SAmbientSlotRaw *)slot;
        found = false;
        int carId = rs->carId;
        if (carId != -1) {
            for (int i = 0; i < g_raceState.numLocal; i++) {
                const char *racer = (const char *)&g_raceState.racerPool[0] + i * 0x27E0;
                int count = g_aiNearCarCount[(signed char)racer[0x19BC]];
                for (int k = 0; k < count; k++) {
                    if (g_aiNearCarIds[rs->racer][k] == carId) {
                        found = true;
                        break;      // esc437: the game leaves the k loop at the first hit
                    }
                }
            }
            if (!found)
                slot->Retire();
        }
    }
    r->m_d4 = 0;
    for (int i = 0; i < 16; i++) {
        if (((const SAmbientSlotRaw *)r->slots)[i].m_c8)
            r->m_d4++;
    }
    for (int i = 0; i < 16; i++) {
        if (r->slots[i].m_00)
            r->slots[i].UpdateSlot(r->m_d8[0]);
    }
    for (int i = 0; i < 16; i++) {
        if (r->loops[i].m_00)
            r->loops[i].Update();
    }
}

// FUNCTION: 0x00146280
void CAmbientSlots::ReleaseAll()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Release();
        m_loops[i].Release();
    }
}

// FUNCTION: 0x001462b0
void FxSoundSub(char *snd, SFxCrashCar *car)
{
    CAmbientSlots *slots = (CAmbientSlots *)snd;
    int freeSlot = -1;
    int i;
    for (i = 0; i < 16; i++) {
        if (slots->m_loops[i].m_00 == (int)car)
            break;
        if (freeSlot == -1 && slots->m_loops[i].m_00 == 0)
            freeSlot = i;
    }
    if (i < 16) {
        slots->m_loops[i].m_04 = 5;
        return;
    }
    if (freeSlot != -1 && freeSlot < 16)
        slots->m_loops[freeSlot].m_00 = (int)car;
}

// The two horn-variant counters of the ambient sound manager (g_soundMgr + 0x48A0).
struct CHornState
{
    char          pad00[0xD1];
    unsigned char m_cycleHigh;          // +0xD1 variant counter of the high horn
    unsigned char m_cycleLow;           // +0xD2 variant counter of the low horn
};

// FUNCTION: 0x00146360 (matched: each counter arm returns early for the letter range 10..35 and falls into one shared `variant <= 10 -> '0' + variant` tail with an uninitialised fallback char)
// Picks the next variant of a horn sound: the id's last character is the number of variants, the
// one before it is replaced by the counter.
CgsID NextHornSoundId(bool high, CHornState *state)
{
    char name[CGSID_MAX_CHARS + 1];
    unsigned char variantCount;
    char variantChar;
    CgsIDToString(high ? 0xBEADD71AAF0A9F27ui64 : 0xBEC06656E82A9F25ui64, name);
    for (char *p = &name[CGSID_MAX_CHARS - 1]; *p == ' ' && p >= name; p--)
        *p = 0;
    char lastChar = name[CGSID_MAX_CHARS - 1];
    if (lastChar >= 'A' && lastChar <= 'Z')
        variantCount = lastChar - 'A' + 10;
    else if (lastChar >= 'a' && lastChar <= 'z')
        variantCount = lastChar - 'a' + 10;
    else if (lastChar >= '0' && lastChar <= '9')
        variantCount = lastChar - '0';
    unsigned char variant;
    if (high) {
        state->m_cycleHigh = (unsigned char)(state->m_cycleHigh + 1) % variantCount;
        variant = state->m_cycleHigh + 1;
        if (variant >= 10 && variant < 36) {
            name[CGSID_MAX_CHARS - 2] = (char)(variant + 'A' - 10);
            return CgsIDFromString(name);
        }
    } else {
        state->m_cycleLow = (unsigned char)(state->m_cycleLow + 1) % variantCount;
        variant = state->m_cycleLow + 1;
        if (variant >= 10 && variant < 36) {
            name[CGSID_MAX_CHARS - 2] = (char)(variant + 'A' - 10);
            return CgsIDFromString(name);
        }
    }
    if (variant <= 10)
        variantChar = (char)('0' + variant);
    name[CGSID_MAX_CHARS - 2] = variantChar;
    return CgsIDFromString(name);
}

// FUNCTION: 0x00146480
bool CAmbientSlots::IsAnyAudible()
{
    float limit = 0.25f;
    for (int i = 0; i < 16; i++) {
        CAmbientSlot &slot = m_slots[i];
        if (slot.m_00 && slot.m_voice && slot.m_voice->IsPlaying() && slot.m_15 < 8) {
            float level = slot.m_level;
            if (level > limit)
                return true;
        }
    }
    return false;
}

// The racer-pool player car pointer (0x0073C610) and the CRT rand it feeds the front-end rev display with.
struct CCarEntity;
struct SCarRevView                      // the fields of g_playerCar the front-end rev display reads
{
    char  pad0[0x146C];
    float steer;                        // +0x146C
    char  pad1470[0x1488 - 0x1470];
    float speed;                        // +0x1488
};

// FUNCTION: 0x00149730
// (h4h 36 -> MATCH: PlaceEmitter 0x159060 is a member of the balance (14 -> 0: the game sets ESI before `mov edi,esi`), EngineListenerResponse with src first, Set's parameters as (src, float, float, float), `rise = speed; rise *= 10.0;`
// (keeps the fstp behind the steer store), steer read last. Earlier: esc531 out[i] at each use instead of a row local, esc211 voiceB
// at +0x98 and the real Update3D / EvaluateCurves bodies.)
// Per-frame engine sound of the wave-dictionary bank (the player's own car): the slot version
// (0x14A0D0) plus the front-end rev display (the car's revs follow a randomised ramp) and the
// listener Doppler response, driving each curve group by its kind (0 emitter, 1 DSP filter, 2 3D voice).
// src = the engine audio source (the racer); `layer` scales the emitters.
void CVehicleSoundBank::Set(CEngineAudioSource *src, float volume, float load, float layer)
{
    struct Raw
    {
        char                pad00[0x08];
        CEngineAudioParams  prev;               // +0x08
        char                pad24[0x34 - 0x24];
        CEngineSoundCfg    *cfg;                // +0x34
        char                pad38[0x48 - 0x38];
        float               m_48;               // +0x48 front-end rev display clock
        char                pad4C[0x5F - 0x4C];
        bool                started;            // +0x5F
        bool                m_60;               // +0x60
        char                pad61[0x68 - 0x61];
        CSound3D           *voiceA[4];          // +0x68
        char                pad78[0x98 - 0x78];
        CSound3D           *voiceB;             // +0x98
    };
    Raw *r = (Raw *)this;
    if (!*((char *)src + 0x19A8)) {
        if (r->started)
            Release();
        return;
    }
    if (!r->started)
        Stop();
    if (r->m_60)
        return;
    CEngineAudioParams params;
    GetEngineParamsOf(&params, *src, load);
    if (g_game.feLocalPlayer != -1) {
        r->m_48 += 0.016f;
        float speed = ((const SCarRevView *)g_playerCar)->speed;
        float rise = speed;
        rise *= 10.0;
        float fall = (float)(speed * 1.5384615384615383 + 0.10000000149011612);   // game doubles 0x3FF89D89D89D89D8 (~20/13, one ulp low) and (double)0.1f (esc308)
        float steer = ((const SCarRevView *)g_playerCar)->steer;
        if ((double)r->m_48 > rand() % 1000 * 0.0025f + 0.75)
            r->m_48 = rand() % 1000 * 0.00025f;
        float y;
        if (0.25f > r->m_48) {
            params.rpm = 1000.0f;
            y = 0.25f;
        } else if (g_k39B2B0 > r->m_48) {
            params.rpm = steer + (r->m_48 - 0.25f) * rise;
            y = 1.0f;
        } else {
            params.rpm = (float)(speed - (r->m_48 - 0.35) * fall);
            y = 0.0f;
        }
        params.throttle[0] = y;
    }
    LimitParamChange(&r->prev, &params, r->cfg->limits);
    AccumulateVoiceJitter((CVoiceJitter *)this, &params.rpm, (CRacer *)src);
    VehicleSlotEngineStep(&params, (CVoiceJitter *)this, src);
    float out[12][CURVE_OUTPUTS];
    ((CEngineSoundEval *)0)->EvaluateCurves(r->cfg, &params.rpm, out);
    float gain, pitch;
    int dspCount = 0;
    EngineListenerResponse(src, &gain, &pitch, (CVehicleSoundSlot *)this);
    for (unsigned i = 0; i < r->cfg->numGroups; i++) {
        switch (((unsigned char *)r->cfg->groups)[i * 0x10 + 0xD] & 0xF) {
        case 0:
            ((const SBalance *)out[i])->PlaceEmitter((SVoice *)r->voiceA[i], (const CEngineEmitterPlayer *)src, gain * volume * layer, pitch);
            break;
        case 1:
            UpdateEngineDsp((const SDspSettings *)out[i], dspCount);
            dspCount++;
            break;
        case 2:
            ((CEngineVoice *)src)->Update3D(out[i], r->voiceB, volume);
            break;
        }
    }
    r->prev = params;
}

// FUNCTION: 0x0014a0d0
// esc211: voiceB sits at +0x98 (a missing pad had it at +0x78), Update3D is the real body (voice=EBX), and the
// gain row is indexed out[i] in the loop (a walking gain pointer took EDI from the voiceB walker).
// Per-frame engine sound of the slot: while the source car is audible, gathers its engine
// parameters, limits their change, evaluates the layer curves and drives every layer's voices.
// src = the engine audio source (the racer); `layer` is unused here.
void CVehicleSoundSlot::Set(CEngineAudioSource *src, float volume, float load, float layer)
{
    struct Raw
    {
        char                pad00[0x08];
        CEngineAudioParams  prev;               // +0x08
        char                pad24[0x34 - 0x24];
        CEngineSoundCfg    *cfg;                // +0x34
        char                pad38[0x5F - 0x38];
        bool                started;            // +0x5F
        bool                m_60;               // +0x60
        char                pad61[0x68 - 0x61];
        CSound3D           *voiceA[4];          // +0x68
        char                pad78[0x98 - 0x78];
        CSound3D           *voiceB[4];          // +0x98 (the second set, when m_c8)
        char                padA8[0xC8 - 0xA8];
        bool                voiceBOn;           // +0xC8
    };
    Raw *r = (Raw *)this;
    if (!*((char *)src + 0x19A8)) {
        if (r->started)
            Release();
        return;
    }
    if (!r->started)
        Stop();
    if (r->m_60)
        return;
    CEngineAudioParams params;
    GetEngineParamsOf(&params, *src, load);
    LimitParamChange(&r->prev, &params, r->cfg->limits);
    AccumulateVoiceJitter((CVoiceJitter *)this, &params.rpm, (CRacer *)src);
    VehicleSlotEngineStep(&params, (CVoiceJitter *)this, src);
    float out[12][CURVE_OUTPUTS];
    ((CEngineSoundEval *)0)->EvaluateCurves(r->cfg, &params.rpm, out);
    for (unsigned i = 0; i < r->cfg->numGroups; i++) {
        ((CEngineVoice *)src)->Update3D(out[i], r->voiceA[i], volume);
        if (r->voiceBOn)
            ((CEngineVoice *)src)->Update3D(out[i], r->voiceB[i], volume);
    }
    r->prev = params;
}

// FUNCTION: 0x0014a200
void CVehicleSoundSlot::Update()
{
    struct Set { char pad00[0x40]; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; void *m_38; char pad3c[0x68 - 0x3C]; CSfxVoice *voiceA[4]; char pad78[0x98 - 0x78]; CSfxVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; bool voiceBOn; };
    Raw *r = (Raw *)this;
    Release();
    for (unsigned i = 0; i < r->set->count; i++) {
        CSfxVoice *v = r->voiceA[i];
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags = 0;
        r->voiceA[i] = 0;
        if (r->voiceBOn) {
            v = r->voiceB[i];
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags = 0;
            r->voiceB[i] = 0;
        }
    }
    r->voiceBOn = false;
    if (r->bank) {
        g_soundMgr.m_banks.Unload(r->bank);
        r->bank = 0;
    }
    r->set = 0;
    r->m_38 = 0;
}

// FUNCTION: 0x0014a2d0
// Restarts every voice of the slot's set (the sounds named by the set's id table) at a long range
// and priority 6, looped, then marks the slot started (+0x5F).
void CVehicleSoundSlot::Stop()
{
    struct Entry { CgsID id; char pad08[8]; };
    struct Set { char pad00[0x3C]; Entry *ids; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; char pad38[0x68 - 0x38]; CVoice *voiceA[4]; char pad78[0x98 - 0x78]; CVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; bool voiceBOn; };
    struct Flag5F { char pad[0x5F]; bool v; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    params.m_looped = true;
    params.m_priority = 6;
    params.m_maxDistance = 150.0f;
    for (unsigned i = 0; i < r->set->count; i++) {
        const CgsID *id = &r->set->ids[i].id;
        params.m_sound = FindBankSound(r->bank, id, 0);
        StartVoice(r->voiceA[i], &params);
        if (r->voiceBOn)
            StartVoice(r->voiceB[i], &params);
    }
    ((Flag5F *)this)->v = true;
}

// FUNCTION: 0x0014a3e0
void CVehicleSoundSlot::Release()
{
    struct Set { char pad00[0x40]; unsigned char count; };
    struct Raw { char pad00[0x34]; Set *set; char pad38[0x68 - 0x38]; CSfxVoice *voiceA[4]; char pad78[0x98 - 0x78]; CSfxVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; bool voiceBOn; };
    struct Flag5F { char pad[0x5F]; bool v; };
    Raw *r = (Raw *)this;
    for (unsigned i = 0; i < r->set->count; i++) {
        CSfxVoice *v = r->voiceA[i];
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        if (r->voiceBOn) {
            v = r->voiceB[i];
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
        }
    }
    ((Flag5F *)this)->v = false;
}

// esc214 (R11, esc44 form): UpdateVoice holds the CVec4s a/b, so a direct call from it would make AmbientSlotUpdate
// (and FindSound 0x1C9E50 below it) an aligned holder's callee; this wrapper holds none and is the direct caller.
static __forceinline void AmbSlotUpdateCall(void *voice, float param, const CVec4 *matCol30, const CVec4 *vel, void *pos,
                                            void *owner90, int arg)
{
    AmbientSlotUpdate(voice, param, matCol30, vel, pos, owner90, arg);
}
// FUNCTION: 0x00147df0
void CAmbientSlot::UpdateVoice(float param)
{
    struct Mat { char pad00[0x20]; CVec4 c20; CVec4 c30; };
    struct Car { char pad00[0xB0]; CVec4 velocity; char pad_c0[0x204 - 0xC0]; Mat * mat; };
    struct Raw { char * owner; char pad04[0xAC]; char pad_b0[0x4C]; int arg; char pad100[0x12C - 0x100]; signed char carIndex; };
    // (the nested scopes and the reused speed slot give the game's CVec4 copy-construct order; flattening them
    // stores [esp+0x18] before loading [esi+0xC] again)
    {
        Raw *r = (Raw *)this;
        Car *car = (Car *)g_slotCars[r->carIndex].car;
        CVec4 b;
        Mat *mat = car->mat;
        {
            float speed = g_k38994C * car->velocity.w;
            CVec4 a = mat->c30;
            if (1.0f > speed)
                b = mat->c20;
            else
                b = car->velocity;
            {
                speed = param;
                AmbSlotUpdateCall((char *)this + 0x10, speed, &a, &b, (char *)this + 0xB0, r->owner + 0x90, r->arg);
            }
        }
    }
}

// FUNCTION: 0x0014a490
void CVehicleSoundBanks::Init()
{
    CWaveBank *bank = (CWaveBank *)(m_pad + 8);
    bank->Init();
    bank->m_5e = true;
    bank->m_98 = 0;
    CVehicleSoundSlot *slots = (CVehicleSoundSlot *)(m_pad + 0xD0);
    for (int i = 0; i < 5; i++) {
        CWaveBank *slotBank = (CWaveBank *)&slots[i];
        slotBank->Init();
        slotBank->m_5e = false;
        slots[i].m_c8 = false;
    }
}

// FUNCTION: 0x00145f00
bool CAmbientSlots::Reset()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Reset();
        m_loops[i].Init();
    }
    m_d1 = false;
    m_d2 = false;
    m_d0 = false;
    return true;
}

// FUNCTION: 0x001464d0
bool CAmbientVoice::Reset(int param20, int param38)
{
    if (m_voice) {
        if (m_voice->IsPlaying()) {
            if (m_voice->m_id == m_34)
                m_voice->Stop();
        }
        m_voice = 0;
    }
    m_34 = 0;
    m_voice = 0;
    m_05 = false;
    m_04 = false;
    m_06 = false;
    m_24 = -1.0f;
    m_28 = -1.0f;
    m_20 = param20;
    m_38 = param38;
    return true;
}

// FUNCTION: 0x001490e0
void GetVehicleModelPath(CgsID id, bool high, char *out)
{
    char path[0x80];
    int index = g_vehicleList.IndexOf(id);
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[index]);
    const char *suffix = high ? g_modelSuffixHigh : g_modelSuffixLow;
    sprintf(out, "%s%s", path, suffix);
}

// The response curve's default tuning (the game has no out-of-line copy: expanded in CVehicleSoundBank::Play
// 0x149510 and twice in CAmbientSlot::Reset 0x146DD0, same constants and store set).
// TODO(header): a CSoundCurve member of include/audio/audio014.h.
static inline void SoundCurveSetDefaults(CSoundCurve *c)
{
    c->m_00 = 0.5f;
    if (g_752D80)
        c->m_0c = g_k3A2808;            // 500.0f; n11x: every reader in the game uses the named constant (AIAddSweptBox 0x16D420 needs it in the full link)
    else
        c->m_0c = 50.0f;
    c->m_10 = 150.0f;
    c->m_24 = 2;
    c->m_28 = 3;
    c->m_04 = 1.0f;
    c->m_14 = 150.0f;
    c->m_18 = 0.153f;
    c->m_1c = 0.6f;
    c->m_20 = 0.35f;
}

// FUNCTION: 0x00149510
// f37a 2 -> MATCH: the tuning tail is the curve's inlined defaults (SoundCurveSetDefaults, the store set of
// CAmbientSlot::Reset 0x146DD0: both read 0.153 from 0x3B185C, its only two users) followed by three overrides
// written through the owner (`r->curve.m_18 = 0.9f`). The helper's stores go through its pointer parameter, the
// overrides through `r`, so VC keeps the dead 0.153 / 0.6 / 0.35 stores; m_04 = 1.0 sits before the 150 / 0.153
// stores in the helper, which is what puts 1.0 in XMM1 at the block top. Overrides through the same named
// pointer as the helper call: 30 (the first stores die).
// History (superseded work-around forms, kept for the record): f2a 2 -> 2 (docs/research/batches/f2a.md): the residue is ONE register
// choice: the game's 1.0 (fa0) lives in XMM1, ours in XMM0; every load then sits at the earliest row where its
// register is free (1.0 at the block top, 0.9 after the 0.35 store, 0.1 after the fa0 store), stores keep source
// order. Ours gives 1.0 XMM1 only when it overlaps another live value: fa0 after `fb8 = 0.0f` (zero live) loads
// 1.0 at the top as the game but stores it late (16); `*one = 1.0f` through a pointer set before the select 10.
// No effect (2): one Tun struct pointer for the whole group / part of it (15 forms), SetEnv(0.9f, 0.0f, 0.1f)
// forceinline or inline helpers with the constants as parameters in 4 orders, a defaults helper + overrides 29,
// `float sel` before fa0 and fa8 after, a dead plain fa0 store at 5 positions (2; 144 before the select),
// fa0 x ints at every position of the tail (70 builds, none below 2). esc622 14 -> 2: fc0/fc4 through an `int *ic` slot keeps the int stores
// before fb4; left: the game hoists 1.0 (fa0) into XMM1 at the fa8 merge and loads 0.1 late, ours hoists 0.1;
// no effect at 2: fb4..fbc / fbc / fa0 slots, fa0 placed before/inside/after the t[] group (3-17), fbc before
// fb4 (16), a 300 s permuter run. esc659 (17 forms, none below 2; the store order always follows the source,
// only which constant takes XMM1 at the top of the block differs): fa0 after f9c 17 / after fa8 8, a `float one`
// local set before fa8 2, fa0 through its own pointer or `t[-5]` 2, fa0 after the `ic` declaration 2, the second
// group through `t` 25 (dead stores go) or the first group plain and the second through `t` 2, one = 1.0 in both
// arms of an if/else with the 500/50 select 2, `one = g ? 1.0f : 1.0f` 2, initialised then re-set in the if 5,
// the fa8/fa0 stores inside both arms 129, a second (dead) `fa0 = 1.0f` after f9c 144 / after fa8 2 / through
// `t[-5]` 12, all stores plain with the dead fa0 43. History: only the tuning tail is scheduled differently: the game preloads 1.0 (fa0) into XMM1 after the fa8 select and loads 0.1 late, ours preloads 0.1 (fbc) and loads 1.0 late (fb4 store before the fc0/fc4 int stores); stores and calls match; tried: cached stream pointer/count locals, pointer-walk streams/entries, helper and pointer-form tuning stores (a plain second store pair gets dead-store-eliminated, so the first group goes through a float *); esc411: `unsigned char n` count locals (170 -> 157), r->streams[i] indexed instead of a walked Stream **sp (the compiler's own induction pointer gets EBP and `this` goes back to ESI with the game's spill: 157 -> 22), entries[i * 16 + 0xD] instead of an `off += 16` counter (its IV is initialised in the loop preheader as in the game: 22 -> 14); fa0 moved after fc0/fc4 in source = same 14 (scheduler); best score 14)
// Loads the set, then takes what each entry needs: kind 0 a stream slot (its channels muted), kind 2 the
// shared voice; sets the engine-sound tuning defaults. Plays through the slot's Release.
bool CVehicleSoundBank::Play(char kind, CgsID id, int c)
{
    struct Set { char pad00[0x3C]; unsigned char *entries; unsigned char count; };
    struct Stream { char pad00[0x18]; void *h; char pad1c[8]; void *h2; char pad28[4]; unsigned char n; unsigned char n2; };
    struct Raw { char pad00[8]; float f08, f0c, f10, f14, f18, f1c, f20; char pad24[0x34 - 0x24]; Set *set; int state; char pad3c[0x68 - 0x3C]; Stream *streams[4]; char pad78[0x98 - 0x78]; CPoolVoice *voice; CSoundCurve curve; };
    Raw *r = (Raw *)this;
    if (!Load(kind, id, c))
        return false;
    if (r->state != 5) {
        for (unsigned i = 0; i < r->set->count; i++) {
            switch (r->set->entries[i * 16 + 0xD] & 0xF) {
            case 0: {
                Stream *s = (Stream *)((CVoiceSlotPool *)&g_soundMgr.m_player)->AllocStream();
                r->streams[i] = s;
                void *h = s->h;
                unsigned char n = s->n;
                for (int j = 0; j < n; j++)
                    RwVoiceSetChannelLevel(h, j, 0.0f);
                s = r->streams[i];
                h = s->h2;
                n = s->n2;
                for (int j = 0; j < n; j++)
                    RwVoiceSetChannelLevel(h, j, 0.0f);
                break;
            }
            case 2:
                r->voice = ((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
                r->streams[i] = 0;
            case 1:
                r->streams[i] = 0;
                break;
            }
        }
        r->state = 5;
    }
    Release();
    SoundCurveSetDefaults(&r->curve);
    r->curve.m_18 = 0.9f;
    r->curve.m_1c = 0.0f;
    r->curve.m_20 = 0.1f;
    r->f08 = 0.0f;
    r->f0c = 0.0f;
    r->f10 = 0.0f;
    r->f14 = 0.0f;
    r->f18 = 0.0f;
    r->f1c = 0.0f;
    r->f20 = 0.0f;
    return true;
}


// Takes a voice record from the free list (inlined at 0x149FE0).
static inline CSfxVoice *AllocVoiceRec()
{
    CVoiceSlotPool *pool = (CVoiceSlotPool *)&g_soundMgr.m_player;
    if (pool->m_freeCount > 0) {
        pool->m_freeCount--;
        CPoolVoice *v = &pool->m_voices[pool->m_free[pool->m_freeCount]];
        v->m_flags |= 1;
        return (CSfxVoice *)&pool->m_voices[pool->m_free[pool->m_freeCount]];
    }
    return 0;
}

// FUNCTION: 0x00149150
// Jitters the engine voice while the car is in the air: re-rolls the level when the car's counter
// moves past the stored one, then adds a sine wobble scaled by the level to *acc and decays it.
void AccumulateVoiceJitter(CVoiceJitter *state, float *acc, CRacer *racer)
{
    struct Car { char pad000[0x14A4]; int m_airborne; char pad14A8[0x14C8 - 0x14A8]; int m_counter; };
    struct Racer { char pad000[0x11EE]; unsigned char m_flag; char pad11EF[0x19BC - 0x11EF]; signed char m_slot; };
    Racer *r = (Racer *)racer;
    Car *car = (Car *)g_slotCars[r->m_slot].car;
    if (car->m_airborne) {
        if (car->m_counter > (signed char)state->m_carCounter) {
            float rnd = (float)(unsigned)g_rand4A1BE0.Int() * g_breakerRandScale;
            state->m_level = g_voiceJitterBase - rnd * (g_voiceJitterBase * 0.5f);
        }
    }
    if (state->m_level > 0.0f && !car->m_airborne) {
        float ratio;
        if (g_voiceJitterBase >= state->m_level)
            ratio = state->m_level / g_voiceJitterBase;
        else
            ratio = 1.0f;
        float wobble = Sin((float)(unsigned)g_frameCount / g_voiceJitterPeriod);
        float amp = g_voiceJitterAmp * ratio;
        *acc = *acc + amp * wobble;
        state->m_level = state->m_level - g_frameTime;
    }
    state->m_carCounter = (unsigned char)car->m_counter;
    state->m_racerFlag = r->m_flag;
}

// Tuning constants of VehicleSlotEngineStep (.data at 0x003EC308..0x003EC324).
extern float g_slotStepScale;           // 0x003EC308 2.0
extern float g_slotStepGain;            // 0x003EC310 250
extern float g_slotStepLoFrac;          // 0x003EC314 0.3
extern float g_slotStepHiFrac;          // 0x003EC318 0.8
extern float g_slotStepBlend;           // 0x003EC31C 0.5
extern float g_slotStepPeriodMin;       // 0x003EC320 10
extern float g_slotStepPeriodMax;       // 0x003EC324 40

// The jitter record's tail and the car fields read by VehicleSlotEngineStep (TODO(merge): CVoiceJitter, CCarEntity).
struct CVoiceJitterTail
{
    char  pad00[0x4C];
    float m_level;                      // +0x4C (clamped to 2.0, grows while two or more wheels count)
    float m_period;                     // +0x50 current sine period
    float m_prevPeriod;                 // +0x54 the previous one (blended out)
    float m_blend;                      // +0x58 time left blending
};
struct CCarWheelRec { unsigned char m_type; char pad01[0xBF]; };
struct CCarStepView
{
    char         pad000[0xBC];
    float        m_speed;               // +0xBC
    char         pad0C0[0x8D0 - 0xC0];
    CCarWheelRec m_wheels[1];           // +0x8D0 (0xC0 each)
    char         pad990[0x1169 - 0x990];
    signed char  m_numWheels;           // +0x1169
    char         pad116A[0x13D4 - 0x116A];
    float        m_limit;               // +0x13D4
};

// FUNCTION: 0x00149270
// esc122: `wob = sinCur` first in the else arm (R8b) and the gain product in its own local (`gw`) gave the
// game's XMM numbers. The wheel type is read as an unsigned short :8 bitfield (xor/mov cl/and 0xff load,
// params=EBX direct, counter EBP).
void VehicleSlotEngineStep(CEngineAudioParams *params, CVoiceJitter *slot, CEngineAudioSource *src)
{
    struct W { unsigned short type : 8; unsigned short hi : 8; char pad02[0xBE]; };
    CVoiceJitterTail *st = (CVoiceJitterTail *)slot;
    CCarStepView *car = (CCarStepView *)g_slotCars[src->m_player].car;
    float frame = (float)(unsigned)g_frameCount;
    int count = 0;
    for (int i = 0; i < car->m_numWheels; i++) {
        switch (((W *)car->m_wheels)[i].type) {
        case 1: case 2: case 3: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        case 13: case 17: case 19: case 20:
            break;
        default:
            count++;
            break;
        }
    }
    if (count >= 2) {
        st->m_blend = st->m_blend - g_frameTime;
        st->m_level = st->m_level + g_frameTime;
    } else {
        st->m_blend = g_slotStepBlend;
        st->m_level = 0.0f;
    }
    float lo = car->m_limit * g_slotStepLoFrac;
    float hi = car->m_limit * g_slotStepHiFrac;
    float mph = car->m_speed * g_k38994C;
    float c = ClampF(mph, lo, hi);
    float range = hi - lo;
    float t = 0.0f;
    if (!IsNearZero(range))
        t = c / range;
    float level = MinF(g_slotStepScale, st->m_level);
    st->m_level = level;
    float w = level / g_slotStepScale * t;
    float sinPrev = Sin(frame / st->m_prevPeriod);
    float sinCur = Sin(frame / st->m_period);
    float wob;
    if (st->m_blend > 0.0f) {
        wob = (1.0f - st->m_blend / g_slotStepBlend) * (sinCur - sinPrev) + sinPrev;
    } else {
        wob = sinCur;
        st->m_prevPeriod = st->m_period;
        st->m_blend = g_slotStepBlend;
        float rnd = (float)(unsigned)g_rand4A1BE0.Int() * g_breakerRandScale;
        st->m_period = rnd * (g_slotStepPeriodMax - g_slotStepPeriodMin) + g_slotStepPeriodMin;
    }
    float gw = g_slotStepGain * w;
    params->rpm = gw * wob + params->rpm;
}

// FUNCTION: 0x00149fe0
bool CVehicleSoundSlot::Play(char kind, CgsID id, int c)
{
    struct Set { char pad00[0x40]; unsigned char count; };
    struct Raw { char pad00[8]; float f08, f0c, f10, f14, f18, f1c, f20; char pad24[0x34 - 0x24]; Set *set; int state; char pad3c[0x68 - 0x3C]; CSfxVoice *voiceA[4]; char pad78[0x98 - 0x78]; CSfxVoice *voiceB[4]; char pad_a8[0xC8 - 0xA8]; char voiceBOn; };
    Raw *r = (Raw *)this;
    if (!Load(kind, id, c))
        return false;
    if (r->state != 5) {
        for (unsigned i = 0; i < r->set->count; i++) {
            r->voiceA[i] = AllocVoiceRec();
            r->voiceBOn = kind;
            if (kind)
                r->voiceB[i] = (CSfxVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
        }
        r->state = 5;
    }
    Release();
    r->f08 = 0.0f;
    r->f0c = 0.0f;
    r->f10 = 0.0f;
    r->f14 = 0.0f;
    r->f18 = 0.0f;
    r->f1c = 0.0f;
    r->f20 = 0.0f;
    return true;
}

// Stops a stream-type voice (the body of 0x1CB1C0, inlined).
static inline void StopStreamVoice(void *voice)
{
    struct Raw { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char type; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)voice;
    RwSoundStopHandle(r->h, 0);
    RwSoundDetachHandle(r->h, 0);
    if (r->h2) {
        RwSoundStopHandle(r->h2, 0);
        RwSoundDetachHandle(r->h2, 0);
    }
    r->type = 0;
    r->flags &= 1;
}

// FUNCTION: 0x00149a10
// Releases the set, then stops the stream and voice of every entry and unloads the bank.
void CVehicleSoundBank::Update()
{
    struct Entry { char pad00[0xD]; unsigned char type; char pad0e[2]; };
    struct Set { char pad00[0x3C]; Entry *entries; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; void *m_38; char pad3c[0x68 - 0x3C]; void *streams[4]; char pad78[0x98 - 0x78]; CSfxVoice *voice; };
    struct Stream { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char type; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    Release();
    for (unsigned i = 0; i < r->set->count; i++) {
        switch (r->set->entries[i].type & 0xF) {
        case 0:
            if (Stream *s = (Stream *)r->streams[i]) {
                RwSoundStopHandle(s->h, 0);
                RwSoundDetachHandle(s->h, 0);
                if (s->h2) {
                    RwSoundStopHandle(s->h2, 0);
                    RwSoundDetachHandle(s->h2, 0);
                }
                s->type = 0;
                s->flags = 0;
                r->streams[i] = 0;
            }
            break;
        case 2:
            if (CSfxVoice *v = r->voice) {
                RwSoundStop(v->sound, 0);
                RwSoundSetCallback(v->sound, 0);
                v->active = false;
                v->level = 0.0f;
                v->flags = 0;
                r->voice = 0;
            }
            break;
        }
    }
    if (r->bank) {
        g_soundMgr.m_banks.Unload(r->bank);
        r->bank = 0;
    }
    r->set = 0;
    r->m_38 = 0;
}

// m8s (23 forms, 6 holds): walked stream / filter pointers in a guarded do-while (0x122830's fix) 58-161, with a border behind them 27, border alone 12.
// m11s (14 builds, 6 holds): element references, dead first values, an own counter 6; a walked stream pointer 117; equal arms on the addresses 141-148.
// m17s (13 forms, 6 holds): byte offsets written out, element pointers, dead addresses 6; a named offset or renamed index 130-142.
// m21s (8 forms, 6 holds): StartChannel as a read-only stand-in, streams / filter as typed records 6; an int counter 9; the channel in a local 160.
// FUNCTION: 0x00149b30 (MATCH, t4x 6 -> 0, plain C++: the DSP through a reference inside the loop. Older: i3a 49 -> 6: the counter is passed by
// value to StartChannel's ignored third parameter (i1a / i2a: the same 6 with the parameter on FindBankSound or StartVoice). About 5,600 other
// forms by i2a: 6 or worse. h15a 49 unchanged:22 forms with an exposed counter 151-175. h12a 52 -> 49: the entries are read through the set at each use and the volatile counter is gone. Left:
// the game keeps a counter of the filter entries on the stack (`mov [slot],0`, `inc [slot]` at 0x149C47) that nothing reads; h8a: with `r->set->entries[i]` written at each use every row but the counter's agrees; the
// game's counter (`mov [slot],0`, `inc [slot]`, never read) is deleted by VC when it is a plain int (49, ~35 forms: returned,
// by reference, pinned, tested) and costs a register when volatile (59), so nothing was landed;h2h: 52 holds over 38 forms (build/agent_h2h/st.py); h1h (no gain, 5 forms): the stream counter exposed with CONV_EXPOSE gives the game's plain `inc [mem]` but moves the zero register to EBX (166-172); esc214 161 -> 60 once FindSound 0x1C9E50 got its EBX id back (UpdateVoice/0x146530/0x146FA0 fixes), -> 54 with m_looped assigned before m_priority; left: the streams/filters walker spill slots swapped ([esp+0x10]/[esp+0x14]; case order 0,1,2 no change; plain or CONV_STACK counter 110), the entry pointer and the counter (below); frame size, switch, calls and spills match; the game has a dead per-entry counter kept in memory with a plain `inc dword [mem]` (no volatile) and computes the entry pointer once (lea eax,[edx+edi]); ours needs volatile for the counter (load/inc/store) and folds the entry address; tried: plain int counter (deleted), volatile counter, entry pointer local; esc340: counter at frame +8 just below params (+0xC); an inline helper taking the counter by reference (deleted, 104), the counter and params in one local struct (175); score 52)
// Starts every entry of the set: kind 0 plays its sound on the entry's stream channel, kind 1 sets the
// DSP filter of the entry's player, kind 2 plays the (fallback) sound on the shared voice.
void CVehicleSoundBank::Stop()
{
    struct Entry { CgsID id; char pad08[5]; unsigned char type; char pad0e[2]; };
    struct Set { char pad00[0x3C]; Entry *entries; unsigned char count; };
    struct Raw { char pad00[0x30]; void *bank; Set *set; char pad38[0x68 - 0x38]; CPlayerChannel *streams[4]; char pad78[0x98 - 0x78]; CVoice *voice; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    int filters = 0;
    params.m_looped = true;
    params.m_priority = 4;
    for (unsigned i = 0; i < r->set->count; i++) {
        CEngineDsp &dsp = g_engineDsp;  // t4x: through a reference the filter pointer needs one step more in the loop pass and is set up behind the stream pointer
        switch (r->set->entries[i].type & 0xF) {
        case 2:
            params.m_sound = FindBankSound(r->bank, &r->set->entries[i].id, 0);
            if (!params.m_sound)
                params.m_sound = g_soundMgr.m_banks.FindSound(&kFallbackSound, 0);
            StartVoice(r->voice, &params);
            break;
        case 1:
            filters++;
            *(int *)&dsp.m_filters[i] = r->set->entries[i].type >> 4;
            break;
        case 0:
            params.m_sound = FindBankSound(r->bank, &r->set->entries[i].id, 0);
            StartChannel(r->streams[i], &params, filters);
            break;
        }
    }
    *((bool *)this + 0x5F) = true;
}

// FUNCTION: 0x00149cc0
void CVehicleSoundBank::Release()
{
    struct Entry { char pad00[0xD]; unsigned char type; char pad0e[2]; };
    struct Set { char pad00[0x3C]; Entry *entries; unsigned char count; };
    struct Raw { char pad00[0x34]; Set *set; char pad38[0x5F - 0x38]; bool m_5f; char pad60[0x68 - 0x60]; void *streams[4]; char pad78[0x98 - 0x78]; CSfxVoice *voice; };
    Raw *r = (Raw *)this;
    for (unsigned i = 0; i < r->set->count; i++) {
        switch (r->set->entries[i].type & 0xF) {
        case 0:
            if (void *s = r->streams[i])
                StopStreamVoice(s);
            break;
        case 2:
            if (CSfxVoice *v = r->voice) {
                RwSoundStop(v->sound, 0);
                RwSoundSetCallback(v->sound, 0);
                v->active = false;
                v->level = 0.0f;
                v->flags &= 1;
            }
            break;
        }
    }
    r->m_5f = false;
}

// m5s (9 forms, 6 holds): the velocity stored y before z 12, with a BLOCK_BORDER before / after the copies or before `d` 20-81.
// m11s (12 builds, 6 holds): the x, y, z order with dead first values, volatile reads, a pointer or equal arms: all 12.
// m17s (11 forms, 6 holds): the x, y, z order with references, source pointers, scopes or a dead store: all 12.
// FUNCTION: 0x00149db0 (MATCH m34x 6 -> 0, plain C++: x, y, z in all three copies; the cause was NormaliseFast 0xFF030, a COMDAT inline
// in the game (src/net/net_019.cpp), whose call then counts as a change of ECX. Older notes: i3a unchanged, 88 forms: copy order, element copies, by-value / by-reference helpers; f37a: with vel x,y,z the residue (12) is two `movss xmm0,[esp+0x10]` one row early (ours reloads the temp's x after ONE of the two remaining dword loads, the game after both): a store-to-reload latency fill of the esc579 skip class, in the pos and dir copies only; no change (12): block-scoped CVec3f temps, one `CVec3f t3` reassigned, d declared first, listenerVel declared first; `listenerVel.w = 0.0f` 57. f2a 6 -> 6: not re-attacked (f1a's 39 forms + the 108-build order grid stand; the kept `x, z, y` order of the vel copy is a scheduling work-around, the game's stores are x, y, z); f1a 6 -> 6 (docs/research/batches/f1a.md): with vel x,y,z every copy form gives the same code (12): memcpy, declare-then-assign, scoped temps, by-value/by-reference helpers, getters, a ctor from CVec3f or from three floats, Set3(x,y,z), int-typed temp, d declared first, src pos / listenerPos read into locals; the schedule of the pos/dir copies follows the whole block down to the NormaliseFast call (probes: a call right after the vel copy, no vel copy, swapped subtract each re-order the pos copy), object order and function position do not; pointer locals 35-113, d computed earlier 53-62. w8a 6 -> 6: joint search of the component orders of all three vectors (vel xzy/xyz/yxz x dir 6 x pos 6 = 108 builds): only vel xzy / yxz with dir and pos x,y,z reach 6, vel x,y,z is 12 with every dir/pos order; w7b 12 -> 6:the listenerVel components copied x, z, y (a permuter swap_adjacent hit, confirmed by hand: the pos/dir copies then load all three dwords first as in the game); left: the game's vel y/z dword temps are stored y then z ([esp+0x14] then [esp+0x18]), ours z then y; tried w7b: all 6 orders of each of vel/dir/pos (vel xzy/yxz 6, yzx 9, the rest 15-36), direct member reads (174), all temps first (48), AssignRef on pos/dir x/y/z (12), `*pitchOut = *gainOut = 1.0f` (neutral), 420 s permuter (6). esc159 best score 12 (49 -> 12): `CVec4 rel = m_vel * m_speed;` as its own statement, then the subtract, and the `speed` local read after rel.Length() (the game loads m_speed twice); left: 2 moved `movss xmm0,[esp+0x10]` in the listener pos/dir CVec3f copies (game loads all three dwords first); tried: ClampedDotR arg swap (60), speed local before rel (49), no speed local (60/25), speed after the sub (32); esc168: a by-value `SetVec3(CVec4 &, CVec3f)` forceinline helper 12, one CVec3f temp reassigned per vector 12, `const CVec3f *` then copy 49)
// Doppler/distance response of a vehicle sound slot (see audio014.h). The listener control at the
// manager's first listener slot gives the listener's position (+0x30), velocity (+0x3C) and facing
// (+0x54); the pitch side uses |relative velocity| x cos(angle), the gain side the slot's curve at +0x9C.
void __stdcall EngineListenerResponse(CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundSlot *slot)
{
    struct SrcView { char pad00[0x30]; CVec4 m_vel; CVec4 m_pos; char pad50[0x64 - 0x50]; float m_speed; };
    struct ListenerView { char pad00[0x30]; CVec3f m_pos; CVec3f m_vel; char pad48[0x54 - 0x48]; CVec3f m_dir; };
    struct SlotView { char pad00[0x9C]; CSoundCurve m_curve; };
#define SRC ((const SrcView *)src)
    C_vt_003AD188 *ctl = *(C_vt_003AD188 **)&g_soundMgr.m_banks.m_pad[0x3C];   // TODO(header): CListenerSet m_listeners[0] at g_soundMgr+0x520
    if (!ctl->m_0c) {
        *gainOut = 1.0f;
        *pitchOut = 1.0f;
        return;
    }
    const ListenerView *l = (const ListenerView *)ctl->m_listener;
    CVec3f lp = l->m_pos;
    CVec4 listenerPos;
    listenerPos.x = lp.x;
    listenerPos.y = lp.y;
    listenerPos.z = lp.z;
    CVec3f ld3 = l->m_dir;
    CVec4 listenerDir;
    listenerDir.x = ld3.x;
    listenerDir.y = ld3.y;
    listenerDir.z = ld3.z;
    CVec3f lv = l->m_vel;
    CVec4 listenerVel;
    listenerVel.x = lv.x;
    listenerVel.y = lv.y;
    listenerVel.z = lv.z;
    CVec4 d;
    d.v = _mm_sub_ps(SRC->m_pos.v, listenerPos.v);
    float dist = d.Length();
    d.NormaliseFast();
    float cosAngle = ClampedDotR(d, listenerDir);
    float along = (float)fabs(dist * cosAngle);
    CVec4 rel = SRC->m_vel * SRC->m_speed;
    rel.v = _mm_sub_ps(rel.v, listenerVel.v);
    float relSpeed = rel.Length();
    float speed = SRC->m_speed;                 // read again after the length (the game loads m_speed twice)
    CSoundCurve *curve = &((SlotView *)slot)->m_curve;
    curve->m_08 = 1.0f;
    *pitchOut = curve->EvalPitch(relSpeed * cosAngle, along);
    *gainOut = curve->Eval(Abs(along), Abs(speed));
#undef SRC
}

// AmbientSlotUpdate's voice record (CAmbientSlot +0x10).
struct SAmbVoice
{
    CVoice       *voice;            // +0x00
    unsigned char state;            // +0x04 0 = none, 1 = the "cardry1" voice is playing
    unsigned char count;            // +0x05
    unsigned char timer;            // +0x06 frames to wait before looking again (max 0x3C)
    char          pad07;
    float         volume;           // +0x08
    char          pad0c[4];
    CVec4         pos;              // +0x10
    int           kind;             // +0x20 (7 = unused, 1 and 2 = the short whoosh)
    float         closing;          // +0x24
    float         prevClosing;      // +0x28
    float         pitch;            // +0x2C
    float         pitchRate;        // +0x30
    int           voiceId;          // +0x34
    int           carSlot;          // +0x38
};
struct SAmbCar { char pad00[0x204]; CVec4 *mat; };

#define AMB_DIST (*(float *)&arg)
#define AMB_F(off) (*(float *)&g_soundMgr.m_pad47A0[off])
// esc214: the closing-speed measurement of AmbientSlotUpdate. Every vector object of 0x146530 lives in this
// helper, so the FindSound 0x1C9E50 calls of the caller's own body are not made from a function holding an
// aligned object (R11; FindSound keeps id in EBX only then). The region runs at inline_depth(2): the helper is
// inlined at depth 1 and the header CVec4 operators, Abs, ClampF and CRandom::Int at depth 2, as the game
// expands them; Dot goes through AmbDot so that it sits at depth 3 and stays a call (0x13C60), as in the game.
#pragma inline_depth(2)
static __forceinline float AmbDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline void AmbSlotMeasure(SAmbVoice *v, CVec4 *velocity, const CVec4 *matCol30, void *pos,
                                         void *owner90, int &arg, float &t, float &ratio, float &base)
{
    CVec4 a, d;                                 // d: the owner's direction, then the offset to the listener (one slot)
    a.v = velocity->v;
    d.v = ((CVec4 *)owner90)->v;
    a.NormaliseFast();
    d.NormaliseFast();
    t = Abs(AmbDot(a, d));
    t *= t;
    float k = AMB_F(0x164);
    k *= t;
    velocity->NormaliseFast();
    v->pos = Vec4Add(*matCol30, *velocity * v->pitchRate);
    d = Vec4Sub(*(CVec4 *)pos, v->pos);         // v->pos reloaded after the store, as in the game
    CVec4 d2;
    d2.v = d.v;                                 // (`d2 = d` is a memberwise integer copy)
    d.NormaliseFast();
    SAmbCar *car = (SAmbCar *)g_slotCars[v->carSlot].car;
    float lat = Abs(AmbDot(d2, *car->mat));
    if (lat > k)
        lat = k;
    ratio = (k - lat) / k;
    float lerpA = (AMB_F(0x168) - AMB_F(0x16C)) * ratio + AMB_F(0x16C);
    float range = AMB_F(0x144) - AMB_F(0x140);
    float c = ClampF((range - (AMB_DIST - AMB_F(0x140))) / range, 0.0f, 1.0f);
    // The volume by distance; the whoosh multiplies it by the kind's own level (m15s, 0x146953).
    base = (AMB_F(0x160) - AMB_F(0x15C)) * c + AMB_F(0x15C);
    v->pitch = (AMB_F(0x14C) - AMB_F(0x148)) * c + AMB_F(0x148);
    float newPitch = ((float)(g_random40FBB8.Int() % 2000) * 0.0001f - 0.1f + v->pitch) * lerpA;
    v->pitch = newPitch;
    v->pitchRate = -(AMB_F(0x150) / newPitch * AMB_DIST) - AMB_F(0x154) * 0.5f;
    v->prevClosing = v->closing;
    v->closing = AmbDot(d, *velocity);
}

// FUNCTION: 0x00146530 ?AmbientSlotUpdate@@YGXPAXMPBUCVec4@@100H@Z (MATCH m20s 52 -> 0, plain C++: the whoosh in a block of its own)
// m15s 64 -> 52 (56 builds), BEHAVIOUR FIX: the whoosh's level is AMB_F(0x170 / 0x174) times the volume by distance, not times t.
// `mulss xmm0,[esp+0x20]` at 0x146953 stands in front of `add esp,0xc`, so it reads slot 0x14 (the lerp stored at 0x146803, called
// "dead" in the notes below), not t's slot 0x20. No second kind test. All instructions agree and all scalar slots; left: d in its own
// slot (0x60, frame 0x10 too large), in the game it shares 0x30 with name. (`level * ratio * t * param` in one sum: 45, but t,
// ratio and level then have the wrong slots.) No effect on d: name[16], name at function scope, memset on it, dead stores to d.
// m13s 64 unchanged (10 builds): the second kind test replaced by an edge that folds late (`v == v`, `arg == arg`, a known state) 79:
// it folds too early and the store to `base` is lost; a flag 104.
// l1a 69 -> 64 (36 forms), CONV_EXPOSE(t) and CONV_EXPOSE(base) are gone: with `k *= t` / `base *= t` as statements of their own and
// prevClosing set after pitchRate every instruction agrees, and the "dead" lerp store at [esp+0x14] is `base`, kept because the
// compiler sees a path that still reads it: the kind test repeated on the else arm. The game folds that second test, ours
// emits its cmp / je / cmp / jne (4 rows). A bool flag, __assume(0), a goto, a dead conditional fold it but lose the store (92).
// Left besides: slots only. In the game t ranks behind the vector a and shares its slot, so d2 gets 0x50 and d 0x30.
// k2a 69 unchanged (~100 forms). In the game t is an ordinary float spilled into a's slot (a's last use is the Dot in front of it), which
// pushes the second `d` into the owner's direction's slot; ours needs t exposed to keep its store (not exposed 111), so it cannot share.
// i1a 69 unchanged (17 forms): the raw offset first and its normalised copy second 68; the owner's direction in a vector of
// its own (also in a block) 119; base not exposed 92, t not exposed 111; the distance volume as an ignored argument of a call 93-150.
// h7a 90 -> 69: the "dead" lerp(+0x15C, +0x160, c) at [esp+0x14] is `base`, the variable the volume choice below assigns
// (same slot): computed in the measuring block and exposed with t (base alone 92, its store deleted). ~250 climbed forms: 68.
// h4h 107 -> 90: the distance range in a named local (`range`) before the clamp. No effect: dropping any or all of the
// CONV_STACK pins, t squared in place, d2 declared at the top. A branch on the dead lerp with two identical arms emits its
// store (107 -> 96, 89 with the range), but its threshold would be invented: not used. 92 generated forms.
// h1h 163 -> 107 (about 25 forms): the base volume multiplied in each arm (155 -> 115), the owner's direction and the
// listener offset in one vector `d` (163 -> 155), ratio as an out parameter (115 -> 107). Left: d2 packs into a's slot (the
// game packs t there first, so d2 gets a new one), and the dead lerp(+0x15C, +0x160, c) store at [esp+0x14] (7
// instructions): a plain or CONV_EXPOSE'd helper / block local is deleted, an exposed function-scope one is emitted
// but gets its own slot (135), MATCH_VOLATILE 113 (not used). t returned instead of ratio 133, dp squared in place 128-133.
// w50a (no change, 163): slot analysis with slotrefs (the stack-slot rows are 40 of 100). Game frame: {a, t} at [esp+0x20], {b, d} at [esp+0x30]
// (d = the normalised offset reuses b's slot), d2 at [esp+0x50], k at [esp+0x18]; ours {a} 0x30, {b, d2} 0x40, d alone at 0xA0: the game ranks d above
// d2 (d is first-fit into b's slot, d2 gets a new one), ours d2 above d. Not yet tried: a source form giving d more references than d2
// (d is read three times, d2 twice in AmbSlotMeasure); t shares a's slot in the game (a float spill), ours keeps t in the caller's frame.
// NONMATCHING: esc214 368 -> 163. The vector work is in AmbSlotMeasure (inline_depth(2) region, header operators,
// Abs, ClampF, Int; Dot out of line through AmbDot), which gave the game's frame (0xA4), homes (v=ESI, vel=EBX,
// matCol30=EDI, 0x3C in BL) and FindSound's EBX id. Left: stack-slot layout (params at 0x58, game 0x68; the
// game spills ratio/lerpA/cx into 0x48..0x50 and keeps t at 0x20) and the c/pitch load order before the random
// step. tried esc214: `CVec4 d2 = d` (memberwise int copy, 185), `v->pos.v = Vec4Add(..).v` (187); before: nested
// scopes for a/b, newPitch local (single x87 expression), volatile pos (reloads it three times, worse).
// Per-frame update of the voice of one ambient slot (a passing traffic car's whoosh): while the car is
// close enough it keeps a "cardry1" voice at the slot's position; otherwise it measures the closing speed
// (dot of the car's heading with the direction to the listener, the lateral offset against the car's
// right vector scaled by the distance tuning) and, when the car has just passed (closing < 0 after
// being >= 0), starts a one-shot "bstpsl0N"/"bstpss0N" whoosh whose volume and pitch come from them.
// voice = &slot.m_voice (CAmbientSlot +0x10, layout SAmbVoice), param = the update's rate (the caller's
// level), matCol30 = the car matrix's row 3, vel = the car's heading (normalised in place), pos = the
// slot's position (+0xB0, aligned), owner90 = the owner's direction (+0x90, aligned) and arg = the
// distance to the listener (a float passed in an int slot; the caller's Raw view calls it int).
// The Abs/ClampF calls are expanded and Dot kept out of line as in the game (see AmbSlotMeasure).
// lerp(+0x15C,+0x160,c) is the volume by distance, read at 0x146953 (m15s; earlier notes call its store dead).
void __stdcall AmbientSlotUpdate(void *voice, float param, const CVec4 *matCol30, const CVec4 *vel, void *pos, void *owner90, int arg)
{
    CONV_STACK(voice); CONV_STACK(param); CONV_STACK(matCol30); CONV_STACK(vel);
    CONV_STACK(pos); CONV_STACK(owner90); CONV_STACK(arg);
    SAmbVoice *v = (SAmbVoice *)voice;
    CVec4 *velocity = (CVec4 *)vel;
    float t, ratio, base;
    if (v->kind == 7)
        return;
    if (0.09f > param)
        param = 0.09f;
    param = param * 2.0f;
    unsigned char state = v->state;
    if (state == 0 && AMB_DIST > 0.0f - AMB_F(0x140))
        return;
    if (state != 1 || v->voice == 0) {
        if (v->timer > 0x3C)
            v->timer = 0x3C;
        if (v->timer != 0) {
            v->timer--;
            return;
        }
    }
    if (state == 1 && v->voice != 0) {
        if (!v->voice->IsPlaying() || v->voice->m_id != v->voiceId) {
            v->timer = 0x3C;
            v->state = 0;
            v->voice = 0;
            return;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString("cardry1");
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = ((CVec3f *)pos)->x;
        params.m_y = ((CVec3f *)pos)->y;
        params.m_z = ((CVec3f *)pos)->z;
        v->voice->SetParams(&params);
        v->count++;
    }
    if (v->state == 0)
        AmbSlotMeasure(v, velocity, matCol30, pos, owner90, arg, t, ratio, base);
    if (!(v->prevClosing >= 0.0f))
        return;
    if (!(0.0f > v->closing))
        return;
    // m20s: the whoosh in the block of its own test, not behind an early return: `name` is then in a scope beside AmbSlotMeasure's
    // `d` and shares its slot (0x30), as in the game.
    if (v->state == 0) {
        char name[12];
        float level;                                // m15s: the kind's level times the volume by distance
        if (v->kind != 2 && v->kind != 1) {
            sprintf(name, "bstpsl0%i", rand() % 4 + 1);
            level = AMB_F(0x170) * base;
        } else {
            sprintf(name, "bstpss0%i", rand() % 4 + 1);
            level = AMB_F(0x174) * base;
        }
        CgsSoundParams params;
        CgsID id = CgsIDFromString(name);
        CSound *sound = g_soundMgr.m_banks.FindSound(&id, 0);
        params.m_x = matCol30->x;
        params.m_y = matCol30->y;
        params.m_z = matCol30->z;
        float volume = level * ratio;               // m15s: in the game's order; as statements they fix t's slot too
        volume *= t;
        volume *= param;
        params.m_sound = sound;                     // k1: stored here (0x1469C3); in front of the reads of *matCol30 the link kept it there
        params.m_volume = volume;
        v->volume = volume;
        params.m_looped = false;
        params.m_priority = 10;
        CgsID id2 = CgsIDFromString("bstpss01");
        CSound *whoosh = g_soundMgr.m_banks.FindSound(&id2, 0);
        params.m_frequency = (float)whoosh->m_data->m_sampleRate * v->pitch;
        CVoice *nv = g_soundMgr.m_player.Play(&params);
        v->voice = nv;
        v->count = 0;
        if (nv) {
            *(unsigned char *)(*(char **)((char *)nv + 0xC) + 0x84) = 0xFF;
            v->voiceId = v->voice->m_id;
            v->state = 1;
        }
    }
#undef AMB_DIST
#undef AMB_F
}
#pragma inline_depth()

// FUNCTION: 0x00146dd0
// Drops the slot's three voices and puts its tuning parameters back to their defaults (this=ESI).
bool CAmbientSlot::Reset()
{
#define SLOT(T, off) (*(T *)((char *)this + (off)))
    CSfxVoice *voice = SLOT(CSfxVoice *, 0xC8);
    SLOT(char, 0x12c) = -1;
    SLOT(int, 0x110) = -1;
    SLOT(char, 0x124) = 0;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        SLOT(CSfxVoice *, 0xC8) = 0;
    }
    ReleaseVoice(SLOT(CSfxVoice *, 0xC0));
    ReleaseVoice(SLOT(CSfxVoice *, 0xC4));
    SoundCurveSetDefaults(&SLOT(CSoundCurve, 0x50));    // f37a: the two response curves (+0x50, +0x7C)
    SoundCurveSetDefaults(&SLOT(CSoundCurve, 0x7c));
    SLOT(float, 0x100) = 1.0f;
    SLOT(float, 0x104) = 1.0f;
    SLOT(float, 0x108) = 1.0f;
    SLOT(float, 0x10c) = 1.0f;
    return true;
}
#undef SLOT

extern float g_ambMinDistance, g_ambMaxDistance;                 // 0x003EC2B8 / 2B4
extern float g_ambMaxPitchGain, g_ambMinPitchGain, g_ambPitchGainStep;   // 0x003EC294 / 298 / 29C
extern int   g_ambSqueakLength, g_ambSqueakGap, g_ambSqueakLengthVar, g_ambSqueakGapVar;   // 0x003EC2A0 / 2A4 / 2BC / 2C0
extern float g_ambSqueakBasePitch, g_ambSqueakPitchRange, g_ambSqueakBaseVolume, g_ambSqueakVolumeRange, g_ambRailsVolume;   // 0x003EC2C4 / 2C8 / 2A8 / 2AC / 2B0
extern const unsigned char g_ambHornTable[];                     // 0x0039C780 (16 entries per type)
#include "game/gameobj.h"
#define SndI(off) (*(int *)&g_soundMgr.m_pad47A0[off])
#define SndF(off) (*(float *)&g_soundMgr.m_pad47A0[off])

// Header Dot written out (the function below is compiled with Length/IsNearZero out of line).
#define DOT4(res, a, b) do { __m128 sq_ = _mm_mul_ps((a).v, (b).v); __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39);     __m128 len_ = _mm_add_ss(sq_, yzwx_); __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39); len_ = _mm_add_ss(len_, zwxy_);     _mm_store_ss(&(res), len_); } while (0)

// mvp_loop32: the horn/squeak ranges SndI(0x1C0..0x1CC) are 0 while CVehicleAudioSet::Init 0x137F50 is a trap, so
// the random modulo below divides by zero (#DE) once traffic comes near. B3_MVP only; the plain form is the original.
#ifdef B3_MVP
#define SND_MOD(n, d) ((d) ? (n) % (d) : 0u)
#else
#define SND_MOD(n, d) ((n) % (d))
#endif

struct SAmbSlotMat { char pad00[0x20]; CVec4 c20; CVec4 c30; };
struct SAmbSlotCar { char pad00[0xB0]; CVec4 velocity; char pad_c0[0x204 - 0xC0]; SAmbSlotMat *mat; };
#pragma inline_depth(1)
// UpdateSlot's geometry: the car's heading against the slot owner's direction (along), the direction from the
// car to the slot against it (toward) and the distance. All of 0x146FA0's vector objects live in these two
// helpers, so its own body (which calls AmbientSlotStartHorn -> FindSound) holds none (R11): FindSound 0x1C9E50
// keeps id in EBX only then. Inlined at depth 1; Length/IsNearZero/NormaliseFast stay calls (depth 2).
static __forceinline float AmbSlotGeometry(const SAmbSlotCar *car, const CVec4 *slotPos, const CVec4 *owner90,
                                           float &along, float &toward)
{
    CVec4 vel, ownerDir, rel, c30, p;
    vel.v = car->velocity.v;
    ownerDir.v = owner90->v;
    if (1.0f > vel.Length())
        vel.v = car->mat->c20.v;
    else
        vel.NormaliseFast();
    c30.v = car->mat->c30.v;
    p.v = slotPos->v;
    rel.v = _mm_sub_ps(p.v, c30.v);
    if (!IsNearZero(rel))
        rel.NormaliseFast();
    if (!IsNearZero(ownerDir))
        ownerDir.NormaliseFast();
    DOT4(along, ownerDir, vel);
    DOT4(toward, rel, ownerDir);
    CVec4 off;
    off.v = _mm_sub_ps(c30.v, p.v);
    return off.Length();
}

// |car velocity| (Length out of line, depth 2).
static __forceinline float AmbSlotCarSpeed(int slot)
{
    CVec4 p;
    p.v = ((const SAmbSlotCar *)g_slotCars[slot].car)->velocity.v;
    return p.Length();
}

// FUNCTION: 0x00146fa0
// h1h 71 -> MATCH: the car-to-slot vector for the distance in its own local `off` (65: p and c30 get the game's slots); the horn
// level in its own variable `horn` instead of reusing `along`, k not exposed (44); the dead byte as `MATCH_VOLATILE bool ahead`
// declared at the top of the function (29; in the block it packs behind the floats); the last row (the zero reloaded after
// CRandomGen::Next) was the harness: Next is a COMDAT (harness/audio/audio_014.p338.cpp).
// History, superseded: f43k 91 -> 71: CONV_EXPOSE(k), the game stores k to [esp+0x2c] and reloads it into xmm1 (0x14726B/71; w stays in a register); w19c 121 -> 91 (53 with the volatile dead byte of (2), not kept: volatile only where it is the one matching form): (1) the speed helper takes the SLOT and reads `g_slotCars[slot].car->velocity` itself: the game's
// reload of [car+0xB0] for the speed test (121 -> 91; passing `car` or a non-const car was CSE'd to a second store of vel's load at
// entry, 121); (2) tried: the game's dead byte at [esp+0x17] as `MATCH_VOLATILE bool ahead = false; if (toward > 0) ahead = true;` before
// UpdateParamsC (-> 67 as `= toward > 0`, 53 as the if form with the game's `mov byte,0 / jbe / mov byte,1`). Left: the speed test's
// `p` is the geometry's p slot in the game (0x70, c30 0x60), ours p 0x60 / c30 0x70 (declaration order `p, c30` no change); scalar
// slots 0x14.. vs game 0x18.. (the bool sits at 0x13 vs 0x17: the game has one more dword below it, same frame size).
// Earlier: esc214 145 -> 121: vector work moved into AmbSlotGeometry/AmbSlotCarSpeed under inline_depth(1) (FindSound keeps EBX), header ClampF, `along = 0` when the car is slow (missed before); left: the car-velocity copy for the speed test is stored to its own slot at entry (CSE with vel's load; game re-copies [car+0xB0] into p's slot 0x70, so its aligned slots are 0x30..0x70 and ours 0x20..0x70), scalar slots shifted with it, and the dead `bool` byte at [esp+0x17] is missing; tried esc214: speed helper as `CVec4 p = car->velocity`, CVec4(..).Length() (234), a body-local p (re-homes FindSound), the helpers at inline_depth(2) with operator= copies and Length/IsNearZero behind depth-3 wrappers (121, same code); before: switch vs if-chain, named locals p/c30/rel order, reusing p and along as scratch, hi/lo/x declaration order)
// Per-frame update of an ambient traffic-sound slot (this=EDI, level on the stack): derives the
// closing Doppler values, starts the horn when a car is about to pass, keeps the squeak/rails voices
// of a train slot going and finally hands the car state to UpdateVoice.
void CAmbientSlot::UpdateSlot(float level)
{
    struct Owner { char pad00[0x90]; CVec4 m_90; CVec4 m_a0; };
    typedef SAmbSlotCar Car;
    struct Raw
    {
        Owner *owner;                   // +0x00
        char pad04[0xB0 - 4];
        CVec4 pos;                      // +0xB0
        CVoice *voiceA;                 // +0xC0
        CVoice *voiceB;                 // +0xC4
        CVoice *voiceC;                 // +0xC8
        CSound *soundCC;                // +0xCC
        CSound *soundD0;                // +0xD0
        char padd4[4];
        float m_d8;                     // +0xD8
        char paddc[4];
        float m_e0;                     // +0xE0
        float m_e4;                     // +0xE4
        char pade8[0x100 - 0xE8];
        float m_100;                    // +0x100
        float m_104;                    // +0x104
        float m_108;                    // +0x108
        char pad10c[0x114 - 0x10C];
        unsigned m_114;                 // +0x114
        int m_118;                      // +0x118
        int m_11c;                      // +0x11C
        int kind;                       // +0x120
        char active;                    // +0x124
        char m_125;
        char m_126;                     // +0x126
        signed char m_127;              // +0x127
        signed char m_128;              // +0x128
        char m_129;                     // +0x129
        char m_12a;                     // +0x12A
        char m_12b;                     // +0x12B
        signed char slot;               // +0x12C
    };
    Raw *r = (Raw *)this;
    if (!r->owner || !r->active)
        return;
    r->pos.v = r->owner->m_a0.v;
    UpdateDoppler(&r->m_e0, &r->m_e4, level);
    if (r->kind == 5 || r->kind == 4) {
        if (!r->voiceB)
            AmbientSlotStartB(this);
        else
            UpdateParamsB(r->m_e4);
    }
    Car *car = (Car *)g_slotCars[r->slot].car;
    // Stored below but never read, as in the game (byte [esp+0x17], 0x14747F). MATCH_VOLATILE: only form found (a plain or
    // CONV_EXPOSE'd bool is deleted or packs behind the floats).
    MATCH_VOLATILE bool ahead;
    float along, toward;
    float dist = AmbSlotGeometry(car, &r->pos, &r->owner->m_90, along, toward);
    if (!(along > 0.0f)) {
        if (!r->voiceC) {
            if (toward < -0.55) {
                if (15.0f > dist && toward < -0.998 && !(r->m_114 & 8)) {
                    if (r->kind == 5 || r->kind == 2 || r->kind == 3 || r->kind == 4 || r->kind == 1)
                        r->m_114 |= 8;
                }
                if (50.0f > dist) {
                    AmbientSlotStartHorn(this);
                    r->m_126 = 1;
                    r->m_12a = 0;
                    r->m_12b = (char)(SND_MOD((unsigned)((CRandomGen *)&g_random40FBB8)->Next(), (unsigned)(SndI(0x1CC) - SndI(0x1C4))) + SndI(0x1C4));
                }
            }
        } else {
            float horn;                 // the horn voice's volume level
            if (AmbSlotCarSpeed(r->slot) > 15.0f) {
                float k = ClampF((100.0f - dist) * 0.01f, 0.0f, 1.0f);
                float w = k * k;
                if (level > 0.5f)
                    w = w * w;
                horn = k * SndF(0x1BC);
                if (w > horn)
                    horn = w;
            } else
                horn = 0.0f;            // a slow car: no horn level (game 0x1472AE)
            unsigned flags = r->m_114;
            if (!(flags & 0x10) && dist > 5.0f) {
                if (r->m_12b != 0) {
                    r->m_12b--;
                    if (r->m_d8 > 0.0f) {
                        r->m_d8 -= 0.25f;
                        if (0.0f > r->m_d8)
                            r->m_d8 = 0.0f;
                    }
                    horn = r->m_d8;
                    if (r->m_12b <= 0) {
                        if (flags & 0x20) {
                            r->m_12a = g_ambHornTable[r->m_128 * 16 + r->m_127];
                            r->m_127 = (signed char)((signed char)(r->m_127 + 1) % 16);
                        } else
                            r->m_12a = (char)(SND_MOD((unsigned)((CRandomGen *)&g_random40FBB8)->Next(), (unsigned)(SndI(0x1C8) - SndI(0x1C0))) + SndI(0x1C0));
                    }
                } else {
                    r->m_12a--;
                    if (r->m_126) {
                        float lim = horn * 1.25f;
                        if (lim >= r->m_d8) {
                            r->m_d8 += 0.25f;
                            if (r->m_d8 > lim) {
                                r->m_126 = 0;
                                r->m_d8 = lim;
                            }
                        }
                    } else if (r->m_d8 >= horn) {
                        r->m_d8 -= g_k3A69BC;
                        if (horn > r->m_d8)
                            r->m_d8 = horn;
                    }
                    horn = r->m_d8;
                    if (r->m_12a <= 0) {
                        if (flags & 0x20) {
                            r->m_12b = g_ambHornTable[r->m_128 * 16 + r->m_127];
                            r->m_127 = (signed char)((signed char)(r->m_127 + 1) % 16);
                        } else
                            r->m_12b = (char)(SND_MOD((unsigned)((CRandomGen *)&g_random40FBB8)->Next(), (unsigned)(SndI(0x1CC) - SndI(0x1C4))) + SndI(0x1C4));
                    }
                }
            }
            ahead = false;
            if (toward > 0.0f)
                ahead = true;
            UpdateParamsC((level * 0.75f + 0.25) * horn);
        }
    }
    if (r->kind == 7) {
        if (!r->voiceB) {
            AmbientPlayAt(r->soundD0, this, g_ambRailsVolume, g_ambMaxDistance, g_ambMinDistance, r->m_108, &r->voiceB);
            r->m_11c = r->voiceB->m_id;
        } else
            Func_1486D0(r->soundD0, g_ambRailsVolume, r->m_108, r->voiceB);
        if (!r->voiceA) {
            if (!r->m_129 && (r->m_114 & 4)) {
                r->m_100 = g_random40FBB8.Float() * g_ambSqueakPitchRange + g_ambSqueakBasePitch;
                float vol = g_random40FBB8.Float() * g_ambSqueakVolumeRange + g_ambSqueakBaseVolume;
                r->m_104 = vol;
                AmbientPlayAt(r->soundCC, this, vol, g_ambMaxDistance, g_ambMinDistance, r->m_100, &r->voiceA);
                r->m_118 = r->voiceA->m_id;
                r->m_129 = (char)((unsigned)((CRandomGen *)&g_random40FBB8)->Next() % (unsigned)g_ambSqueakLengthVar + g_ambSqueakLength);
            }
        } else if (!r->m_129) {
            r->voiceA->Stop();
            r->voiceA = 0;
            r->m_129 = (char)((unsigned)((CRandomGen *)&g_random40FBB8)->Next() % (unsigned)g_ambSqueakGapVar + g_ambSqueakGap);
        } else
            Func_1486D0(r->soundCC, r->m_104, r->m_100, r->voiceA);
        r->m_129--;
        if (r->m_114 & 1) {
            r->m_108 += g_ambPitchGainStep;
            if (r->m_108 >= g_ambMaxPitchGain)
                r->m_114 &= ~1u;
        } else {
            r->m_108 -= g_ambPitchGainStep;
            if (g_ambMinPitchGain >= r->m_108)
                r->m_114 |= 1;
        }
    } else if (!r->voiceA)
        AmbientSlotStartA(this);
    else
        UpdateParams(r->m_e0, r->m_e4);
    UpdateVoice(level);
}
#pragma inline_depth()

// The slot's own voice record (+0x10 voice, +0x14 flag, +0x16 volume step, +0x44 voice id).
struct CSlotVoice { CVoice *voice; char flag; char pad15; char step; char pad07[0x34 - 0x07]; int id; };
static __forceinline void DropSlotVoice(CSlotVoice *s)
{
    CVoice *v = s->voice;
    if (v) {
        if (v->IsPlaying()) {
            v = s->voice;
            if (v->m_id == s->id)
                v->Stop();
        }
        s->voice = 0;
    }
    s->flag = 0;
    s->id = 0;
    s->step = 0x3C;
}

// FUNCTION: 0x00147700
void CAmbientSlot::Release()
{
    struct Raw { char pad00[0x44]; int m_44; char pad48[0xC0 - 0x48]; CSfxVoice *voiceA, *voiceB, *voiceC; char pad_cc[0x110 - 0xCC]; int m_110; char pad114[0x124 - 0x114]; char m_124; };
    Raw *r = (Raw *)this;
    ReleaseVoice(r->voiceA);
    ReleaseVoice(r->voiceB);
    ReleaseVoice(r->voiceC);
    r->m_110 = -1;
    m_00 = 0;
    r->m_124 = 0;
    DropSlotVoice((CSlotVoice *)&m_voice);
}

extern int   g_ambSqueakGap;                                  // 0x003EC2A4
extern float g_ambSqueakBaseVolume, g_ambRailsVolume;          // 0x003EC2A8 / 2B0
// Sound-manager floats (g_soundMgr +0x48B0..+0x4958): the ambient slot types' volume/rate tuning.
#define SM_AMB(off) (*(float *)((char *)&g_soundMgr + (off)))
static const CgsID kSqueakSoundA = 0xBEADEA07CF400000ULL;   // 0x0039C770
static const CgsID kSqueakSoundB = 0xB8C9123D315C0000ULL;   // 0x0039C778

// FUNCTION: 0x00147800 AssignAmbientSlot
// f16b 30 -> MATCH: `r->m_114 = 0;` is written BEFORE `r->m_12c = (char)racer;`. The zero's web then starts while
// racer still sits in EBX, so the zero register is EDI (no byte form: the byte zero stores become immediates) and
// the flags temp gets EBX; VC still emits the m_12c store first. Notes from the rounds before (esc675: 53 -> 30, the 0x1c frame was the harness (an ALIGN_NEED in the FindBankSound stand-in; frame 0x18 now); esc214 127 -> 57 (FindSound id in EBX again, see 0x146530/0x146FA0/UpdateVoice) and the id as a plain CgsID local; left: 0x1c frame (game 0x18: 4 unreferenced bytes at the top; a dword-pair id gives the same), zero in EBX (game EDI, imm byte stores, flags temp EBX), the m_e8 store before the second FindSound; earlier notes: body, float/x87 math, switch and jump table match; the game keeps the zero constant in EDI (byte zero stores are imm) and ours in EBX (bl byte stores, EDI as the flags temp), and ours has a 0x1c frame (game 0x18: an extra 8-byte CgsID temp); tried: char/bool byte fields, id as {lo,hi} dword pair, name[12]/[16], local order, swapped m_12a/m_12b stores, zero-store move (hk4_04: 57), per-call CgsID temps (hk4_04: 57 -> 53, kept; name[12] 73, m_127 reorder 58, inline rate 58); suspect: game zero in EDI doubles as the FindSound flags push, ours in EBX; frame 0x18 vs 0x1c; best score 53; esc211: case 7 stores +0x129 (was m_128), 127; the frame/EDI differences are FindSound 0x1C9E50 taking id on the stack in our build (game EBX), caused by 0x146530's and 0x146FA0's bodies: with their calls bypassed this scores 57, ltcg-matching.md "esc211")
// Hands a traffic car to a free ambient slot: driver=EAX, carId=ECX, racer=EDX, slot=ESI. Randomises the
// slot's flags and rate and, by the car's type (+0x173 of the driver), picks its tuning and bank sounds.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer)
{
    struct Raw
    {
        int m_00; char pad04[0xCC - 0x04]; CSound *soundCC; CSound *soundD0; char padD4[0xE8 - 0xD4];
        float m_e8, m_ec, m_f0; char padF4[0x100 - 0xF4]; float m_100, m_104, m_108, m_10c;
        int m_110; int m_114; char pad118[0x120 - 0x118]; int m_120; char m_124; char pad125[2];
        bool m_127; unsigned char m_128, m_129; bool m_12a, m_12b; char m_12c;
    };
    Raw *r = (Raw *)slot;
    CgsID a, b;
    char name[16];
    r->m_110 = carId;
    r->m_124 = 1;
    r->m_00 = (int)driver;
    r->m_120 = *((signed char *)driver + 0x173);
    ((CAmbientVoice *)&slot->m_voice)->Reset(r->m_120, racer);
    sprintf(name, "cartar0%i", rand() % 5 + 1);
    r->m_114 = 0;
    r->m_12c = (char)racer;
    unsigned rate = g_random40FBB8.Int() % 10;
    r->m_127 = false;
    r->m_128 = (unsigned char)rate;
    if ((g_random40FBB8.Int() & 1) == 0)
        r->m_114 |= 0x20;
    if (g_random40FBB8.Int() % 100 < 60)
        r->m_114 |= 0x10;
    r->m_114 |= 8;
    r->m_12b = false;
    r->m_12a = false;
    r->m_ec = (float)(unsigned)g_random40FBB8.Int() * g_breakerRandScale;
    r->m_ec = r->m_ec * SM_AMB(0x4950) * 2.0f + (1.0f - SM_AMB(0x4950));
    r->m_f0 = (float)(unsigned)g_random40FBB8.Int() * g_breakerRandScale + 0.5f;
    r->m_f0 = r->m_f0 * SM_AMB(0x4948);
    switch (r->m_120) {
    case 5:
        r->m_100 = SM_AMB(0x48C0);
        r->m_104 = SM_AMB(0x48B0);
        r->m_10c = SM_AMB(0x48D4);
        r->m_108 = SM_AMB(0x48D0);
        a = CgsIDFromString("buseng01");
        r->soundD0 = g_soundMgr.m_banks.FindSound(&a, 0);
        b = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&b, 0);
        r->m_e8 = SM_AMB(0x4958);
        return;
    case 2:
    case 3:
        r->m_100 = SM_AMB(0x48C8);
        r->m_104 = SM_AMB(0x48B8);
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = SM_AMB(0x48BC);
        return;
    case 4:
        r->m_100 = SM_AMB(0x48C4);
        r->m_104 = SM_AMB(0x48B4);
        r->m_10c = SM_AMB(0x48DC);
        r->m_108 = SM_AMB(0x48D8);
        a = CgsIDFromString("trkeng01");
        r->soundD0 = g_soundMgr.m_banks.FindSound(&a, 0);
        b = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&b, 0);
        r->m_e8 = SM_AMB(0x4958);
        return;
    case 1:
        r->m_100 = SM_AMB(0x48CC);
        r->m_104 = SM_AMB(0x48BC);
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = SM_AMB(0x48BC);
        return;
    case 11:
        r->m_114 &= ~8;
        r->m_100 = SM_AMB(0x48C4);
        r->m_104 = SM_AMB(0x48B4);
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = 0.0f;
        return;
    case 7:
        r->m_100 = 1.0f;
        r->m_104 = g_ambSqueakBaseVolume;
        r->m_10c = g_ambRailsVolume;
        r->m_108 = 1.0f;
        r->soundD0 = g_soundMgr.m_banks.FindSound(&kSqueakSoundA, 0);
        r->soundCC = g_soundMgr.m_banks.FindSound(&kSqueakSoundB, 0);
        r->m_129 = (unsigned char)(g_random40FBB8.Int() % g_ambSqueakGap);
        r->m_114 &= ~7;
        if (g_activeAmbientSlots % 3 == 0)
            r->m_114 |= 7;
        g_activeAmbientSlots++;
        r->m_e8 = 0.0f;
        return;
    case 8:
    case 9:
        r->m_100 = SM_AMB(0x48CC);
        r->m_104 = 0.0f;
        r->soundD0 = 0;
        a = CgsIDFromString(name);
        r->soundCC = g_soundMgr.m_banks.FindSound(&a, 0);
        r->m_e8 = 0.0f;
        return;
    case 6:
    case 10:
        slot->Retire();
        return;
    }
}

// FUNCTION: 0x00147ea0
// g17: the stack pin is CONV_STACK_ASM, not CONV_STACK: CONV_STACK takes &slot, so `slot` is a memory variable and
// a load through it (r->m_110) may alias `params`, whose address escapes through the real Play -> StartVoice ->
// RwSoundSetVec in the whole-program link; that kept the constructor's dead `m_voice = -1` store there (6 -> 0 in
// the relink; the harness Play stand-in keeps no pointer, so it matched there either way).
void __stdcall AmbientSlotStartA(CAmbientSlot *slot)
{
    struct Raw { char pad00[0xC0]; CVoice *voiceA; CVoice *voiceB; char pad_c8[4]; CSound *soundA; CSound *soundB; char pad_d4[0x110 - 0xD4]; int m_110; char pad114[4]; int idA; int idB; };
    CONV_STACK_ASM(slot);
    Raw *r = (Raw *)slot;
    CSound *sound = r->soundA;
    CSoundParams params;
    params.m_sound = sound;
    params.m_looped = true;
    params.m_priority = 8;
    if (g_752D80)
        params.m_maxDistance = g_k3A2808;
    params.m_voice = r->m_110 * 100 % 0xFD2;
    CVoice *v = g_soundMgr.m_player.Play(&params);
    r->voiceA = v;
    if (v)
        r->idA = v->m_id;
}

// FUNCTION: 0x00147f90
// g17: CONV_STACK_ASM for the same reason as AmbientSlotStartA above.
void __stdcall AmbientSlotStartB(CAmbientSlot *slot)
{
    struct Raw { char pad00[0xC0]; CVoice *voiceA; CVoice *voiceB; char pad_c8[4]; CSound *soundA; CSound *soundB; char pad_d4[0x110 - 0xD4]; int m_110; char pad114[4]; int idA; int idB; };
    CONV_STACK_ASM(slot);
    Raw *r = (Raw *)slot;
    CSound *sound = r->soundB;
    CSoundParams params;
    params.m_sound = sound;
    params.m_priority = 8;
    params.m_looped = true;
    if (g_752D80)
        params.m_maxDistance = g_k3A2808;
    params.m_voice = r->m_110 * 100 % 0xF6E;
    CVoice *v = g_soundMgr.m_player.Play(&params);
    r->voiceB = v;
    if (v)
        r->idB = v->m_id;
}

// FUNCTION: 0x00148080
// h1h 48 -> MATCH: NextHornSoundId and FindSound are called in each switch arm (VC merges the tails, but ESI is then
// pushed before the jump table, EDI after the merged calls, and r->sound is reloaded); the params are set in the order
// max distance, sound, volume, x, y, z.
// Starts the horn of an ambient slot (kinds 1-3 the high horn, 4-5 the low one).
void __stdcall AmbientSlotStartHorn(CAmbientSlot *slot)
{
    struct Raw { char pad00[0xB0]; CVec3f pos; char padbc[0xC8 - 0xBC]; CVoice *voice; char padcc[0xD4 - 0xCC]; CSound *sound; float m_d8; char paddc[0xE8 - 0xDC]; float m_e8; char padec[0x114 - 0xEC]; unsigned char flags; char pad115[0x120 - 0x115]; int kind; };
    CONV_STACK_ASM(slot);    // not CONV_STACK: `&slot` lets r-> loads alias params in the whole-program link (g17)
    Raw *r = (Raw *)slot;
    if (!(r->flags & 8))
        return;
    if (r->m_e8 == 0.0f)
        return;
    if (*(int *)&g_soundMgr.m_pad47A0[0x1D4] >= 2)
        return;
    CgsID id;
    switch (r->kind) {
    case 4:
    case 5:
        id = NextHornSoundId(false, (CHornState *)&g_soundMgr.m_pad47A0[0x100]);
        r->sound = g_soundMgr.m_banks.FindSound(&id, 0);
        break;
    case 1:
    case 2:
    case 3:
        id = NextHornSoundId(true, (CHornState *)&g_soundMgr.m_pad47A0[0x100]);
        r->sound = g_soundMgr.m_banks.FindSound(&id, 0);
        break;
    default:
        return;
    }
    CgsSoundParams params;
    params.m_maxDistance = *(float *)&g_soundMgr.m_pad47A0[0x1AC];
    params.m_sound = r->sound;
    params.m_volume = 0.0f;
    params.m_x = r->pos.x;
    params.m_y = r->pos.y;
    params.m_z = r->pos.z;
    params.m_looped = true;
    params.m_priority = 9;
    r->m_d8 = 0.0f;
    r->voice = g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x001481a0
// (esc659 6 -> MATCH: 0x1CA270 is a member, CListenerSet::Find(pos): `this` is evaluated last (R9), so the pos register
// is loaded before the set constant, and unpinned LTCG gives the game's pos=ECX, this=EDX by itself.)
// (formerly NONMATCHING 2 operand, 2 moved, 5 regalloc: FindListener args set up edx before ecx (game ecx first), the Dot result's `lea ecx` is scheduled before the second shufps (game after the first addss) and the sound-data pointer chain uses eax/edx/eax where ours uses edx/eax/ecx; frame, body and calls match; tried: owner*speed through _mm_load1_ps(&speed), pos as a const CVec4 &, &r->pos.x as the FindListener arg, CVec3f temp reused for listener pos/vel, frequency before velocity, sound-data local, ratio local, listener-set local; esc125: FindListener(&pos.x) through the reference 19, the Dot written out with zwxy before the first add and stored into speed's slot 28, a shift-ratio local 19; suspect: scheduling only (the same FindListener expression matches in 0x148400-area callers); best score 19)
// Doppler-shifts the slot's voice at +0xC8: the pitch follows the closing speed between the listener
// (its velocity) and the owner (+0x00, velocity +0x90 scaled by its speed), along the line from the
// listener to the slot; volume is the slot's +0xE8 times `level`. Only for slots with flag 8 (+0x114)
// that have a sound (this=ESI, level on the stack, ret 4).
void CAmbientSlot::UpdateParamsC(float level)
{
    struct Owner { char pad00[0x90]; CVec4 m_vel; char padA0[0xC4 - 0xA0]; float m_speed; };
    struct Raw { Owner *owner; char pad04[0xAC]; CVec4 pos; char padC0[8]; CVoice *voice; char padCC[8]; CSound *sound; char padD4[0xE8 - 0xD8]; float volume; float rate; float soundSpeed; char padF4[0x114 - 0xF4]; unsigned char flags; };
    Raw *r = (Raw *)this;
    if (r->flags & 8) {
        CSoundParams params;
        const CVec4 &pos = r->pos;
        params.m_x = pos.x;
        params.m_y = pos.y;
        params.m_z = pos.z;
        params.m_maxDistance = *(float *)&g_soundMgr.m_pad47A0[0x1AC];
        if (r->sound) {
            Owner *owner = r->owner;
            float speed = owner->m_speed;
            CListenerRef *listener = ((CListenerSet *)((char *)&g_soundMgr + 0x520))->Find(&r->pos.x);
            CVec3f t = *(const CVec3f *)((char *)listener->m_data + 0x30);
            CVec4 lp;
            lp.x = t.x;
            lp.y = t.y;
            lp.z = t.z;
            t = *(const CVec3f *)((char *)listener->m_data + 0x3C);
            CVec4 lv;
            lv.x = t.x;
            lv.y = t.y;
            lv.z = t.z;
            CVec4 dir;
            dir.v = _mm_sub_ps(pos.v, lp.v);
            dir.Normalise();
            CVec4 rel;
            rel.v = _mm_sub_ps(lv.v, _mm_mul_ps(owner->m_vel.v, _mm_load1_ps(&speed)));
            float closing = dir.Dot(rel);
            params.m_frequency = (float)r->sound->m_data->m_sampleRate * (r->soundSpeed / (r->soundSpeed - closing)) * r->rate;
            params.m_vx = t.x;
            params.m_vy = t.y;
            params.m_vz = t.z;
            params.m_volume = r->volume * level;
            r->voice->SetParams(&params);
        }
    }
}

// FUNCTION: 0x00148400
void CAmbientSlot::UpdateParams(float rateMul, float volMul)
{
    struct Raw { char pad00[0xB0]; CVec3f pos; char padbc[4]; CVoice *voice; char padc4[8]; CSound *sound; char padd0[0xF4 - 0xD0]; float volume; char padf8[0x100 - 0xF8]; float rate; };
    Raw *r = (Raw *)this;
    if (!r->sound)
        return;
    CSoundParams params;
    params.m_x = r->pos.x;
    params.m_y = r->pos.y;
    params.m_z = r->pos.z;
    params.m_volume = r->volume * volMul;
    params.m_frequency = (float)r->sound->m_data->m_sampleRate * r->rate * rateMul;
    if (g_752D80)
        params.m_maxDistance = g_k3A2808;
    r->voice->SetParams(&params);
}

// FUNCTION: 0x00148520
// (esc659 6 -> MATCH: CListenerSet::Find(pos) as a member, see 0x1481A0.)
// (formerly NONMATCHING esc565: FindListener args as `0x520 + (int)&g_soundMgr`, the pos inline in the call, an id local first, a pos pointer local, a car-cast pos: all 6 (the game sets ECX first at 0x148285 too, but EDX first at 0x1CD935); esc424 204 -> 6: CONV_ALIGN16_OBJ() gives the game's `and esp,-16` frame (Func_1486D0's form), CONV_EXPOSE(params) keeps the CSoundParams ctor's dead stores, m_sound stored after m_minDistance. Left: FindListener's args load `mov edx,const; mov ecx,esi` where the game loads ecx first (pure order); tried: pos declared before params (17). Older: ALIGN_NEED in the Play/Alloc/FindListener stand-ins and CONV_ALIGN_NEED in the body (frame stayed unaligned)
// Plays `sound` as a looped 3D voice at the car's position with the listener's velocity (sound in
// EAX, the rest on the stack, ret 0x18); without a sound it only reserves a voice slot.
void __stdcall AmbientPlayAt(CSound *sound, const CAmbientSlot *car, float volume, float maxDistance,
                             float minDistance, float rate, CVoice **out)
{
    struct SlotPos { char pad[0xB0]; CVec3f pos; };
    struct ListenerVel { char pad[0x3C]; CVec3f vel; };
    CONV_STACK(car); CONV_STACK(volume); CONV_STACK(maxDistance); CONV_STACK(minDistance);
    CONV_STACK(rate); CONV_STACK(out);
    CONV_ALIGN16_OBJ();
    if (!sound) {
        *out = (CVoice *)((CVoiceSlotPool *)&g_soundMgr.m_player)->Alloc();
        return;
    }
    CSoundParams params;
    CONV_EXPOSE(params);
    const CVec3f &pos = ((const SlotPos *)car)->pos;
    CListenerRef *listener = ((CListenerSet *)((char *)&g_soundMgr + 0x520))->Find(&pos.x);
    CVec3f vel = ((const ListenerVel *)listener->m_data)->vel;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    params.m_volume = volume;
    params.m_maxDistance = maxDistance;
    params.m_minDistance = minDistance;
    params.m_sound = sound;
    params.m_frequency = (float)sound->m_data->m_sampleRate * rate;
    params.m_looped = true;
    params.m_priority = 8;
    if (g_752D80)
        params.m_maxDistance = maxDistance * 10.0f;
    *out = g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x001486d0
// Re-applies the slot's position, the listener's velocity, volume and pitch to a playing squeak/rails
// voice (this=ECX, sound=ESI, volume/rate/voice on the stack, ret 0xC).
void CAmbientSlot::Func_1486D0(CSound *sound, float volume, float rate, CVoice *voice)
{
    struct SlotPos { char pad[0xB0]; CVec3f pos; };
    struct ListenerVel { char pad[0x3C]; CVec3f vel; };
    CONV_ALIGN16_OBJ();
    CSoundParams params;
    const CVec3f &pos = ((const SlotPos *)this)->pos;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    CListenerRef *listener = ((CListenerSet *)((char *)&g_soundMgr + 0x520))->Find(&pos.x);
    CVec3f vel = ((const ListenerVel *)listener->m_data)->vel;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    params.m_volume = volume;
    params.m_sound = sound;
    params.m_frequency = (float)sound->m_data->m_sampleRate * rate;
    if (g_game.IsShowingReplay())
        params.m_maxDistance = g_k3A2808;
    voice->SetParams(&params);
}

// FUNCTION: 0x00148820
// Re-applies position, volume and pitch to the slot's second looped voice (+0xC4): the volume follows
// `level`, the pitch follows the owner's speed (+0xC4, clamped to 0..1).
void CAmbientSlot::UpdateParamsB(float level)
{
    struct Owner { char pad00[0xC4]; float speed; };
    struct Raw { Owner *owner; char pad04[0xAC]; CVec3f pos; char padbc[8]; CVoice *voice; char padc8[8]; CSound *sound; char padd0[0xF8 - 0xD4]; float volume; char padfc[0x108 - 0xFC]; float rate; };
    Raw *r = (Raw *)this;
    CSoundParams params;
    params.m_x = r->pos.x;
    params.m_y = r->pos.y;
    params.m_z = r->pos.z;
    float t = ClampF(r->owner->speed * g_k3A69C4, 0.0f, 1.0f);
    params.m_volume = r->volume * level;
    if (params.m_volume < g_k3A69B4)
        params.m_volume = g_k3A69B4;
    params.m_frequency = r->rate * t;
    if (params.m_frequency < 0.5f)
        params.m_frequency = 0.5f;
    params.m_frequency = (float)r->sound->m_data->m_sampleRate * params.m_frequency;
    if (g_game.IsShowingReplay())
        params.m_maxDistance = g_k3A2808;
    r->voice->SetParams(&params);
}


// FUNCTION: 0x001489b0
// h1h 109 -> MATCH: the racer index read before the slot car; the speed's own address given to the splat (no
// operator*(float) copy); `dist` read back from m_dc after the speed; the closing speed in a local; the curve
// through a pointer.
// Doppler/distance response of an ambient slot's traffic car: derives the closing speed (+0xFC)
// between the listener car and the traffic car along their line, then feeds the slot's curve (+0x50):
// *pitchOut = EvalPitch(closing speed, distance), *gainOut = Eval(|distance|, |speed in mph|).
void CAmbientSlot::UpdateDoppler(float *pitchOut, float *gainOut, float curveGain)
{
    struct Driver { char pad00[0x90]; CVec4 m_at; CVec4 m_pos; char pad0b0[0xBC - 0xB0]; float m_bc; char pad0c0[4]; float m_speed; char pad0c8[0x177 - 0xC8]; unsigned char m_index; };
    struct Car { char pad00[0xB0]; CVec4 m_velocity; char pad0c0[0x204 - 0xC0]; char *m_204; };
    struct Raw
    {
        Driver *m_driver;
        char    pad04[0x4C];
        CSoundCurve m_curve;            // +0x50
        char    pad7c[0xDC - 0x7C];
        float   m_dc;                   // +0xDC distance to the car
        char    padE0[0xF4 - 0xE0];
        float   m_f4;                   // +0xF4
        float   m_f8;                   // +0xF8
        float   m_fc;                   // +0xFC closing speed
        char    pad100[4];
        float   m_104;                  // +0x104
        char    pad108[4];
        float   m_10c;                  // +0x10C
        char    pad110[0x12C - 0x110];
        signed char m_slot;             // +0x12C
    };
    Raw *r = (Raw *)this;
    unsigned index = r->m_driver->m_index;
    CSlotCar *car = g_slotCars[r->m_slot].car;
    ClampF(r->m_driver->m_speed * 0.025f, 0.0f, 1.0f);
    float k = ClampF(r->m_driver->m_speed * 0.025f, 0.0f, 1.0f);
    r->m_f4 = r->m_104 * k;
    r->m_f8 = r->m_10c * k;
    r->m_dc = g_trafficRacerDist[r->m_slot][index];
    Driver *drv = r->m_driver;
    float spd = drv->m_speed;
    float dist = r->m_dc;
    CVec4 pos = *(CVec4 *)(((Car *)car)->m_204 + 0x30);
    CVec4 dir;
    dir.v = _mm_div_ps(_mm_sub_ps(pos.v, drv->m_pos.v), _mm_load1_ps(&dist));
    CVec4 velocity;
    velocity.v = _mm_mul_ps(drv->m_at.v, _mm_load1_ps(&spd));
    float closing = car->velocity.Dot(dir) - velocity.Dot(dir);
    r->m_fc = closing;
    float d = r->m_dc;
    float mph = *(float *)((char *)g_slotCars[r->m_slot].car + 0xBC) * 2.2369363f;
    CSoundCurve *curve = &r->m_curve;
    curve->m_08 = curveGain;
    *pitchOut = curve->EvalPitch(closing, d);
    *gainOut = curve->Eval(Abs(d), Abs(mph));
}

// FUNCTION: 0x00147ce0
// The voice tail goes through the CSlotVoice sub-object pointer: through it LTCG cannot hoist the +0x10
// load above the +0x124/+0x00 stores (written on this, the load was scheduled first).
void CAmbientSlot::Retire()
{
    struct Raw { char pad00[0x44]; int m_44; char pad48[0xC0 - 0x48]; CSfxVoice *voiceA, *voiceB, *voiceC; char pad_cc[0x110 - 0xCC]; int m_110; char pad114[0x120 - 0x114]; int m_120; char m_124; char pad125[0x12C - 0x125]; char m_12c; };
    Raw *r = (Raw *)this;
    ReleaseVoice(r->voiceA);
    ReleaseVoice(r->voiceB);
    ReleaseVoice(r->voiceC);
    if (r->m_120 == 7)
        g_activeAmbientSlots--;
    r->m_12c = -1;
    r->m_110 = -1;
    r->m_124 = 0;
    m_00 = 0;
    DropSlotVoice((CSlotVoice *)&m_voice);
}

// Sound/Esm value-DB registration state (.data). The two ids are lazily reset from -1.
extern const char *g_esmCfgPath;        // 0x003EC2DC "../export/ValueDB/Sound/Esm.cfg"
extern const char *g_esmGroup;          // 0x003EC2E0 "Sound/Esm"
extern int g_esmId1;                    // 0x003EC2E4
extern int g_esmId2;                    // 0x003EC2E8
extern bool g_esmRegistered;            // 0x004A1DCD
extern float g_esmAirSatTime;           // 0x003EC2FC
extern float g_esmAirSatScalar;         // 0x003EC300
extern float g_esmLandModTime;          // 0x003EC304
extern float g_esmOffroadPeriod;        // 0x003EC30C
extern float g_slotStepScale, g_slotStepGain, g_slotStepLoFrac, g_slotStepHiFrac, g_slotStepBlend,
             g_slotStepPeriodMin, g_slotStepPeriodMax;

// FUNCTION: 0x00148c10 ?Init@CWaveBank@@QAEXXZ
void CWaveBank::Init()
{
    m_5d = 0;
    m_34 = 0;
    m_30 = 0;
    m_38 = 0;
    m_5e = false;
    m_5f[0] = 0;
    m_5f[1] = 0;
    m_3c = 0;
    for (int i = 0; i < 7; i++)
        m_08[i] = 0.0f;
    if (g_esmId1 == -1)
        g_esmId1 = 0;
    if (g_esmId2 == -1)
        g_esmId2 = 0;
    if (g_esmRegistered)
        return;
    g_valueDB->m_registry.RegisterFloat("Rpm Modulation Max Amplitude", g_esmGroup, &g_voiceJitterAmp, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Oscillator period", g_esmGroup, &g_voiceJitterPeriod, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Total Modulation Time (seconds)", g_esmGroup, &g_voiceJitterBase, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time Till Full Air Saturation", g_esmGroup, &g_esmAirSatTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Full Air Saturation Scalar", g_esmGroup, &g_esmAirSatScalar, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time to modulate on landing", g_esmGroup, &g_esmLandModTime, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time Till Full Offroad Saturation", g_esmGroup, &g_slotStepScale, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Oscillator period", g_esmGroup, &g_esmOffroadPeriod, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Max Amplitude", g_esmGroup, &g_slotStepGain, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation Start Speed (percent of top)", g_esmGroup, &g_slotStepLoFrac, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation End Speed (percent of top)", g_esmGroup, &g_slotStepHiFrac, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation Period Min", g_esmGroup, &g_slotStepPeriodMin, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Modulation Period Max", g_esmGroup, &g_slotStepPeriodMax, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Offroad Lerp time", g_esmGroup, &g_slotStepBlend, g_esmCfgPath, 0.0f, 0.0f, 0, 0);
    g_esmRegistered = true;
}

// Ambient (train/rails) squeak tuning registered by CAmbientSlot::InitTuning (.data at 0x003EC294..0x003EC2D0).
extern float g_ambMaxPitchGain, g_ambMinPitchGain, g_ambPitchGainStep;      // 0x003EC294 / 298 / 29C
extern int   g_ambSqueakLength, g_ambSqueakGap;                              // 0x003EC2A0 / 2A4
extern float g_ambSqueakBaseVolume, g_ambSqueakVolumeRange, g_ambRailsVolume;    // 0x003EC2A8 / 2AC / 2B0
extern float g_ambMaxDistance, g_ambMinDistance;                             // 0x003EC2B4 / 2B8
extern int   g_ambSqueakLengthVar, g_ambSqueakGapVar;                        // 0x003EC2BC / 2C0
extern float g_ambSqueakBasePitch, g_ambSqueakPitchRange;                    // 0x003EC2C4 / 2C8
extern const char *g_ambGroup;          // 0x003EC2CC "Sound/L Train/"
extern const char *g_ambCfgPath;        // 0x003EC2D0 "../export/ValueDB/Sound/LTrain.cfg"
extern bool g_ambTuningRegistered;      // 0x004A1DCC

// An int variable registered by hand (0x1AEDB0 plus the entry set-up), as in vehicleaudio.cpp.
static __forceinline void RegisterIntValue14(int *var, const char *name, const char *group, const char *cfg)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = 0;
    *(int *)&e->min = 0;
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x00146a70
// Registers the train/rails squeak tuning values with the ValueDB the first time a slot is set up
// (this=EAX; the slot's byte at +0x124 is cleared first).
void CAmbientSlot::InitTuning()
{
    *((char *)this + 0x124) = 0;
    if (g_ambTuningRegistered)
        return;
    g_valueDB->m_registry.RegisterFloat("Max distance", g_ambGroup, &g_ambMaxDistance, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min distance", g_ambGroup, &g_ambMinDistance, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max pitch gain", g_ambGroup, &g_ambMaxPitchGain, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min pitch gain", g_ambGroup, &g_ambMinPitchGain, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Pitch gain step", g_ambGroup, &g_ambPitchGainStep, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak base pitch", g_ambGroup, &g_ambSqueakBasePitch, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak pitch range", g_ambGroup, &g_ambSqueakPitchRange, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    RegisterIntValue14(&g_ambSqueakLength, "Length of squeak (frames)", g_ambGroup, g_ambCfgPath);
    RegisterIntValue14(&g_ambSqueakGap, "Frames between squeaks", g_ambGroup, g_ambCfgPath);
    RegisterIntValue14(&g_ambSqueakLengthVar, "Squeak duration variation (frames)", g_ambGroup, g_ambCfgPath);
    RegisterIntValue14(&g_ambSqueakGapVar, "Time between squeaks variation (frames)", g_ambGroup, g_ambCfgPath);
    g_valueDB->m_registry.RegisterFloat("Rails volume", g_ambGroup, &g_ambRailsVolume, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak base volume", g_ambGroup, &g_ambSqueakBaseVolume, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Squeak volume range", g_ambGroup, &g_ambSqueakVolumeRange, g_ambCfgPath, 0.0f, 0.0f, 0, 0);
    g_ambTuningRegistered = true;
}

// ---- The vehicle sound bank load step, polled by both Play overrides. ----
#include <stdio.h>
#define g_racerModels73A1A8 IN_OBJECT(g_world, 0x12b7a8, char *(*)[])  // 0x0073A1A8 per racer slot: the car model view (+0x50 the loaded model data)
extern CRandom g_rand4A1BE0;            // 0x004A1BE0
// Play reads the offroad tuning CWaveBank::Init registers (g_slotStepBlend 0x3EC31C, g_slotStepPeriodMin/Max
// 0x3EC320/0x3EC324). esc644: these were alias names g_vehSnd*, which ltcgfull defined as separate objects.

// FUNCTION: 0x00148ee0
// State +0x38: 0 picks the model's sound entry (+0x16E0, or +0x16DC for the alternate set +0x5E), 2 opens
// "<model path>wd" through the bank list (retried until it loads), 4/5 loaded: resets the playback state and
// draws two random rates. Returns true once loaded.
bool CVehicleSoundSet::Play(char kind, CgsID id, int c)
{
    char *s = (char *)this;
    char base[256];
    char name[256];
    switch (*(int *)(s + 0x38)) {
    case 0:
        if (*(bool *)(s + 0x5E))
            *(int *)(s + 0x34) = *(int *)(*(char **)(g_racerModels73A1A8[c] + 0x50) + 0x16DC);
        else
            *(int *)(s + 0x34) = *(int *)(*(char **)(g_racerModels73A1A8[c] + 0x50) + 0x16E0);
        *(int *)(s + 0x38) = 2;
    // fall through
    case 2:
        GetVehicleModelPath(id, *(bool *)(s + 0x5E), base);
        sprintf(name, "%swd", base);
        m_bank = (CBankHandle *)g_soundMgr.m_banks.Load(name, 0, 0x800);
        if (!m_bank)
            break;
        *(int *)(s + 0x38) = 3;
    // fall through
    case 3:
        *(int *)(s + 0x38) = 4;
    // fall through
    case 4:
    case 5:
        *(float *)(s + 0x44) = 0.0f;
        *(float *)(s + 0x48) = 0.0f;
        *(float *)(s + 0x4C) = 0.0f;
        *(float *)(s + 0x40) = 0.0f;
        *(float *)(s + 0x58) = g_slotStepBlend;
        float r = (float)g_rand4A1BE0.Int() * g_breakerRandScale;
        *(float *)(s + 0x50) = r * (g_slotStepPeriodMax - g_slotStepPeriodMin) + g_slotStepPeriodMin + 0.001f;
        r = (float)g_rand4A1BE0.Int() * g_breakerRandScale;
        *(float *)(s + 0x54) = r * (g_slotStepPeriodMax - g_slotStepPeriodMin) + g_slotStepPeriodMin + 0.001f;
        s[0x5C] = 0;
        s[0x61] = 0;
        break;
    }
    *(CgsID *)(s + 0x28) = id;
    int st = *(int *)(s + 0x38);
    return st == 4 || st == 5;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k39C514 = 1360.0f;                  // 0x0039C514
extern const unsigned char g_ambHornTable[160] = {       // 0x0039C780
    6, 2, 8, 3, 8, 2, 43, 30, 6, 2, 8, 3, 8, 2, 43, 30, 6, 2, 16, 2, 28, 1, 0, 1, 6, 2, 16, 2, 28, 1, 0, 1, 6, 2, 8, 2,
    20, 3, 46, 20, 6, 2, 8, 2, 20, 3, 46, 20, 9, 5, 11, 2, 8, 16, 45, 28, 9, 5, 11, 2, 8, 16, 45, 28, 16, 3, 7, 5, 70,
    30, 30, 30, 16, 3, 7, 5, 70, 30, 30, 30, 7, 2, 7, 3, 26, 4, 9, 1, 27, 4, 8, 3, 27, 90, 10, 10, 16, 8, 12, 127, 0, 0,
    0, 0, 0, 0, 0, 5, 70, 30, 30, 30, 7, 2, 18, 127, 6, 0, 0, 0, 0, 0, 0, 3, 27, 90, 10, 10, 12, 6, 16, 127, 0, 0, 0, 0,
    0, 0, 0, 5, 70, 30, 30, 30, 8, 4, 12, 127, 6, 0, 0, 0, 0, 0, 0, 3, 27, 90, 10, 10,
};
extern const CgsID kFallbackSound = 0xBF2D5701878A8000ui64; // 0x0039C8E8
extern const float g_k3A2808 = 500.0f;                   // 0x003A2808
const char *g_menuBankPath = "sound\\generic.awd";       // 0x003EC270
const char *g_trafficCfgPath = "../export/ValueDB/Sound/Traffic.cfg"; // 0x003EC274
const char *g_trafficGroup = "Sound/Traffic";            // 0x003EC278
const char *g_trafficGroupLarge = "Sound/CrashingTraffic/Skids/Large"; // 0x003EC27C
const char *g_trafficGroupSmall = "Sound/CrashingTraffic/Skids/Small"; // 0x003EC280
const char *g_boostCfgPath = "../export/ValueDB/Sound/Boost.cfg"; // 0x003EC284
const char *g_boostGroup = "Sound/Boost";                // 0x003EC288
const char *g_pitchCurveGroup = "Sound/Doppler";         // 0x003EC28C
int g_trafficInit290 = -1;                               // 0x003EC290
float g_ambMaxPitchGain = 1.05f;                         // 0x003EC294
float g_ambMinPitchGain = 0.95f;                         // 0x003EC298
float g_ambPitchGainStep = 0.01f;                        // 0x003EC29C
int g_ambSqueakLength = 45;                              // 0x003EC2A0
int g_ambSqueakGap = 120;                                // 0x003EC2A4
float g_ambSqueakBaseVolume = 0.9f;                      // 0x003EC2A8
float g_ambSqueakVolumeRange = 0.1f;                     // 0x003EC2AC
float g_ambRailsVolume = 1.0f;                           // 0x003EC2B0
float g_ambMaxDistance = 100.0f;                         // 0x003EC2B4
float g_ambMinDistance = 70.0f;                          // 0x003EC2B8
int g_ambSqueakLengthVar = 30;                           // 0x003EC2BC
int g_ambSqueakGapVar = 30;                              // 0x003EC2C0
float g_ambSqueakBasePitch = 0.9f;                       // 0x003EC2C4
float g_ambSqueakPitchRange = 0.2f;                      // 0x003EC2C8
const char *g_ambGroup = "Sound/L Train/";               // 0x003EC2CC
const char *g_ambCfgPath = "../export/ValueDB/Sound/LTrain.cfg"; // 0x003EC2D0
const char *g_modelSuffixLow = ".l";                     // 0x003EC2D4
const char *g_modelSuffixHigh = ".h";                    // 0x003EC2D8
const char *g_esmCfgPath = "../export/ValueDB/Sound/Esm.cfg"; // 0x003EC2DC
const char *g_esmGroup = "Sound/Esm";                    // 0x003EC2E0
int g_esmId1 = -1;                                       // 0x003EC2E4
int g_esmId2 = -1;                                       // 0x003EC2E8
float g_voiceJitterAmp = 250.0f;                         // 0x003EC2EC
float g_voiceJitterPeriod = 1.2f;                        // 0x003EC2F0
float g_voiceJitterBase = 0.5f;                          // 0x003EC2F4
float g_esmAirSatTime = 0.5f;                            // 0x003EC2FC
float g_esmAirSatScalar = 1.08f;                         // 0x003EC300
float g_esmLandModTime = 1.0f;                           // 0x003EC304
float g_slotStepScale = 2.0f;                            // 0x003EC308
float g_esmOffroadPeriod = 1.2f;                         // 0x003EC30C
float g_slotStepGain = 250.0f;                           // 0x003EC310
float g_slotStepLoFrac = 0.3f;                           // 0x003EC314
float g_slotStepHiFrac = 0.8f;                           // 0x003EC318
float g_slotStepBlend = 0.5f;                            // 0x003EC31C
float g_slotStepPeriodMin = 10.0f;                       // 0x003EC320
float g_slotStepPeriodMax = 40.0f;                       // 0x003EC324
float g_pitchCurveGainA[4];                              // 0x0047A034
float g_pitchCurveGainB[4];                              // 0x0047A044
float g_pitchCurveSpeed[4];                              // 0x0047A054
int g_activeAmbientSlots;                                // 0x004A1DC8
bool g_ambTuningRegistered;                              // 0x004A1DCC
bool g_esmRegistered;                                    // 0x004A1DCD
// ==== end of data ====
