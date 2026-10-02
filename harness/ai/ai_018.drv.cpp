// Harness driver for src/ai/ai_018.cpp: call sites shaped like the originals.
#include "score/boostbar.h"

struct CFlameRacer
{
    char      pad0000[0x119C];
    CBoostBar bar;                      // +0x119C
    char      pad11F4[0x1901 - 0x11F4];
    bool      strongFlame;              // +0x1901
};

volatile float g_sink;

// 0x18720a: xor eax,eax; mov al,[esi+0x1901]; lea ecx,[esi+0x119c]; push eax; lea eax,[esp+..]; call
extern "C" __declspec(dllexport) void HarnessEntry(CFlameRacer *r)
{
    CBoostFlame flame;
    r->bar.GetFlame(&flame, r->strongFlame);
    g_sink = flame.intensity + flame.colour.x;
}
