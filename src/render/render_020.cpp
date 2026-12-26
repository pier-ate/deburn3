// render_020 (config/tu_split.csv tu 82, 0x44170-0x44BF0, .CRT$XCU segment 76).
// Drawing the spark pools (render/sparkpool.h) as point sprites. The caller at 0x17F83A runs
// 0x44470 (set-up), DrawSparks for each of 4 pools (stride 0xE150), then EndSparks.
// DrawSparkList 0x44170 (pool in EBX) writes the points straight into the push buffer
// (D3DDevice_BeginPush 0x351C20, NV2A methods 0x417FC / 0x59001818).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "render/sparkpool.h"
#include <d3dx8math.h>
#include "core/vec4.h"
#include "core/ftoi.h"
#include "core/rdataconst.h"            // g_k3A5600
#include "core/conv.h"                  // CONV_STACK_ASM

#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20


// g10: DrawSparkList is built everywhere (the B3_MVP / B3_FINAL_DRAFTS / B3_WHOLE_PROGRAM guard is gone). The
// harness keeps D3DDevice_BeginPush out of line as the game does with the driver's `/d2:"-inlT56 -inlfcsw20"`
// plus an address-taken BeginPush (declared convention); esc75's "pool on the stack" was the body: the old draft
// copied the point into the push buffer AFTER the four FloatToInt, so the copy needed a third scratch register
// and took EBX (reloading pool from its parameter slot afterwards), which re-homed the parameter on the stack.
// The pool as DrawSparkList sees it: 400 blocks (the placeholder CSparkPool::blocks is 100), then the
// config and the two end colours of the colour ramp.
struct CSparkConfigFull                     // CSparkConfig (render/sparkpool.h) plus the life time
{
    char  _pad0[0x0C];
    float life;                             // +0x0C seconds a spark is drawn for
    char  _pad10[0x48 - 0x10];
    float gravity;                          // +0x48
};

struct CSparkPoolFull
{
    char         _pad0[0x10];
    CSparkBlock  blocks[400];               // +0x0010 (400 * 0x90 ends at +0xE110: no pad; mvp_loop54 r2 faulted
                                            // reading config at +0xE1D0 with the old 0xC0-byte pad here)
    CSparkConfigFull *config;               // +0xE110
    char         _padE114[0xE11C - 0xE114];
    float        fadeHeight;                // +0xE11C
    char         _padE120[0xE130 - 0xE120];
    CVec4        colourA;                   // +0xE130
    CVec4        colourB;                   // +0xE140
};

// FUNCTION: 0x00044170 DrawSparkList
// Writes every live spark as a point (x y z, packed ARGB) straight into the push buffer, in four
// chunks of 100 blocks. pool in EBX.
// g10 (255 -> MATCH), each step measured: the point copy before the colour conversions (pool = EBX, 180);
// `!(a >= b)` tests (the game's `comiss t0,now; jae`; `a < b` gives `comiss now,t0; jbe`) and dt from a second
// read of startTime[j]; the position built in place `np = vel; .. np *= dt;` (vel held in XMM5 from before the
// gravity terms; `vel * dt` in one expression loads it late: 63 -> 40); gravity read once per acc component
// (two re-reads of pool->config = the game's `mov ecx,eax` copy, esc672: 40 -> 25); blocks indexed
// `&pool->blocks[chunk * 100 + b]` instead of one pointer walked across the chunks (the game re-spills the
// block pointer at each chunk head: 25 -> 0); `(count * 4) << 18` keeps the redundant `and 0xFFFC0000`.
void DrawSparkList(CSparkPool *poolIn)
{
    CSparkPoolFull *pool = (CSparkPoolFull *)poolIn;
    float now = g_worldTime;
    DWORD *p = D3DDevice_BeginPush(0x1908);
    *p++ = 0x417FC;
    *p++ = 1;
    for (int chunk = 0; chunk < 4; chunk++) {
        *p = 0x59001818;
        DWORD *hdr = p;
        p++;
        int count = 0;
        for (int b = 0; b < 100; b++) {
            CSparkBlock *blk = &pool->blocks[chunk * 100 + b];
            for (int j = 0; j < 4; j++) {
                float dt = now - blk->startTime[j];
                if (!(blk->startTime[j] >= now) && !(now - pool->config->life >= blk->startTime[j])) {
                    // pos + vel * dt + acc on all four lanes: the W lane (landY, landVelY) is the same
                    // fall after the first bounce, and the higher of the two heights is drawn.
                    CVec4 np;
                    np = *(CVec4 *)&blk->spark[j].vel;
                    float h = dt * dt * 0.5f;
                    CVec4 acc;
                    acc.x = h;
                    acc.y = pool->config->gravity * h;
                    acc.z = h;
                    acc.w = pool->config->gravity * h;
                    np *= dt;
                    np = Vec4Add(Vec4Add(np, *(CVec4 *)&blk->spark[j].pos), acc);
                    float y = np.y;
                    if (!(y > np.w))
                        y = np.w;
                    np.y = y;
                    float t = dt / pool->config->life;
                    CVec4 pt;
                    pt = np;
                    CVec4 col = Lerp(pool->colourA, pool->colourB, t);
                    float fade = 1.0f - pt.z / pool->fadeHeight;
                    *(RwV3d *)p = *(RwV3d *)&pt;
                    p += 3;
                    int a = FloatToInt(fade * col.w);
                    int r = FloatToInt(col.x);
                    int g = FloatToInt(col.y);
                    int bl = FloatToInt(col.z);
                    *p++ = (((((a << 8) | (r & 0xFF)) << 8) | (g & 0xFF)) << 8) | (bl & 0xFF);
                    count++;
                }
            }
        }
        if (count == 0)
            p--;
        else
            *hdr = (((count * 4) << 18) & 0xFFFC0000) + 0x40001818;
    }
    *p++ = 0x417FC;
    *p++ = 0;
    D3DDevice_EndPush(p);
}

