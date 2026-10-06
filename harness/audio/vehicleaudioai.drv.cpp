// Harness driver for src/audio/vehicleaudioai.cpp.
#define SOUNDCORE_MGR
#include "soundcore.standins.h"
#include "audio/vehicleaudiomgr.h"
#include "game/racers.h"
#include "vehicle/carentity.h"

#include "core/valuedb.h"
#include "common/conv.h"
int g_numVehicleCfgs;

CRaceState g_raceState;
CPlayerSlot g_playerSlots[6];
void *volatile harness_escape_vaai[] = {&g_raceState, &g_playerSlots, &g_valueDB, &g_numVehicleCfgs};

// Virtual slots this TU doesn't define (standard thiscall, clobber the scratch registers).
// 0x1371A0 (this=ECX, id on the stack, ret 8).
void CVehicleAudio::FindConfig(CgsID id) { g_coreSink = (int)id + (int)(id >> 32); g_coreFp(); }

// 0x136F80 shared init: this=ECX, id and c on the stack, ret 0xC.
bool CVehicleAudioAI::InitCommon(CgsID id, int c) { g_coreSink = (int)id + (int)(id >> 32) + c; g_coreFp(); return c != 0; }
typedef bool (CVehicleAudioAI::*PFN_VAAI_InitCommon)(CgsID, int);
PIN_METHOD(CVehicleAudioAI, InitCommon, PFN_VAAI_InitCommon);   // esc37: unpinned, LTCG gave it this=EDI
// 0x1C9C80: this, name, flags and size on the stack, ret 0x10.
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    g_coreSink = (int)name + flags + size;
    g_coreFp();
    return (void *)m_pad[0];
}
char g_vehicleAudioMgrStorage[sizeof(CVehicleAudioMgr)];
#pragma comment(linker, "/alternatename:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=?g_vehicleAudioMgrStorage@@3PADA")
void *volatile harness_escape_mgr = g_vehicleAudioMgrStorage;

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
CgsID g_loadId;
#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CVehicleAudioAI *va, int racer)
{
    va->Init(g_loadId, racer);          // virtual slot 0
    va->Update(racer);                  // virtual slot 1
    va->Load(g_loadId);                 // virtual slot 3
    va->Stop();
    va->Pause();
    va->StopIdle();
    g_sink++;
}
#pragma inline_depth()

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls StopIdle 0x135C20 out of line in UpdateIdle 0x135DC0;
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
