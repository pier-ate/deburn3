// Harness driver for src/world/world_001.cpp: SFxFireSys::Spawn (0x189D50), called by
// CB3EffectsManager::DoVehicleFire (0x181780, an aligned context) once per fire point.
#include "common/align.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "core/random.h"
#include "physics/corona.h"

// g_fxFireSys (0x60E200) is the effects object whose generator sits at +0xF0: raw storage.
extern "C" { char g_fxFireSysStorage[0x200]; }
#pragma comment(linker, "/alternatename:?g_fxFireSys@@3USFxFireSys@@A=_g_fxFireSysStorage")

CCoronaFx g_fx;                                 // 0x005A9A00
float g_fxEpoch = 0.0f;                         // 0x0060DF78 (never written)
float g_breakerRandScale = 2.3283064e-10f;      // 0x0054F46C
void *volatile harness_escape_fire[] = { &g_fx };

static __declspec(noinline) void SpawnAligned(float intensity, float dt)
{
    ALIGN_PROVIDER();
    CVec4 pos;
    pos.v = _mm_setzero_ps();
    g_fxFireSys.Spawn(&pos, intensity, dt);
}

extern "C" __declspec(dllexport) void HarnessEntry(float intensity, float dt)
{
    SpawnAligned(intensity, dt);
}
