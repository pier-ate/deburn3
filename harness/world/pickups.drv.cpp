// Harness driver for src/world/pickups.cpp.
#include "world/worldenv.h"
#include "game/statustable.h"
#include "core/rdataconst.h"
extern const float g_k3A7950 = 20.0f;

static void (*volatile g_fp)();
volatile int g_sink;
int g_pickupState[10];
__declspec(align(16)) char g_statusTableStorage[0x990];
#pragma comment(linker, "/ALTERNATENAME:?g_statusTable@@3UCStatusTable@@A=?g_statusTableStorage@@3PADA")

struct CWorldStub
{
    char      m_pad[0x1265C0];
    CWorldEnv m_env;
};
CWorldStub g_world;
extern "C" __declspec(dllexport) void HarnessEntry(int kind, int value)
{
    g_world.m_env.Update();
    g_world.m_env.Shutdown();
    g_world.m_env.Configure(kind, value, true);
    if (g_world.m_env.Prepare())
        g_sink = 2;
    if (g_world.m_env.IsIdle())
        g_sink = 1;
}
