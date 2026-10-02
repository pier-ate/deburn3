// Harness driver for src/world/environment.cpp.
#include "common/pin.h"
#include "core/conv.h"
#include "world/environment.h"

static void (*volatile g_fp)();
volatile int g_sink;

struct CResource
{
    void Prepare();
};
void CResource::Prepare() { g_fp(); g_sink = (int)this; }
typedef void (CResource::*PFN_Prepare)();
PIN_METHOD(CResource, Prepare, PFN_Prepare);

// 0x32DC0: position in EAX, colour in EDI (a local living across the calls takes ESI), size and
// id on the stack.
void SpawnFlare(const CVec4 *pos, const CVec4 *colour, float size, int id)
{
    CONV_STACK(size);
    CONV_STACK(id);
    g_sink = (int)pos;
    const int *c = (const int *)colour;
    int n = 1;
    g_fp();
    n += c[0];
    g_fp();
    n += c[1];
    g_fp();
    g_sink = n + c[2];
}

CEnvironment g_environment;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_environment.FixupPointers();          // 0x1888F0.. : mov esi, [ebx+0x148]
    g_environment.SpawnSunFlare();          // mov eax, 0x60e040; call
}