// FUNCTION: 0x00044470
// The real d3d8ltcg SetTransform is inlined; its dirty-flag load stays after the rep movsd only
// because D3D__DirtyFlags is address-taken in the full program (escaped in the driver, as 0x43020).
// Point sprites on stage 3: texture * diffuse with alpha kill, blending on, z-test LESS without
// writes, point scaling with only the constant term, identity world, FVF xyz|diffuse.
void BeginSparks()
{
    DWORD zero = FtoDW(0.0f);
    DWORD maxSize = FtoDW(64.0f);      // 0x35BF1C is the pooled 64.0f literal
    RwXbSetStageState(3, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    RwXbSetStageState(3, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(3, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    RwXbSetStageState(3, D3DTSS_ALPHAKILL, D3DTALPHAKILL_ENABLE);
    RwXbSetStageState(3, D3DTSS_COLOROP, D3DTOP_MODULATE);
    RwXbSetStageState(3, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    RwXbSetStageState(3, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_POINTSCALEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_POINTSIZE_MIN, zero);
    RwXbSetRenderState(D3DRS_POINTSIZE_MAX, maxSize);
    RwXbSetRenderState(D3DRS_POINTSCALE_A, zero);
    RwXbSetRenderState(D3DRS_POINTSCALE_C, zero);

    __declspec(align(16)) D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DDevice_SetTransform(D3DTS_WORLD, &identity);
    D3DDevice_SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    D3DDevice_SetPixelShader(0);
}

// g11: the game's DrawSparks is in stack-alignment mode (its caller CoronaFxDraw 0x17F7E0 holds CVec4s, so its
// EBX parameter is re-homed: `push ebx; mov ebx,[esp+8]`, R7a/esc15) but DrawSparkList below it takes the pool
// directly in EBX: alignment mode follows the call graph AS WRITTEN, so the list call sits in an inline helper
// in the original (esc568's wrapper, here as the game's own structure). With the direct call the whole-program
// link re-homed DrawSparkList's pool (`push ebx; mov ebx,[ebp+8]`) and DrawSparks kept it in ESI and pushed it.
// (Named so that no tool matching the map by substring confuses it with DrawSparkList itself.)
static __forceinline void SparkListDrawInline(CSparkPool *pool)
{
    DrawSparkList(pool);
}

// FUNCTION: 0x00044860
// pool on the stack, loaded into EBX (the re-homed form; no CONV_STACK needed since g11).
void DrawSparks(CSparkPool *pool)
{
    switch (pool->blendMode) {
    case 0:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case 1:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    }
    DWORD scaleB = FtoDW(g_k3A5600);
    g_rwXbStageTexture[3] = pool->texture;
    RwXbSetRenderState(D3DRS_POINTSIZE, pool->pointSize);
    RwXbSetRenderState(D3DRS_POINTSCALE_B, scaleB);
    RwXbFlushRenderStates();
    SparkListDrawInline(pool);
}

// FUNCTION: 0x00044a20
// Stage 3 back to disabled/wrapping, normal blending, point sprites off.
void EndSparks()
{
    RwXbSetStageState(3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(3, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(3, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(3, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(3, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_POINTSCALEENABLE, FALSE);
    g_rwXbStageTexture[3] = NULL;
}
