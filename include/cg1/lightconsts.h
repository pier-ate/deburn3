// Shader lighting constants built from a light rig (0x1C8F70, called by the water renderer at
// 0x40660 with the rig in EAX and the constant block in ECX, which sits at water+0x680).
#ifndef CG1_LIGHTCONSTS_H
#define CG1_LIGHTCONSTS_H

#include "core/vec4.h"

struct SRigColour
{
    float r, g, b, a;
    int   m_pad10;
};

struct SColour4
{
    float r, g, b, a;
};

// The vertex-shader constant block: ambient, the sun, and four directional colours transposed
// (one register per channel, one lane per light).
struct CShaderLighting
{
    SColour4 m_ambient;                 // +0x00
    SColour4 m_sun;                     // +0x10
    float    m_lights[4][4];            // +0x20 [channel][light]
};

struct CLightRig
{
    void GetShaderLighting(CShaderLighting *out) const;    // 0x1C8F70 (this=EAX, out=ECX)

    char       m_pad00[0x94];
    SRigColour m_ambient;               // +0x94
    SRigColour m_sun;                   // +0xA8
    SRigColour m_lights[4];             // +0xBC
};

#endif
