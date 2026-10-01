// Harness driver for src/world/world_003.cpp.
#include "world/worldenv.h"

struct CWorldStub
{
    char      m_pad[0x1265C0];
    CWorldEnv m_env;
};
CWorldStub g_world;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x1A9DD1: lea eax,[ebx+0x1265C0]; call.
    g_world.m_env.Reset();
}
