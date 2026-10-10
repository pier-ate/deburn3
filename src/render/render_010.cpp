// render_010 (config/tu_split.csv tu 68, 0x3A840-0x3B060): the instanced-mesh draws of a CLightVolume
// (include/render/lightvolume.h). Nothing here is a harness target yet: everything is an MVP draft
// from the disassembly (mvp_loop38), compiled only into the B3_MVP link.
//
// What these draw (mvp_loop38): the stream's instanced scenery. g_streamIndex+0x38 holds 0x70-byte
// instance-type records (count +0x34): a box (+0x00 max, +0x10 min), an embedded vertex buffer
// (+0x20, draw args at +0x2C/+0x30), a second LOD buffer (+0x34), the material indices +0x5C/+0x5E
// (into g_streamIndex+8, 0x28-byte records), flags +0x62 (1: has a far LOD, 4: spins), near/far
// distances +0x64/+0x68 and the spin rate +0x6C. Each stream block of row 2 (stream+0x10C, 17 of
// them) points at { char counts[types]; float (*mats[types])[16]; }: one 4x4 world matrix per
// instance. That is the street furniture and the near trees: lamp posts, signs, banners.
// The crash props (0x1ACE00) use the same draw with g_streamIndex+0x3C types and the matrices of
// the crash-prop table 0x737674.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include <xtl.h>
#include <string.h>
#include "render/lightvolume.h"
#include "render/graphicsmgr.h"
#include "world/worldstream.h"
#include "vehicle/surfaces.h"                       // g_crashCueCount (0x737680, inside the 0x737674 table)
#include "core/matrix.h"
#include "world/environment.h"                      // g_environment
#include <xgmath.h>

int FrustumTest(void *frustum, const void *corners);   // 0x1B23F0 (RW, cdecl): gm+0x680 vs 8 corners

extern "C" void LightDraw(int a, int b, int c);    // 0x1D7D10 (RW draw, cdecl)
extern CLightVolume g_lightVolume;                  // 0x00549E50
struct CSnapSession;
extern CSnapSession *g_session;                     // 0x004D5370

template <typename T>
static __forceinline T &F(const void *base, int offset)
{
    return *(T *)((char *)base + offset);
}

// FUNCTION: 0x0003A840 (NONMATCHING prologue, range tests, calls and loop shape match; the 4x4 product loop hoists matrix rows 0,2,3 into XMM5-7 where the game hoists only rows 2,3 (XMM6/7) and keeps row 0/1 loads in the loop, so the shuffle registers and the loop-head pad differ; tried: lo/hi shuffle order x2, a0..a3 mul order, zero-store order, dir/eye slot sharing (block scope), guard-then-for vs for)
// CLightVolume::DrawInstances. Draw `count` instances of the volume's mesh, one 4x4 world matrix each.
// stdcall (lv, count, mats, all), ret 0x10. Range test against the eye gm+0x660 (rangeMode 1: only
// within near, 2: only beyond near; always within far), a half-space test against the view axis
// gm+0x690 unless `all`, then PS c2 = the matrix's w column (the instance colour/fade), VS c112..115
// = the view-projection rows gm+0x5C0 times the matrix (w column cleared, m33 = 1), and one draw.
void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all)
{
    const char *gm = (const char *)&g_graphicsManager;
    CVec4 negDir;
    {
        CVec4 dir = F<CVec4>(gm, 0x690);
        negDir = -dir;
    }
    CVec4 eye = F<CVec4>(gm, 0x660);
    int n = count;
    if (n <= 0)
        return;
    const CVec4 *inst = (const CVec4 *)m;
    for (; n > 0; n--, inst += 4) {
        CVec4 d = Vec4Sub(inst[3], eye);
        float d2 = LengthSq(d);
        if (lv->rangeMode == 1 && d2 > lv->nearSq)
            continue;
        if (lv->rangeMode == 2 && lv->nearSq > d2)
            continue;
        if (d2 > lv->farSq)
            continue;
        if (!all && 0.0f > d.Dot(negDir))
            continue;
        CMatrix M = *(const CMatrix *)inst;
        float c[4] = { M.row[0].w, M.row[1].w, M.row[2].w, M.row[3].w };
        D3DDevice_SetPixelShaderConstant(2, c, 1);
        M.row[2].w = 0.0f;
        M.row[0].w = 0.0f;
        M.row[1].w = 0.0f;
        M.row[3].w = 1.0f;
        CVec4 out[4];
        for (int i = 0; i < 4; i++) {
            const CVec4 &vp = F<CVec4>(gm, 0x5C0 + i * 16);
            __m128 a1 = _mm_mul_ps(M.row[1].v, vp.v);
            __m128 a0 = _mm_mul_ps(M.row[0].v, vp.v);
            __m128 a2 = _mm_mul_ps(M.row[2].v, vp.v);
            __m128 a3 = _mm_mul_ps(M.row[3].v, vp.v);
            __m128 lo01 = _mm_shuffle_ps(a0, a1, 0x44);
            __m128 hi01 = _mm_shuffle_ps(a0, a1, 0xEE);
            __m128 lo23 = _mm_shuffle_ps(a2, a3, 0x44);
            __m128 hi23 = _mm_shuffle_ps(a2, a3, 0xEE);
            __m128 z = _mm_shuffle_ps(hi01, hi23, 0x88);
            __m128 w = _mm_shuffle_ps(hi01, hi23, 0xDD);
            __m128 y = _mm_shuffle_ps(lo01, lo23, 0xDD);
            __m128 zw = _mm_add_ps(z, w);
            __m128 x = _mm_shuffle_ps(lo01, lo23, 0x88);
            __m128 yzw = _mm_add_ps(y, zw);
            out[i].v = _mm_add_ps(x, yzw);
        }
        D3DDevice_SetVertexShaderConstant4(0x70, out);
        const char *vb = (const char *)lv->vertexBuffer;
        LightDraw(6, F<int>(vb, 0xC), F<int>(vb, 0x10));
    }
}

