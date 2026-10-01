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

CGameStandIn::CGameStandIn()                        // 0x15C42: lea edx,[ebp+0x7c3c]; call
    : loadId(0), loaded(false)
{
}

CGameStandIn g_game;
char         g_buffer[0x1000];
int          g_size;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // push size; push buffer; push &done; push name; push 0x4aeddc; call (0x15FAD, 0x14936)
    g_game.loadId = g_game.loadQueue.Load("Data/Global.txd", &g_game.loaded, g_buffer, g_size);
    if (!g_game.loaded)
        g_game.loadQueue.Update();                  // 0x15F23
    if (i)
        g_game.loadId = g_game.loadQueue.Load("Data/HeadUs.bin", &g_game.loaded, g_buffer + i, 0x100);

    // mov edi,[obj+id]; mov esi,0x4aeddc; call (0x18DD3D)
    if (g_game.loadId) {
        g_game.loadQueue.Cancel(g_game.loadId);
        g_game.loadId = 0;
    }
    g_game.loadQueue.Abort();                       // 0x16D08
}
