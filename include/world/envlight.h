// The light of a track: the head of the environment's data, and how the sun's direction follows the place on the track
// (src/world/environment.cpp; the environment itself is in world/environment.h).
#ifndef WORLD_ENVLIGHT_H
#define WORLD_ENVLIGHT_H

#include "core/vec4.h"
#include "world/environment.h"

// The 0xB0-byte block at the start of CEnvironment, copied from the loaded file by 0x188C00. A second view of its first members, only for that
// copy: CEnvironment (world/environment.h) names what is known. fogColour to f2C are its m_fog.
struct CEnvHeader
{
    CVec4 fogColour;
    float fogEnd, fogRange, f18, sunKeyValue, flareAlpha, f24, f28, f2C;
    CVec4 v30;
    float f40, f44, f48, f4C, f50, f54, f58, f5C;
    CVec4 lightColour;
    CVec4 sunColour;
    CVec4 sunDir;
    float flareSize, f94, skyBackdropTex, skyViewTex, skyCubeTex, flareTex, fA8, fAC;

    CEnvHeader &operator=(const CEnvHeader &o);     // 0x00188C00 (this=EAX, o=ECX)
};
typedef char CheckSize_CEnvHeader[sizeof(CEnvHeader) == 0xB0 ? 1 : -1];



// Places of the sun (.rdata at 0x003A3F80): azimuth and elevation in degrees, and a third number that BlendEnvSun only stores
// (m_sunKeyValue).
extern const float g_envSunKeys[9][3];

// The memory of the environment's file is one lock of g_memoryManager per mode (0x003FA5E4 mode 0, 0x003FA66C mode 2,
// 0x003FA65C the others); giving it back sets the lock's `busy` to 2 (free after two frames, game/memoryblock.h).

// 0x00189C40: from=ECX, to=EAX, entry=ESI, t=XMM3; blends two sun keys into the
// entry (t <= 0 gives `from`, t >= 1 gives `to`). Must keep `from` before `to`.
void BlendEnvSun(const float *from, const float *to, float t, CEnvEntry *entry);
// 0x000486E0 (src/render/hudboostbar.cpp): (sin a, cos a, sin b, cos b); hidden return slot in EAX, caller-pop.
CVec4 SinCosVec2(float a, float b);
// 0x00189A90: pos=EAX, entry=ESI; the EU-region version of SunByPlaceUS.
void SunByPlaceEU(const CVec4 *pos, CEnvEntry *entry);
// 0x001899D0: the US-region version (pos=EAX, entry=ESI).
void SunByPlaceUS(const CVec4 *pos, CEnvEntry *entry);
// 0x00189940 (racer=EAX, env=EDX): turns the sun with the racer's place, by the rule of the track's region.
void UpdateSunByPlace(CEnvironment *env, int racer);

// The two that draw with what SetupSunFlare 0x00032DC0 (render/flare.h) has set up; both in render/lensflare.cpp.
void TestSunSeen();                                             // 0x00033130
void DrawSunForReflections();                                             // 0x00033F20
// 0x0034F840: Direct3D's own function (register in ECX, data in EDX).
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(int reg, const void *data);
void BeginEffectPass();                                         // 0x000323D0 (render/skydome)
void EndEffectPass();                                           // 0x000324A0 (render/skydome)
// 0x00032580 (mode in EBX): draws the sky dome for one pass.
void DrawSkyDome(int mode);

#endif
