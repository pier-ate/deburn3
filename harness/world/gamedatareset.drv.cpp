// Harness driver for src/world/gamedatareset.cpp.
#include "world/eventdata.h"

struct CWorldStub
{
    char      m_pad[0x1265C0];
    CB3GameData m_env;
};
CWorldStub g_worldStub;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x1A9DD1: lea eax,[ebx+0x1265C0]; call.
    g_worldStub.m_env.Reset();
}
