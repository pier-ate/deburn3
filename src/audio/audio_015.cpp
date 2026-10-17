// Track (world) audio: crash and ambience sounds (provisional; config/tu_split.csv tu 410,
// 0x14A6A0-0x151EC0, .CRT$XCU segment 391; header blocks H1 H2 H3 H5 H4). The object is
// g_trackAudio (0x0040F270, audio/trackaudio.h).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "audio/trackaudio.h"
#include "audio/audiogame.h"
#include "audio/soundmgr.h"
#include "audio/sfxplayer.h"
#include "core/conv.h"
#include <string.h>
#include <stdio.h>
#include "cg1/cgsid.h"
#include "debug/entitymgr.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "cg1/audioengine.h"
#include "app/feloadtask.h"

// FUNCTION: 0x0014a6a0
// Virtual slot 4 of the sound manager (vtable 0x3AD174).
void CSoundMgr::DisableEffects()
{
    m_effectsOn = false;
}

// FUNCTION: 0x0014a6b0
// A random factor around 1: 1 +- amount (this=EAX; the generator is the alarm picker's).
float CTrackAudio::Jitter(float amount)
{
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    return (float)(unsigned)m_randA * kRandScale * amount * 2.0f + 1.0f - amount;
}

// FUNCTION: 0x00150620
// Stops the voice at +0x864 (this=EDI) and forgets it.
void CTrackAudio::StopVoice864()
{
    CSfxVoice *voice = (CSfxVoice *)m_voice864;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_voice864 = 0;
    }
}

// Calls Func_150D40 (this=EBX) through a wrapper that holds no aligned object, so the callers' aligned
// frames do not re-home its EBX `this` on the stack (esc44).
static __forceinline void StartCone150D40(CTrackAudio *ta, const CVec4 *pos)
{
    ta->Func_150D40(pos);
}

// Refreshes the layered loop of a racer slot (position, level, volume, life).
static __forceinline void SetTrackLoop(CTrackAudio *ta, int slot, const CVec4 *pos, float level, float scale)
{
    CLayeredLoop *loop = &ta->m_loops[slot];
    int life = loop->m_life;
    loop->m_value = level;
    loop->m_volume = scale;
    *(int *)loop->pad34 = 0;
    *(CVec4 *)loop = *pos;
    if (life < 25)
        loop->m_life = life + 2;
    loop->m_trigger = true;
}

// FUNCTION: 0x0014d0f0 (NONMATCHING the game copies m_speed through XMM0 (movss) where ours uses an EDX int copy, which then swaps ECX/EDX in the later m_racer reloads; tried: no pin, CONV_STACK(ta), level/scale locals, m_life read first (64->40), helper SetTrackLoop, level*scale, level hoisted to the top; suspect: the original level value crosses something (a branch or a float use) that keeps it in XMM; best score 40)
void CTrackCar::Func_14D0F0(CTrackAudio *ta, float t)
{
    CONV_STACK(ta);
    CVec4 pos = m_matrix->row[3];
    if (m_racer->m_kind == 0)
        SetTrackLoop(ta, m_racer->m_slot, &pos, m_speed, 1.0f);
    if (m_210) {
        if (m_racer->m_kind == 0 && ta->At<bool>(0x8DB) && !ta->At<bool>(0x8E0)) {
            bool play = true;
            if (g_race.IsShowingReplay()) {
                if (m_1540) {
                    ta->Func_1512C0();
                    if (g_worldTime - ta->At<float>(0x8E8) < 1.0f)
                        return;
                }
                play = m_212 && ta->At<float>(0x8A8) > 15.0f;
            }
            if (play)
                StartCone150D40(ta, &pos);
        }
        if (m_racer->m_kind == 0)
            ta->Func_14F130(&pos, t / m_1F0, 0);
        else
            ta->Func_14F130(&pos, t / m_1F0 * 0.5f, 0);
    } else {
        if (m_racer->m_kind == 0)
            ta->Func_14EEA0(&pos, t / m_1F0 * 10.0f);
        else
            ta->Func_14EEA0(&pos, t / m_1F0 * 0.5f);
    }
}

// FUNCTION: 0x0014d580
// Plays one of two crash variants at the car, picked by the additive generator (this=ECX, car=ESI).
void CTrackAudio::Func_14D580(CCarEntity *car)
{
    if (At<unsigned char>(0x8C6) == 0) {
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        if ((unsigned)m_randA % 10 < 5)
            Func_14DB50(&car->m_matrix->row[3], At<void *>(0x5A8), false);
        else
            Func_14D8A0(&car->m_matrix->row[3], At<void *>(0x5A8), false);
    }
}

// The car and layer fields read by 0x14E7D0 (TODO(merge): game/racers.h's CRacer).
struct CCueCarLoop
{
    char  pad000[0xBC];
    float m_bc;                         // +0xBC
    char  pad0C0[0x210 - 0xC0];
    char  m_210;                        // +0x210 selects the start routine
    char  pad211[0x13F4 - 0x211];
    struct { char pad[0x19BC]; signed char m_slot; } *m_13F4;   // +0x13F4 -> slot index at +0x19BC
};

// FUNCTION: 0x0014e7d0
// Starts the layered loop of the car (the type-2 emitter) of a cue, at the cue position, once for each side
// of the pair, and then the plain start for a type 3/4 pair (this and t on the stack, ret 8; cue=ESI, pos=EDI).
void CTrackAudio::Func_14E7D0(const CVec4 *pos, const CTrackCue *cue, float t)
{
    float scale = 1.0f;
    if (cue->m_a->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)cue->m_a->m_car;
        int slot = car->m_13F4->m_slot;
        signed char other = cue->m_b->m_type;
        float level = car->m_bc;
        if (other == 0 || other == 1 || other == 2)
            scale *= g_k3A2D50;
        CLayeredLoop *loop = &m_loops[slot];
        loop->m_value = level;
        *(int *)loop->pad34 = 0;
        loop->m_volume = scale;
        *(CVec4 *)loop = *pos;
        if (loop->m_life < 25)
            loop->m_life = loop->m_life + 2;
        loop->m_trigger = true;
        if (car->m_210)
            Func_14F690(pos, t);
        else
            Func_14F3E0(pos, t);
    }
    if (cue->m_b->m_type == 2) {
        CCueCarLoop *car = (CCueCarLoop *)cue->m_b->m_car;
        int slot = car->m_13F4->m_slot;
        signed char other = cue->m_a->m_type;
        float level = car->m_bc;
        if (other == 0 || other == 1 || other == 2)
            scale *= g_k3A2D50;
        else if (other == 1 || other == 2) {
            scale *= g_k3A2D50;
        }
        CLayeredLoop *loop = &m_loops[slot];
        loop->m_value = level;
        *(int *)loop->pad34 = 0;
        loop->m_volume = scale;
        *(CVec4 *)loop = *pos;
        if (loop->m_life < 25)
            loop->m_life += 2;
        loop->m_trigger = true;
        if (car->m_210)
            Func_14F690(pos, t);
        else
            Func_14F3E0(pos, t);
    }
    signed char a = cue->m_a->m_type;
    if (a == 3 || a == 4) {
        signed char b = cue->m_b->m_type;
        if (b == 3 || b == 4)
            Func_14F690(pos, t);
    }
}

// The CTrackAudio fields read by 0x150480.
struct CTrackAudioFade
{
    char          pad000[0x680];
    float         m_680, m_684;         // +0x680 start and end time
    float         m_688, m_68C;         // +0x688 volume range
    float         m_690, m_694;         // +0x690 pitch range
    float         m_698, m_69C;         // +0x698 volume scales (flag set / clear)
    char          pad6A0[0x880 - 0x6A0];
    void         *m_bank;               // +0x880
    char          pad884[0x8D0 - 0x884];
    unsigned char m_8D0;                // +0x8D0 state (5 = started)
    char          pad8D1[0x8DF - 0x8D1];
    unsigned char m_8DF;                // +0x8DF disabled
};
static const CgsID kFadeSoundId = 0x5950A10FDA1B4380ui64;

extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// The cue record table read by 0x14E510 (CTrackAudio +0x190, stride 0x18) and its state bytes (+0x514).
struct CTrackCueRec
{
    CgsID id;                           // +0x00 sound id
    float start, end;                   // +0x08 time window
    float a, b;                         // +0x10 level range
};
struct CTrackAudioCues
{
    char          pad000[0x190];
    CTrackCueRec  recs[1];              // +0x190
};

// FUNCTION: 0x0014e510 (NONMATCHING pos arrives in EDX (ours) vs EAX (game), so ours pushes EBX and uses it as the zero register where the game uses EDX; the early loads of the record (id into EDI/EAX, start/end/a/b), the clamp, x87 detune, FindSound/Play/SetMixLevels tail match in shape; tried: decl order (idx,pos) [the original's: corona's caller sets pos before idx], m_pos struct copy, px/py/pz locals, record fields hoisted to locals, id as two dwords)
// Starts a cue's one-shot voice once its window has opened: ramps the level along the window, picks a
// random detune and plays it with fixed mix levels (this on the stack, pos=EAX, idx=ECX, ret 0xC).
void CTrackAudio::Func_14E510(int idx, const CVec4 *pos, bool one, float f)
{
    CTrackAudioCues *c = (CTrackAudioCues *)this;
    CTrackCueRec *rec = &c->recs[idx];
    float px = pos->x, py = pos->y, pz = pos->z;
    CSoundParams params;
    params.m_x = px;
    params.m_y = py;
    params.m_z = pz;
    float start = rec->start, end = rec->end, a = rec->a, b = rec->b;
    CgsID id = rec->id;
    if (start > f)
        return;
    if (At<unsigned char>(0x514 + idx))
        return;
    float frac = (f - start) / (end - start);
    At<unsigned char>(0x514 + idx) = 4;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (b - a) * frac + a;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    float vol = level - (float)(unsigned)m_randA * g_breakerRandScale * At<float>(0x7B0) * level;
    params.m_volume = vol;
    if (one)
        params.m_volume = params.m_volume * 0.5f;
    params.m_20 = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (!params.m_sound)
        return;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_frequency = params.m_frequency * Jitter(g_k3A69C4);
    params.m_maxDistance = 50.0f;
    params.m_priority = 3;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(0.8f, 0.8f, 1.0f, 0.7f, 1.0f, 1.0f, 0);
}

// FUNCTION: 0x00150480 (NONMATCHING the game multiplies the volume (sel * level) before the pitch, ours sinks it past the ctor; the game reloads params.m_sound from its slot after Jitter where ours keeps it in EDI (push edi early, frame 0x54 vs 0x58); tried: const one local, pitch before volume, scale local, forceinline clamp, inline_depth(0), `volume *= level` split, wrapping if (!(k > pitch)), m_frequency = rate; *= jitter (59), Jitter*pitch*rate one expr (62); suspect: params escapes in the game (m_sound not forwarded across Jitter); best score 53 with the jitter local before the rate read)
// Starts the one-shot fade-in voice: once the fade time has come, ramps volume and pitch along the
// time between m_680 and m_684 (this=EAX, pos=EDX, t=XMM0, flag on the stack, ret 4).
void CTrackAudio::Func_150480(const CVec4 *pos, float t, bool flag)
{
    CTrackAudioFade *r = (CTrackAudioFade *)this;
    if (r->m_8DF)
        return;
    if (r->m_680 > t)
        return;
    if (r->m_8D0)
        return;
    float frac = (t - r->m_680) / (r->m_684 - r->m_680);
    r->m_8D0 = 5;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (r->m_68C - r->m_688) * frac + r->m_688;
    float volume = (flag ? r->m_698 : r->m_69C) * level;
    float pitch = (r->m_694 - r->m_690) * frac + r->m_690;
    if (!(g_k3A69C4 > pitch)) {
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound(&kFadeSoundId, r->m_bank, 1);
    float jitter = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jitter;
    if (!r->m_8DF) {
        params.m_priority = 3;
        g_soundMgr.m_player.Play(&params);
    }
    }
}

// The CTrackAudio fields read by 0x150040 and 0x150260 (two cue windows at +0x640 and +0x660).
struct CTrackAudioWindows
{
    char          pad000[0x640];
    float         m_640, m_644, m_648, m_64C, m_650, m_654, m_658, m_65C;
    float         m_660, m_664, m_668, m_66C, m_670, m_674, m_678, m_67C;
    char          pad680[0x880 - 0x680];
    void         *m_bank;               // +0x880
    char          pad884[0x8CE - 0x884];
    unsigned char m_8CE, m_8CF;         // +0x8CE/+0x8CF state of the two windows
    char          pad8D0[0x8DF - 0x8D0];
    unsigned char m_8DF;                // +0x8DF disabled
};
extern float g_trackAudioConeCos;       // 0x003EC414 (data, placeholder name): the replay listener cone
extern int g_numLocalRacers;            // 0x0073A1C0
extern int g_clockState;                // 0x0060EA18 (+0x18 of the entity manager; 1 = running)

