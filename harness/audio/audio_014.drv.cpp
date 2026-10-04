// Harness driver for src/audio/audio_014.cpp.
#include "audio/audio014.h"
#include "audio/soundmgr.h"

extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")

static int (*volatile g_abPick)();
CIdList g_vehicleList;
const char *g_modelSuffixLow, *g_modelSuffixHigh;
void *volatile harness_escape_ab[] = {&g_vehicleList, &g_modelSuffixLow, &g_modelSuffixHigh};

extern "C" __declspec(dllexport) int HarnessEntry(CAmbientSlots *audio, CVehicleSoundBanks *banks, CAmbientLoop *loop, CAmbientSlot *slot, CgsID id, char *out)
{
    int r = 0;
    audio->ReleaseAll();                // 0x13F251 (this=EAX)
    if (audio->IsAnyAudible())          // 0x13F7B6
        r++;
    banks->Init();                      // 0x13E990 (this=EAX)
    loop->m_00 = g_abPick();            // 0x14266E: this in EDI across the call
    loop->StopVoice();
    r += loop->m_00;
    loop->StopVoices();
    if (audio->Reset())                 // 0x13EE8C (this pushed)
        r++;
    CAmbientVoice *av = (CAmbientVoice *)((char *)slot + 0x10);
    av->Reset(r, g_abPick());           // 0x147828 (this=EDI, two pushes)
    GetVehicleModelPath(id, slot->m_15 != 0, out);   // 0x148F5D
    return r;
}
