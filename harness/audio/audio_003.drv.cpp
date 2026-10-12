// Harness driver for src/audio/audio_003.cpp.
#include "soundcore.standins.h"
#include "audio/enginedecel.h"

extern const float g_k384208 = 1.5258789e-05f;   // .rdata object at 0x384208 (core/rdataconst.h)
CPlayerSlot g_playerSlots[6];
void *volatile harness_escape_slots = &g_playerSlots;

// The caller is CVehicleAudio::Update (0x136120): this=ECX -> EBX, racer on the stack.
struct CVehicleAudioView
{
    char             pad00[0x70];
    CEngineDecelCfg *m_decelCfg;        // +0x70
    char             pad74[0x14C - 0x74];
    CEngineDecel     m_decel;           // +0x14C
};

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CVehicleAudioView *va, CRacer *racer)
{
    va->m_decel.Update(racer, va->m_decelCfg);      // 0x136148
    g_sink++;
}