// FUNCTION: 0x00150040 (NONMATCHING body, calls and the replay/cone tail follow 0x150480 but the convention differs: the game takes pos in EBX with only the char flag on the stack (ret 4), ours puts pos on the stack too (ret 8, push ebx; mov ebx,[esp+0x5c]); also the same XMM/volume scheduling gap as 0x150480 (1.0 hoisted into XMM4, volume kept in XMM3); tried: bool then char flag (the game passes CL via 0x14E780); esc105: the EBX re-homing came from the 16-aligned caller 0x14E960 two levels up; with its call wrapped (CueDispatch, esc44) pos arrives in EBX, 108 -> 92; left: the XMM/volume scheduling)
// Starts the one-shot fade sound of the cue window at +0x640 (like 0x150480): once its start time has come
// ramps the volume and pitch along the window, and plays it at `pos` (this=EAX, pos=EBX, t=XMM0, flag on
// the stack, ret 4). In a replay it only plays when a local racer's listener faces the position, louder and farther.
void CTrackAudio::Func_150040(const CVec4 *pos, float t, char flag)
{
    CTrackAudioWindows *r = (CTrackAudioWindows *)this;
    if (r->m_8DF)
        return;
    if (r->m_640 > t)
        return;
    if (r->m_8CE)
        return;
    float frac = (t - r->m_640) / (r->m_644 - r->m_640);
    r->m_8CE = 15;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (r->m_64C - r->m_648) * frac + r->m_648;
    float volume = (flag ? r->m_658 : r->m_65C) * level;
    float pitch = (r->m_654 - r->m_650) * frac + r->m_650;
    if (g_k3A69C4 > pitch)
        return;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    static const CgsID kSoundId = 0x5950A10FD86D9380ui64;
    params.m_sound = FindBankSound(&kSoundId, r->m_bank, 1);
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * (Jitter(g_k3A69C4) * pitch);
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 40.0f;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x00150260 (NONMATCHING same as 0x150040: volume/XMM scheduling as 0x150480 (esc105: pos now EBX direct, ret 4, 108 -> 92, via the CueDispatch wrapper); twin of 0x150040 with the window at +0x660, state byte +0x8CF = 10, sound 0x5950A10FD894A380)
// Starts the one-shot fade sound of the cue window at +0x660 (like 0x150480): once its start time has come
// ramps the volume and pitch along the window, and plays it at `pos` (this=EAX, pos=EBX, t=XMM0, flag on
// the stack, ret 4). In a replay it only plays when a local racer's listener faces the position, louder and farther.
void CTrackAudio::Func_150260(const CVec4 *pos, float t, char flag)
{
    CTrackAudioWindows *r = (CTrackAudioWindows *)this;
    if (r->m_8DF)
        return;
    if (r->m_660 > t)
        return;
    if (r->m_8CF)
        return;
    float frac = (t - r->m_660) / (r->m_664 - r->m_660);
    r->m_8CF = 10;
    frac = ClampF(frac, 0.0f, 1.0f);
    float level = (r->m_66C - r->m_668) * frac + r->m_668;
    float volume = (flag ? r->m_678 : r->m_67C) * level;
    float pitch = (r->m_674 - r->m_670) * frac + r->m_670;
    if (g_k3A69C4 > pitch)
        return;
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    static const CgsID kSoundId = 0x5950A10FD894A380ui64;
    params.m_sound = FindBankSound(&kSoundId, r->m_bank, 1);
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * (Jitter(g_k3A69C4) * pitch);
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 40.0f;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// Raw field access for the track-audio block (CAudioGame1150, the same object as g_trackAudio).
template <class T> static inline T &Fld(CAudioGame1150 *p, int off) { return *(T *)((char *)p + off); }
extern int g_audio3EC42C;               // 0x003EC42C (data, placeholder name): reset to 0 when still -1

#include "core/valuedb.h"
extern const char *g_trkGroup3EC3A4;   // 0x3EC3A4 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3A8;   // 0x3EC3A8 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3AC;   // 0x3EC3AC (.data pointer to the value group name)
extern const char *g_trkGroup3EC3B0;   // 0x3EC3B0 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3B4;   // 0x3EC3B4 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3B8;   // 0x3EC3B8 (.data pointer to the value group name)
extern const char *g_trkGroup3EC3BC;   // 0x3EC3BC (.data pointer to the value group name)
extern const char *g_trkGroup3EC3C0;   // 0x3EC3C0 (.data pointer to the value group name)
extern const char *g_cfg3EC32C;         // 0x003EC32C (.data pointer to the Sound/Tracks cfg path format)
extern float g_audio3EC418;             // 0x003EC418 (.data float, placeholder name)
extern float g_audio3EC41C;             // 0x003EC41C (.data float 2.0, placeholder name)

// FUNCTION: 0x0014a710 (NONMATCHING all stores, the 8 RegisterFloat calls and their arguments are in the original order, but the game hoists eight pooled constants (0.4 0.6 0.8 100 0.015 1.3 0.02 0.5) into XMM4/5/1/7/0/6/2/3 up front and reuses registers, ours reloads XMM0 per store and numbers the registers differently; tried: straight store list, eight named const-float locals (identical output))
// Loads the track-audio block's tuning defaults (cue distances, volumes, pitch windows) and registers
// the Max/Min Impulse and Volume values of eight cue groups with the value database (this=EAX).
void CAudioGame1150::Func_14A710()
{
    Fld<float>(this, 0x5AC) = 0.4f;
    Fld<float>(this, 0x5E4) = 0.4f;
    Fld<float>(this, 0x5A8) = 0.6f;
    Fld<float>(this, 0x610) = 99.0f;
    Fld<float>(this, 0x614) = 1e+02f;
    Fld<float>(this, 0x600) = 0.6f;
    Fld<float>(this, 0x628) = 99.0f;
    Fld<float>(this, 0x6AC) = 0.6f;
    Fld<float>(this, 0x5A4) = 0.015f;
    Fld<float>(this, 0x618) = 0.12f;
    Fld<float>(this, 0x61C) = 0.12f;
    Fld<float>(this, 0x62C) = 1e+02f;
    Fld<float>(this, 0x6E8) = 2.0f;
    Fld<float>(this, 0x598) = 0.01f;
    Fld<float>(this, 0x5D8) = 1.3f;
    Fld<float>(this, 0x5F8) = 0.05f;
    Fld<float>(this, 0x6A0) = 6.0f;
    Fld<float>(this, 0x6EC) = 1e+01f;
    Fld<float>(this, 0x59C) = 0.04f;
    Fld<float>(this, 0x5A0) = 0.02f;
    Fld<float>(this, 0x5E0) = 0.035f;
    Fld<float>(this, 0x5FC) = 0.3f;
    Fld<float>(this, 0x6A4) = 22.0f;
    Fld<float>(this, 0x6F8) = 0.9f;
    Fld<float>(this, 0x5BC) = 0.8f;
    Fld<float>(this, 0x5B0) = 0.5f;
    Fld<float>(this, 0x5C0) = 1.0f;
    Fld<float>(this, 0x5B4) = 0.8f;
    Fld<float>(this, 0x5C4) = 1.0f;
    Fld<float>(this, 0x5B8) = 0.8f;
    Fld<float>(this, 0x5D4) = 1.2f;
    Fld<float>(this, 0x5C8) = 0.8f;
    Fld<float>(this, 0x5CC) = 0.8f;
    Fld<float>(this, 0x5DC) = 1.2f;
    Fld<float>(this, 0x5D0) = 0.8f;
    Fld<float>(this, 0x5F0) = 0.7f;
    Fld<float>(this, 0x5F4) = 1.2f;
    Fld<float>(this, 0x5E8) = 0.8f;
    Fld<float>(this, 0x5EC) = 1.0f;
    Fld<float>(this, 0x620) = 0.8f;
    Fld<float>(this, 0x624) = 1.2f;
    Fld<float>(this, 0x608) = 0.8f;
    Fld<float>(this, 0x60C) = 1.2f;
    Fld<float>(this, 0x604) = 1.0f;
    Fld<float>(this, 0x638) = 0.8f;
    Fld<float>(this, 0x63C) = 1.2f;
    Fld<float>(this, 0x630) = 0.5f;
    Fld<float>(this, 0x634) = 0.5f;
    Fld<float>(this, 0x6B0) = 0.8f;
    Fld<float>(this, 0x6B4) = 1.1f;
    Fld<float>(this, 0x6A8) = g_k3A69B4;
    Fld<float>(this, 0x6FC) = 1.3f;
    Fld<float>(this, 0x6D0) = 7e+02f;
    Fld<float>(this, 0x6D4) = 4e+03f;
    Fld<float>(this, 0x6D8) = 0.25f;
    Fld<float>(this, 0x700) = 1e+02f;
    Fld<float>(this, 0x704) = 5e+03f;
    Fld<float>(this, 0x714) = 1.05f;
    Fld<float>(this, 0x708) = 0.3f;
    Fld<float>(this, 0x7B8) = 0.67f;
    Fld<float>(this, 0x7C0) = 0.55f;
    Fld<float>(this, 0x640) = 8e+02f;
    Fld<float>(this, 0x644) = 1.5e+03f;
    Fld<float>(this, 0x6E4) = 1.1f;
    Fld<float>(this, 0x654) = 1.1f;
    Fld<float>(this, 0x648) = g_k3A69B4;
    Fld<float>(this, 0x674) = 1.1f;
    Fld<float>(this, 0x660) = 8e+02f;
    Fld<float>(this, 0x668) = g_k3A69B4;
    Fld<float>(this, 0x65C) = 0.5f;
    Fld<float>(this, 0x664) = 5e+03f;
    Fld<float>(this, 0x67C) = 0.5f;
    Fld<float>(this, 0x684) = 2.5e+03f;
    Fld<float>(this, 0x6F0) = 0.8f;
    Fld<float>(this, 0x6F4) = 1.0f;
    Fld<float>(this, 0x6E0) = 0.7f;
    Fld<float>(this, 0x6DC) = 0.8f;
    Fld<float>(this, 0x710) = g_k3A55F8;
    Fld<float>(this, 0x70C) = 1.0f;
    Fld<float>(this, 0x650) = 0.8f;
    Fld<float>(this, 0x64C) = 1.0f;
    Fld<float>(this, 0x658) = 0.7f;
    Fld<float>(this, 0x670) = 0.8f;
    Fld<float>(this, 0x66C) = 1.0f;
    Fld<float>(this, 0x678) = 0.7f;
    Fld<float>(this, 0x680) = 1e+03f;
    Fld<float>(this, 0x688) = 0.7f;
    Fld<float>(this, 0x68C) = 1.0f;
    Fld<float>(this, 0x690) = 0.8f;
    Fld<float>(this, 0x694) = 1.2f;
    Fld<float>(this, 0x698) = 1.0f;
    Fld<float>(this, 0x69C) = 1.0f;
    Fld<float>(this, 0x1B0) = 5e+02f;
    Fld<float>(this, 0x1B4) = 1e+03f;
    Fld<float>(this, 0x1B8) = 0.0f;
    Fld<float>(this, 0x1BC) = g_k3A55F8;
    Fld<unsigned>(this, 0x1a8) = 0x65F9FEE6u;
    Fld<unsigned>(this, 0x1ac) = 0xBEADD709u;
    Fld<float>(this, 0x1C8) = 5e+02f;
    Fld<float>(this, 0x1CC) = 1e+03f;
    Fld<float>(this, 0x1D0) = 0.0f;
    Fld<float>(this, 0x1D4) = 1.0f;
    Fld<unsigned>(this, 0x1c0) = 0xACFD55A6u;
    Fld<unsigned>(this, 0x1c4) = 0xCFC16BCBu;
    Fld<float>(this, 0x1E0) = 5e+02f;
    Fld<float>(this, 0x1E4) = 1e+03f;
    Fld<float>(this, 0x1E8) = 0.0f;
    Fld<float>(this, 0x1EC) = 0.0f;
    Fld<unsigned>(this, 0x1d8) = 0x385610A6u;
    Fld<unsigned>(this, 0x1dc) = 0x941C524Fu;
    Fld<float>(this, 0x1F8) = 5e+02f;
    Fld<float>(this, 0x1FC) = 1e+03f;
    Fld<float>(this, 0x200) = 0.0f;
    Fld<float>(this, 0x204) = 1.0f;
    Fld<unsigned>(this, 0x1f0) = 0x54C18AA6u;
    Fld<unsigned>(this, 0x1f4) = 0x537E9066u;
    Fld<float>(this, 0x210) = 5e+02f;
    Fld<float>(this, 0x214) = 1e+03f;
    Fld<float>(this, 0x218) = 0.0f;
    Fld<float>(this, 0x21C) = 1.0f;
    Fld<unsigned>(this, 0x208) = 0x4DB8A626u;
    Fld<unsigned>(this, 0x20c) = 0x9643AE7Du;
    Fld<float>(this, 0x228) = 5e+02f;
    Fld<float>(this, 0x22C) = 1e+03f;
    Fld<float>(this, 0x230) = 0.0f;
    Fld<float>(this, 0x234) = 1.0f;
    Fld<unsigned>(this, 0x220) = 0xB177D0A6u;
    Fld<unsigned>(this, 0x224) = 0xB7923A54u;
    Fld<float>(this, 0x240) = 5e+02f;
    Fld<float>(this, 0x244) = 1e+03f;
    Fld<float>(this, 0x248) = 0.0f;
    Fld<float>(this, 0x24C) = g_k3A55F8;
    Fld<unsigned>(this, 0x238) = 0xEDE1FA6u;
    Fld<unsigned>(this, 0x23c) = 0x595059AFu;
    Fld<float>(this, 0x7D8) = 0.38f;
    Fld<float>(this, 0x7DC) = 0.0035f;
    Fld<float>(this, 0x7E0) = 0.7f;
    Fld<float>(this, 0x7E4) = 0.04f;
    Fld<float>(this, 0x718) = 15.0f;
    Fld<float>(this, 0x71C) = 8e+01f;
    Fld<float>(this, 0x720) = 0.5f;
    Fld<float>(this, 0x724) = g_k3A55F8;
    Fld<float>(this, 0x728) = 0.9f;
    Fld<float>(this, 0x72C) = 1.1f;
    Fld<float>(this, 0x6B8) = 5e+03f;
    Fld<float>(this, 0x6BC) = 1e+04f;
    Fld<float>(this, 0x6C8) = 0.7f;
    Fld<float>(this, 0x6CC) = 1.2f;
    Fld<float>(this, 0x6C0) = 0.8f;
    Fld<float>(this, 0x6C4) = 1.0f;
    Fld<float>(this, 0x7B0) = 0.25f;
    Fld<bool>(this, 0x8e1) = false;
    Fld<float>(this, 0x89C) = 1.0f;
    Fld<float>(this, 0x8A0) = 1.0f;
    Fld<float>(this, 0x594) = 5e+02f;
    g_audio3EC418 = g_audio3EC41C;
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3A4, &Fld<float>(this, 0x730), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3A4, &Fld<float>(this, 0x734), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3A4, &Fld<float>(this, 0x738), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3A4, &Fld<float>(this, 0x73c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3A8, &Fld<float>(this, 0x740), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3A8, &Fld<float>(this, 0x744), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3A8, &Fld<float>(this, 0x748), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3A8, &Fld<float>(this, 0x74c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3AC, &Fld<float>(this, 0x750), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3AC, &Fld<float>(this, 0x754), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3AC, &Fld<float>(this, 0x758), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3AC, &Fld<float>(this, 0x75c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3B0, &Fld<float>(this, 0x760), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3B0, &Fld<float>(this, 0x764), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3B0, &Fld<float>(this, 0x768), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3B0, &Fld<float>(this, 0x76c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3B4, &Fld<float>(this, 0x770), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3B4, &Fld<float>(this, 0x774), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3B4, &Fld<float>(this, 0x778), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3B4, &Fld<float>(this, 0x77c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3B8, &Fld<float>(this, 0x780), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3B8, &Fld<float>(this, 0x784), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3B8, &Fld<float>(this, 0x788), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3B8, &Fld<float>(this, 0x78c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3BC, &Fld<float>(this, 0x790), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3BC, &Fld<float>(this, 0x794), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3BC, &Fld<float>(this, 0x798), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3BC, &Fld<float>(this, 0x79c), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Impulse", g_trkGroup3EC3C0, &Fld<float>(this, 0x7a0), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Impulse", g_trkGroup3EC3C0, &Fld<float>(this, 0x7a4), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max Volume", g_trkGroup3EC3C0, &Fld<float>(this, 0x7a8), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min Volume", g_trkGroup3EC3C0, &Fld<float>(this, 0x7ac), g_cfg3EC32C, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x0014b3d0 (NONMATCHING float store/load schedule of the 0x528-0x574 block and the 0x514/0x518 zero; the game's emitted order as source gives one XMM0 for all constants, the source here (pairs +4 then +0 per 16-byte group) gives the game's XMM0/XMM2/XMM3 rotation but a different schedule; the game zeroes 0x514/0x518 with its own xor eax,eax, ours BL/EBX; tried: Fld<void *> pair, inline Clear(), struct-copy zero, __int64 zero, memset 8 (gives the xor eax but a lea ecx base), offset-sorted, column-first orders; suspect: the 0x528 block is 5 x 16-byte records initialised by an inline ctor/helper, and 0x514 a late-expanded memset; best score 35)
// Sets the track audio block to its start-up state: clears the voices and flags, loads the default
// distances/volumes of the cue windows and the replay listener gain (this=ESI).
void CAudioGame1150::Init()
{
    Fld<float>(this, 0x7C4) = 0.0f;
    Fld<float>(this, 0x7C8) = 0.0f;
    Fld<bool>(this, 0x8C5) = false;
    Fld<bool>(this, 0x8C6) = false;
    Fld<bool>(this, 0x8C7) = false;
    Fld<bool>(this, 0x8CB) = false;
    Fld<bool>(this, 0x8CC) = false;
    Fld<bool>(this, 0x8CD) = false;
    Fld<bool>(this, 0x8C3) = false;
    Fld<bool>(this, 0x8C4) = false;
    Fld<bool>(this, 0x8CE) = false;
    Fld<bool>(this, 0x8CF) = false;
    Fld<int>(this, 0x514) = 0;
    Fld<int>(this, 0x518) = 0;
    for (int i = 0; i < 6; i++) {
        Fld<int>(this, 0x30 + i * 0x40) = 0;
        Fld<int>(this, 0x34 + i * 0x40) = 0;
    }
    Fld<float>(this, 0x52C) = 55.0f;
    Fld<float>(this, 0x528) = 50.0f;
    Fld<float>(this, 0x534) = g_k3A2D50;
    Fld<float>(this, 0x530) = 2.0f;
    Fld<float>(this, 0x53C) = 15.0f;
    Fld<float>(this, 0x538) = 20.0f;
    Fld<float>(this, 0x544) = 5.5f;
    Fld<float>(this, 0x540) = 4.0f;
    Fld<float>(this, 0x54C) = 1.2f;
    Fld<float>(this, 0x548) = 0.9f;
    Fld<float>(this, 0x554) = 1.0f;
    Fld<float>(this, 0x550) = 0.6f;
    Fld<float>(this, 0x55C) = g_k3A69B4;
    Fld<float>(this, 0x558) = 0.5f;
    Fld<float>(this, 0x564) = 0.0f;
    Fld<float>(this, 0x560) = 0.0f;
    Fld<float>(this, 0x56C) = 1.0f;
    Fld<float>(this, 0x568) = 0.9f;
    Fld<float>(this, 0x574) = 1.0f;
    Fld<float>(this, 0x570) = 1.0f;
    Fld<float>(this, 0x834) = 1.0f;
    Fld<float>(this, 0x838) = g_k39CC00;
    Fld<float>(this, 0x83C) = g_sfxGainCScale;
    Fld<int>(this, 0x884) = 0;
    Fld<bool>(this, 0x8DC) = false;
    Fld<int>(this, 0x888) = 0;
    Fld<bool>(this, 0x8E2) = false;
    Fld<bool>(this, 0x8E3) = false;
    Fld<int>(this, 0x87C) = 0;
    Func_14A710();
    Fld<bool>(this, 0x8D8) = false;
    Fld<bool>(this, 0x93E) = false;
    Fld<int>(this, 0x000) = 1;
    if (g_audio3EC42C == -1)
        g_audio3EC42C = 0;
}

// FUNCTION: 0x0014e780  (NONMATCHING: block layout; the game's compare chain keeps the shared handler's body right after the type==5 test, ours puts it at the end; tried: switch, if-chains in 4 shapes, gotos, ordering of the handlers; esc22: the cmp chain is an if-chain (a switch gives a jump table), and the calls here convert flag with setne because Func_150040/150260 take bool: making them char moves pos to the stack in the stand-ins, so fix the callee stand-in conventions first; esc33: block layout now equal to the game with one goto label per handler placed in the LAST test that reaches it (types 5 and 6); left: the convention, game flag=ECX/type=EDX/3 stack dwords, ours type=ECX and flag on the stack (ret 0x10); with the || chain it was type=ESI/flag=DL; sv61_03: block layout and the 3 stack dwords are now right, the rest is the callee entries: ours calls Func_150040/150260 with pos+flag on the stack (push esi; push edx; ret 8 in the callees: `push ebx; mov ebx,[esp+0x5c]`), the game passes pos in EBX and only flag (push ecx); suspect: fix 0x150040/0x150260's own convention (pos must arrive in EBX direct, R7d/R11), then flag/type registers here follow; best score 35; esc105: fixed by calling this from the 16-aligned 0x14E960 through the CueDispatch forceinline wrapper (pos now EBX in the callees, 3 stack dwords, ret 0xc): 36 -> 9, left only flag/type in EDX/ECX where the game has ECX/EDX; tried: local flag copy, CONV_STACK(t) (both 9); esc122: declaration (type, flag) everywhere (9, registers unchanged: the body's allocation decides; game sites set EDX up before CL, so (flag, type) stays), driver flag constant 1 (9), no CONV_STACK_THIS / CONV_STACK(pos) (25-27))
// Dispatches on the cue type (0,1,4,5 one handler; 2,3,6 the other).
void CTrackAudio::Func_14E780(char flag, int type, const CVec4 *pos, float t)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    if (type == 0)
        goto a;
    if (type == 1)
        goto a;
    if (type == 2)
        goto b;
    if (type == 3)
        goto b;
    if (type == 4)
        goto a;
    if (type == 5) {
    a:
        Func_150040(pos, t, flag);
        return;
    }
    if (type == 6) {
    b:
        Func_150260(pos, t, flag);
    }
}

// esc105: the 16-aligned Func_14E960 (its own CVec4 pos copy) calls the dispatcher through a wrapper with no
// aligned object, so 0x150040/0x150260 below keep pos in EBX (esc44).
static __forceinline void CueDispatch(CTrackAudio *ta, char flag, int type, const CVec4 *pos, float t)
{
    ta->Func_14E780(flag, type, pos, t);
}

// FUNCTION: 0x0014e960 (NONMATCHING only the Func_14E780 call differs: the game passes flag=CL, type=EDX, ours (that callee's own convention is NONMATCHING: type in ESI, flag in DL) type=ESI, flag=DL; everything else, incl. the two jump tables and the pos copy, matches; tried: type local before the pos copy, bool flag on 0x14E780 (moves flag to the stack), int flag on 0x14E780 (this fn 17->15 but 0x14E780 worse, reverted); sv54_07: the other diff is the Func_14E510 call, game pos=EAX (lea eax), ours pos=EDX: also the callee's own NONMATCHING convention; suspect: fix 0x14E510/0x14E780 entries first, this body is right; best score 17; esc105: 0x14E780 called through CueDispatch (no aligned object) 17 -> 15)
// Starts the sound of a cue from the types of its two emitters (0-4 / 5-6 / car).
void CTrackAudio::Func_14E960(const CTrackCue *cue)
{
    signed char ta = cue->m_a->m_type;
    CVec4 pos;
    pos = cue->m_pos;
    switch (ta) {
    case 0: case 1: case 2: case 3: case 4:
        switch (cue->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            Func_14E7D0(&pos, cue, cue->m_t);
            return;
        case 5: case 6:
            if (ta != 0) {
                CCueCar *car = cue->m_b->m_car;
                if (car->m_220)
                    Func_14E510(g_cueTable[car->m_220[2]], &pos, 0, cue->m_t);
            }
            return;
        case 7: {
            CCueCar *car = cue->m_b->m_car;
            if (!car->m_2BA)
                Func_150480(&car->m_matrix->row[3], car->m_194, 0);
            else
                CueDispatch(this, 0, car->m_2B8, &car->m_matrix->row[3], car->m_194);
            return;
        }
        }
        break;
    case 5: case 6:
        switch (cue->m_b->m_type) {
        case 0: case 1: case 2: case 3: case 4:
            Func_14E7D0(&pos, cue, cue->m_t);
            return;
        case 5: case 6:
            if (cue->m_b->m_type != 0) {
                CCueCar *car = cue->m_b->m_car;
                if (car->m_220)
                    Func_14E510(g_cueTable[car->m_220[2]], &pos, 0, cue->m_t);
            }
            return;
        case 7: {
            CCueCar *car = cue->m_b->m_car;
            if (!car->m_2BA)
                Func_150480(&car->m_matrix->row[3], car->m_194, 0);
            else
                CueDispatch(this, 0, car->m_2B8, &car->m_matrix->row[3], car->m_194);
            return;
        }
        }
        break;
    }
}


// FUNCTION: 0x0014eac0
void CTrackAudio::Func_14EAC0(const CVec4 *pos, float t)
{
    if (m_bank) {
        if (t > At<float>(0x598))
            Func_14D5F0(pos, t, 0);
        Func_14EB00(pos, t);
    }
}

// FUNCTION: 0x0014fc30
// Dispatches on the crash kind: 0/1/4/5 take one handler, 2/3/6 the other. The jump-into-block
// shape reproduces the game's compare chain (each handler placed after the last test reaching it).
void CTrackAudio::Func_14FC30(int type, const CVec4 *pos, float t)
{
    CONV_STACK(pos);
    if (type == 0) goto handlerA;
    if (type == 1) goto handlerA;
    if (type == 2) goto handlerB;
    if (type == 3) goto handlerB;
    if (type == 4) goto handlerA;
    if (type == 5) {
    handlerA:
        Func_14FC80(pos, t);
        return;
    }
    if (type == 6) {
    handlerB:
        Func_14FE60(pos, t);
    }
}

// Stops a crash stream: marks it stopping, releases it to the voice pool and forgets it.
static __forceinline void ReleaseStream(CStreamVoice *&slot)
{
    CStreamVoice *s = slot;
    if (s) {
        if (s->state != 5 && s->state != 4) {
            s->state = 5;
            RwStreamSetState(s->handle, 1);
        }
        s->m_196 = 0;
        slot->Func_1CB900b();
        g_soundMgr.m_voicePool.Release(slot);
        slot = 0;
    }
}

// FUNCTION: 0x0014cdf0
// this=EDI.
void CTrackAudio::Func_14CDF0()
{
    ReleaseStream(At<CStreamVoice *>(0x884));
    ReleaseStream(At<CStreamVoice *>(0x888));
}

// Fades a loop layer's voice out and forgets it (flags |= 4, fade times 0.1).
static inline void ReleaseFadeVoice(CVoice *&slot)
{
    CVoice *v = slot;
    if (v) {
        v->flags37 |= 4;
        v->m_fadeA = v->m_fadeB = g_k3A69C4;
        slot = 0;
    }
}

// FUNCTION: 0x0014cec0 (NONMATCHING only scheduling: the game hoists each next loop's voice load/compare above the previous loop's two m_sounds zero stores (zeros land between cmp and je); alarm stores fixed by active/level/flags order; tried: zeros between the two releases, after both, chained, memset (rolls into a loop), nested j loop (384), indexed t->m_loops[i] (same), no v local in ReleaseFadeVoice (177), ReleaseVoice helper (49); suspect: IL-level alias/order of the m_sounds stores; best score 44)
// CAudioGame1150 is the track audio object g_trackAudio (this=EAX): fades the six layered loops out,
// unloads the per-track bank, stops the car alarm voices and the crash streams.
void CAudioGame1150::Release()
{
    CTrackAudio *t = (CTrackAudio *)this;
    for (int i = 0; i < 6; i++) {
        ReleaseFadeVoice(t->m_loops[i].m_voices[0]);
        ReleaseFadeVoice(t->m_loops[i].m_voices[1]);
        t->m_loops[i].m_sounds[1] = t->m_loops[i].m_sounds[0] = 0;
    }
    if (t->m_bank) {
        g_soundMgr.m_banks.Unload(t->m_bank);
        t->m_bank = 0;
    }
    for (int i = 0; i < kMaxCarAlarms; i++) {
        CSfxVoice *v = (CSfxVoice *)t->m_alarmVoices[i];
        if (v) {
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags &= 1;
        }
        t->m_alarmVoices[i] = 0;
        t->m_alarmCars[i] = 0;
    }
    t->Func_14CDF0();
    *(int *)this = 0x18;
}

// FUNCTION: 0x00150e80 (NONMATCHING structure, calls, ret 8, block order and constants match; the game hoists EBX=0 after the numLocal test (cmp byte [..],bl, mov byte [..],bl, null tests as cmp r,bl; edi=6) where ours hoists EBX=1 at entry and uses imm/test forms; same zero-register cause as 0x14DB50; tried: char flags, bool flags; esc32: the entry compare `g_numLocalRacers > 1` pins its constant in EBX at entry (`>= 2` pins 2 instead), while the game keeps it as an immediate and gives EBX to 0)
// Fades and (re)starts the two crash streams (this and `active` on the stack, ret 8): keeps the
// replay/crash stream levels in step with the clock, restarts the stream file when it stops.
void CTrackAudio::Func_150E80(bool active)
{
    CONV_STACK_THIS();
    CONV_STACK(active);
    if (g_numLocalRacers > 1)
        return;
    if (At<bool>(0x8E2)) {
        CStreamVoice *s = At<CStreamVoice *>(0x888);
        if (s) {
            if (s->state != 6) {
                RwStreamCmd_1F9310(s->handle, 1);
                RwStreamSetState(s->handle, 2);
                s->state = 6;
                s->Func_1CBA60();
            }
            s->m_195 = 0;
            ((CChannelLevels *)At<CStreamVoice *>(0x888))->m_level[0] = At<float>(0x83C);
            At<CStreamVoice *>(0x888)->m_18C = 2;
            At<bool>(0x8E2) = 0;
        }
    } else if (At<CStreamVoice *>(0x888)) {
        ((CChannelLevels *)At<CStreamVoice *>(0x888))->m_level[0] = At<float>(0x83C);
    }
    if (!At<CStreamVoice *>(0x884))
        return;
    if (active) {
        if (!g_race.IsShowingReplay()) {
            if (g_clockState != 1) {
                ((CChannelLevels *)At<CStreamVoice *>(0x884))->m_level[0] = 0.0f;
                ((CChannelLevels *)At<CStreamVoice *>(0x884))->m_level[1] = At<float>(0x834) * 0.7f;
                At<bool>(0x8DF) = 1;
            } else {
                ((CChannelLevels *)At<CStreamVoice *>(0x884))->m_level[0] = At<float>(0x834) * 0.7f;
                ((CChannelLevels *)At<CStreamVoice *>(0x884))->m_level[1] = 0.0f;
                At<bool>(0x8DF) = 0;
            }
        } else {
            if (At<float>(0x8A8) > 15.0f) {
                At<float>(0x8A4) = 1.0f;
            } else {
                if (At<float>(0x8A4) > 0.0f)
                    At<float>(0x8A4) -= 0.01f;
                if (At<float>(0x8A4) <= 0.0f && At<bool>(0x8DC)) {
                    CStreamVoice *s = At<CStreamVoice *>(0x884);
                    At<float>(0x8A4) = 0.0f;
                    s->Func_1CB900b();
                    At<bool>(0x8E0) = 0;
                    At<bool>(0x8DC) = 0;
                }
            }
            float vol = ClampF(At<float>(0x8A4), 0.0f, 1.0f);
            ((CChannelLevels *)At<CStreamVoice *>(0x884))->m_level[0] = At<float>(0x838) * vol;
            ((CChannelLevels *)At<CStreamVoice *>(0x884))->m_level[1] = 0.0f;
        }
    } else if (At<CStreamVoice *>(0x884)->state == 6) {
        if (!At<bool>(0x8DE)) {
            At<float>(0x8B0) = g_worldTime;
            At<float>(0x8B4) = g_worldTime + 0.5f;
            At<bool>(0x8C0) = g_clockState != 1;
            At<bool>(0x8DE) = 1;
        } else if (g_worldTime > At<float>(0x8B4)) {
            At<CStreamVoice *>(0x884)->Func_1CB900b();
            At<bool>(0x8DE) = 0;
            At<bool>(0x8DC) = 0;
        } else {
            ((CChannelLevels *)At<CStreamVoice *>(0x884))->SetLevel(
                At<bool>(0x8C0), (At<float>(0x8B4) - g_worldTime) * 2.0f * (At<float>(0x834) * 0.7f));
        }
    }
    CStreamVoice *s = At<CStreamVoice *>(0x884);
    int state = s->state;
    if (state == 1 || state == 4 || state == 0) {
        if (!At<bool>(0x8DB) && (state == 1 || ((CVoiceList *)&g_soundMgr.m_voicePool)->CountKind1() == 0))
            At<bool>(0x8DB) = ((CFeStreamVoice *)s)->Open(&At<char>(0x4B0), 0, 4, 0);
    } else if (state == 6 && At<bool>(0x8DB)) {
        char name[0x18];
        unsigned char a = At<unsigned char>(0x891);
        At<unsigned char>(0x891) = a + 1;
        if (a % 5 == 0 && !g_raceState.pointToPoint && !*((bool *)&g_raceState.pointToPoint + 1)) {
            unsigned char b = At<unsigned char>(0x892);
            At<unsigned char>(0x892) = b + 1;
            Func_1513E0(&At<char>(0x4B0));
            sprintf(name, "crash%d.rws", b % 2 + 1);
            strcat(&At<char>(0x4B0), name);
            At<bool>(0x8DB) = 0;
            return;
        }
        unsigned char c = At<unsigned char>(0x890);
        At<unsigned char>(0x890) = c + 1;
        sprintf(&At<char>(0x4B0), "tracks\\crash%d.rws", c % 20 + 1);
        At<bool>(0x8DB) = 0;
    }
}

// FUNCTION: 0x001513e0
// The track's sound directory, "tracks", the first two characters of the track id's text, then
// characters 3-4, "_v1", each part ended by a backslash (buf=EAX).
void CTrackAudio::Func_1513E0(char *buf)
{
    char name[16];
    CgsID id = *(const CgsID *)&g_raceState.f0c;
    strcpy(buf, "tracks\\");
    CgsIDToString(id, name);
    strncat(buf, name, 2);
    strcat(buf, "\\");
    strncat(buf, name + 3, 2);
    strcat(buf, "_");
    strncat(buf, "v1", 2);
    strcat(buf, "\\");
}

// The racer fields read by 0x151D30 (TODO(merge): game/racers.h's CRacer).
struct CRacerCarInfo
{
    char          pad00[0xB0];
    CVec4         m_vel;                // +0xB0
    char          padC0[0xCC4 - 0xC0];
    struct { char pad[0x1016]; unsigned char m_1016; } *m_car;     // +0xCC4
};
struct CRacerTrack
{
    char           pad00[0x40];
    CVec3f         m_pos;               // +0x40
    char           pad4C[0x18FA - 0x4C];
    bool           m_18FA;              // +0x18FA local human racer
    char           pad18FB[0x2440 - 0x18FB];
    CRacerCarInfo *m_info;              // +0x2440
};

// FUNCTION: 0x00151d30 (NONMATCHING structure, convention (this=ESI, aligned frame), calls and the loop-carried state in EBX/[esp+0xC] match; differences: the induction pointer is racer+0x44 (ours) vs racer+0x48 (game), so every racer offset is +/-4, and the game schedules the g_audio3EC410 load/push and the velocity stores interleaved; tried: int active, per-component pos, nested stop test, info pointer first, z-first pos, byte-offset racer pointer, volume local; suspect: the game's racer view reads one more field near +0x48 (or pos.z as base), and the stop tail's `mov edi,eax` copy = an inline helper taking the voice by value; esc140: `const CVec3f &p = racer->m_pos` as in 0x151B70 gives 26 -> 20 (active first is neutral with it); best score 20)
// Keeps the loop voice (+0x878) of the first local racer whose car state asks for it: starts it, moves
// it with the car and fades it, and stops it when no racer wants it (this=ESI).
void CTrackAudio::Func_151D30()
{
    int active;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        const CVec3f &p = racer->m_pos;
        CVec3f pos;
        pos.x = p.x;
        pos.y = p.y;
        active = 0;
        pos.z = p.z;
        if ((racer->m_info->m_car->m_1016 & 0xF0) && racer->m_18FA) {
            active = 1;
            if (!At<CVoice *>(0x878)) {
                float startTime;
                Func_1509F0(&pos, At<CSound *>(0x858), g_audio3EC410, (CSoundParams *)&At<char>(0x428),
                            (CVoice **)&At<char>(0x878), &startTime);
                At<signed char>(0x8D5) = (signed char)i;
                At<bool>(0x8D6) = active;
            } else if (At<signed char>(0x8D5) == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
                At<float>(0x434) = vel.x;
                At<float>(0x438) = vel.y;
                At<float>(0x43C) = vel.z;
                ((CSoundParams *)&At<char>(0x428))->UpdateFade(&pos, (CVoice **)&At<char>(0x878), g_worldTime, 1.0f, g_audio3EC410);
            }
        }
    }
    if (!active) {
        CSfxVoice *voice = At<CSfxVoice *>(0x878);
        if (voice) {
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            At<CSfxVoice *>(0x878) = 0;
        }
    }
}

extern int g_ambientFlag4A1DD0;         // 0x004A1DD0 (g_activeAmbientSlots + 8)
extern float g_audio3EC40C;             // 0x003EC40C (0.4f: volume of the alarm loop)

// FUNCTION: 0x00151b70 (NONMATCHING racer IV base now = game via `const CVec3f &p = racer->m_pos` (sv60_02, 23 -> 14); pos.z/active store order fixed by `active = 0` before `pos.z = p.z` (esc140, 14 -> 8); left: the stop tail tests the voice in EAX then copies to EDI (ours loads EDI directly); tried: ReleaseVoice, chained m_840 store, store inside the argument, CVec3f copy of the position, double-read tail, z-pointer pos, info local; esc140 (all 8 with active first, or 10 with an extra test): by-value Stop helper under `if (v)`, ref helper with the copy inside its null test, a derived-struct member Stop, a pointer/reference to the slot, an inline getter for the voice, early returns, `if (!active && m_860)` before ReleaseVoice (10); best score 8)
// Like Func_151D30 for the second loop voice (+0x860): starts it for the first local racer whose
// car state asks for it (or while an ambient flag is set), moves and fades it, and stops it when no
// racer wants it (this=ESI).
void CTrackAudio::Func_151B70()
{
    static const CgsID kLoopSoundId = 0xB929D7BEAFAEFA00ui64;
    int active;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        const CVec3f &p = racer->m_pos;
        CVec3f pos;
        pos.x = p.x;
        pos.y = p.y;
        active = 0;
        pos.z = p.z;
        if (racer->m_info &&
            (((racer->m_info->m_car->m_1016 & 0x0F) && racer->m_18FA) || g_ambientFlag4A1DD0)) {
            active = 1;
            if (!At<CVoice *>(0x860)) {
                float startTime;
                CSound *sound = At<CSound *>(0x840) = FindBankSound(&kLoopSoundId, At<void *>(0x880), 1);
                Func_1509F0(&pos, sound, g_audio3EC40C, (CSoundParams *)&At<char>(0x3E0),
                            (CVoice **)&At<char>(0x860), &startTime);
                At<signed char>(0x8D2) = (signed char)i;
                At<bool>(0x8D6) = active;
            } else if (At<signed char>(0x8D2) == i) {
                CVec4 vel;
                vel = racer->m_info->m_vel;
                At<float>(0x3EC) = vel.x;
                At<float>(0x3F0) = vel.y;
                At<float>(0x3F4) = vel.z;
                ((CSoundParams *)&At<char>(0x3E0))->UpdateFade(&pos, (CVoice **)&At<char>(0x860), g_worldTime, 1.0f, g_audio3EC40C);
            }
        }
    }
    if (!active)
        ReleaseVoice(At<CSfxVoice *>(0x860));
}

// FUNCTION: 0x001512c0
// Starts the looped voice at +0x87C once.
void CTrackAudio::Func_1512C0()
{
    CONV_STACK_THIS();
    CSoundParams params;
    if (!At<char>(0x8E4)) {
        At<float>(0x8E8) = g_worldTime;
        params.m_sound = At<CSound *>(0x85C);
        params.m_volume = 0.7f;
        params.m_looped = true;
        params.m_priority = 2;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        At<CVoice *>(0x87C) = voice;
        *((unsigned char *)((CSfxVoice *)voice)->sound + 0x84) = 0xFF;
        if (At<CVoice *>(0x87C))
            At<CVoice *>(0x87C)->flags37 |= 0x10;
    }
    At<char>(0x8E4) = 1;
}

// CVec4::NormaliseFast (0xFF030) as the game inlines it here (vec4.h declares it out of line).
static inline float NormaliseFastInline(CVec4 &vec)
{
    __m128 a = vec.v;
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    vec.v = _mm_mul_ps(a, len);
    float r;
    _mm_store_ss(&r, len);
    return r;
}

// FUNCTION: 0x00151490
// Starts the car-alarm style one-shot: a volume interpolated between +0x89C and +0x8A0 by t, a randomised
// pitch, at pos, when any local racer's flag is set (pos=EAX, flag=CL, this and t on the stack, ret 8).
// With one local racer the voice is kept (+0x874, its id at +0x8AC); otherwise it is only started.
void CTrackAudio::Func_151490(const CVec3f *pos, bool flag, float t)
{
    CONV_STACK_THIS();
    if (!flag)
        return;
    static const CgsID kAlarmSoundId = 0x4ED677740EA40000ui64;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    CSound *sound = FindBankSound(&kAlarmSoundId, At<void *>(0x880), 1);
    params.m_sound = sound;
    float lo = At<float>(0x89C);
    params.m_volume = (At<float>(0x8A0) - lo) * t + lo;
    bool any = false;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        any = any || racer->m_18FA;
    }
    if (!any)
        return;
    if (At<unsigned char>(0x8DF))
        params.m_volume = params.m_volume * 0.5f;
    // Jitter(g_k3A69C4) inlined (0x14A6B0).
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    float jitter = (float)(unsigned)m_randA * kRandScale * g_k3A69C4 * 2.0f + 1.0f - g_k3A69C4;
    params.m_frequency = (float)sound->m_data->m_sampleRate * (jitter * 1.5f);
    if (g_raceState.numLocal == 1) {
        if (At<CVoice *>(0x874))
            return;
        params.m_priority = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        At<CVoice *>(0x874) = voice;
        At<char>(0x8D6) = 1;
        if (voice)
            At<int>(0x8AC) = voice->m_id;
    } else {
        params.m_priority = 3;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        At<CVoice *>(0x874) = voice;
        if (voice) {
            voice->SetParams(&params);
            At<CVoice *>(0x874) = 0;
        }
    }
}

extern bool g_hudHidden;                // 0x0073BACA (the first racer's byte; stride 0x27E0)
extern float g_engineDuckTime;          // 0x0040E12C (g_soundMgr+0x2E1C: the count cue may retrigger after this time)

// FUNCTION: 0x001516c0
// esc32: `hidden` is declared first and set with `if (hidden || hud) hidden = true;`; m_20 is set with the pos, the volume/distances are stored before m_sound.
// Replay count cue: when a local racer's listener faces pos, plays the positional cue (the louder
// variant while a local racer's HUD is hidden) on both the player and, without surround, a second
// voice, then feeds pos to the two track-audio cue starters (this and pos on the stack, ret 8).
void CTrackAudio::Func_1516C0(const CVec4 *pos)
{
    CONV_STACK_THIS();
    bool hidden = false;
    bool inCone = false;
    for (int i = 0; i < g_raceState.numLocal; i++)
        inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
    if (!inCone)
        return;
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_20 = 1.0f;
    for (int i = 0; i < g_raceState.numLocal; i++)
        if (hidden || *((bool *)&g_hudHidden + i * 0x27E0))
            hidden = true;
    CSound *sound;
    float volume;
    if (hidden) {
        g_engineDuckTime = g_worldTime + g_k3A55F8;
        static const CgsID kLoudSoundId = 0x684B27D360000000ui64;
        sound = FindBankSound(&kLoudSoundId, At<void *>(0x880), 1);
        volume = 1.0f;
    } else {
        static const CgsID kQuietSoundId = 0x684B27D360000000ui64;
        sound = FindBankSound(&kQuietSoundId, At<void *>(0x880), 1);
        volume = 0.5f;
    }
    params.m_volume = volume;
    params.m_maxDistance = 450.0f;
    params.m_sound = sound;
    params.m_minDistance = g_k3A2928;
    params.m_frequency = (float)sound->m_data->m_sampleRate;
    params.m_priority = 2;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->flags37 |= 0x10;
        voice->SetParams(&params);
    }
    if (!g_soundMgr.m_surround) {
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            params.m_volume = 0.5f;
            voice->flags37 |= 0x10;
            voice->SetParams(&params);
        }
    }
    Func_14D5F0(pos, 100000.0f, 1);
    Func_14F130(pos, 100000.0f, 1);
}

// FUNCTION: 0x001518f0
// match_m36: ClampedDotR (the EAX operand declared last) gives the game's lea order; `? 1 : 0` stored to the bool
// gives the full-register `mov eax,1 / xor eax,eax` tail.
// True when `pos` lies inside the cone of listener `idx` (the listeners are 0x40 bytes apart at
// +0x270: a direction at +0x00 and a position at +0x10).
bool CTrackAudio::Func_1518F0(int idx, const CVec4 *pos, float cosLimit)
{
    const CVec4 &listenerPos = At<CVec4>((idx + 10) * 0x40);
    CVec4 dir;
    dir.v = At<CVec4>(idx * 0x40 + 0x270).v;
    CVec4 d = Vec4Sub(*pos, listenerPos);
    NormaliseFastInline(d);
    return ClampedDotR(dir, d) > cosLimit ? 1 : 0;
}

// FUNCTION: 0x001509f0
// Starts a looped voice at `pos` (the sound's own sample rate as its frequency) unless disabled.
void CTrackAudio::Func_1509F0(const CVec3f *pos, CSound *sound, float volume, CSoundParams *params,
                              CVoice **voiceOut, float *timeOut)
{
    CONV_STACK_THIS();
    CONV_STACK(params);
    CSoundParams *params_0 = params;
    if (!At < unsigned char > (0x8DF)) {
        params_0->CSoundParams::CSoundParams();
        params_0->m_pos = *pos;
        params_0->m_volume = volume;
        params_0->m_looped = true;
        params_0->m_sound = sound;
        params->m_frequency = (float) sound->m_data->m_sampleRate;
        *timeOut = g_worldTime;
        params->m_priority = 3;
        *voiceOut = g_soundMgr.m_player.Play(params);
    }
}

// FUNCTION: 0x00150af0
void CSoundParams::UpdateFade(const CVec3f *pos, CVoice **slot, float start, float duration, float volume)
{
    CONV_STACK(slot);
    float level = (1.0f - (g_worldTime - start) / duration) * volume;
    m_volume = level;
    if (level <= 0.0f) {
        CSfxVoice *voice = (CSfxVoice *)*slot;
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        *slot = 0;
        return;
    }
    m_pos = *pos;
    (*slot)->SetParams(this);
}


// The game calls CVec4::Length (0x13C10) out of line here (this=EAX); a wrapper keeps it a call.
static __declspec(noinline) float LengthOf(const CVec4 &v) { return v.Length(); }

// FUNCTION: 0x00150b90
// Plays the one-shot sound of every flagged emitter slot (4 slots of 0xC0 bytes at +0x820 of the
// car record, flag at +0x8D2) for each local racer (this on the stack, ret 4).
void CTrackAudio::Func_150B90()
{
    static const CgsID kEmitterSoundId = 0x8ACA4A6DD9FD3040ui64;
    if (At<unsigned char>(0x8DF))
        return;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        for (int slot = 0; slot < 0x300; slot += 0xC0) {
            if (!*(unsigned char *)((char *)racer->m_info + slot + 0x8D2))
                continue;
            char *car = (char *)racer->m_info + slot;
            CSoundParams params;
            params.m_x = *(float *)(car + 0x820);
            params.m_y = *(float *)(car + 0x824);
            params.m_z = *(float *)(car + 0x828);
            params.m_looped = false;
            params.m_volume = 1.0f;
            params.m_sound = FindBankSound(&kEmitterSoundId, At<void *>(0x880), 1);
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 5;
            g_soundMgr.m_player.Play(&params);
        }
    }
}

// FUNCTION: 0x00150d40 NONMATCHING
// Boundary fixed (p516_r3f): this=EBX direct and the frame now match (the callers call it through the
// StartCone150D40 wrapper, esc44). Left: the game loads both halves of the 64-bit event id into ECX/EAX
// before comparing, ours compares memory against immediates; tried: id locals, 32-bit halves, helper
// functions, a bail flag.
// Single-player only: when the sound's position is close to listener 0 (50 m), and (in replays)
// inside its cone or (otherwise) the event is not the one whose id is checked, starts the crash
// stream's fade-out and sets the crash flags.
void CTrackAudio::Func_150D40(const CVec4 *pos)
{
    if (g_raceState.numLocal > 1)
        return;
    if (g_race.IsShowingReplay()) {
        if (!Func_1518F0(0, pos, 0.8660254f))
            return;
    } else {
        CEventInfo *event = *(CEventInfo **)((char *)&g_race + 0x5984);
        if (event && event->id == 0xBA38E7C8878337FFui64)
            return;
    }
    CVec4 offset = Vec4Sub(*pos, At<CVec4>(0x280));
    if (LengthOf(offset) < 50.0f) {
        At<CStreamVoice *>(0x884)->Func_1CBCA0(-1, 0.71f, 0.6f, 0.0f, 0.35f);
        CStreamVoice *s = At<CStreamVoice *>(0x884);
        if (s->state != 6) {
            RwStreamCmd_1F9310(s->handle, 0);
            RwStreamSetState(s->handle, 2);
            s->state = 6;
            s->Func_1CBA60();
        }
        s->m_195 = 0;
        At<CStreamVoice *>(0x884)->m_18C = 3;
        At<CStreamVoice *>(0x884)->flags18D |= 0x10;
        At<char>(0x8DD) = 0;
        At<char>(0x8E0) = 1;
        At<char>(0x8DC) = 1;
        At<float>(0x8A4) = 2.0f;
    }
}

// The game-mode rules object's slot 36 (+0x90) returns an int (as in src/game/gameobj.cpp).
struct CModeSlot36
{
#define S4(n) virtual void V##n##a(); virtual void V##n##b(); virtual void V##n##c(); virtual void V##n##d();
    S4(0) S4(1) S4(2) S4(3) S4(4) S4(5) S4(6) S4(7) S4(8)
#undef S4
    virtual int Slot36();
};

extern int g_clockState;                // 0x0060EA18 (+0x18 of the entity manager; 1 = running)

// The listener matrix of a camera: the quaternion's rotation with the camera position as the
// translation row (ToMatrix leaves that row unset).
static inline CMatrix MakeListenerMatrix(const CQuat &q, const CVec4 &pos)
{
    CMatrix t;
    t = q.ToMatrix();
    CMatrix m;
    m.row[0] = t.row[0];
    m.row[1] = t.row[1];
    m.row[2] = t.row[2];
    m.row[3] = pos;
    return m;
}

// A timer that counts down to zero.
static inline void Tick(unsigned char &t)
{
    if (t)
        t = t - 1;
}

// esc66 (esc44 wrapper): called straight from Update's aligned body, CLayeredLoop::Update 0x152290's callee
// CLayeredLoop::Start 0x152330 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline void TrackLoopUpdate(CLayeredLoop *loop, bool active)
{
    loop->Update(active);
}

// FUNCTION: 0x0014c880  (NONMATCHING: CQuat::ToMatrix is called out of line as in the game under the driver's inlining budget (HARNESS-LINK /d2:-inlT70, esc9) and MakeListenerMatrix reads it through EAX (`t = q.ToMatrix()`); left: the three row copies are scheduled as load/store pairs in the game, ours loads all three first; the !active tail pushes 0 where the game pushes the active local; tried: voice re-read for SetParams + mode local (64->35), CLayeredLoop::Update stand-in this=ECX (35->31); suspect: the final Func_150E80 is one call the compiler tail-duplicated (try if/else-if + one call); best score 31)
void CTrackAudio::Update()
{
    CLink *cur = g_race.current;
    bool active = false;
    bool modeThree = false;
    bool aborted = false;
    Tick(At<unsigned char>(0x8C5));
    Tick(At<unsigned char>(0x8C6));
    Tick(At<unsigned char>(0x8C7));
    Tick(At<unsigned char>(0x8C8));
    Tick(At<unsigned char>(0x8C9));
    Tick(At<unsigned char>(0x8CA));
    Tick(At<unsigned char>(0x8CB));
    Tick(At<unsigned char>(0x8CC));
    Tick(At<unsigned char>(0x8CD));
    Tick(At<unsigned char>(0x8C3));
    Tick(At<unsigned char>(0x8C4));
    Tick(At<unsigned char>(0x8CE));
    Tick(At<unsigned char>(0x8CF));
    Tick(At<unsigned char>(0x8C2));
    Tick(At<unsigned char>(0x8D0));
    Tick(At<unsigned char>(0x514));
    Tick(At<unsigned char>(0x515));
    Tick(At<unsigned char>(0x516));
    Tick(At<unsigned char>(0x517));
    Tick(At<unsigned char>(0x518));
    Tick(At<unsigned char>(0x519));
    Tick(At<unsigned char>(0x51A));
    Tick(At<unsigned char>(0x51B));
    if (cur) {
        CModeSlot36 *mode = (CModeSlot36 *)g_race.current->mode;
        if (mode && mode->Slot36() == 3)
            modeThree = true;
    }
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer &racer = g_raceState.racerPool[i];
        if (*((char *)&racer + 0x18FA))
            active = true;
        if (modeThree && racer.progress.boost <= 0.0f) {
            active = false;
            aborted = true;
        }
        const CQuat &quat = *(const CQuat *)((char *)&g_race + 0x28BF0 + i * 0xC50);
        At<CMatrix>(0x250 + i * 0x40) = MakeListenerMatrix(quat, *(const CVec4 *)((const char *)&quat + 0x10));
    }
    At<bool>(0x8DF) = g_clockState != 1;
    Func_151990();
    if (aborted) {
        ReleaseVoice(At<CSfxVoice *>(0x864));
        ReleaseVoice(At<CSfxVoice *>(0x860));
        ReleaseVoice(At<CSfxVoice *>(0x878));
    } else {
        Func_150670();
        Func_151B70();
        Func_151D30();
    }
    Func_150B90();
    UpdateCarAlarms();
    if (active) {
        if (g_raceState.numLocal == 1) {
            CVoice *voice = At<CVoice *>(0x874);
            if (voice && voice->m_id == At<int>(0x8AC) && voice->IsPlaying()) {
                CSoundParams params;
                const CVec3f *carPos = (const CVec3f *)((char *)&g_raceState.racerPool[0] + 0x40);
                params.m_x = carPos->x;
                params.m_y = carPos->y;
                params.m_z = carPos->z;
                At<CVoice *>(0x874)->SetParams(&params);
            } else {
                At<CVoice *>(0x874) = 0;
            }
        }
    } else if (At<char>(0x8D6)) {
        At<char>(0x8D6) = 0;
        At<char>(0x8DA) = 0;
    }
    for (int k = 0; k < 6; k++)
        TrackLoopUpdate(&m_loops[k], active);
    if (!active) {
        if (At<char>(0x8E0)) {
            At<char>(0x8E0) = 0;
            Func_150E80(active);
            return;
        }
    } else if (At<char>(0x8DD)) {
        active = false;
    }
    Func_150E80(active);
}

extern float g_trackAudioConeCos;       // 0x003EC414 (data, placeholder name): the replay listener cone
extern int g_numLocalRacers;            // 0x0073A1C0


extern bool g_hudHidden;                // 0x0073BACA (the first racer's byte; stride 0x27E0)

// FUNCTION: 0x0014db50
// esc32: index HUD loop; the state byte is stored before the pos copy (no CVec3f temp here).
// Starts the one-shot HUD-hidden cue sound at `pos` (this=EAX, pos/x/flag on the stack, ret 0xC): needs a local
// racer with the HUD hidden; `x` carries the time as a float's bits. Fades volume and pitch along the window
// m_59C..m_5A8; in a replay it is louder and reaches farther when a local racer's listener faces pos.
void CTrackAudio::Func_14DB50(const CVec4 *pos, void *x, bool flag)
{
    float t = *(float *)&x;
    if (At<bool>(0x8DF))
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
        return;
    if (At<unsigned char>(0x8CD) && !flag)
        return;
    CSoundParams params;
    At<unsigned char>(0x8CD) = 30;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    float frac = (t - At<float>(0x59C)) / (At<float>(0x5A8) - At<float>(0x59C));
    frac = ClampF(frac, 0.0f, 1.0f);
    float freqScale = (At<float>(0x5D8) - At<float>(0x5CC)) * frac + At<float>(0x5CC);
    float volume = (At<float>(0x5C0) - At<float>(0x5B4)) * frac + At<float>(0x5B4);
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * g_k39CC00;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x72231F9BBA8081C0ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d8a0
// esc32: same fixes as 0x14D5F0 (CVec3f pos temp, m_20 after the replay branch, index HUD loop).
// The twin of 0x14DB50 for the other HUD-hidden cue: window m_5A0..m_5AC, state byte +0x8CC, sound
// 0x72231F97E86ADBC0 (this=EAX, pos/x/zero on the stack, ret 0xC); `x` carries the time as a float's bits.
void CTrackAudio::Func_14D8A0(const CVec4 *pos, void *x, bool zero)
{
    float t = *(float *)&x;
    if (At<bool>(0x8DF))
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
        return;
    if (At<unsigned char>(0x8CC) && !zero)
        return;
    CSoundParams params;
    At<unsigned char>(0x8CC) = 30;
    CVec3f p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    params.m_pos = p;
    float frac = (t - At<float>(0x5A0)) / (At<float>(0x5AC) - At<float>(0x5A0));
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x5C4) - At<float>(0x5B8)) * frac + At<float>(0x5B8);
    float freqScale = (At<float>(0x5DC) - At<float>(0x5D0)) * frac + At<float>(0x5D0);
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * g_k39CC00;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x72231F97E86ADBC0ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d5f0 ?Func_14D5F0@CTrackAudio@@QAEXPBUCVec4@@M_N@Z
// esc32: the EBX zero came back once the harness ClampedDot (0xFF0E0) used the hand-asm ClampF and 0x3EC414 stopped being escaped; pos goes through a CVec3f temp, m_20 is set after the replay branch, and the HUD loop is an index loop.
// The third HUD-hidden cue (window m_598..m_5A4, state byte +0x8CB, sound 0x72231F8BBB3BDC00); this=EAX, pos/t/zero
// on the stack, ret 0xC. Unlike its twins 0x14D8A0/0x14DB50 it has no re-trigger flag: `zero` picks the priority.
void CTrackAudio::Func_14D5F0(const CVec4 *pos, float t, bool zero)
{
    if (At<bool>(0x8DF))
        return;
    bool hidden = false;
    for (int i = 0; i < g_numLocalRacers; i++)
        hidden = hidden || (&g_hudHidden)[i * 0x27E0];
    if (!hidden)
        return;
    if (At<unsigned char>(0x8CB))
        return;
    CSoundParams params;
    At<unsigned char>(0x8CB) = 30;
    CVec3f p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    params.m_pos = p;
    float frac = (t - At<float>(0x598)) / (At<float>(0x5A4) - At<float>(0x598));
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x5BC) - At<float>(0x5B0)) * frac + At<float>(0x5B0);
    float freqScale = (At<float>(0x5D4) - At<float>(0x5C8)) * frac + At<float>(0x5C8);
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 45.0f;
        volume = volume * g_k39CC00;
    } else {
        params.m_maxDistance = 15.0f;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x72231F8BBB3BDC00ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * freqScale;
    params.m_priority = zero ? 1 : 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014d2c0 (NONMATCHING esc39: the out-of-line ctor is now CgsSoundParams (call 0x1CD180, frac kept in XMM4 across it as in the game); left: the game stores x/y/z right after the ctor and then runs the second generator step, ours runs the generator step first (sound-id selection and float schedule follow); the frame (and esp,-16), the two generator steps, FindBankSound/Jitter/Play calls and constants line up; tried: the driver's -inlT70 and -inlT56 (the latter regresses other targets); no src-side way to force an out-of-line header inline)
// Plays one of two crash-cue variants (picked by the additive generator) at the car once its window
// m_6B8..m_6BC has opened (this=ECX, car=EAX; car+0x194 is the cue time). The state byte +0x8C9 holds a
// random 20..39 retrigger delay; the voice's two bytes at +0x84/+0x87 are set to 0xFF.
void CTrackAudio::Func_14D2C0(CCarEntity *car)
{
    if (At<bool>(0x8DF))
        return;
    if (At<unsigned char>(0x8C9))
        return;
    float t = *(float *)((char *)car + 0x194);
    if (At<float>(0x6B8) > t)
        return;
    CVec4 pos = car->m_matrix->row[3];
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned pick = (unsigned)m_randA % 20;
    float frac = (t - At<float>(0x6B8)) / (At<float>(0x6BC) - At<float>(0x6B8));
    At<unsigned char>(0x8C9) = (unsigned char)(pick + 20);
    frac = ClampF(frac, 0.0f, 1.0f);
    float freqScale = (At<float>(0x6CC) - At<float>(0x6C8)) * frac + At<float>(0x6C8);
    CgsSoundParams params;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    params.m_volume = (At<float>(0x6C4) - At<float>(0x6C0)) * frac + At<float>(0x6C0);
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    static const CgsID kSoundIdA = 0x7DFA26669FBC1200ui64;
    static const CgsID kSoundIdB = 0x7DFA266669AA26C0ui64;
    params.m_20 = 1.0f;
    params.m_sound = FindBankSound((unsigned)m_randA % 10 < 5 ? &kSoundIdA : &kSoundIdB, At<void *>(0x880), 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_priority = 3;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, &pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 40.0f;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        struct CVoiceHw { char pad00[0x84]; unsigned char m_84; char pad85[2]; unsigned char m_87; };
        unsigned char full = 0xFF;
        (*(CVoiceHw **)((char *)voice + 0xC))->m_87 = full;
        (*(CVoiceHw **)((char *)voice + 0xC))->m_84 = full;
    }
}

// FUNCTION: 0x0014f130 ?Func_14F130@CTrackAudio@@QAEXPBUCVec4@@M_N@Z (NONMATCHING best score 40; sv32_10: an inline helper reading p->m_sound through a CSoundParams pointer gave the same diff; same EBX=0-at-entry cause as 0x14D5F0 (cmp al,bl forms, byte ctor stores from BL, FindBankSound result reloaded from its stack slot after Jitter); ours uses imm/test forms with a 0x4c-sized frame difference; body, calls and constants line up; tried: zero as int and bool; esc32: with the ClampedDot/0x3EC414 harness fixes everything matches except that the game reloads params.m_sound from its slot after Jitter, where ours keeps it in ESI, so the priority is computed in CL; tried: Jitter*freqScale in parentheses, reassigning freqScale, staging through m_frequency)
// Starts the one-shot cue of the window m_6E8..m_6EC (state byte +0x8C8 = 20) and drops the voice at +0x87C when
// +0x8E4 is set; louder when +0x8DF is set, farther and louder-in-range in a replay. `zero` picks the priority
// (this=EAX, pos/t/zero on the stack, ret 0xC).
void CTrackAudio::Func_14F130(const CVec4 *pos, float t, bool zero)
{
    if (At<float>(0x6E8) > t)
        return;
    if (At<unsigned char>(0x8C8))
        return;
    if (At<bool>(0x8E4)) {
        CVoice *old = At<CVoice *>(0x87C);
        if (old) {
            old->Stop();
            At<CVoice *>(0x87C) = 0;
        }
    }
    float frac = (t - At<float>(0x6E8)) / (At<float>(0x6EC) - At<float>(0x6E8));
    At<unsigned char>(0x8C8) = 20;
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x6F4) - At<float>(0x6F0)) * frac + At<float>(0x6F0);
    float freqScale = (At<float>(0x6FC) - At<float>(0x6F8)) * frac + At<float>(0x6F8);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_20 = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    static const CgsID kSoundId = 0x7DFA266635D86140ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_priority = zero ? 1 : 2;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 50.0f;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(0.63f, 0.63f, 0.31f, 0.5f, 0.42f, 0.42f, 1);
}

