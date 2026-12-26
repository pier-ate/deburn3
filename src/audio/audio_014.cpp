// Ambient and vehicle sound banks (provisional; config/tu_split.csv tu 408, 0x142550-0x14A4E0,
// .CRT$XCU segment 389; header blocks H1 H2 H3 H5 H4). Only the small functions are decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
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
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/audio014.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/ambientaudio.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"

// The file's own constants, in the game's order (row 401 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krHornShare        = 0.7f;
const float krHornLimitScale   = 1.25f;
const float krEngineStepPeriod = 40.0f;
const CgsID kSqueakSoundA = 0xBEADEA07CF400000ui64;  // 0x0039C770
const CgsID kSqueakSoundB = 0xB8C9123D315C0000ui64;  // 0x0039C778
extern const unsigned char g_ambHornTable[160] = {       // 0x0039C780
    6, 2, 8, 3, 8, 2, 43, 30, 6, 2, 8, 3, 8, 2, 43, 30, 6, 2, 16, 2, 28, 1, 0, 1, 6, 2, 16, 2, 28, 1, 0, 1, 6, 2, 8, 2,
    20, 3, 46, 20, 6, 2, 8, 2, 20, 3, 46, 20, 9, 5, 11, 2, 8, 16, 45, 28, 9, 5, 11, 2, 8, 16, 45, 28, 16, 3, 7, 5, 70,
    30, 30, 30, 16, 3, 7, 5, 70, 30, 30, 30, 7, 2, 7, 3, 26, 4, 9, 1, 27, 4, 8, 3, 27, 90, 10, 10, 16, 8, 12, 127, 0, 0,
    0, 0, 0, 0, 0, 5, 70, 30, 30, 30, 7, 2, 18, 127, 6, 0, 0, 0, 0, 0, 0, 3, 27, 90, 10, 10, 12, 6, 16, 127, 0, 0, 0, 0,
    0, 0, 0, 5, 70, 30, 30, 30, 8, 4, 12, 127, 6, 0, 0, 0, 0, 0, 0, 3, 27, 90, 10, 10,
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants401(float r) { return r * krHornShare + r * krEngineStepPeriod; }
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
#include "game/gameobj.h"

// ---- The vehicle sound bank load step, polled by both Play overrides. ----
#include <stdio.h>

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

// Tuning tables of CSoundCurve::EvalPitch (0x0047A034, 0x0047A044, 0x0047A054; unnamed, next to g_boostInVolume).
extern float g_pitchCurveGainA[4];      // 0x0047A034
extern float g_pitchCurveGainB[4];      // 0x0047A044
extern float g_pitchCurveSpeed[4];      // 0x0047A054 (descending thresholds)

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
#define TUNE_OUT(name, group, field) \
    g_valueDB->m_registry.RegisterFloat(name, group, &v->field, g_trafficCfgPath, 0.0f, 0.0f, 0, 0)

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

extern float g_ambMinDistance, g_ambMaxDistance;                 // 0x003EC2B8 / 2B4
extern float g_ambMaxPitchGain, g_ambMinPitchGain, g_ambPitchGainStep;   // 0x003EC294 / 298 / 29C
extern int   g_ambSqueakLength, g_ambSqueakGap, g_ambSqueakLengthVar, g_ambSqueakGapVar;   // 0x003EC2A0 / 2A4 / 2BC / 2C0
extern float g_ambSqueakBasePitch, g_ambSqueakPitchRange, g_ambSqueakBaseVolume, g_ambSqueakVolumeRange, g_ambRailsVolume;   // 0x003EC2C4 / 2C8 / 2A8 / 2AC / 2B0

extern int   g_ambSqueakGap;                                  // 0x003EC2A4
extern float g_ambSqueakBaseVolume, g_ambRailsVolume;          // 0x003EC2A8 / 2B0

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
extern const unsigned char g_ambHornTable[];                     // 0x0039C780 (16 entries per type)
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
                        float lim = horn * krHornLimitScale;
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
// Sound-manager floats (g_soundMgr +0x48B0..+0x4958): the ambient slot types' volume/rate tuning.
#define SM_AMB(off) (*(float *)((char *)&g_soundMgr + (off)))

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

// Tuning constants of VehicleSlotEngineStep (.data at 0x003EC308..0x003EC324).
extern float g_slotStepScale;           // 0x003EC308 2.0
extern float g_slotStepGain;            // 0x003EC310 250
extern float g_slotStepLoFrac;          // 0x003EC314 0.3
extern float g_slotStepHiFrac;          // 0x003EC318 0.8
extern float g_slotStepBlend;           // 0x003EC31C 0.5
extern float g_slotStepPeriodMin;       // 0x003EC320 10
extern float g_slotStepPeriodMax;       // 0x003EC324 40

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

// The racer-pool player car pointer (0x0073C610) and the CRT rand it feeds the front-end rev display with.
struct CCarEntity;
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
const char *g_modelSuffixLow = ".l";                     // 0x003EC2D4 (q31x: with g_voiceJitter*, from C_vt_003AD148.cpp)
const char *g_modelSuffixHigh = ".h";                    // 0x003EC2D8
const char *g_esmCfgPath = "../export/ValueDB/Sound/Esm.cfg"; // 0x003EC2DC
const char *g_esmGroup = "Sound/Esm";                    // 0x003EC2E0
int g_esmId1 = -1;                                       // 0x003EC2E4
int g_esmId2 = -1;                                       // 0x003EC2E8
float g_voiceJitterAmp = 250.0f;                         // 0x003EC2EC
float g_voiceJitterPeriod = 1.2f;                        // 0x003EC2F0
float g_voiceJitterBase = 0.5f;                          // 0x003EC2F4
float g_3EC2F8 = 0.5f;                                   // 0x003EC2F8 (q27x: nothing reads it)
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
int g_activeAmbientSlots = 0;                            // 0x004A1DC8
bool g_ambTuningRegistered = false;                      // 0x004A1DCC
bool g_esmRegistered = false;                            // 0x004A1DCD
// ==== end of data ====
