// Harness driver for src/audio/audio_014.cpp.
#define CVehicleSoundSlot CVehicleSoundSlotData
#include "audio/audio014.h"
#undef CVehicleSoundSlot
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "physics/corona.h"
#include "audio/sound3d.h"
#include <new>

extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")

static int (*volatile g_abPick)();
CIdList g_vehicleList;
const char *g_modelSuffixLow, *g_modelSuffixHigh;
void *volatile harness_escape_ab[] = {&g_vehicleList, &g_modelSuffixLow, &g_modelSuffixHigh};

// Virtual slots of CVehicleSoundSlot other than Release (0x14A3E0 is in the source under test).
static void (*volatile g_slotFp)();
static volatile int g_slotSink;
bool CVehicleSoundSlot::Play(char kind, CgsID id, int c) { g_slotSink = kind + (int)id + c; g_slotFp(); return c != 0; }
void CVehicleSoundSlot::Set(int a, int b, int c, int d) { g_slotSink = a + b + c + d; g_slotFp(); }
void CVehicleSoundSlot::Update() { g_slotSink = 7; g_slotFp(); }
void CVehicleSoundSlot::Stop() { g_slotSink = 8; g_slotFp(); }
CRacerSlotRec g_slotCars[16];
static char g_slotObjStorage[0xD0];
static CVehicleSoundSlot *volatile g_slotObj;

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
    FxSoundSub((char *)audio, (SFxCrashCar *)slot);   // 0x1805a4 (snd=EBX, car=EDI)
    if (!g_slotObj)
        g_slotObj = new (g_slotObjStorage) CVehicleSoundSlot;
    ((CVehicleSoundSet *)g_slotObj)->Release();   // slot 4 of 0x3AD190
    slot->UpdateVoice((float)r);   // 0x14766a (this=EDX, one push)
    return r;
}
