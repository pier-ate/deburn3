// Lighting constants. The middle five are the constants c1..c5 of the spherical-harmonics irradiance formula
// (Ramamoorthi and Hanrahan, 2001). The four in front of them give the ranges of the packed light of the track (UnpackLight 0x19C640,
// world/worldstream.cpp): 1.6, 0.6 and 0.4 are krLightScale, krLightHigh and krLightMiddle times krLightLimit.
#ifndef CORE_CONSTS_IRRADIANCE_H
#define CORE_CONSTS_IRRADIANCE_H

const float krLightScale    = 2.0f;
const float krLightHigh     = 0.75f;
const float krLightMiddle   = 0.5f;
const float krLightLimit    = 0.8f;
const float krIrradianceC1  = 0.429043f;
const float krIrradianceC2  = 0.511664f;
const float krIrradianceC3  = 0.743125f;
const float krIrradianceC4  = 0.886227f;
const float krIrradianceC5  = 0.247708f;
const float krSqrtThree     = 1.7320508f;

inline float LightRange(float r)  { return r * krLightScale * krLightHigh + krLightMiddle - krLightLimit; }
inline float IrradianceL22(float r) { return krIrradianceC1 * r; }
inline float IrradianceL11(float r) { return krIrradianceC2 * r; }
inline float IrradianceL20(float r) { return krIrradianceC3 * r - krIrradianceC5; }
inline float IrradianceL00(float r) { return krIrradianceC4 * r; }
inline float DiagonalOfCube(float rSide) { return rSide * krSqrtThree; }

#endif