// FUNCTION: 0x0014f3e0 (NONMATCHING one cause: the game reloads params.m_sound from its stack slot after the Jitter call (mov eax,[esp+0x38]) where ours keeps the FindBankSound result in EBP, which also turns the cone-cos push into edx; everything else (rand step, clamp, lerps, params, x87 frequency product, replay tail, SetMixLevels call) matches; tried: Jitter result as a named local (fixes the fmul st(1) shape), jit before the product, rate/scale locals; sv23_09: a `CSoundParams *pp = &params` pointer for the store/read (no change); suspect: the game treats params as aliased by Jitter's stores through `this` (params escapes into the real Play 0x1CD8D0 / its 0x1CC910 callee), so the harness Play stand-in's escape or Jitter's mod set decides the CSE; same as 0x14EEA0, 0x14F130, 0x150480; best score 30)
// Starts the one-shot cue sound of the window m_6D0..m_6D4 once its time has come (state byte +0x8C7 = 20 +
// a random 0..19), fading volume and pitch along the window; louder when +0x8DF is set; in a replay it plays
// only where a local racer's listener faces pos, louder and farther (this=ECX, pos=EAX, t=XMM0).
void CTrackAudio::Func_14F3E0(const CVec4 *pos, float t)
{
    if (At<float>(0x6D0) > t)
        return;
    if (At<unsigned char>(0x8C7))
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned pick = (unsigned)m_randA % 20;
    float frac = (t - At<float>(0x6D0)) / (At<float>(0x6D4) - At<float>(0x6D0));
    At<unsigned char>(0x8C7) = (unsigned char)(pick + 20);
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x6DC) - At<float>(0x6D8)) * frac + At<float>(0x6D8);
    float freqScale = (At<float>(0x6E4) - At<float>(0x6E0)) * frac + At<float>(0x6E0);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_20 = 1.0f;
    if (At<unsigned char>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    static const CgsID kSoundId = 0x7DFA266669AA26C0ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 40.0f;
    }
    params.m_priority = 12;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice)
        voice->SetMixLevels(0.63f, 0.63f, 0.31f, 0.5f, 0.42f, 0.42f, 1);
}

