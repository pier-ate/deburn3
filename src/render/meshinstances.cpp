// Draws one mesh many times, once per world matrix: the street furniture and the near trees (lamp posts, signs, banners), and
// the props that a crash knocks over (0x1ACE00). The data they come from:
//   g_streamIndex+0x38: 0x70-byte records, one per kind of prop (count +0x34): box (+0x00 max, +0x10 min), vertex buffer
//   (+0x20, draw arguments +0x2C/+0x30), a second one for the distance (+0x34), materials +0x5C/+0x5E (into g_streamIndex+8,
//   0x28-byte records), flags +0x62 (1: has the second buffer, 2: a third one +0x48 for the cube map, 4: spins), near/far
//   distances +0x64/+0x68, turns per second +0x6C.
//   Each block of the stream (stream+0x10C, 17 of them) points at { char counts[kinds]; float (*mats[kinds])[16]; }.
//   The crash props use the kinds at g_streamIndex+0x3C and the matrices of the table 0x737674.
#include "core/inobject.h"
#include <xtl.h>
#include <string.h>
#include "render/instancedmesh.h"
#include "render/graphicsmgr.h"
#include "world/worldstream.h"
#include "vehicle/entitycontacts.h"                 // g_loosePropTable (0x737680, inside the 0x737674 table)
#include "core/matrix.h"
#include "world/environment.h"                      // g_environment
#include <xgmath.h>

int FrustumTest(void *frustum, const void *corners);   // 0x1B23F0: gm+0x680 vs 8 corners

extern "C" void LightDraw(int a, int b, int c);    // 0x1D7D10 (RenderWare)
extern CInstancedMesh g_instancedMesh;                  // 0x00549E50
// FUNCTION: 0x0003A840
// Draws `count` instances of the mesh, one 4x4 world matrix each. Range test against the eye gm+0x660 (EMeshRange;
// always within far), unless `all` also a test for being in front of the eye (view
// axis gm+0x690). The matrix's w column is the instance's colour (pixel-shader constant 2); the rest times the
// view-projection gm+0x5C0 goes to the vertex shader. The products must stay an array, a[4], with this sum.
void __stdcall DrawMeshInstances(CInstancedMesh *lv, char count, const float *m, char all)
{
    CVec4 negDir;
    {
        CVec4 dir = ((const CVec4 *)g_graphicsManager.m_viewFrustum)[1];
        negDir = -dir;
    }
    CVec4 eye = *(const CVec4 *)g_graphicsManager.m_eye;
    int n = count;
    if (n <= 0)
        return;
    const CVec4 *inst = (const CVec4 *)m;
    for (; n > 0; n--, inst += 4) {
        CVec4 toInst = Vec4Sub(inst[3], eye);
        float distSq = LengthSq(toInst);
        if (lv->rangeMode == MESHRANGE_NEAR && distSq > lv->nearSq)
            continue;
        if (lv->rangeMode == MESHRANGE_FAR && lv->nearSq > distSq)
            continue;
        if (distSq > lv->farSq)
            continue;
        if (!all && 0.0f > toInst.Dot(negDir))
            continue;
        CMatrix M = *(const CMatrix *)inst;
        float colour[4] = { M.row[0].w, M.row[1].w, M.row[2].w, M.row[3].w };
        D3DDevice_SetPixelShaderConstant(2, colour, 1);
        M.row[2].w = 0.0f;
        M.row[0].w = 0.0f;
        M.row[1].w = 0.0f;
        M.row[3].w = 1.0f;
        CVec4 out[4];
        for (int i = 0; i < 4; i++) {
            const CVec4 &vp = ((const CVec4 *)g_graphicsManager.m_viewProjTransposed)[i];
            __m128 a[4];
            a[0] = _mm_mul_ps(M.row[0].v, vp.v);
            a[1] = _mm_mul_ps(M.row[1].v, vp.v);
            a[2] = _mm_mul_ps(M.row[2].v, vp.v);
            a[3] = _mm_mul_ps(M.row[3].v, vp.v);
            _MM_TRANSPOSE4_PS(a[0], a[1], a[2], a[3]);
            out[i].v = _mm_add_ps(a[0], _mm_add_ps(a[1], _mm_add_ps(a[2], a[3])));
        }
        // Must stay the public call, here and in the Lit draw below: the direct one changes 0x38200.
        D3DDevice_SetVertexShaderConstant(16, out, 4);
        const SMeshBuffer *vb = (const SMeshBuffer *)lv->vertexBuffer;
        LightDraw(D3DPT_TRIANGLESTRIP, vb->count, vb->indices);
    }
}

// The game calls CVec4::Normalise (0x11640) out of line here: only this wrapper sits under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void NormaliseOutOfLine(CVec4 &v)
{
    v.Normalise();
}
#pragma inline_depth()

// core/matrix.h's TransformPointsInline, always expanded: that one would become a call in DrawMeshInstancesLit.
// HAND-ASM: Criterion's inline asm, as in core/matrix.h.
static __forceinline void TransformPointsForced(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        movaps  xmm7, [esi + 0x30]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        addps   xmm0, xmm7
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    TransformPointsInline(m, dst, src, count);
#endif
}

