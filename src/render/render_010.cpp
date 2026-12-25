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
#include "core/inobject.h"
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
#include "vehicle/surfaces.h"                       // g_crashCueTable (0x737680, inside the 0x737674 table)
#include "core/matrix.h"
#include "world/environment.h"                      // g_environment
#include <xgmath.h>

int FrustumTest(void *frustum, const void *corners);   // 0x1B23F0 (RW, cdecl): gm+0x680 vs 8 corners

extern "C" void LightDraw(int a, int b, int c);    // 0x1D7D10 (RW draw, cdecl)
extern CLightVolume g_lightVolume;                  // 0x00549E50
struct CSnapSession;
#define g_session IN_OBJECT(g_game, 0x2e1d0, CSnapSession **)  // 0x004D5370

template <typename T>
static __forceinline T &F(const void *base, int offset)
{
    return *(T *)((char *)base + offset);
}

// FUNCTION: 0x0003A840
// f37c 6 -> MATCH: the four products live in an array `__m128 a[4]`, transposed with xmmintrin's own
// _MM_TRANSPOSE4_PS and summed a[0] + (a[1] + (a[2] + a[3])). Array elements are not forwarded into the add tree
// (named __m128 locals are, and the tree is then walked right operand first): the shuffles are emitted in statement
// order (first user of a value on the copy, last in place) and each addps writes its left operand; the row loads then
// follow the products' natural order 0,1,2,3.
// Superseded notes (f9b 51 -> 6, named locals: the transpose written out with the two 0x44 shuffles first (t0, t1, then the 0xEE pair t2, t3; xmmintrin's _MM_TRANSPOSE4_PS orders them t0, t2, t1, t3): the a2 copy is then made while a1 is still live, the loop needs a sixth register (XMM5) and only rows 2/3 are hoisted, as in the game; the sum as (r1 + (r3 + r2)) + r0 gives the game's copy/in-place shuffles (r0 and r2 on the copies); left, 6 rows: the game adds INTO the copies (addps r2,r3 / r1,r2 / r0,r1 = r0 + (r1 + (r2 + r3)) evaluated left to right) where ours adds r3 += r2, r1 += .., r1 += r0, and it loads row 0 before row 1; tried f9b (92 variants): all 8 operand orders of the add chain x mul order a1,a0 / a0,a1 x r statement orders (s1/s2 32, s3/s4 16-18, s5 8, s6 6, s7/s8 23-25; statement order of the r's and the mul order of a0/a1 never matter: the shuffles are forwarded into the add tree and evaluated right operand first), t orders 0213 (20), 2301 (16-18), 1032 (= 0123), vp as the left mul operand (46), the sum as statements / CVec4 += / Vec4Add / a TU-local class with member or free operator+ (same code as the intrinsic tree of the same shape); older notes: prologue, range tests, calls and loop shape match; the 4x4 product loop hoists matrix rows 0,2,3 into XMM5-7 where the game hoists only rows 2,3 (XMM6/7) and keeps row 0/1 loads in the loop, so the shuffle registers and the loop-head pad differ; tried: lo/hi shuffle order x2, a0..a3 mul order, zero-store order, dir/eye slot sharing (block scope), guard-then-for vs for; esc109: _MM_TRANSPOSE4_PS + ((r2 + r3) + r1) + r0 54 -> 51, r0 + (r1 + (r2 + r3)) 54, a0-first mul order 56; the row-0 hoist stays; hk3_11: mul order 2,3,1,0 60, rows copied to locals 53, vp-first operand 70, do-while inner loop 51 (game's loop is a do-while with a jmp over a pad to the body), suspect: the game keeps rows 0/1 loaded in the loop (register pressure), ours hoists row 0; esc370: the transpose written out in the game's shuffle order (t2,t0,t1,t3 then r2,r3,r1,+,r0: 55; t0,t2,..: 54; one nested expression: 55), `const CVec4 *R = M.row` 51, vp copied to a local 95, an out pointer stepped per row 64, a0-first mul + r0 + (r1 + (r2 + r3)) 56, w stores in row order 53; everything outside the 4x4 loop matches; best score 51)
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
            __m128 a[4];
            a[0] = _mm_mul_ps(M.row[0].v, vp.v);
            a[1] = _mm_mul_ps(M.row[1].v, vp.v);
            a[2] = _mm_mul_ps(M.row[2].v, vp.v);
            a[3] = _mm_mul_ps(M.row[3].v, vp.v);
            _MM_TRANSPOSE4_PS(a[0], a[1], a[2], a[3]);
            out[i].v = _mm_add_ps(a[0], _mm_add_ps(a[1], _mm_add_ps(a[2], a[3])));
        }
        // k3x: the public call, here and in the Lit draw below: LTCG compiles the functions layer by layer (call depth), and with the d3d8.h
        // wrapper in both they stand in one layer. Else the Lit draw comes right before 0x38200 and leaves it without EBX (link: 57 rows).
        D3DDevice_SetVertexShaderConstant(16, out, 4);
        const char *vb = (const char *)lv->vertexBuffer;
        LightDraw(6, F<int>(vb, 0xC), F<int>(vb, 0x10));
    }
}