// FUNCTION: 0x0014f690 (NONMATCHING structure, constants, ret 8 and the x87 rand/jitter chain are in the same shape; differs: our Func_150D40 (itself NONMATCHING, this=EBX/pos=EAX in the game) takes this on the stack (push ebp) which shifts the frame, the game reloads params.m_sound from its stack slot after FindBankSound, reloads [voice+0xC] before each of the two byte stores (ours CSEs it) and keeps a zero register; tried: first attempt only)
// Starts the one-shot cue of the window m_700..m_704 (state byte +0x8C7 = 20), fading volume and pitch along
// the window; louder when +0x8DF is set; in a replay it plays only where a local racer's listener faces pos
// (farther, quieter). The first voice also keeps two jittered copies (+0x8C2 once-flag, pitch scales +0x7B8 and
// +0x7C0) with the position and +0x10 offset randomised (this and t on the stack, pos=EAX, ret 8).
void CTrackAudio::Func_14F690(const CVec4 *pos, float t)
{
    if (At<float>(0x700) > t)
        return;
    if (At<unsigned char>(0x8C7))
        return;
    if (At<bool>(0x8DB) && !At<bool>(0x8E0))
        StartCone150D40(this, pos);
    float frac = (t - At<float>(0x700)) / (At<float>(0x704) - At<float>(0x700));
    At<unsigned char>(0x8C7) = 20;
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x70C) - At<float>(0x708)) * frac + At<float>(0x708);
    float freqScale = (At<float>(0x714) - At<float>(0x710)) * frac + At<float>(0x710);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_20 = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    static const CgsID kSoundId = 0x7DFA266635D86140ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    float jit = Jitter(g_k3A69C4) * freqScale;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * jit;
    params.m_priority = 3;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 50.0f;
    }
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->SetMixLevels(0.63f, 0.63f, 0.31f, 0.5f, 0.42f, 0.42f, 1);
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xFF;
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
    }
    if (At<unsigned char>(0x8C2))
        return;
    At<unsigned char>(0x8C2) = 0xFF;
    float vol = params.m_volume;
    {
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        params.m_x += (float)(unsigned)m_randA * g_breakerRandScale * kRandScale * 4.0f - 2.0f;
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        params.m_vy += (float)(unsigned)m_randA * g_breakerRandScale * kRandScale * 4.0f - 2.0f;
        params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
        params.m_20 = Jitter(g_k3A69B4) * vol;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(g_k3A69B4) * At<float>(0x7B8);
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(0.63f, 0.63f, 0.31f, 0.5f, 0.42f, 0.42f, 1);
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xFF;
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
        }
    }
    {
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        params.m_x += (float)(unsigned)m_randA * g_breakerRandScale * kRandScale * 4.0f - 2.0f;
        m_randA = (m_randA << 16) + (m_randA >> 16);
        m_randA += m_randB;
        m_randB += m_randA;
        params.m_vy += (float)(unsigned)m_randA * g_breakerRandScale * kRandScale * 4.0f - 2.0f;
        params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
        params.m_20 = Jitter(g_k3A69B4) * vol;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(g_k3A69B4) * At<float>(0x7C0);
        voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->SetMixLevels(0.63f, 0.63f, 0.31f, 0.5f, 0.42f, 0.42f, 1);
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xFF;
            *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
        }
    }
}