#ifdef B3_MVP

// ---- 0x3AAD0: the same draw for spinning types (lv+0xC0) and type 9 (24-byte vertices, lit) ----
// AL=count, ECX=mats, stack lv/all, ret 8. Differences from 0x3A840: rangeMode 1 tests only the
// near distance; a spinning volume premultiplies the instance by its spin matrix (lv+0x80, CMatrix::
// operator* 0x116E0, only xyz of each row taken over); unless `all` the volume box (lv corners,
// through the full instance rows) is frustum-tested (0x1B23F0 with gm+0x680) instead of the
// half-space test; VS c112.. = transpose(W * gm+0x580) (XGMatrixMultiply 0x1CF153); type 9 sets
// VS 0x64..0x66 (the environment light of this view, g_environment+0xB0+view*0x40, against the
// normalised, transposed 3x3 of the instance, and the w column times 0.5 and 0.25) where the
// others set PS c2 = (w column, 0).
static void Mvp_DrawInstancesB_3AAD0(CLightVolume *lv, char count, const float *m, char all)
{
    const char *gm = (const char *)&g_graphicsManager;
    const float *eye = (const float *)(gm + 0x660);
    for (int n = count; n > 0; n--, m += 16) {
        CMatrix M;
        memcpy(&M, m, sizeof(M));
        float dx = eye[0] - M.row[3].x, dy = eye[1] - M.row[3].y, dz = eye[2] - M.row[3].z;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (lv->rangeMode == 1) {
            if (d2 > lv->nearSq)
                continue;
        } else {
            if (lv->rangeMode == 2 && lv->nearSq > d2)
                continue;
            if (d2 > lv->farSq)
                continue;
        }
        CMatrix C = M;
        if (lv->hasMatrix) {
            C = lv->matrix * C;
            for (int r = 0; r < 4; r++) {
                M.row[r].x = C.row[r].x;
                M.row[r].y = C.row[r].y;
                M.row[r].z = C.row[r].z;
            }
        }
        if (!all) {
            __declspec(align(16)) float corners[8][4];
            for (int c = 0; c < 8; c++) {
                const CVec4 &p = lv->corners[c];
                for (int k = 0; k < 4; k++)
                    corners[c][k] = p.x * (&C.row[0].x)[k] + C.row[3].v.m128_f32[k] + p.y * (&C.row[1].x)[k]
                                  + p.z * (&C.row[2].x)[k];
            }
            if (!FrustumTest((void *)(gm + 0x680), corners))
                continue;
        }
        XGMATRIX W, P;
        for (int r = 0; r < 3; r++) {
            W.m[r][0] = (&M.row[r].x)[0];
            W.m[r][1] = (&M.row[r].x)[1];
            W.m[r][2] = (&M.row[r].x)[2];
            W.m[r][3] = 0.0f;
        }
        W.m[3][0] = M.row[3].x;
        W.m[3][1] = M.row[3].y;
        W.m[3][2] = M.row[3].z;
        W.m[3][3] = 1.0f;
        XGMatrixMultiply(&P, &W, (XGMATRIX *)(gm + 0x580));
        XGMatrixTranspose(&P, &P);
        D3DDevice_SetVertexShaderConstant4(0x70, &P);
        if (*lv->type == 9) {
            int view = F<int>(&g_environment, 0x130);
            const float *L = (const float *)((char *)&g_environment + 0xB0 + view * 0x40);
            CVec4 a = M.row[0], b = M.row[1], c = M.row[2];
            a.Normalise();
            b.Normalise();
            c.Normalise();
            // the 3x3 [a; b; c] transposed in place (w lanes untouched)
            float t;
            t = a.y; a.y = b.x; b.x = t;
            t = a.z; a.z = c.x; c.x = t;
            t = b.z; b.z = c.y; c.y = t;
            __declspec(align(16)) float k[12];
            k[0] = M.row[0].w * 0.5f;
            k[1] = M.row[1].w * 0.5f;
            k[2] = M.row[2].w * 0.5f;
            k[3] = 0.0f;
            for (int i = 0; i < 4; i++)
                k[4 + i] = k[i] * 0.5f;
            const float *pa = &a.x, *pb = &b.x, *pc = &c.x;
            for (int i = 0; i < 4; i++)
                k[8 + i] = L[i] * pa[i] + L[i] * pb[i] + L[i] * pc[i];
            D3DDevice_SetVertexShaderConstantNotInlineFast(0x64, k, 12);   // raw register (public 4..6)
        } else {
            float pc[4] = { M.row[0].w, M.row[1].w, M.row[2].w, 0.0f };
            D3DDevice_SetPixelShaderConstant(2, pc, 1);
        }
        const char *vb = (const char *)lv->vertexBuffer;
        LightDraw(6, F<int>(vb, 0xC), F<int>(vb, 0x10));
    }
}

