// Harness driver for src/camera/camera_011.cpp.
#include "audio/engineaudio.h"
#include "camera/relocdata.h"

struct CEngineAudioState
{
    char               pad00[8];
    CEngineAudioParams prev;            // +0x08
    char               pad24[0x34 - 0x24];
    CParamRange       *limits;          // +0x34
};

CEngineAudioParams g_out;
void Consume(const CEngineAudioParams *p) { g_out = *p; }

struct CRaceData { char pad[0x2E204]; CRelocSet *set; };

extern "C" __declspec(dllexport) void HarnessEntry(CEngineAudioState *st, CEngineAudioParams *in,
                                                   CRaceData *race)
{
    // 0x1498B7: mov eax,[ebp+0x34]; lea edx,[ebp+8]; lea ecx,[esp+..]; call
    CEngineAudioParams p = *in;
    LimitParamChange(&st->prev, &p, st->limits);
    Consume(&p);
    CEngineAudioParams q = in[1];
    LimitParamChange(&st->prev, &q, st->limits);
    Consume(&q);
    // 0x16170: mov eax,[ebp+0x2E204]; mov esi,eax; call
    CRelocSet *set = race->set;
    set->Relocate((char *)set);
}