static const CgsID kRockIdA[17] = {
    0x557852A3504B0A00ui64, 0x557852A3504B0A00ui64,
    0x557852A3504B0A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x557852A3504B0A00ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x557852A3504B0A00ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CD20
static const CgsID kRockIdB[17] = {
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0x0000000000000000ui64, 0x941C524F385610A6ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0x0000000000000000ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64,
};   // 0x0039CC98
static const CgsID kRockIdC[17] = {
    0x537E906654C18AA6ui64, 0x5941A311061CF700ui64,
    0x0000000000000000ui64, 0x5941A311061CF700ui64,
    0x5941A311061CF700ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x5941A311061CF700ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x5941A311061CF700ui64, 0x5941A311061CF700ui64,
    0x5941A311061CF700ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0x5941A311061CF700ui64,
};   // 0x0039CF40
static const CgsID kRockIdD[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x5B568999817AD900ui64,
    0x5B568999817AD900ui64, 0x5B568999817AD900ui64,
    0x0000000000000000ui64, 0x5B568999817AD900ui64,
    0x941C524F385610A6ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0xA04E303B8D1D0A00ui64,
    0xA04E303B8D1D0A00ui64, 0xA04E303B8D1D0A00ui64,
    0x5B568999817AD900ui64,
};   // 0x0039CFC8
static const CgsID kRockIdE[17] = {
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0x0000000000000000ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0x941C524F385610A6ui64,
    0xCFC16BCBACFD55A6ui64, 0x9643AE7D4DB8A626ui64,
    0x5B568999817AD900ui64, 0x5B568999817AD900ui64,
    0x5B568999817AD900ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64, 0xCFC16BCBACFD55A6ui64,
    0xCFC16BCBACFD55A6ui64,
};   // 0x0039CC10
static const CgsID kRockIdF[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x767167278D650A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x767167278D650A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CE30
static const CgsID kRockIdG[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CEB8
static const CgsID kRockIdH[17] = {
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0xCFC16CD7C5E60A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0xCFC16CD7C5E60A00ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64,
};   // 0x0039CDA8

// FUNCTION: 0x0014ddf0 (NONMATCHING the 64-bit id switch tree, the eight table cases (tables 0x39CC10..0x39D050 as kRockId*), params ctor/pos copy, Jitter, cone loop and Play match in shape; differs: car arrives in EBP in the game (EDI ours), FindSound (stand-in, id=EBX in the game) is called with id on the stack in ours, the ctor stores are ordered differently (game: stores FLT_MIN/zero early with xmm1/xmm2/xmm3, bl-zero byte stores) and the comiss operand order; tried: first attempt only)
// Starts the rock-slide / crash scrape cue of the car's body-part sound record: its 64-bit sound-class id
// picks the id table (indexed by the state byte +0x8C1) and the fade window (+0x730..+0x7AC) that gives the
// volume (this=EAX, car on the stack, t=XMM0, ret 4). Plays at the car, jittered pitch; in a replay only where a
// local racer's listener faces the car, farther and quieter.
void CTrackAudio::Func_14DDF0(CCarEntity *car, float t)
{
    char *rec = *(char **)(*(char **)(*(char **)(*(char **)((char *)car + 0x2B0) + 0xCC4) + 0x1024) + 8)
              + *(short *)((char *)car + 0x2B8) * 0x50;
    unsigned __int64 key = *(unsigned __int64 *)rec;
    if (3.0f > t)
        return;
    if (At<unsigned char>(0x8CA))
        return;
    CSoundParams params;
    CgsID id;
    float volume = -1.0f;
    At<unsigned char>(0x8CA) = 4;
    CVec4 *pos = &car->m_matrix->row[3];
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    switch (key) {
    case 0x55784E69E8000000ui64:
        id = kRockIdA[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x754)) / (At<float>(0x750) - At<float>(0x754));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x758) - At<float>(0x75C)) * frac + At<float>(0x75C);
        }
        break;
    case 0x537E8FD3B1000000ui64:
        id = kRockIdB[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x734)) / (At<float>(0x730) - At<float>(0x734));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x738) - At<float>(0x73C)) * frac + At<float>(0x73C);
        }
        break;
    case 0x5970064FC9FA8000ui64:
        id = kRockIdC[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x784)) / (At<float>(0x780) - At<float>(0x784));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x788) - At<float>(0x78C)) * frac + At<float>(0x78C);
        }
        break;
    case 0x5B568999817A5C00ui64:
        id = kRockIdD[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x794)) / (At<float>(0x790) - At<float>(0x794));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x798) - At<float>(0x79C)) * frac + At<float>(0x79C);
        }
        break;
    case 0x5BBA30EB90C68000ui64:
        id = kRockIdE[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x744)) / (At<float>(0x740) - At<float>(0x744));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x748) - At<float>(0x74C)) * frac + At<float>(0x74C);
        }
        break;
    case 0x8FB24F74B8000000ui64:
        id = kRockIdH[(signed char)At<char>(0x8C1)];
        if (At<float>(0x7A4) >= t)
            return;
        {
            float frac = (t - At<float>(0x7A4)) / (At<float>(0x7A0) - At<float>(0x7A4));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x7A8) - At<float>(0x7AC)) * frac + At<float>(0x7AC);
        }
        break;
    case 0x76716724D9535000ui64:
        id = kRockIdG[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x774)) / (At<float>(0x770) - At<float>(0x774));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x778) - At<float>(0x77C)) * frac + At<float>(0x77C);
        }
        break;
    case 0x76716724D92C4000ui64:
        id = kRockIdF[(signed char)At<char>(0x8C1)];
        {
            float frac = (t - At<float>(0x764)) / (At<float>(0x760) - At<float>(0x764));
            frac = ClampF(frac, 0.0f, 1.0f);
            volume = (At<float>(0x768) - At<float>(0x76C)) * frac + At<float>(0x76C);
        }
        break;
    }
    params.m_volume = volume;
    params.m_20 = 1.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 1);
    if (!params.m_sound)
        return;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * Jitter(g_k3A69C4);
    params.m_priority = 3;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, &car->m_matrix->row[3], g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 50.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014eea0 (NONMATCHING only the reload: the game keeps params.m_sound in its stack slot and reloads it after the Jitter call, ours also copies it into EBP and reads the sample rate through that (same open problem as 0x14ECB0/0x14FC80); everything else, incl. the ctor stores, clamp, random step, cone loop and shared Play call, matches; tried: one expression, Jitter*pitch in a local; sv27_06: diff confirmed as only that reload, harness listing labels this block 0x14DDF0; untried idea: compute the frequency in an inline CSoundParams helper reading m_sound through `this` (an indirect read Jitter's stores would kill); best score 33)
// Starts the one-shot cue at `pos` (this=ECX, pos=EAX, t=XMM0) once its window (m_6A0..m_6A4) has opened and
// the retrigger counter m_8C8 is clear; picks the next retrigger delay (20..39) from the generator.
void CTrackAudio::Func_14EEA0(const CVec4 *pos, float t)
{
    if (At<float>(0x6A0) > t)
        return;
    if (At<unsigned char>(0x8C8))
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    unsigned delay = (unsigned)m_randA % 20;
    float frac = (t - At<float>(0x6A0)) / (At<float>(0x6A4) - At<float>(0x6A0));
    At<unsigned char>(0x8C8) = (unsigned char)(delay + 20);
    frac = ClampF(frac, 0.0f, 1.0f);
    float volume = (At<float>(0x6AC) - At<float>(0x6A8)) * frac + At<float>(0x6A8);
    float pitch = (At<float>(0x6B4) - At<float>(0x6B0)) * frac + At<float>(0x6B0);
    CSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_20 = 1.0f;
    if (At<bool>(0x8DF))
        volume = volume * 2.0f;
    params.m_volume = volume;
    static const CgsID kSoundId = 0x7DFA26669FBC1200ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    float rateScale = Jitter(g_k3A69C4) * pitch;
    params.m_frequency = rateScale * (float)params.m_sound->m_data->m_sampleRate;
    params.m_priority = 3;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++)
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        if (!inCone)
            return;
        params.m_maxDistance = 150.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 50.0f;
    }
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014eb00 ?Func_14EB00@CTrackAudio@@QAEXPBUCVec4@@M@Z (NONMATCHING)
// Same x87 spill problem as 0x14ECB0: the game stores the x87 pitch to a stack slot before the out-of-line
// ctor and reloads params.m_sound from its slot after Jitter (ours keeps pitch in ST0 and the sound in EDI, so
// frame offsets and the Jitter*pitch order differ); convention, constants, calls and tails line up;
// tried: plain, volatile pitch.
// Like Func_14ECB0 for the cue whose time window is at +0x5E0 (pos=EDX, t=XMM0): volume and pitch fade
// across the window; in a replay it is louder and reaches farther (no listener-cone test).
void CTrackAudio::Func_14EB00(const CVec4 *pos, float t)
{
    if (At<bool>(0x8DF) || At<float>(0x5E0) > t || At<bool>(0x8C3))
        return;
    float frac = (t - At<float>(0x5E0)) / (At<float>(0x5E4) - At<float>(0x5E0));
    At<unsigned char>(0x8C3) = 4;
    frac = ClampF(frac, 0.0f, 1.0f);
    float pitch = (At<float>(0x5F4) - At<float>(0x5F0)) * frac + At<float>(0x5F0);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x5EC) - At<float>(0x5E8)) * frac + At<float>(0x5E8);
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x5950A10FD8618A40ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = Jitter(g_k3A69C4) * pitch * (float)params.m_sound->m_data->m_sampleRate;
    params.m_priority = 3;
    if (g_race.IsShowingReplay()) {
        params.m_maxDistance = 105.0f;
        params.m_volume = params.m_volume * g_k39CC00;
        g_soundMgr.m_player.Play(&params);
        return;
    }
    params.m_maxDistance = 35.0f;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014ecb0 (NONMATCHING sv83: replay with nobody in the cone now returns without playing, as the game's jle/je to the epilogue; best score 59; untested: #define SOUNDCORE_FINDBANK_NOGL in the driver (FindBankSound stand-in then calls harness/audio/audio_015.findbank.nogl.cpp, like the real 0x244A20 call) to make the pitch spill; the game stores the x87 pitch ((m60C-m608)*t+m608) to a stack slot before the out-of-line CSoundParams ctor call; ours keeps it in ST0 across our helper (LTCG knows the helper leaves x87 alone) and so the Jitter/rate multiplies are ordered differently; convention (this=EAX, pos=EBX, t=XMM0) and the replay loop now match; tried: inline_depth(0) (breaks At<> inlining), /d2:-inlT 45-60, noinline ctor helper, found = found || call, call from a noinline CVec-free helper)
// Starts the one-shot track sound (the 0x3B16A8 pitch-shifted cue) at `pos` when its time window
// (m_5F8..m_5FC) holds `t`: volume and pitch are interpolated across the window. In a replay
// it is louder and reaches farther when a local racer's listener faces the position.
void CTrackAudio::Func_14ECB0(const CVec4 *pos, float t)
{
    if (At<bool>(0x8DF) || At<float>(0x5F8) > t || At<bool>(0x8C4))
        return;
    float frac = (t - At<float>(0x5F8)) / (At<float>(0x5FC) - At<float>(0x5F8));
    At<unsigned char>(0x8C4) = 7;
    frac = ClampF(frac, 0.0f, 1.0f);
    float pitch = (At<float>(0x60C) - At<float>(0x608)) * frac + At<float>(0x608);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x604) - At<float>(0x600)) * frac + At<float>(0x600);
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x5950A10FD8889A40ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = Jitter(g_k3A69C4) * pitch * (float)params.m_sound->m_data->m_sampleRate;
    params.m_priority = 3;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++) {
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        }
        if (inCone) {
            params.m_maxDistance = 105.0f;
            params.m_volume = params.m_volume * g_k39CC00;
            g_soundMgr.m_player.Play(&params);
        }
        return;
    }
    params.m_maxDistance = 35.0f;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014fc80 (NONMATCHING esc43: convention this=EAX, pos=EBX as in the game (cone flag scoped inside the replay block keeps 0x14FC30's MATCH); sv38: replay with no listener in the cone returns without playing, as the game's jle/je to the epilogue; left: the game stores the x87 pitch to a stack slot before the ctor and reloads params.m_sound after Jitter, ours keeps pitch in ST0 across the calls and m_sound in EDI; tried: helper ctor, direct inline ctor, /d2:-inlT50 and 30, ClampF; suspect: the real FindBankSound 0x1C99D0 calls non-LTCG code 0x244A20 so the caller must empty the x87 stack, our soundcore stand-in only calls a /GL function pointer: make it call a .nogl.cpp helper - the extern "C" decl must be at file scope, untested; best score 43)
// Like Func_14ECB0 for the cue whose time window is at +0x610: fades its volume and pitch across the window
// and starts the one-shot sound (this=EAX, pos=EBX, t=XMM0).
void CTrackAudio::Func_14FC80(const CVec4 *pos, float t)
{
    if (At<bool>(0x8DF) || At<float>(0x610) > t || At<bool>(0x8C3))
        return;
    float frac = (t - At<float>(0x610)) / (At<float>(0x614) - At<float>(0x610));
    At<unsigned char>(0x8C3) = 4;
    frac = ClampF(frac, 0.0f, 1.0f);
    float pitch = (At<float>(0x624) - At<float>(0x620)) * frac + At<float>(0x620);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x61C) - At<float>(0x618)) * frac + At<float>(0x618);
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x5950A10FD86F3640ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = Jitter(g_k3A69C4) * pitch * (float)params.m_sound->m_data->m_sampleRate;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++) {
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        }
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 40.0f;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

