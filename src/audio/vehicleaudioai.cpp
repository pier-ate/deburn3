// AI-car engine sound (provisional; config/tu_split.csv tu 394, 0x1357E0-0x135F40, .CRT$XCU
// segment 375; header blocks H1 H2 H3 H5 H4). vtable 0x3AD15C.
// Not attempted yet: Init 0x1357E0, Load 0x135B40, Release 0x135BC0 (they need the shared
// vehicle-audio code of vehicleaudio.cpp and the ValueDB registry).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/conv.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/vehiclesoundpool.h"
#include "audio/soundmgr.h"
#include "core/maths.h"                // ClampF
#include "game/racers.h"
#include "vehicle/carentity.h"
#include "audio/sound3d.h"
#include "core/valuedb.h"
#include <stdio.h>
#include "cg1/cgsid.h"

// The idle loops of an AI car: two layers of the generic bank's idle sound, faded in while the
// car stands still.

// Wheel contact flags (one per wheel, stride 0xC0) and the moving flag of the car (+0x198).
// TODO(merge): fields of vehicle/carentity.h's CCarEntity.
struct CCarIdleView
{
    char  pad000[0x198];
    int   m_moving;                     // +0x198
    char  pad19C[0x8D3 - 0x19C];
    bool  m_wheel0;                     // +0x8D3
    char  pad8D4[0x993 - 0x8D4];
    bool  m_wheel1;                     // +0x993
    char  pad994[0xA53 - 0x994];
    bool  m_wheel2;                     // +0xA53
    char  padA54[0xB13 - 0xA54];
    bool  m_wheel3;                     // +0xB13
};

// The racer fields read here (TODO(merge): game/racers.h).
struct CRacerAudioView
{
    char        pad0000[0x40];
    CVec3f      m_soundPos;             // +0x40
    char        pad004C[0x18FA - 0x4C];
    bool        m_muteAudio;            // +0x18FA (also silences the race timer, audio_004)
    char        pad18FB[0x1920 - 0x18FB];
    int         m_kind;                 // +0x1920 1 = local human
    char        pad1924[0x19BC - 0x1924];
    signed char m_slot;                 // +0x19BC
    char        pad19BD[0x2440 - 0x19BD];
    CCarEntity *m_car;                  // +0x2440
};

// FUNCTION: 0x001357e0
// esc37: convention, homes (this=ESI, bank=EDI) and block layout come from the pinned InitCommon stand-in and the
// nested if/else; esc85: the slot is addressed from the pool base (audio/vehiclesoundpool.h).
// Loads the generic bank, looks up the two idle sounds and takes a free sound slot (this=ECX).
bool CVehicleAudioAI::Init(CgsID id, int c)
{
    if (!m_bank)
        m_bank = g_soundMgr.m_banks.Load("sound\\generic.awd", 0, 0x2000);
    void *bank = m_bank;
    if (bank) {
        CgsID idle = CgsIDFromString("crashescap");
        m_idleSounds[0] = FindBankSound(&idle, bank, 0);
        idle = CgsIDFromString("crashescap");
        m_idleSounds[1] = FindBankSound(&idle, m_bank, 0);
        StopIdle();
        bool ok = InitCommon(id, c);
        if (ok) {
            if (!m_slot) {
                CVehicleSoundPool *pool = VehicleSoundPool();
                CVehicleSoundSlot *slot;
                for (unsigned i = 0; i < 5; i++) {
                    if (!pool->m_slots[i].m_inUse) {
                        pool->m_slots[i].m_inUse = true;
                        slot = &pool->m_slots[i];
                        goto found;
                    }
                }
                slot = 0;
            found:
                m_slot = slot;
            }
            ok = m_slot->Play(0, id, c);
        }
        return ok;
    }
    return false;
}

// FUNCTION: 0x00135c20
// Inline: expanded in Pause and Stop; Init and UpdateIdle (after its asm ClampF) call this copy.
inline void CVehicleAudioAI::StopIdle()
{
    CVoice *voice = m_idleVoices[0];
    if (voice) {
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.5f;
        m_idleVoices[0] = 0;
        m_idleIds[0] = 0;
    }
    voice = m_idleVoices[1];
    if (voice) {
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.5f;
        m_idleVoices[1] = 0;
        m_idleIds[1] = 0;
    }
    m_idleFrames = 0;
}

