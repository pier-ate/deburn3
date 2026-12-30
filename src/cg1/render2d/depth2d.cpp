// The depth at which the 2D library draws.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "cg1/twod.h"
#include "frontend/feheap.h"
#include "core/conv.h"
#include <string.h>
#include "core/ftoi.h"
#include "core/maths.h"          // MinF
#include "core/byval.h"          // Get
#include "core/vec4.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/eatrax.h"              // CSpriteView
#include "render/carmeshdraw.h"         // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CGt2dScene
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // Begin2D / End2D
#include "frontend/fecommon.h"
#include "frontend/feview.h"            // Set2DRenderStates
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader
void Flush2D();
void Flush2D();

// ONLY-MATCHING: gives 0x1C8650 its 16-byte aligned stack. Must be a function of its own, not a CVec4 in the body.
static __forceinline void AlignStack16()
{
    CVec4 aligned;
    (void)aligned;
}

// FUNCTION: 0x001c8650
// Sets the z (`x`) and w (`y`) that the 2D vertex shader gives to every vertex; the depth is z / w. It counts only while the z test is on:
// a car's tag is drawn at the depth of its place (vehicle/cartags.cpp), the movie at the far end. The shapes gathered so far are
// drawn with the old depth.
void Set2DDepth(float x, float y)
{
    AlignStack16();
    if (g_2dBatchCount > 0)
        Flush2D();
    g_2dDepth.x = x;
    g_2dDepth.y = y;
}
