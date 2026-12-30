// Harness driver for src/world/vehiclefire.cpp: SFxFireSys::Spawn (0x189D50), called by
// CB3EffectsManager::DoVehicleFire (0x181780, an aligned context) once per fire point.
#include "common/align.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "core/random.h"
#include "fx/effectsmanager.h"
#include "audio/trackaudio.h"

extern const float g_k39BF24 = 3.1415927f;      // 0x0039BF24 (rdataconst.h)
CMatrix g_carVecs;                              // car+0x204 target
extern CB3EffectsManager g_effectsManager;
static volatile float g_randScaleSource = 2.3283064e-10f;
float g_breakerRandScale = g_randScaleSource;   // 0x0054F46C: set at run time so that it is not folded; the game never takes its address
void *volatile harness_escape_fire[] = { &g_effectsManager, &g_fxFireSys };       // both escape in the whole program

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
    rows.StartExplosionFire(&g_fxFireSys, &g_carVecs, &v);
}

// 0x184BE0 CVehicle::DoRamSmoke: three vectors of its own; this=EAX.
static __declspec(noinline) void FireBurstAligned(const CVec4 *src)
{
    ALIGN_PROVIDER();
    CVec4 place, up, vel;
    place = src[0];
    up = src[1];
    vel = src[2];
    g_fxFireSys.SpawnFireBurst(&place, &up, &vel);
}

static CVec4 g_carSrc[3];
void *volatile harness_escape_car[] = { &g_carVecs, g_carSrc };

extern "C" __declspec(dllexport) void HarnessEntry(float intensity, float dt, int mode)
{
    if (mode == 2)
        FireBurstAligned(g_carSrc);
    else if (mode)
        CarFireAligned(g_carSrc, mode);
    else
        SpawnAligned(intensity, dt);
}