// FUNCTION: 0x00135900  (NONMATCHING ECX/EDX swapped between the zero register and the temporaries: game zero=ECX, loop ptr/wheels/`4`=EDX/DL, and `or bl,4` scheduled before the fades; tried: numLocal local, hoisted loop pointer, indexed loop, StopIdle call in the tail, flags-first stores, char wheels, voice load before m_idleFrames=0; suspect: regalloc tie from the byte constant 4 wanting DL; esc331: the loop without the `numLocal > 0` guard (identical code, 40). Class: pure ECX/EDX regalloc tie; best score 40; f9c (40 holds): no change from i declared before numLocal, the count read from the global in the loop, a counted-down pointer walk, `0 < numLocal`, `i != numLocal`, the idle test inverted to a goto, ids/voices store order; `m_fadeA = m_fadeB = 0.5f` is 38 with more differing rows (not kept); f42j (f42g's plain-loop rule does not apply, 40 and the same code): `muted = muted || x` with or without the guard, the count local or read from the global, a second flag after the loop, a ternary; `muted |= x` 85, `if (x) muted = true` 78; worse: unsigned i (60), do/while (105), a 2-trip loop over the voices (50), flags first (57-61))
void CVehicleAudioAI::Update(int a)
{
    CRacer *racer = (CRacer *)a;
    bool muted = false;
    UpdateCommon(racer);
    int numLocal = g_raceState.numLocal;
    if (numLocal > 0) {
        for (int i = 0; i < numLocal; i++) {
            if (muted || ((const CRacerAudioView *)&g_raceState.racerPool[i])->m_muteAudio)
                muted = true;
            else
                muted = false;
        }
        if (muted)
            goto stop;
    }
    {
        const CCarIdleView *car = (const CCarIdleView *)g_playerSlots[((const CRacerAudioView *)racer)->m_slot].car;
        int wheels = 0;
        if (car->m_wheel0)
            wheels = 1;
        if (car->m_wheel1)
            wheels++;
        if (car->m_wheel2)
            wheels++;
        if (car->m_wheel3)
            wheels++;
        if (!car->m_moving && !wheels) {
            if (++m_idleFrames < 5)
                return;
            if (!m_idleVoices[0])
                StartIdle();
            else
                UpdateIdle(racer);
            return;
        }
    }
stop:
    {
        CVoice *voice = m_idleVoices[0];
        m_idleFrames = 0;
        if (voice) {
            voice->m_fadeA = 0.5f;
            voice->m_fadeB = 0.5f;
            voice->flags37 |= 4;
            m_idleIds[0] = 0;
            m_idleVoices[0] = 0;
        }
        voice = m_idleVoices[1];
        if (voice) {
            voice->m_fadeA = 0.5f;
            voice->m_fadeB = 0.5f;
            voice->flags37 |= 4;
            m_idleIds[1] = 0;
            m_idleVoices[1] = 0;
        }
    }
    m_idleFrames = 0;
}

// FUNCTION: 0x00135a40
void CVehicleAudioAI::Stop()
{
    Release();
    m_layers.Stop();
    if (m_slot) {
        m_slot->Update();
        if (m_slot)
            m_slot->m_inUse = false;
        m_slot = 0;
    }
    StopIdle();
    g_soundMgr.m_banks.Unload(m_bank);
    m_bank = 0;
}

// FUNCTION: 0x00135ae0
void CVehicleAudioAI::Pause()
{
    StopIdle();
}

// FUNCTION: 0x00135b40
// Picks the tuning block of the car model (the shared vehicle-audio FindConfig) and registers its
// volume with the ValueDB (../Export/ValueDB/VehicleAudioAI/<model>.cfg).
void CVehicleAudioAI::Load(CgsID id)
{
    ((CVehicleAudio *)this)->FindConfig(id);
    if (m_registered) {
        char name[16];
        CgsIDToTrimmedString(id, name);
        sprintf(m_cfgPath, "../Export/ValueDB/VehicleAudioAI/%s.cfg", name);
        g_valueDB->m_registry.RegisterFloat("Car Volume", "VehicleAudioAI", (float *)((char *)m_cfg + 0x24), m_cfgPath, 0.0f, 0.0f, 0, 0);
    }
}

// FUNCTION: 0x00135bc0
// Drops the ValueDB registration of the config block and frees its slot.
void CVehicleAudioAI::Release()
{
    if (m_registered) {
        UnregisterValue((char *)m_cfg + 0x24);
        if (m_registered) {
            ((char *)m_cfg)[0x2c] = 0;
            int numCfgs = g_numVehicleCfgs - 1;
            m_cfg = 0;
            g_numVehicleCfgs = numCfgs;
            m_registered = false;
        }
    }
}

// FUNCTION: 0x00135c80
// Starts both idle layers silent; the second one 2.05 times higher.
void CVehicleAudioAI::StartIdle()
{
    CONV_STACK_THIS();
    CSoundParams params;
    params.m_maxDistance = 35.0f;
    params.m_minDistance = 5.0f;
    params.m_looped = true;
    params.m_volume = 0.0f;
    params.m_sound = m_idleSounds[0];
    params.m_frequency = (float)m_idleSounds[0]->m_data->m_sampleRate;
    params.m_priority = 12;
    m_idleVoices[0] = g_soundMgr.m_player.Play(&params);
    params.m_sound = m_idleSounds[1];
    params.m_frequency = (float)m_idleSounds[1]->m_data->m_sampleRate * 2.05f;
    params.m_priority = 12;
    m_idleVoices[1] = g_soundMgr.m_player.Play(&params);
    if (m_idleVoices[0])
        m_idleIds[0] = m_idleVoices[0]->m_id;
    if (m_idleVoices[1])
        m_idleIds[1] = m_idleVoices[1]->m_id;
}

// FUNCTION: 0x00135dc0
// StopIdle is called out of line as in the game under the driver's inlining budget (esc9); p602: storing the
// unclamped volume into params first and clamping in place fixed the ClampF schedule; sv41: the velocity copy
// written in each arm (not a merged car pointer) gives the game's EDX slot index.
// Follows the car and fades the idle in over 30 frames.
void CVehicleAudioAI::UpdateIdle(CRacer *racer)
{
    const CRacerAudioView *r = (const CRacerAudioView *)racer;
    CSoundParams params;
    params.m_x = r->m_soundPos.x;
    params.m_y = r->m_soundPos.y;
    params.m_z = r->m_soundPos.z;
    CVec4 vel;
    if (r->m_kind == 1)
        vel.v = ((const CSlotCar *)r->m_car)->velocity.v;
    else
        vel.v = ((const CSlotCar *)g_playerSlots[r->m_slot].car)->velocity.v;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    if (m_idleFrames > 0) {
        params.m_volume = m_idleFrames * (1.0f / 30.0f);
        params.m_volume = ClampF(params.m_volume, 0.0f, 1.0f);
        m_idleVoices[0]->SetParams(&params);
        m_idleVoices[1]->SetParams(&params);
        return;
    }
    StopIdle();
}
