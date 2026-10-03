// Harness driver for src/score/score.cpp (n2_score batch). Call sites shaped like the originals.
#include "common/conv.h"
#include "game/racers.h"
#include "score/scorenet.h"

extern "C" char g_netSessionStorage[0x31000];
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CRaceState g_raceState;

// Local LapDistance stand-in (0x194380): this=ECX preserved, result XMM0 (the real body clobbers
// only EAX/EDX/XMM). Reads through `this` once so ECX stays the input.
volatile float g_lapScale;
volatile int g_lapSink;
float CRaceProgress::LapDistance()
{
    g_lapSink <<= (int)this;      // busy ECX at entry pins this=ECX
    return g_lapScale;
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) float HarnessEntry(CRacer *a, CRacer *b, int k)
{
    float r = 0;
    // 0x1029f9: ecx = [x+0x6f0]+0x10d0, eax = racer
    a->progress.LinkRacer(b);
    // 0x18f4de: eax = &a->progress, ecx = &b->progress
    if (b->progress.EitherMet(&a->progress))
        r += 1;
    // 0x197e12 / 0x197dd0 / 0x11839a: push 1.0f; eax = progress
    if (a->progress.TimeSinceMarkA(1.0f)) r += 2;
    if (a->progress.TimeSinceMarkB(1.0f)) r += 3;
    if (b->progress.TimeSinceMarkC(1.0f)) r += 4;
    // 0x164270: lap progress
    r += a->progress.LapProgress();
    // net flag setters: mov edi,[racer slot]; mov esi,0x572980
    int slot = *((signed char *)a + 0x19bc);
    switch (k) {
    case 0: NetFlag10_A(&g_netSession, slot); break;
    case 1: NetFlag10_B(&g_netSession, slot); break;
    case 2: NetFlag08_A(&g_netSession, slot); break;
    case 3: NetFlag08_B(&g_netSession, slot); break;
    case 4: NetFlag01_A(&g_netSession, slot); break;
    case 5: NetFlag01_B(&g_netSession, slot); break;
    }
    return r;
}