// FUNCTION: 0x0014fe60 (NONMATCHING esc43: convention this=EAX, pos=EBX as in the game (cone flag scoped inside the replay block keeps 0x14FC30's MATCH); sv62: replay with no listener in the cone now returns without playing, as the game's jle/je to the epilogue (same as 0x14FC80, score-neutral but the game's behaviour); left: the game stores the x87 pitch to a stack slot before the out-of-line ctor and reloads params.m_sound after Jitter, ours keeps pitch on the x87 stack and m_sound in EDI; tried: helper ctor, direct inline ctor, /d2:-inlT50 and 30, ClampF; suspect: the real FindBankSound 0x1C99D0 calls non-LTCG 0x244A20, our soundcore stand-in only calls a /GL function pointer: make it call a .nogl.cpp helper; best score 43)
// Like Func_14ECB0 for the cue whose time window is at +0x628: fades its volume and pitch across the window
// and starts the one-shot sound (this=EAX, pos=EBX, t=XMM0).
void CTrackAudio::Func_14FE60(const CVec4 *pos, float t)
{
    if (At<bool>(0x8DF) || At<float>(0x628) > t || At<bool>(0x8C4))
        return;
    float frac = (t - At<float>(0x628)) / (At<float>(0x62C) - At<float>(0x628));
    At<unsigned char>(0x8C4) = 7;
    frac = ClampF(frac, 0.0f, 1.0f);
    float pitch = (At<float>(0x63C) - At<float>(0x638)) * frac + At<float>(0x638);
    CgsSoundParams params;
    params.m_x = pos->x;
    params.m_y = pos->y;
    params.m_z = pos->z;
    params.m_volume = (At<float>(0x634) - At<float>(0x630)) * frac + At<float>(0x630);
    params.m_20 = 1.0f;
    static const CgsID kSoundId = 0x5950A10FD8964640ui64;
    params.m_sound = FindBankSound(&kSoundId, At<void *>(0x880), 1);
    params.m_frequency = Jitter(g_k3A69C4) * pitch * (float)params.m_sound->m_data->m_sampleRate;
    if (g_race.IsShowingReplay()) {
        bool inCone = false;
        for (int i = 0; i < g_numLocalRacers; i++) {
            inCone = inCone || Func_1518F0(i, pos, g_trackAudioConeCos);
        }
        if (!inCone)
            return;
        params.m_maxDistance = 120.0f;
        params.m_volume = params.m_volume * g_k39CC00;
    } else {
        params.m_maxDistance = 40.0f;
    }
    params.m_priority = 3;
    g_soundMgr.m_player.Play(&params);
}

