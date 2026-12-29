// The engine sound of a racer's car that nobody drives on this console (CVehicleAudioAI, vtable 0x3AD15C): a computer driver's or
// that of a player on another console. The bank of its model, and two loops of "crashescap" while the car flies through the air.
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

// FUNCTION: 0x001357e0
// Loads the generic bank, looks up the two flight sounds (the same one twice) and takes a free sound slot.
bool CVehicleAudioAI::Init(CgsID id, int racerSlot)
{
    if (!m_bank)
        m_bank = g_soundMgr.m_banks.Load("sound\\generic.awd", 0, 0x2000);
    void *bank = m_bank;
    if (bank) {
        CgsID flightSound = CgsIDFromString("crashescap");
        m_flightSounds[0] = FindBankSound(bank, &flightSound, 0);
        flightSound = CgsIDFromString("crashescap");
        m_flightSounds[1] = FindBankSound(m_bank, &flightSound, 0);
        StopFlightVoices();
        bool ok = InitCommon(id, racerSlot);
        if (ok) {
            if (!m_slot) {
                CVehicleSoundPool *pool = VehicleSoundPool();
                CVehicleSoundSlot *slot;
                for (unsigned i = 0; i < 5; i++) {
                    if (!pool->m_slots[i].m_inUse) {
                        pool->m_slots[i].m_inUse = true;
                        slot = &pool->m_slots[i];
                        goto found;     // must stay: `slot` is set to 0 only when the loop runs out
                    }
                }
                slot = 0;
            found:
                m_slot = slot;
            }
            ok = m_slot->LoadSet(0, id, racerSlot);
        }
        return ok;
    }
    return false;
}

// FUNCTION: 0x00135900
// a = the racer. Starts or updates the flight loops once no wheel and no part of the body has touched anything for five
// frames; stops them when the car lands, and while a local player crashes. StopFlightVoices must be called in both arms.
void CVehicleAudioAI::Update(int a)
{
    CRacer *racer = (CRacer *)a;
    bool muted = false;
    UpdateCommon(racer);
    int numLocal = g_raceState.numLocal;
    for (int i = 0; i < numLocal; i++)
        muted = muted || g_raceState.racerPool[i].progress.crashing;
    if (muted) {
        m_airFrames = 0;
        StopFlightVoices();
    } else {
        const CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        int wheels = 0;                 // that touch the ground
        if (car->m_wheels[0].m_onGround)
            wheels++;
        if (car->m_wheels[1].m_onGround)
            wheels++;
        if (car->m_wheels[2].m_onGround)
            wheels++;
        if (car->m_wheels[3].m_onGround)
            wheels++;
        if (!car->m_contactKind && !wheels) {
            if (++m_airFrames >= 5) {
                if (!m_flightVoices[0])
                    StartFlightVoices();
                else
                    UpdateFlightVoices(racer);
            }
        } else {
            m_airFrames = 0;
            StopFlightVoices();
        }
    }
}

// FUNCTION: 0x00135a40
void CVehicleAudioAI::Stop()
{
    Release();
    m_layers.Stop();
    if (m_slot) {
        m_slot->Unload();
        if (m_slot)
            m_slot->m_inUse = false;
        m_slot = 0;
    }
    StopFlightVoices();
    g_soundMgr.m_banks.Unload(m_bank);
    m_bank = 0;
}

// FUNCTION: 0x00135ae0
void CVehicleAudioAI::Pause()
{
    StopFlightVoices();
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
        g_valueDB->m_registry.RegisterFloat("Car Volume", "VehicleAudioAI", &((CVehicleAudioCfg *)m_cfg)->m_volume, m_cfgPath, 0.0f, 0.0f, 0, 0);
    }
}

// FUNCTION: 0x00135bc0
// Drops the ValueDB registration of the config block and frees its slot.
void CVehicleAudioAI::Release()
{
    if (m_registered) {
        UnregisterValue(&((CVehicleAudioCfg *)m_cfg)->m_volume);
        if (m_registered) {
            ((CVehicleAudioCfg *)m_cfg)->m_inUse = false;
            int numCfgs = g_numVehicleCfgs - 1;
            m_cfg = 0;
            g_numVehicleCfgs = numCfgs;
            m_registered = false;
        }
    }
}

// FUNCTION: 0x00135c20
// Inline: expanded in Pause and Stop; Init and UpdateFlightVoices (after its asm ClampF) call this copy.
inline void CVehicleAudioAI::StopFlightVoices()
{
    CVoice *voice = m_flightVoices[0];
    if (voice) {
        voice->flags37 |= VOICEF_RELEASE;
        voice->m_fadeA = voice->m_fadeB = 0.5f;
        m_flightVoices[0] = 0;
        m_flightIds[0] = 0;
    }
    voice = m_flightVoices[1];
    if (voice) {
        voice->flags37 |= VOICEF_RELEASE;
        voice->m_fadeA = voice->m_fadeB = 0.5f;
        m_flightVoices[1] = 0;
        m_flightIds[1] = 0;
    }
    m_airFrames = 0;
}

// FUNCTION: 0x00135c80
// Starts both flight loops silent; the second one 2.05 times higher.
void CVehicleAudioAI::StartFlightVoices()
{
    CONV_STACK_THIS();
    CSoundParams params;
    params.m_maxDistance = 35.0f;
    params.m_minDistance = 5.0f;
    params.m_looped = true;
    params.m_volume = 0.0f;
    params.m_sound = m_flightSounds[0];
    params.m_frequency = (float)m_flightSounds[0]->m_data->m_sampleRate;
    params.m_group = 12;
    m_flightVoices[0] = g_soundMgr.m_player.Play(&params);
    params.m_sound = m_flightSounds[1];
    params.m_frequency = (float)m_flightSounds[1]->m_data->m_sampleRate * 2.05f;
    params.m_group = 12;
    m_flightVoices[1] = g_soundMgr.m_player.Play(&params);
    if (m_flightVoices[0])
        m_flightIds[0] = m_flightVoices[0]->m_id;
    if (m_flightVoices[1])
        m_flightIds[1] = m_flightVoices[1]->m_id;
}

// FUNCTION: 0x00135dc0
// The flight loops follow the car and reach their full volume at the 30th frame of the flight. Update has tested the first voice
// only: if the second was not free, SetParams gets 0 and the game would crash. The volume must be stored first and then
// clamped in place; the velocity must be copied in each arm.
void CVehicleAudioAI::UpdateFlightVoices(CRacer *racer)
{
    CSoundParams params;
    params.m_x = racer->Position().x;
    params.m_y = racer->Position().y;
    params.m_z = racer->Position().z;
    CVec4 vel;
    if (racer->progress.kind == RACERKIND_AI)
        vel.v = racer->progress.car->Velocity().v;
    else
        vel.v = g_playerSlots[racer->progress.slot].car->Velocity().v;
    params.m_vx = vel.x;
    params.m_vy = vel.y;
    params.m_vz = vel.z;
    if (m_airFrames > 0) {
        params.m_volume = m_airFrames * (1.0f / 30.0f);
        params.m_volume = ClampF(params.m_volume, 0.0f, 1.0f);
        m_flightVoices[0]->SetParams(&params);
        m_flightVoices[1]->SetParams(&params);
        return;
    }
    StopFlightVoices();
}
