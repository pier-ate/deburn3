// The half-texel shift of the texture coordinates in the 2D drawing code.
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
#include "render/radialblur.h"          // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CGt2dScene
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // HudBeginBatch / HudEndBatch
#include "frontend/fecommon.h"          // CFeCamera
#include "frontend/feview.h"            // Set2DRenderStates
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader
void Flush2D();
void Flush2D();

// ONLY-MATCHING: gives 0x1C8650 its 16-byte aligned stack. Must be a function of its own, not a CVec4 in the body.
static __forceinline void TexelBiasAlign16()
{
    CVec4 aligned;
    (void)aligned;
}

// FUNCTION: 0x001c8650
// Sets the half-texel bias applied to the 2D rectangles' UVs.
void Set2DTexelBias(float x, float y)
{
    TexelBiasAlign16();
    if (g_2dBatchCount > 0)
        Flush2D();
    g_2dTexelBias.x = x;
    g_2dTexelBias.y = y;
}
