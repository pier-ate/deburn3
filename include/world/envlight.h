// Track environment lighting helpers (world/environment, 0x188750-0x189D50): additions to
// world/environment.h that fit the not-yet-named fields of CEnvironment. Names are placeholders.
#ifndef WORLD_ENVLIGHT_H
#define WORLD_ENVLIGHT_H

#include "core/vec4.h"
#include "world/environment.h"

// 0x188C00: the 0xB0-byte block at the start of CEnvironment (copied from the loaded file image).
// CVec4 members copy with movaps, the floats between them with integer moves.
struct CEnvHeader
{
    CVec4 v00;
    float f10, f14, f18, f1C, f20, f24, f28, f2C;
    CVec4 v30;
    float f40, f44, f48, f4C, f50, f54, f58, f5C;
    CVec4 v60;
    CVec4 v70;
    CVec4 v80;
    float f90, f94, f98, f9C, fA0, fA4, fA8, fAC;

    CEnvHeader &operator=(const CEnvHeader &o);     // 0x00188C00 (this=EAX, o=ECX)
};
typedef char CheckSize_CEnvHeader[sizeof(CEnvHeader) == 0xB0 ? 1 : -1];


extern int g_localOwnerId;                                      // 0x003FA644

// Sun/ambient keyframes (.rdata at 0x003A3F80): 9 triples of floats.
extern const float g_envSunKeys[9][3];

// Per-owner "light changed" words, set to 2 by the lighting reset (0x003FA5E4 owner 0,
// 0x003FA66C owner 2, 0x003FA65C anything else).
extern int g_3FA5E4, g_3FA66C, g_3FA65C;
// 0x0041A55C: lift added to the flare colour's green channel (0.3).
extern float g_flareGreenLift;

// 0x00189C40 (not decompiled): from=ECX, to=EAX, entry=ESI, t=XMM3; blends two sun keys into the
// entry (t <= 0 gives `from`, t >= 1 gives `to`). Callers set EAX before ECX: `from` is declared first.
void BlendEnvSun(const float *from, const float *to, float t, CEnvEntry *entry);
// 0x000486E0 (src/render/C_vt_003AB368.cpp): (sin a, cos a, sin b, cos b); hidden return slot in EAX, caller-pop.
CVec4 SinCosVec2(float a, float b);
// 0x00189A90 (not decompiled): pos=EAX, entry=ESI; the EU-region version of EnvTintUS.
void EnvTintEU(const CVec4 *pos, CEnvEntry *entry);
// 0x001899D0: the US-region version (pos=EAX, entry=ESI).
void EnvTintUS(const CVec4 *pos, CEnvEntry *entry);
// 0x00189940 (racer=EAX, env=EDX): picks the tint by the track's region.
void UpdateRacerTint(CEnvironment *env, int racer);

// 0x00032DC0 SetupFlareA (render/flare.h) and its two flush variants (no arguments).
void FlushFlareA();                                             // 0x00033130
void FlushFlareB();                                             // 0x00033F20
// 0x0034F840 d3d8ltcg (d3d8.h; LTCG: register in ECX, data in EDX). esc230: was declared as SetVSConstant1, a name
// with no body outside B3_MVP (a trap in the final link).
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(int reg, const void *data);
void BeginEffectPass();                                         // 0x000323D0 (render_004)
void EndEffectPass();                                           // 0x000324A0 (render_004)
// 0x00032580 (mode in EBX): draws the effect quad strip.
void DrawEffectStrip(int mode);

#endif