extern unsigned g_audio3EC404;          // 0x003EC404 (12: one in this many alarm picks starts the loop)
extern float g_audio3EC408;             // 0x003EC408 (volume of the alarm loop)

// FUNCTION: 0x00151990 (harness MATCH since esc35 escape fix; old note: only scheduling of the velocity copy: the game loads g_audio3EC408 and pushes it between the velocity stores (EAX/push interleaved) while ours loads it after all three stores; racer addressing, convention, calls match (reading pos through a `const CVec3f *pp = &racer->m_pos` pointer makes the induction pointer racer+0x48 like the game: try it on 0x151B70/0x151D30); tried: z-first, active-first, CVec3f copy, pointer-walk racer, pp pointer)
// Keeps the car-alarm loop voice (+0x868): when a local racer's car is flagged it picks (additive
// generator, one in g_audio3EC404) whether to start it, then moves and fades it with the car's
// velocity; stops it when no local racer is flagged (this=ESI).
void CTrackAudio::Func_151990()
{
    if (At<bool>(0x8DA))
        return;
    int flagged = 0;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        const CVec3f *pp = &racer->m_pos;
        CVec3f pos;
        pos.x = pp->x;
        pos.y = pp->y;
        pos.z = pp->z;
        bool on = racer->m_18FA;
        if (on)
            flagged++;
        if (!At<CVoice *>(0x868)) {
            if (on) {
                m_randA = (m_randA << 16) + (m_randA >> 16);
                m_randA += m_randB;
                m_randB += m_randA;
                if ((unsigned)m_randA % g_audio3EC404 == 0) {
                    float startTime;
                    Func_1509F0(&pos, m_alarmSoundB, g_audio3EC408, (CSoundParams *)&At<char>(0x7E8),
                                (CVoice **)&At<char>(0x868), &startTime);
                    At<signed char>(0x8D3) = (signed char)i;
                    At<bool>(0x8D6) = true;
                } else {
                    At<bool>(0x8DA) = true;
                }
            }
        } else if (on && At<signed char>(0x8D3) == i) {
            CVec4 vel;
            vel = racer->m_info->m_vel;
            At<float>(0x7F4) = vel.x;
            At<float>(0x7F8) = vel.y;
            At<float>(0x7FC) = vel.z;
            ((CSoundParams *)&At<char>(0x7E8))->UpdateFade(&pos, (CVoice **)&At<char>(0x868), g_worldTime, 1.0f, g_audio3EC408);
        }
    }
    if (!flagged)
        ReleaseVoice(At<CSfxVoice *>(0x868));
}

// FUNCTION: 0x0014c4e0
// Picks the vehicle-audio set index (+0x8C1, this=EBX) from the race's track/mode id: each set has
// a "_v1" and a "_v2" name (us_, eu_ and AS_ regions).
void CTrackAudio::Func_14C4E0()
{
    CgsID id = *(CgsID *)&g_raceState.f0c;
    if (id == CgsIDFromString("us_c1_v1") || id == CgsIDFromString("us_c1_v2")) {
        At<unsigned char>(0x8C1) = 0;
        return;
    }
    if (id == CgsIDFromString("us_c2_v1") || id == CgsIDFromString("us_c2_v2")) {
        At<unsigned char>(0x8C1) = 1;
        return;
    }
    if (id == CgsIDFromString("us_c3_v1") || id == CgsIDFromString("us_c3_v2")) {
        At<unsigned char>(0x8C1) = 2;
        return;
    }
    if (id == CgsIDFromString("us_m1_v1") || id == CgsIDFromString("us_m1_v2")) {
        At<unsigned char>(0x8C1) = 10;
        return;
    }
    if (id == CgsIDFromString("us_m2_v1") || id == CgsIDFromString("us_m2_v2")) {
        At<unsigned char>(0x8C1) = 11;
        return;
    }
    if (id == CgsIDFromString("us_p1_v1") || id == CgsIDFromString("us_p1_v2")) {
        At<unsigned char>(0x8C1) = 12;
        return;
    }
    if (id == CgsIDFromString("eu_c1_v1") || id == CgsIDFromString("eu_c1_v2")) {
        At<unsigned char>(0x8C1) = 3;
        return;
    }
    if (id == CgsIDFromString("eu_c2_v1") || id == CgsIDFromString("eu_c2_v2")) {
        At<unsigned char>(0x8C1) = 4;
        return;
    }
    if (id == CgsIDFromString("eu_c3_v1") || id == CgsIDFromString("eu_c3_v2")) {
        At<unsigned char>(0x8C1) = 5;
        return;
    }
    if (id == CgsIDFromString("eu_c4_v1") || id == CgsIDFromString("eu_c4_v2")) {
        At<unsigned char>(0x8C1) = 6;
        return;
    }
    if (id == CgsIDFromString("eu_m1_v1") || id == CgsIDFromString("eu_m1_v2")) {
        At<unsigned char>(0x8C1) = 13;
        return;
    }
    if (id == CgsIDFromString("eu_m2_v1") || id == CgsIDFromString("eu_m2_v2")) {
        At<unsigned char>(0x8C1) = 14;
        return;
    }
    if (id == CgsIDFromString("eu_p1_v1") || id == CgsIDFromString("eu_p1_v2")) {
        At<unsigned char>(0x8C1) = 15;
        return;
    }
    if (id == CgsIDFromString("AS_c1_v1") || id == CgsIDFromString("AS_c1_v2")) {
        At<unsigned char>(0x8C1) = 7;
        return;
    }
    if (id == CgsIDFromString("AS_c2_v1") || id == CgsIDFromString("AS_c2_v2")) {
        At<unsigned char>(0x8C1) = 8;
        return;
    }
    if (id == CgsIDFromString("AS_c3_v1") || id == CgsIDFromString("AS_c3_v2")) {
        At<unsigned char>(0x8C1) = 9;
        return;
    }
    if (id == CgsIDFromString("AS_m1_v1") || id == CgsIDFromString("AS_m1_v2")) {
        At<unsigned char>(0x8C1) = 16;
        return;
    }
}

