// Harness driver for src/core/loadqueue.cpp. The queue lives in the game object at +0x7C3C
// (0x004AEDDC); call sites are shaped like the originals.
#include "core/loadqueue.h"

struct CGameStandIn
{
    char       pad[0x7c3c];
    CLoadQueue loadQueue;                           // +0x7C3C
    int        loadId;
    bool       loaded;

    CGameStandIn();
};

CGameStandIn::CGameStandIn()                       // 0x15C42: lea edx,[ebp+0x7c3c]; call
    : loadId(0), loaded(false)
{
    loadQueue.Init();
}

// 0x11000: the compiler's vector constructor iterator; the game's non-LTCG callers give it the standard
// stdcall convention, here its address is taken (the same effect for the LTCG compile).
void __stdcall VectorConstructorIterator(void *first, unsigned size, int count, void *(__fastcall *ctor)(void *));
void *volatile g_vciPin = (void *)&VectorConstructorIterator;

CGameStandIn g_gameStub;
char         g_buffer[0x1000];
int          g_size;

// The game reaches the queue through CB3Game's `this` (lea edi,[ebp+0x7c3c] at 0x16686), not a
// known global, so LTCG can't prove member stores leave other globals alone (Update reloads
// g_fileDevice after retiring a request). The entry takes the object as a parameter to match.
extern "C" __declspec(dllexport) void HarnessEntry(CGameStandIn *game, int i)
{
    CGameStandIn &g_gameStub = *game;
    // push size; push buffer; push &done; push name; push 0x4aeddc; call (0x15FAD, 0x14936)
    g_gameStub.loadId = g_gameStub.loadQueue.Load("Data/Global.txd", &g_gameStub.loaded, g_buffer, g_size);
    if (!g_gameStub.loaded)
        g_gameStub.loadQueue.Update();                  // 0x15F23
    if (i)
        g_gameStub.loadId = g_gameStub.loadQueue.Load("Data/HeadUs.bin", &g_gameStub.loaded, g_buffer + i, 0x100);

    // mov edi,[obj+id]; mov esi,0x4aeddc; call (0x18DD3D)
    if (g_gameStub.loadId) {
        g_gameStub.loadQueue.Cancel(g_gameStub.loadId);
        g_gameStub.loadId = 0;
    }
    g_gameStub.loadQueue.Abort();                       // 0x16D08
}
