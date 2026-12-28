// The view frustum of a RenderWare camera in the form that the culling tests read (0x1C8F70, called by UpdateViewBlock
// 0x40660 with the camera in EAX and g_graphicsManager's m_viewFrustum in ECX).
//
// All names in this file are wrong, there are no lights here: a "colour" is a plane (r, g, b its normal, a its distance), the
// "ambient" one the far plane, the "sun" the near plane, and the "lights" are the four sides of the frustum.
#ifndef CG1_LIGHTCONSTS_H
#define CG1_LIGHTCONSTS_H

#include "core/vec4.h"

// A plane as the camera has it (RwFrustumPlane); the last word says which corner of a box is nearest to it.
struct SRigColour
{
    float r, g, b, a;
    int   m_pad10;
};

// A plane as the tests want it.
struct SColour4
{
    float r, g, b, a;
};

// CFrustumPlanes (cg1/frustum.h) under another name: the far and the near plane, then the four side planes transposed, all x
// together, all y and so on, so that a point is tested against the four at once.
struct CShaderLighting
{
    SColour4 m_ambient;                 // +0x00
    SColour4 m_sun;                     // +0x10
    float    m_lights[4][4];            // +0x20 [channel][light]
};

// The RwCamera of the view, of which only the six planes are read (frustumPlanes, +0x94).
struct CLightRig
{
    void GetShaderLighting(CShaderLighting *out) const;    // 0x1C8F70 (this=EAX, out=ECX)

    char       m_pad00[0x94];
    SRigColour m_ambient;               // +0x94
    SRigColour m_sun;                   // +0xA8
    SRigColour m_lights[4];             // +0xBC
};

#endif