// FUNCTION: 0x00150670 (NONMATCHING the game builds the CSoundParams twice (Play path and SetParams path, ctor stores duplicated per path) in one shared 0x50 frame and strength-reduces the racer loop on racer+0x2440 (ebx-0xb46 flag, ebx-0x2400 pos); ours with two locals takes a 0x9c frame, with one local hoists the ctor above the branches (shorter) and bases on racer+0x40; tried: 2 locals, 1 local at loop top / before voice test, car pointer before flag test, Play/SetParams stand-ins non-escaping)
// Rumble/scrape loop of the local racers' cars (this on the stack, ret 4): while a flagged racer's
// car record shows no active emitter the loop voice (+0x864) is started, ramped up to its ceiling
// (+0x7D8) and then follows the car; otherwise it ramps down and is stopped. Stops it when no local
// racer is flagged.
void CTrackAudio::Func_150670()
{
    CONV_STACK_THIS();
    if (At<unsigned char>(0x8DF))
        return;
    int flagged = 0;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacerTrack *racer = (CRacerTrack *)&g_raceState.racerPool[i];
        char *car = (char *)racer->m_info;
        if (!racer->m_18FA)
            continue;
        flagged++;
        bool quiet = true;
        if (*(unsigned char *)(car + 0x212))
            quiet = false;
        if (*(unsigned char *)(car + 0x8D3))
            quiet = false;
        if (*(unsigned char *)(car + 0x993))
            quiet = false;
        if (*(unsigned char *)(car + 0xA53))
            quiet = false;
        if (*(unsigned char *)(car + 0xB13))
            quiet = false;
        CSoundParams params;
        if (!At<CVoice *>(0x864)) {
            if (quiet) {
                At<float>(0x7CC) = 0.0f;
                params.m_x = racer->m_pos.x;
                params.m_y = racer->m_pos.y;
                params.m_z = racer->m_pos.z;
                params.m_sound = At<CSound *>(0x854);
                params.m_volume = 0.0f;
                params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
                params.m_priority = 3;
                params.m_looped = true;
                CVoice *voice = g_soundMgr.m_player.Play(&params);
                At<CVoice *>(0x864) = voice;
                if (!voice)
                    return;
                At<bool>(0x8D9) = false;
                At<int>(0x7D4) = voice->m_id;
                At<signed char>(0x8D1) = (signed char)i;
            }
        } else if (At<signed char>(0x8D1) == i) {
            if (quiet) {
                float level;
                if (!At<bool>(0x8D9))
                    level = At<float>(0x7DC) + At<float>(0x7CC);
                else
                    level = At<float>(0x7E0) * At<float>(0x7CC);
                At<float>(0x7CC) = level;
                if (level > At<float>(0x7D8)) {
                    At<bool>(0x8D9) = true;
                    At<float>(0x7CC) = At<float>(0x7D8);
                }
            } else {
                float level = At<float>(0x7CC) - At<float>(0x7E4);
                At<float>(0x7CC) = level;
                At<bool>(0x8D9) = false;
                if (0.0f > level) {
                    StopVoice864();
                    continue;
                }
            }
            params.m_x = racer->m_pos.x;
            params.m_y = racer->m_pos.y;
            params.m_z = racer->m_pos.z;
            params.m_volume = At<float>(0x7CC);
            At<CVoice *>(0x864)->SetParams(&params);
        }
    }
    if (!flagged) {
        // StopVoice864, expanded here in the game (the loop's stop calls it out of line).
        CSfxVoice *voice = (CSfxVoice *)At<CVoice *>(0x864);
        if (voice) {
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            At<CVoice *>(0x864) = 0;
        }
    }
}

// ---- MVP draft (round 23): the track audio load step, polled by CAudioGame::Func_13EA20 state 9. ----
#include "audio/ambientaudio.h"
extern bool g_752D80;                       // 0x00752D80
extern const char *g_trkPropGroup3EC388;    // 0x003EC388 "Sound/Prop/Cone/"
extern const char *g_trkPropGroup3EC38C;    // 0x003EC38C "Sound/Prop/Card Box/"
extern const char *g_trkPropGroup3EC390;    // 0x003EC390 "Sound/Prop/Metal Box/"
extern const char *g_trkPropGroup3EC394;    // 0x003EC394 "Sound/Prop/Woodbox/"
extern const char *g_trkPropGroup3EC398;    // 0x003EC398 "Sound/Prop/Signpost/"
extern const char *g_trkPropGroup3EC39C;    // 0x003EC39C "Sound/Prop/Barrier/"
extern const char *g_trkPropGroup3EC3A0;    // 0x003EC3A0 "Sound/Prop/Metal Barrier/"
extern const char *g_trkStreamName3EC3C8;   // 0x003EC3C8 "crash3.rws"
extern const CgsID kTrkAlarmId39CB30;       // 0x0039CB30 (generic bank: +0x84C, the second car alarm)
extern const CgsID kTrkSoundId39CB48;       // 0x0039CB48 (track bank -> +0x844)
extern const CgsID kTrkSoundId39CB40;       // 0x0039CB40 (track bank -> +0x848)
extern const CgsID kTrkSoundId39CB50;       // 0x0039CB50 (track bank -> +0x858)
extern const CgsID kTrkSoundId39CB60;       // 0x0039CB60 (track bank -> +0x85C)
extern const CgsID kTrkLoopId39CB80;        // 0x0039CB80 (track bank, looped -> +0x854, the scrape loop)

// The game-mode rules object's type queries, slots 36/37 (the same view as C_vt_003AD188.cpp's).
class CTrkModeTypes
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual int  GetType();             // slot 36 (+0x90)
    virtual int  GetSubType();          // slot 37 (+0x94)
};

// The inlined voice stop of 0x14B600 (same shape as StopVoice864).
static void TrkStopSfxVoice(CSfxVoice *v)
{
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
    }
}

// FUNCTION: 0x0014b600 Func_14B600 (NONMATCHING the game keeps zero in EBX for the whole function (xor ebx,ebx at entry, cmp eax,ebx / mov [..],bl) where ours tests with test/imm 0 and uses EBX for cfg; frame 0x14c vs 0x110 (ours keeps the 7 group descriptors in a local array, the game builds them on the stack and the loop is not rolled over g_valueDB); tried: CONV_STACK_THIS, unrolled 28 UnregisterValue)
// The track audio load step (g_trackAudio, polled until it returns true). State (+0x00) 1/0x17/0x18 loads
// the prop bank into +0x880 ("sound\crashmod.awd" in a replay, else MakeSoundPath("g_crsh04")), registers the
// prop impulse/volume values from "Sound/Tracks/<track>.cfg", finds the track sounds, resets the voices,
// the six loops and the crash stream (+0x884, "tracks\crash%d.rws"); state 2 opens the road-rage/crash-mode
// stream (+0x888) for mode type 6 or sub-type 3..5; state 3 waits for it. Other states return true.
bool CAudioGame1150::Func_14B600()
{
    CONV_STACK_THIS();
    CTrackAudio *t = (CTrackAudio *)this;
    switch (Fld<int>(this, 0)) {
    case 1:
    case 0x17:
    case 0x18: {
        if (!t->m_bank) {
            if (!Fld<bool>(this, 0x8E1)) {
                if (g_race.IsShowingReplay()) {
                    strcpy(&Fld<char>(this, 0x2D0), "sound\\crashmod.awd");
                } else {
                    char path[0x100];
                    MakeSoundPath("g_crsh04", "sound\\", ".awd", path, 2);
                    strcpy(&Fld<char>(this, 0x2D0), path);
                }
            }
            t->m_bank = g_soundMgr.m_banks.Load(&Fld<char>(this, 0x2D0), 1, 0x2000);
            if (!t->m_bank) {
                Fld<bool>(this, 0x8E1) = true;
                return false;
            }
            Fld<bool>(this, 0x8E1) = false;
        }
        if (Fld<bool>(this, 0x8D8)) {
            // The game unrolls the 28 unregisters (max/min impulse and volume of the seven prop groups).
#define TRK_UNREG(off) UnregisterValue(&Fld<float>(this, off))
            TRK_UNREG(0x1B4); TRK_UNREG(0x1B0); TRK_UNREG(0x1BC); TRK_UNREG(0x1B8);
            TRK_UNREG(0x1CC); TRK_UNREG(0x1C8); TRK_UNREG(0x1D4); TRK_UNREG(0x1D0);
            TRK_UNREG(0x1E4); TRK_UNREG(0x1E0); TRK_UNREG(0x1EC); TRK_UNREG(0x1E8);
            TRK_UNREG(0x1FC); TRK_UNREG(0x1F8); TRK_UNREG(0x204); TRK_UNREG(0x200);
            TRK_UNREG(0x214); TRK_UNREG(0x210); TRK_UNREG(0x21C); TRK_UNREG(0x218);
            TRK_UNREG(0x22C); TRK_UNREG(0x228); TRK_UNREG(0x234); TRK_UNREG(0x230);
            TRK_UNREG(0x244); TRK_UNREG(0x240); TRK_UNREG(0x24C); TRK_UNREG(0x248);
#undef TRK_UNREG
            Fld<bool>(this, 0x8D8) = false;
        }
        char track[0x10];
        CgsIDToTrimmedString(*(const CgsID *)&g_raceState.f0c, track);
        char *cfg = &Fld<char>(this, 0x470);
        sprintf(cfg, "../export/ValueDB/Sound/Tracks/%s.cfg", track);
        // Group order of the game: Cone, Card Box, Metal Box, Woodbox, Signpost, Barrier, Metal Barrier;
        // per group Max/Min Impulse then Max/Min Volume.
        struct Group { const char *const *name; int base; };
        const Group groups[7] = {
            { &g_trkPropGroup3EC388, 0x1B0 }, { &g_trkPropGroup3EC38C, 0x240 }, { &g_trkPropGroup3EC390, 0x1E0 },
            { &g_trkPropGroup3EC394, 0x1C8 }, { &g_trkPropGroup3EC398, 0x228 }, { &g_trkPropGroup3EC39C, 0x1F8 },
            { &g_trkPropGroup3EC3A0, 0x210 },
        };
        for (int g = 0; g < 7; g++) {
            const char *grp = *groups[g].name;
            int b = groups[g].base;
            g_valueDB->m_registry.RegisterFloat("Max Impulse", grp, &Fld<float>(this, b + 4), cfg, 0.0f, 0.0f, 0, 0);
            g_valueDB->m_registry.RegisterFloat("Min Impulse", grp, &Fld<float>(this, b + 0), cfg, 0.0f, 0.0f, 0, 0);
            g_valueDB->m_registry.RegisterFloat("Max Volume", grp, &Fld<float>(this, b + 0xC), cfg, 0.0f, 0.0f, 0, 0);
            g_valueDB->m_registry.RegisterFloat("Min Volume", grp, &Fld<float>(this, b + 8), cfg, 0.0f, 0.0f, 0, 0);
        }
        Fld<bool>(this, 0x8D8) = true;
        t->Func_14C4E0();
        // The alarm picker's generator seed (the game stores two seeds; the second wins).
        Fld<int>(this, 0x524) = 0x02B9D6F8;
        Fld<int>(this, 0x520) = (int)0xFD462907;
        Fld<int>(this, 0x524) = 0x00024B04;
        Fld<int>(this, 0x520) = (int)0xFFFDB4FB;
        Fld<bool>(this, 0x8C5) = false;
        Fld<float>(this, 0x7C4) = 0.0f;
        Fld<bool>(this, 0x8C6) = false;
        Fld<float>(this, 0x7C8) = 0.0f;
        Fld<bool>(this, 0x8C7) = false;
        Fld<bool>(this, 0x8CB) = false;
        Fld<bool>(this, 0x8CC) = false;
        Fld<bool>(this, 0x8CD) = false;
        Fld<bool>(this, 0x8C3) = false;
        Fld<bool>(this, 0x8C4) = false;
        Fld<bool>(this, 0x8CE) = false;
        Fld<bool>(this, 0x8CF) = false;
        Fld<bool>(this, 0x8C2) = false;
        Fld<bool>(this, 0x8CA) = false;
        Fld<int>(this, 0x514) = 0;
        Fld<int>(this, 0x518) = 0;
        Fld<CSound *>(this, 0x84C) = g_soundMgr.m_banks.FindSound(&kTrkAlarmId39CB30, 0);
        Fld<CSound *>(this, 0x844) = FindBankSound(&kTrkSoundId39CB48, t->m_bank, 0);
        Fld<CSound *>(this, 0x848) = FindBankSound(&kTrkSoundId39CB40, t->m_bank, 0);
        Fld<CSound *>(this, 0x858) = FindBankSound(&kTrkSoundId39CB50, t->m_bank, 0);
        Fld<CSound *>(this, 0x85C) = FindBankSound(&kTrkSoundId39CB60, t->m_bank, 0);
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x868));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x860));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x870));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x86C));
        CVoice *v874 = Fld<CVoice *>(this, 0x874);
        if (v874 && v874->m_id == Fld<int>(this, 0x8AC) && v874->IsPlaying())
            Fld<CVoice *>(this, 0x874)->Stop();
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x878));
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x87C));
        Fld<int>(this, 0x874) = 0;
        Fld<int>(this, 0x868) = 0;
        Fld<int>(this, 0x860) = 0;
        Fld<int>(this, 0x870) = 0;
        Fld<int>(this, 0x86C) = 0;
        Fld<int>(this, 0x878) = 0;
        Fld<int>(this, 0x87C) = 0;
        Fld<bool>(this, 0x8D6) = false;
        Fld<bool>(this, 0x8D7) = false;
        for (int i = 0; i < 6; i++)
            ((CAmbientAudio *)&t->m_loops[i])->Reset();
        Fld<CSound *>(this, 0x854) = FindBankSound(&kTrkLoopId39CB80, t->m_bank, 1);
        TrkStopSfxVoice(Fld<CSfxVoice *>(this, 0x864));
        Fld<int>(this, 0x864) = 0;
        if (!g_752D80) {
            if (g_raceState.numLocal == 1) {
                CStreamVoice *s = Fld<CStreamVoice *>(this, 0x884);
                if (!s)
                    Fld<CStreamVoice *>(this, 0x884) = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
                else
                    s->Func_1CB900b();
                unsigned char c = Fld<unsigned char>(this, 0x890);
                Fld<unsigned char>(this, 0x890) = c + 1;
                sprintf(&Fld<char>(this, 0x4B0), "tracks\\crash%d.rws", c % 20 + 1);
                Fld<bool>(this, 0x8DE) = false;
                Fld<bool>(this, 0x8DD) = false;
            }
        } else {
            Fld<int>(this, 0x884) = 0;
        }
        Fld<bool>(this, 0x8DC) = false;
        Fld<bool>(this, 0x8DB) = false;
        Fld<bool>(this, 0x8E2) = false;
        Fld<bool>(this, 0x8E3) = false;
        Fld<bool>(this, 0x93E) = false;
        Fld<bool>(this, 0x8DF) = false;
        Fld<unsigned char>(this, 0x890)++;
        Fld<float>(this, 0x894) = g_worldTime;
        Fld<float>(this, 0x898) = 0.0f;
        Fld<float>(this, 0x8E8) = 0.0f;
        Fld<bool>(this, 0x8E4) = false;
        t->m_alarmTick = 0;
        t->m_numAlarms = 0;
        for (int i = 0; i < kMaxCarAlarms; i++) {
            t->m_alarmVoices[i] = 0;
            t->m_alarmCars[i] = 0;
        }
        Fld<int>(this, 0) = 2;
    }
        // fall through
    case 2:
        break;
    case 3:
        goto wait_stream;
    default:
        return true;
    }
    {
        CLink *cur = g_race.current;
        CTrkModeTypes *mode = cur ? (CTrkModeTypes *)cur->mode : 0;
        if (!mode || !(mode->GetType() == 6 || mode->GetSubType() == 3 || mode->GetSubType() == 4 ||
                       mode->GetSubType() == 5)) {
            Fld<int>(this, 0) = 0x17;
            return true;
        }
        CStreamVoice *s = Fld<CStreamVoice *>(this, 0x888);
        if (s) {
            if (s->state != 5 && s->state != 4) {
                s->state = 5;
                RwStreamSetState(s->handle, 1);
            }
            s->m_196 = 0;
            Fld<CStreamVoice *>(this, 0x888)->Func_1CB900b();
        } else {
            Fld<CStreamVoice *>(this, 0x888) = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        }
        t->Func_1513E0(&Fld<char>(this, 0x4E2));
        strcat(&Fld<char>(this, 0x4E2), g_trkStreamName3EC3C8);
        Fld<int>(this, 0) = 3;
    }
wait_stream:
    if (Fld<CStreamVoice *>(this, 0x888)->state != 1 &&
        ((CVoiceList *)&g_soundMgr.m_voicePool)->CountKind1() != 0)
        return false;
    if (!((CFeStreamVoice *)Fld<CStreamVoice *>(this, 0x888))->Open(&Fld<char>(this, 0x4E2), 0, 4, 0))
        return false;
    Fld<bool>(this, 0x8E2) = true;
    Fld<int>(this, 0) = 0x17;
    return true;
}
