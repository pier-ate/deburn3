// Harness driver for src/world/world_001.cpp: SFxFireSys::Spawn (0x189D50), called by
// CB3EffectsManager::DoVehicleFire (0x181780, an aligned context) once per fire point.
#include "common/align.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "core/random.h"
#include "physics/corona.h"
#include "audio/trackaudio.h"

extern const float g_k39BF24 = 3.1415927f;      // 0x0039BF24 (rdataconst.h)
CTrackAudio g_trackAudio;                       // 0x0040F270
SFxFlameTune g_fxFlameTune = { 0x16, 0x10, 0.5f, 2.5f, 0.1f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, -1.5f, 0.0f, 0.0f, 0.4f,
                               0.06f, 0.0f, 1.0f, true, {0, 0, 0}, 1 };   // 0x0041A570
SFxCarVec30 g_carVecs;                          // car+0x204 target (0x30 basis bytes + position)
// g_fxFireSys (0x60E200) is the effects object whose generator sits at +0xF0: raw storage.
extern "C" { char g_fxFireSysStorage[0x200]; }
#pragma comment(linker, "/alternatename:?g_fxFireSys@@3USFxFireSys@@A=_g_fxFireSysStorage")

CB3EffectsManager g_effectsManager;                                 // 0x005A9A00
float g_fxEpoch = 0.0f;                         // 0x0060DF78 (never written)
float g_breakerRandScale = 2.3283064e-10f;      // 0x0054F46C
void *volatile harness_escape_fire[] = { &g_effectsManager, &g_breakerRandScale };    // both escape in the whole program

static __declspec(noinline) void SpawnAligned(float intensity, float dt)
{
    ALIGN_PROVIDER();
    CVec4 pos;
    pos.v = _mm_setzero_ps();
    g_fxFireSys.Spawn(&pos, intensity, dt);
}

// 0x181900 UpdateCrashingVehicleEffectsPoints: rows (this=ECX) copied from the car, v = the car's velocity.
static __declspec(noinline) void CarFireAligned(const CVec4 *src, int mode)
{
    ALIGN_PROVIDER();
    SFxCarRows rows;
    rows.a = src[0];
    rows.b = src[1];
    CVec4 v;
    v.v = src[2].v;
    rows.Func18A170(&g_fxFireSys, &g_carVecs, &v);
}

static CVec4 g_carSrc[3];
void *volatile harness_escape_car[] = { &g_carVecs, g_carSrc };

extern "C" __declspec(dllexport) void HarnessEntry(float intensity, float dt, int mode)
{
    if (mode)
        CarFireAligned(g_carSrc, mode);
    else
        SpawnAligned(intensity, dt);
}
