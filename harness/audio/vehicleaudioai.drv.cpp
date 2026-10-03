// Harness driver for src/audio/vehicleaudioai.cpp.
#define SOUNDCORE_MGR
#include "soundcore.standins.h"
#include "audio/vehicleaudiomgr.h"
#include "game/racers.h"
#include "vehicle/carentity.h"

#include "core/valuedb.h"
#include "common/conv.h"
CValueDB *g_valueDB;
int g_numVehicleCfgs;

// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

CRaceState g_raceState;
CPlayerSlot g_playerSlots[6];
void *volatile harness_escape_vaai[] = {&g_raceState, &g_playerSlots, &g_valueDB, &g_numVehicleCfgs};

// Virtual slots this TU doesn't define (standard thiscall, clobber the scratch registers).
bool CVehicleAudioAI::Init(CgsID id, int c) { g_coreSink = (int)id + (int)(id >> 32) + c; g_coreFp(); return c != 0; }
void CVehicleAudioAI::Load(CgsID id) { g_coreSink = (int)id + (int)(id >> 32); g_coreFp(); }

// 0x1372F0 shared update: thiscall, racer pushed, ret 4.
void CVehicleAudioAI::UpdateCommon(CRacer *racer) { g_coreSink = (int)racer + m_idleFrames; g_coreFp(); }
typedef void (CVehicleAudioAI::*PFN_VAAI_Update)(CRacer *);
PIN_METHOD(CVehicleAudioAI, UpdateCommon, PFN_VAAI_Update);

// 0x13E4F0: this on the stack, ret 4.
void CEngineLayers::Stop() { CONV_STACK_THIS(); g_coreFp(); g_coreSink = m_state[0]; }

// The sound-slot vtable (I17), owned by audio_014.
bool CVehicleSoundSlot::Play(char kind, CgsID id, int c) { g_coreSink = kind + (int)id + (int)(id >> 32) + c; g_coreFp(); return c != 0; }
void CVehicleSoundSlot::Set(int a, int b, int c, int d) { g_coreSink = a + b + c + d; g_coreFp(); }
void CVehicleSoundSlot::Update() { g_coreSink = 7; g_coreFp(); }
void CVehicleSoundSlot::Stop() { g_coreSink = 8; g_coreFp(); }
void CVehicleSoundSlot::Release() { g_coreSink = 9; g_coreFp(); }

CVehicleAudioAI g_vaai;
void *volatile harness_escape_vaaiobj = &g_vaai;
int g_sink;
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CVehicleAudioAI *va, int racer)
{
    va->Update(racer);                  // virtual slot 1
    va->Stop();
    va->Pause();
    va->StopIdle();
    g_sink++;
}
#pragma inline_depth()

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls StopIdle 0x135C20 out of line in UpdateIdle 0x135DC0;
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:-inlT60
