// render2d_r568: the game's source file of row 568 of config/xcu/header_profiles.csv. Part of render2d_006.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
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
#include "cg1/fenode.h"                 // CFeNodeOwner
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // HudBeginBatch / HudEndBatch
#include "frontend/fecommon.h"          // CFeCamera
#include "frontend/feview.h"            // Present2D
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader
void Flush2D();
void Flush2D();

// esc593: the aligned frame of 0x1C8650 from a call-free forceinline helper, not a dead CVec4 in the body
// (an __m128 holder in the whole program, esc591's 0x828F0 rule).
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