static void DrawInstances(char count, const float *m, char all)
{
    CLightVolume *lv = &g_lightVolume;
    if (!lv->hasMatrix && *lv->type != 9)
        LightVolumeDrawInstances(lv, count, m, all);
    else
        Mvp_DrawInstancesB_3AAD0(lv, count, m, all);
}

// The per-block walk of 0x1ADD60 (both halves): blocks of row 2 (stream+0x10C), visibility at
// stream+0x58; forward when the material has flag 0x10, else from block 16 down to 0.
static void DrawTypeInBlocks(void *stream, int type, int mat)
{
    bool forward = (F<unsigned char>((void *)mat, 0x24) & 0x10) != 0;
    for (int k = 0; k < 17; k++) {
        int j = forward ? k : 16 - k;
        int vis = F<unsigned char>(stream, 0x58 + j * 2) & 3;
        char *blk = F<char *>(stream, 0x10C + j * 4);
        if (!vis || !blk)                           // (the original has no null test)
            continue;
        char cnt = F<char *>(blk, 0)[type];
        if (!cnt)
            continue;
        DrawInstances(cnt, F<float **>(blk, 4)[type], vis == 2);
    }
}

// ---- 0x1ADD60 tail: the instanced scenery (gm+0x59) ----
// For every instance type: Setup (0x3A740) its near mesh (vb rec+0x20, rangeMode = flags & 1,
// material +0x5C) and draw it in every visible block; if it has a far LOD (flags & 1), Setup that
// (vb rec+0x34, rangeMode 2, material +0x5E) and draw again.
extern "C" void __stdcall Mvp_DrawStreamInstances_1ADD60(void *stream)
{
    char *index = (char *)g_streamIndex;
    for (int i = 0; i < F<short>(index, 0x34); i++) {
        char *rec = F<char *>(index, 0x38) + i * 0x70;
        bool rotate = false;
        float spin = 0.0f;
        if (F<unsigned char>(rec, 0x62) & 4) {
            spin = F<float>(rec, 0x6C);
            rotate = true;
        }
        float nearSq = F<float>(rec, 0x64) * F<float>(rec, 0x64);
        float farSq = F<float>(rec, 0x68) * F<float>(rec, 0x68);
        char *mat = F<char *>(index, 8) + F<short>(rec, 0x5C) * 0x28;
        g_lightVolume.Setup(rec + 0x20, F<signed char>(rec, 0x62) & 1, *(const CLightBox *)rec, (int *)mat,
                            nearSq, farSq, spin, rotate);
        DrawTypeInBlocks(stream, i, (int)mat);
        if (F<unsigned char>(rec, 0x62) & 1) {
            mat = F<char *>(index, 8) + F<short>(rec, 0x5E) * 0x28;
            g_lightVolume.Setup(rec + 0x34, 2, *(const CLightBox *)rec, (int *)mat, nearSq, farSq, spin,
                                rotate);
            DrawTypeInBlocks(stream, i, (int)mat);
        }
    }
}

