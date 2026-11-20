// render_020 (config/tu_split.csv tu 82, 0x44170-0x44BF0, .CRT$XCU segment 76).
// Drawing the spark pools (render/sparkpool.h) as point sprites. The caller at 0x17F83A runs
// 0x44470 (set-up), DrawSparks for each of 4 pools (stride 0xE150), then EndSparks.
// Not yet attempted: 0x44170 (DrawSparkList, 0x2E9 bytes, pool in EBX): writes the points straight
// into the push buffer (D3DDevice_BeginPush 0x351C20, NV2A methods 0x417FC / 0x59001818).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/sparkpool.h"
#include <d3dx8math.h>
#include "core/vec4.h"
#include "core/ftoi.h"
#include "core/rdataconst.h"            // g_k3A5600
#include "core/conv.h"                  // CONV_STACK_ASM

extern float g_worldTime;               // 0x0060EA20


#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS) || defined(B3_WHOLE_PROGRAM)   // (g8: B3_WHOLE_PROGRAM = tools/ltcgfull.py only, never the harness: whole-program link 3449 -> 3450 (+0x5F4A0 flipper), 0 lost, DrawSparks 34 -> 32, DrawSparkList 255 = pool on the stack here, EBX in the game) (mvp_loop57: ran in the crash state without fault, r4/r5) disabled for the harness: it cannot link it next to the real d3d8ltcg.lib without regressing DrawSparks
        // 0x44860 (its stand-in keeps the pool in EBX); enable once BeginPush can be kept out of line. MVP links build it
        // (mvp_loop54: the body re-read against 0x44170-0x44461, it follows the disassembly).
// esc75: still harness-only-stand-in. Cause, exactly: in the small harness module LTCG inlines the lib's
// D3DDevice_BeginPush into this body; the extra register pressure takes EBX, so `pool` arrives on the stack and
// DrawSparks 0x44860 pushes it (`push esi; call`) where the game passes it in EBX (0x44860 MATCH -> differs). In the
// final link (finallink_esc74, ours 0x3F570) BeginPush stays out of line as in the game and the body lines up; the
// only entry difference there is `push ebx; mov ebx,[ebp+8]` (pool re-homed, R7a), so the fix belongs to the
// final link, not to this body. Module-size dependent inlining: final-link.md esc59.
// The pool as DrawSparkList sees it: 400 blocks (the placeholder CSparkPool::blocks is 100), then the
// config and the two end colours of the colour ramp.
struct CSparkPoolFull
{
    char         _pad0[0x10];
    CSparkBlock  blocks[400];               // +0x0010 (400 * 0x90 ends at +0xE110: no pad; mvp_loop54 r2 faulted
                                            // reading config at +0xE1D0 with the old 0xC0-byte pad here)
    char        *config;                    // +0xE110 (+0x0C life, +0x48 gravity)
    char         _padE114[0xE11C - 0xE114];
    float        fadeHeight;                // +0xE11C
    char         _padE120[0xE130 - 0xE120];
    CVec4        colourA;                   // +0xE130
    CVec4        colourB;                   // +0xE140
};

// FUNCTION: 0x00044170 DrawSparkList (NONMATCHING the real d3d8ltcg.lib inlines D3DDevice_BeginPush (CIL) where the game calls 0x351C20 out of line with `push 0x1908`; every offset after the entry then differs (frame 0x84 vs 0x98), so the body is unverified; the chunk/block/spark loops, Lerp colour ramp and ARGB packing are written from the disassembly; tried: PIN_FUNC and an address-taken BeginPush, /d2 inline thresholds (-inlT30: out of line but with the lib wrapper convention esi=count+1), BeginPush/EndPush stand-ins (pusher.obj still pulled: duplicate COMDAT), FloatToInt for the colour bytes)
// Writes every live spark as a point (x y z, packed ARGB) straight into the push buffer, in four
// chunks of 100 blocks. pool in EBX.
void DrawSparkList(CSparkPool *poolIn)
{
    CSparkPoolFull *pool = (CSparkPoolFull *)poolIn;
    float now = g_worldTime;
    DWORD *p = D3DDevice_BeginPush(0x1908);
    *p++ = 0x417FC;
    *p++ = 1;
    CSparkBlock *blk = pool->blocks;
    for (int chunk = 4; chunk != 0; chunk--) {
        DWORD *hdr = p;
        *p++ = 0x59001818;
        int count = 0;
        for (int b = 100; b != 0; b--, blk++) {
            for (int j = 0; j < 4; j++) {
                float t0 = blk->startTime[j];
                float dt = now - t0;
                if (t0 < now && now - *(float *)(pool->config + 0xC) < t0) {
                    CSpark *sp = &blk->spark[j];
                    float h = dt * dt * 0.5f;
                    float gh = *(float *)(pool->config + 0x48) * h;
                    CVec4 acc;
                    acc.x = h; acc.z = h; acc.y = gh; acc.w = gh;
                    CVec4 np = Vec4Add(Vec4Add(((CVec4 *)&sp->vel)[0] * dt, ((CVec4 *)&sp->pos)[0]), acc);
                    np.y = (np.y > np.w) ? np.y : np.w;
                    CVec4 pt;
                    pt = np;
                    float t = dt / *(float *)(pool->config + 0xC);
                    CVec4 col = Lerp(pool->colourA, pool->colourB, t);
                    float fade = 1.0f - pt.z / pool->fadeHeight;
                    int a = FloatToInt(col.w * fade);
                    int r = FloatToInt(col.x);
                    int g = FloatToInt(col.y);
                    int bl = FloatToInt(col.z);
                    *(RwV3d *)p = *(RwV3d *)&pt;
                    p += 3;
                    *p++ = (((((a << 8) | (r & 0xFF)) << 8) | (g & 0xFF)) << 8) | (bl & 0xFF);
                    count++;
                }
            }
        }
        if (count == 0)
            p--;
        else
            *hdr = ((count << 20) & 0xFFFC0000) + 0x40001818;
    }
    *p++ = 0x417FC;
    *p++ = 0;
    D3DDevice_EndPush(p);
}
#endif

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

// FUNCTION: 0x00044860
void DrawSparks(CSparkPool *pool)
{
    CONV_STACK_ASM(pool);   // esc692: plain cdecl in the game (pool pushed); ESI in the whole-program link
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
    DrawSparkList(pool);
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