// FUNCTION: 0x0003AAD0
// The same draw for kinds that spin (lv+0xC0) and for TRACKMATERIAL_24_BYTE (lit). Differences from 0x3A840: MESHRANGE_NEAR
// tests only the near distance; a spinning mesh multiplies its spin matrix (lv+0x80) in; unless `all`, the mesh's box is
// tested against the view (0x1B23F0); the 24-byte kind sends the direction to the sun, meant to be turned into the instance's
// axes, and its colour times 0.5 and 0.25, to the vertex shader, the others the colour to the pixel shader.
// Probably a mistake of the original: `lit` multiplies component by component, without first spreading light.x, .y and .z over a
// vector each (0x3AF14 to 0x3AF32), so that each component of the light is only scaled. It is right for an instance that is not turned.
// Must stay: `spun` copied in both arms of hasMatrix, three separate axes, litZ and litY named in front of lit.
void __stdcall DrawMeshInstancesLit(char count, const float *m, CInstancedMesh *lv, char all)
{
    const float *eye = g_graphicsManager.m_eye;
    int n = count;
    if (n <= 0)
        return;
    const CMatrix *inst = (const CMatrix *)m;   // must stay a copy that walks
    for (; n > 0; n--, inst++) {
        CMatrix M;
        memcpy(&M, inst, sizeof(M));
        CVec4 here = *(const CVec4 *)eye;
        CVec4 toEye = Vec4Sub(here, M.row[3]);
        float distSq = LengthSq(toEye);
        if (lv->rangeMode == MESHRANGE_NEAR) {
            if (distSq > lv->nearSq)
                continue;
        } else {
            if (lv->rangeMode == MESHRANGE_FAR && lv->nearSq > distSq)
                continue;
            if (distSq > lv->farSq)
                continue;
        }
        CMatrix spun;                               // the placement with the mesh's spin, if it has one
        if (lv->hasMatrix) {
            spun = M;
            spun = lv->matrix * spun;
            M.row[0].x = spun.row[0].x;
            M.row[0].y = spun.row[0].y;
            M.row[0].z = spun.row[0].z;
            M.row[1].x = spun.row[1].x;
            M.row[1].y = spun.row[1].y;
            M.row[1].z = spun.row[1].z;
            M.row[2].x = spun.row[2].x;
            M.row[2].y = spun.row[2].y;
            M.row[2].z = spun.row[2].z;
            M.row[3].x = spun.row[3].x;
            M.row[3].y = spun.row[3].y;
            M.row[3].z = spun.row[3].z;
        } else {
            spun = M;
        }
        if (!all) {
            CVec4 corners[8];
            TransformPointsForced(&spun, corners, lv->corners, 8);
            if (!FrustumTest((void *)g_graphicsManager.m_viewFrustum, corners))
                continue;
        }
        CMatrix world;
        XGMATRIX worldViewProj;
        const CVec4 &left = M.row[0];
        _mm_store_ps(&world.row[0].x, left.v);     // must stay stores through pointers
        _mm_store_ps(&world.row[1].x, M.row[1].v);
        _mm_store_ps(&world.row[2].x, M.row[2].v);
        _mm_store_ps(&world.row[3].x, M.row[3].v);
        world.row[0].w = 0.0f;
        world.row[1].w = 0.0f;
        world.row[2].w = 0.0f;
        world.row[3].w = 1.0f;
        XGMatrixMultiply(&worldViewProj, (XGMATRIX *)&world, (XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
        XGMatrixTranspose(&worldViewProj, &worldViewProj);
        D3DDevice_SetVertexShaderConstant(16, &worldViewProj, 4);
        if (*lv->type == TRACKMATERIAL_24_BYTE) {
            CVec4 light = g_environment.m_entries[g_environment.m_entry].m_sunDir;
            CVec4 xAxis;
            CVec4 yAxis;
            CVec4 zAxis;
            yAxis = M.row[1];
            xAxis = M.row[0];
            zAxis = M.row[2];
            NormaliseOutOfLine(xAxis);
            NormaliseOutOfLine(yAxis);
            NormaliseOutOfLine(zAxis);
            // the 3x3 transposed in place (w lanes untouched)
            float xy = xAxis.y;
            float xz = xAxis.z;
            xAxis.y = yAxis.x;
            xAxis.z = zAxis.x;
            zAxis.x = xz;
            float yz = yAxis.z;
            yAxis.x = xy;
            yAxis.z = zAxis.y;
            zAxis.y = yz;
            CVec4 k[3];
            const CVec4 &litZ = light * zAxis;
            const CVec4 &litY = light * yAxis;
            CVec4 lit = light * xAxis;
            lit += litY;
            lit += litZ;
            k[2] = lit;
            k[0].x = M.row[0].w;
            k[0].y = M.row[1].w;
            k[0].z = M.row[2].w;
            k[0].w = 0.0f;
            k[0] = k[0] * 0.5f;
            k[1] = k[0] * 0.5f;
            D3DDevice_SetVertexShaderConstant(4, k, 3);     // the library also keeps a copy at 0x360438
        } else {
            float pc[4] = { M.row[0].w, M.row[1].w, M.row[2].w, 0.0f };
            D3DDevice_SetPixelShaderConstant(2, pc, 1);
        }
        const SMeshBuffer *vb = (const SMeshBuffer *)lv->vertexBuffer;
        LightDraw(D3DPT_TRIANGLESTRIP, vb->count, vb->indices);
    }
}