// ---- 0x1ACE00: the crash props (gm+0x5B) ----
// EDI = the crash-prop table 0x737674 { +4 matrices (0x40 each), +0xC loose count, +0x12 type count,
// +0x14 per-section count tables, +0x18 per-section entry lists, +0x1C loose entries }; stack: the
// number of linked sections (17), the base section and the 17 link offsets of the current block.
// An entry is { ushort matrix; byte type (loose list only); byte state } and state 2 is not drawn
// (the prop has been knocked loose and is drawn as an object). Skipped while the session's slot 44
// says so.
extern "C" void __stdcall Mvp_DrawCrashProps_1ACE00(char numLinks, short base, const signed char *offs)
{
    typedef bool (__fastcall *PFN)(void *, int);
    char *index = (char *)g_streamIndex;
    char *P = (char *)&g_crashCueCount - 0xC;       // 0x737674 (the data blob keeps the layout)
    void *obj = F<void *>(g_session, 0x1B8);
    if (obj && ((PFN)(*(void ***)obj)[44])(obj, 0))
        return;
    CLightVolume *lv = &g_lightVolume;
    for (int t = 0; t < F<unsigned char>(P, 0x12); t++) {
        char *rec = F<char *>(index, 0x3C) + t * 0x70;
        lv->nearSq = F<float>(rec, 0x64) * F<float>(rec, 0x64);
        lv->farSq = F<float>(rec, 0x68) * F<float>(rec, 0x68);
        lv->vertexBuffer = rec + 0x20;
        lv->rangeMode = 0;
        lv->hasMatrix = false;
        lv->SetBox(*(const CLightBox *)rec);
        lv->SetType((int *)(F<char *>(index, 8) + F<short>(rec, 0x5C) * 0x28));
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)lv->vertexBuffer, *lv->type == 9 ? 0x18 : 0x14);
        short n = F<short>(index, 0x54);
        for (int k = 0; k < numLinks; k++) {
            short s = (short)(offs[k] + base);
            if (s < 0)
                s = (short)(s + n);
            int sec = s % n;
            unsigned char cnt = F<unsigned char *>(F<char *>(P, 0x14), sec * 4)[t];
            if (!cnt)
                continue;
            unsigned char *list = F<unsigned char **>(F<char *>(P, 0x18), sec * 4)[t];
            for (int e = 0; e < cnt; e++) {
                unsigned char *ent = list + e * 4;
                if (ent[3] != 2)
                    DrawInstances(1, (const float *)(F<char *>(P, 4) + *(unsigned short *)ent * 0x40), 0);
            }
        }
        for (int e = 0; e < F<int>(P, 0xC); e++) {
            unsigned char *ent = (unsigned char *)P + 0x1C + e * 4;
            if (ent[2] == t && ent[3] != 2)
                DrawInstances(1, (const float *)(F<char *>(P, 4) + *(unsigned short *)ent * 0x40), 0);
        }
    }
}
#endif  // B3_MVP
