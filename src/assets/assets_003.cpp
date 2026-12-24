// Point skinning (config/tu_split.csv tu 420, 0x156AB0-0x156D50).
#include "assets/skin.h"
#include "core/conv.h"

// m14s (45 holds, 55 builds): with the old row first in all four sums (109) the game's loop comes out right, head and end copies too, as
// soon as the rows are summed in another order than `b` is loaded: sums 2,3,0,1 53, sums 3,2 last 55, loads 2,3,0,1 68; only the row
// numbers are then turned. Left in source order: m.row[2] stays in XMM1, which the game keeps free for the code behind the loop.
// m8s (12 forms, 45 holds): rows 2 / 3 summed in locals 109, with block borders in front of or behind the stores 147-183.
// FUNCTION: 0x00156ab0  (NONMATCHING i1c 61 -> 45: old row first in the sums of rows 0 and 1, product first in rows 2 and 3 (all 16 mixes; the game
// has the old row first in all four, but then the code after the loop changes registers, 109). No gain: sums stored into the bone copy first,
// rows 2 / 3 as products then sums, other forms of the sums after the loop (about 700 forms). h13c 61 holds: whole-matrix scale / add helpers 271 at best, 1,100 forms. h5p 109 -> 61: the weighted rows are the first add operand, so the code after the bone loop has the game's registers; a hill climb over ~3000 forms stops here. Left: the four sums load the old row into a scratch register in the game (ours add it from memory). History: f27a 109, re-measured only (161 insns, game 163): the two missing instructions are the game's loop-end copies `movaps xmm3,xmm1; movaps xmm4,xmm0`, i.e. the row 2/3 sums are made in scratch registers and moved to the registers the post-loop code reads; the w slot store / `total += w` order and the row 2/3 interleave are the other rows. No new source form tried. f21a 109, unchanged: CONV_EXPOSE(m) removed (no effect since TransformPoint's asm takes &m). The whole remaining diff is ONE allocation decision: after the bone loop the game holds the blend rows 2/3 in XMM3/XMM4 (the registers of the bone rows; row sums made in XMM1/XMM0 and copied over at the loop end, `movaps xmm3,xmm1; movaps xmm4,xmm0`), ours in XMM1/XMM3 without the copies, and the row 2/3 scheduling in the loop and after it follows. 75 source forms of the loop body give ours byte for byte (109): product temporaries, `b.row[r] *= w` in place, the sum through helpers (Scaled / Sum by value, intrinsics, `.v =`), do-while / count-down k, m / b / w at function scope, a pointer or reference to the weight record, rest inline, the base rows through a local copy; worse: CMatrix-level helpers (298-435: result copies), no bone copy (258), `CMatrix b = bones[..]` (249), total elsewhere (134-163), `unsigned k` (161), zero outside the i loop (125), rest as `1 - w0 - w1` (161-178). Not a source-form lever. Earlier: w33c 285 -> 109:the final point transform is the header inline-asm TransformPoint (core/matrix.h: `mov esi,m; mov edi,p`, the game's [esp+0x24]/[esp+0x2c] slot copies, result through [esp+0x90]) as `out[i] = TransformPoint(m, points[i])`, not intrinsics; frame 0xD8 and the prologue now agree; left: scheduling of the bone loop (the game stores w to its slot before the `total += w` addss, loads m.row[1..3] from memory per bone, ours keeps them in XMM); tried: total += w after the rows / before the last row / from sw.weight[k] directly (158 / 152), `CMatrix b = bones[..]` (249), w declared after the b copy (119); older: esc439 353 -> 326: the driver had out/bones swapped (the game pushes 0x5A8120 as out, the first stack param; conv now this-register only, EDI vs the game's EBX), `m.row[r] += b.row[r] * w` with the bone copied through one reference, CONV_EXPOSE(m) (the game stores the blend rows after each bone); left: the game copies the bone rows into XMM1-4 (ours spills b to the stack), keeps zero and a hoisted &m in stack slots ([esp+0x80], [esp+0x2c]) and i in a stack byte, frame 0xD8 vs 0xF8; tried: zero/m/pm hoisted before the loop (328), + CONV_EXPOSE(pm) (337), CONV_STACK(bones) (bones then went to the stack and this too, 352), indexing bones per row (333, but bones took EBX); esc520 326 -> 285, conv SAME: the bone loop index is an `unsigned char` (the game strength-reduces it into two pointers + a countdown in ESI/EDX/EDI, so i spills to a stack byte and `this` gets EBX); left: the game keeps the bone rows in XMM1-4 and reads m.row[1..3] from memory (ours keeps m in XMM and spills b), &m hoisted to [esp+0x2c]; dropping CONV_EXPOSE(m): 308)
// Each point is moved by the weighted sum of two bone matrices; whatever weight is left over
// goes to the identity (the point stays in model space).
bool CSkinData::Skin(CVec4 *out, const CMatrix *bones)
{
    if (!(flags & 2))
        return false;

    CMatrix base;
    base.row[0].v = g_vecX.v;
    base.row[1].v = g_vecY.v;
    base.row[2].v = g_vecZ.v;
    base.row[3].v = g_vecOrigin.v;

    for (unsigned char i = 0; i < numPoints; i++) {
        const CSkinWeight &sw = weights[i];
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        CMatrix m;
        m.row[0].v = zero.v;
        m.row[1].v = zero.v;
        m.row[2].v = zero.v;
        m.row[3].v = zero.v;
        float total = 0.0f;
        for (unsigned char k = 0; k < 2; k++) {
            float w = sw.weight[k];
            CMatrix b;
            const CMatrix &bm = bones[sw.bone[k]];
            b.row[0].v = bm.row[0].v;
            b.row[1].v = bm.row[1].v;
            b.row[2].v = bm.row[2].v;
            b.row[3].v = bm.row[3].v;
            total += w;
            m.row[0].v = _mm_add_ps(m.row[0].v, (b.row[0] * w).v);
            m.row[1].v = _mm_add_ps(m.row[1].v, (b.row[1] * w).v);
            m.row[2].v = _mm_add_ps((b.row[2] * w).v, m.row[2].v);
            m.row[3].v = _mm_add_ps((b.row[3] * w).v, m.row[3].v);
        }
        float rest = 1.0f - total;
        m.row[0] += base.row[0] * rest;
        m.row[1] += base.row[1] * rest;
        m.row[2] += base.row[2] * rest;
        m.row[3] += base.row[3] * rest;

        out[i] = TransformPoint(m, points[i]);
    }
    return true;
}
