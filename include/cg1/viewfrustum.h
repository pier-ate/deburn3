// The view frustum of a RenderWare camera in the form that the culling tests read (0x1C8F70, called by UpdateViewBlock
// 0x40660 with the camera in EAX and g_graphicsManager's m_viewFrustum in ECX).
#ifndef CG1_VIEWFRUSTUM_H
#define CG1_VIEWFRUSTUM_H

#include "core/vec4.h"
#include "cg1/frustum.h"                // CFrustumPlanes

// A plane as the camera has it (RwFrustumPlane).
struct SCameraPlane
{
    float x, y, z, d;                   // +0x00 its normal and its distance
    int   closest;                      // +0x10 which corner of a box is nearest to it
};

// The RwCamera of the view, of which only the six planes are read (frustumPlanes, +0x94).
struct CCameraPlanes
{
    void GetFrustumPlanes(CFrustumPlanes *out) const;    // 0x1C8F70 (this=EAX, out=ECX)

    char         m_pad00[0x94];
    SCameraPlane m_far;                 // +0x94
    SCameraPlane m_near;                // +0xA8
    SCameraPlane m_sides[4];            // +0xBC
};

#endif