// The game calls CVec4::Normalise (0x11640) out of line here: only this wrapper sits under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void NormaliseOutOfLine(CVec4 &v)
{
    v.Normalise();
}
#pragma inline_depth()

// core/matrix.h's TransformPointsInline as a forced inline: the whole-program link calls that one out of line in
// LightVolumeDrawInstancesLit, where the game has the loop (and the EBX frame that comes with it).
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
// i6b 101 -> MATCH: the copy C is made once in each arm of `hasMatrix` (VC hoists it, but the two copies count as uses of
// M.row[3] and keep it in XMM2 over the joins); the axes are three separate CVec4 (a CMatrix leaves a 16-byte hole for its
// unused fourth row); the light's y and z terms are bound to references before the x term is made.
// Superseded notes (h16b 132 -> 101: the axes' rows in the game's order (z, y, x), the transposition through three named temporaries, the light's sum in a named vector (~1,000 climber builds). Left: M.row[3] kept in XMM2 over the hasMatrix arm (a named __m128 for it changes nothing), and C / the two 0.5f temporaries in the frame. h14b 169 -> 132; in the whole-program link 610 -> 138 with TransformPointsForced: the axes copied row 2 first, k[2] built with `= / += / +=`, the first two swaps started from the lower row (1,600 climber builds). Left: 50 slot rows (the frame order looks like reference count / size: M needs one more reference, C about two, to come above the two 0.5f temporaries and the axes). h11b 222 -> 169:the three normalised axes are the rows of one CMatrix, which puts C below M in the frame as in the game (its three slots -0xc0 / -0xd0 / -0xe0 run downwards though, ours upwards). `C = lv->matrix * M` scores 161 but the game passes C (`lea edx,[ebp-0xb0]`). ~450 climber builds over copies, helpers, scopes. w51l 222 re-measured, not edited (no new lever: the notes below already cover the frame order, 175 with &M, and every copy/association form); w49ab 222 re-measured, not edited (f21a's 55 variants cover the source forms; the frame order t1/t2 below M / C above a,b,c is still the whole diff: slot order did not follow declaration order or block scope in the sister 0x182CB0 either, but a named local read twice moved the instruction count there); f27a 222, unchanged: re-measured, 136 of the differing rows are the frame order alone (game from the top: M -0x60, t1/t2 -0x64/-0x68, C -0xb0, then a/b/c; ours M, a/b/c, C -0xd0 with t1/t2 above M) plus the row-3 register kept from the distance. Tried f27a: `k[0] *= 0.5f` 222, a named `spun` product copied into C 234, one named `half` for both scales 236; `C = lv->matrix * M` 175 again (not the game's argument, f21a). f21a 243 -> 222 (insns 310 vs 311): W's rows are `_mm_store_ps(&W.row[i].x, M.row[i].v)` (the game's `lea reg,[W.row]; movaps [reg],xmm`; CVec4 operator= / `.v =` / a row pointer store directly). Left: (1) the frame: the game's priority order from the top is m, dst, inst, n, d2, M, t1, t2 (the two `* 0.5f` temporaries, at -0x64/-0x68), C, a, b, c, light, here, pc, k, W, P, corners, product temp; ours d2 before n, t1/t2 ABOVE M (so the frame is 16 smaller) and a/b/c above C. Diagnostic only: passing &M instead of &C to either the spin product or TransformPointsInline gives the game's frame size, n/d2 and t1/t2 slots (175, 311 insns) but the game passes &C to both, and C still sits below a/b/c; removing reads moves an object DOWN (no swaps: a/b/c below W; half the xyz copies: C below pc). (2) the game keeps M.row[3] in XMM2 from the distance to W.row[3] (reloaded at the end of the spin block and after FrustumTest) and M.row[0] in XMM7 from W to `a` across XGMatrixMultiply (ours keeps row 2 in XMM7 for c). (3) the 3x3 transpose swaps use three registers in the game with other load order, and `test dirty,0x10` is hoisted above them. No change (222): the instance copy as a POD / XGMATRIX assignment, C built row by row or through a reference, the xyz copies through CopyXyz / CopyRot helpers, float pointers or XGMATRIX members, a/b/c by `.v`, constructor or a GetAxes helper, k[2] through operators, every association of its sum (220-223), pc filled by statements, M at function scope; worse: `M = *(CMatrix *)inst` (324), `CMatrix C = M` / memcpy (369), XGVECTOR4 row copies (292), saved-float transpose (226); a/b/c as one array moves here/pc to the game's slots (212) but not a/b/c. Earlier: w32d 686 -> 243 (insns 308 vs the game's 311; mnemonic skeleton diff 298 -> 35 of 619): the distance is `CVec4 here = *(CVec4 *)eye` (dword copy, per iteration) + Vec4Sub(here, M.row[3]) + LengthSq (the game's subps/mulps/shufps + the [ebp-0x14] store/reload); `CMatrix C; C = M` (4 movaps, not rep movsd); the 12 xyz copies from the product written out (a loop was a GPR dword loop); W is a CMatrix built row by row with .w stored after (0/0/0/1), not an XGMATRIX built by element; type 9: CVec4 light = dword copy of the environment light row, a/b/c assigned from M rows (movaps), Normalise out of line through a forwarding wrapper under inline_depth(0) (the game calls 0x11640 three times), k[2] = L*a + L*b + L*c as three mulps (the game computes it BEFORE k[0]/k[1]), k[0] = w column * 0.5, k[1] = k[0] * 0.5 as CVec4::operator*(float) (the temp-slot lea/movss/shufps), then the game's inline `if (!(D3D dirty flags & 0x10)) copy 12 dwords to 0x360438` before the SetVertexShaderConstantNotInlineFast call; `if (n <= 0) return; inst = m` (the `mov esi,ecx` after the jle). Harness: the SetVertexShaderConstant4 stand-in is now a call-free MMX leaf like the game's 0x34F8F0 (pinned, ecx=reg edx=data): 268 -> 243 (an opaque call made XMM values reload). Left (243): the frame (game 0x288, ours 0x278: the game puts C at -0xb0 above a/b/c, light and eye; ours puts a/b/c next to M: slot order follows IL reference counts), n/d2 slots swapped ([ebp-0x10]/[-0x14]), the game keeps M.row[0] in XMM7 and row 3 in XMM2 across the W build and the XGMatrixMultiply call (ours reloads), W's rows go through `lea reg; movaps [reg]` in the game (CVec4::operator= through a pointer) and direct in ours; older: (draft: written from the disassembly, never matched; p557 made it harness-visible;
// esc459: m now arrives in ECX, ret 8 (convention as the game) by walking a copy `inst` (the game spills it to
// [ebp-0xc]); score 686 unchanged. Next: the game copies the eye (gm+0x660 = 0x4D67D0) per iteration with integer
// moves and does the distance as a CVec4 subtract from M.row[3] (movaps [ebp-0x30]); our scalar dx/dy/dz differ)
// ---- 0x3AAD0: the same draw for spinning types (lv+0xC0) and type 9 (24-byte vertices, lit) ----
// AL=count, ECX=mats, stack lv/all, ret 8. Differences from 0x3A840: rangeMode 1 tests only the
// near distance; a spinning volume premultiplies the instance by its spin matrix (lv+0x80, CMatrix::
// operator* 0x116E0, only xyz of each row taken over); unless `all` the volume box (lv corners,
// through the full instance rows) is frustum-tested (0x1B23F0 with gm+0x680) instead of the
// half-space test; VS c112.. = transpose(W * gm+0x580) (XGMatrixMultiply 0x1CF153); type 9 sets
// VS 0x64..0x66 (the environment light of this view, g_environment+0xB0+view*0x40, against the
// normalised, transposed 3x3 of the instance, and the w column times 0.5 and 0.25) where the
// others set PS c2 = (w column, 0).
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all)
{
    const char *gm = (const char *)&g_graphicsManager;
    const float *eye = (const float *)(gm + 0x660);
    int n = count;
    if (n <= 0)
        return;
    const CMatrix *inst = (const CMatrix *)m;   // esc459: a walking copy (the game spills it to [ebp-0xc]; m itself arrives in ECX)
    for (; n > 0; n--, inst++) {
        CMatrix M;
        memcpy(&M, inst, sizeof(M));
        CVec4 here = *(const CVec4 *)eye;
        CVec4 d = Vec4Sub(here, M.row[3]);
        float d2 = LengthSq(d);
        if (lv->rangeMode == 1) {
            if (d2 > lv->nearSq)
                continue;
        } else {
            if (lv->rangeMode == 2 && lv->nearSq > d2)
                continue;
            if (d2 > lv->farSq)
                continue;
        }
        CMatrix C;
        if (lv->hasMatrix) {
            C = M;
            C = lv->matrix * C;
            M.row[0].x = C.row[0].x;
            M.row[0].y = C.row[0].y;
            M.row[0].z = C.row[0].z;
            M.row[1].x = C.row[1].x;
            M.row[1].y = C.row[1].y;
            M.row[1].z = C.row[1].z;
            M.row[2].x = C.row[2].x;
            M.row[2].y = C.row[2].y;
            M.row[2].z = C.row[2].z;
            M.row[3].x = C.row[3].x;
            M.row[3].y = C.row[3].y;
            M.row[3].z = C.row[3].z;
        } else {
            C = M;
        }
        if (!all) {
            CVec4 corners[8];
            TransformPointsForced(&C, corners, lv->corners, 8);     // the game inlines the SSE asm transform
            if (!FrustumTest((void *)(gm + 0x680), corners))
                continue;
        }
        CMatrix W;
        XGMATRIX P;
        const CVec4 &right = M.row[0];
        _mm_store_ps(&W.row[0].x, right.v);     // f21a: the game stores each row through a `lea`'d pointer
        _mm_store_ps(&W.row[1].x, M.row[1].v);
        _mm_store_ps(&W.row[2].x, M.row[2].v);
        _mm_store_ps(&W.row[3].x, M.row[3].v);
        W.row[0].w = 0.0f;
        W.row[1].w = 0.0f;
        W.row[2].w = 0.0f;
        W.row[3].w = 1.0f;
        XGMatrixMultiply(&P, (XGMATRIX *)&W, (XGMATRIX *)(gm + 0x580));
        XGMatrixTranspose(&P, &P);
        D3DDevice_SetVertexShaderConstant(16, &P, 4);
        if (*lv->type == 9) {
            CVec4 light = *(const CVec4 *)((const char *)&g_environment + 0xB0 + F<int>(&g_environment, 0x130) * 0x40);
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
            D3DDevice_SetVertexShaderConstant(4, k, 3);     // (b4x) d3d8ltcg's body expands here (the shadow copy at 0x360438)
        } else {
            float pc[4] = { M.row[0].w, M.row[1].w, M.row[2].w, 0.0f };
            D3DDevice_SetPixelShaderConstant(2, pc, 1);
        }
        const char *vb = (const char *)lv->vertexBuffer;
        LightDraw(6, F<int>(vb, 0xC), F<int>(vb, 0x10));
    }
}

// (The B3_MVP draft of the instanced-scenery tail of 0x1ADD60, Mvp_DrawStreamInstances_1ADD60, was removed
// as unreferenced: p593.)
