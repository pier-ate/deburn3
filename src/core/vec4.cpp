// Out-of-line copies of the core maths header inlines, 0x114E0-0x11FA8.
//
// This is not a translation unit of its own. config/tu_split.csv calls 0x113F0-0x116A0
// "vec4.cpp", but:
// - 0x113F0 is CLoadQueue::Cancel, the end of the load queue (src/core/loadqueue.cpp);
// - 0x114E0-0x11FA8 are out-of-line copies of inline functions from
//   include/core/{maths,vec4,matrix,colour}.h. Under /LTCG such a copy lands at the header's
//   textual position, before the module's own functions, in the first module (link order) that
//   uses the function. So these belong to the module whose own code starts at 0x11FB0
//   (the pad helpers called from 0x12AC0; src/app/boottask.cpp in the CSV).
//
// The functions are defined in the headers. This file only records where their copies are, with
// HEADER_INLINE markers (core/defs.h). The harness driver (harness/core/vec4.drv.cpp) calls them
// under `#pragma inline_depth(0)`, so the calls use out-of-line copies, which keep the same LTCG
// register conventions as the game's.
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "core/colour.h"

// FUNCTION: 0x000114e0 ?Min@@YAHHH@Z
HEADER_INLINE(int Min(int a, int b))

// FUNCTION: 0x00011510 ?Max@@YAHHH@Z
HEADER_INLINE(int Max(int a, int b))

// FUNCTION: 0x00011540 ?GetX@CVec4@@
HEADER_INLINE(float CVec4::GetX() const)

// FUNCTION: 0x00011550 ?GetY@CVec4@@
HEADER_INLINE(float CVec4::GetY() const)

// FUNCTION: 0x00011560 ?SetY@CVec4@@
HEADER_INLINE(void CVec4::SetY(float a))

// FUNCTION: 0x00011570 ??GCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-() const)

// f41a: the names carry the float overload's signature (`@M@Z`): the whole-program link also holds the CVec4
// overloads (??XCVec4@@QAE?AU0@ABU0@@Z in radialblur's object, ??DCVec4@@QBE?AU0@ABU0@@Z), which made the short
// names "ambiguous" in tools/ltcgfull.py.
// FUNCTION: 0x000115c0 ??XCVec4@@QAE?AU0@M@Z
HEADER_INLINE(CVec4 CVec4::operator*=(float s))

// FUNCTION: 0x00011610 ??DCVec4@@QBE?AU0@M@Z
HEADER_INLINE(CVec4 CVec4::operator*(float s) const)

// FUNCTION: 0x00011640 ?Normalise@CVec4@@
HEADER_INLINE(void CVec4::Normalise())

// FUNCTION: 0x000116a0 ??4CVec4@@
HEADER_INLINE(CVec4 CVec4::operator=(const CVec4 &o))

// FUNCTION: 0x000116d0 ?GetZ@CVec4@@
HEADER_INLINE(float CVec4::GetZ() const)

// FUNCTION: 0x000116e0 ??DCMatrix@@
HEADER_INLINE(CMatrix CMatrix::operator*(const CMatrix &b) const)

// FUNCTION: 0x000117e0 ??XCMatrix@@
HEADER_INLINE(CMatrix CMatrix::operator*=(const CMatrix &b))

// FUNCTION: 0x00011900 ?Rotation@CMatrix@@  (h15c 37 -> 0: the three cross products set through the inline CMatrix::SetXYZ. Before, 37 (w7a, was 96): frame and splat order now the game's (diag reuses the n*n local, `diag *= t`, ns = n * s as a separate local); left: ours loads n.z after the diag store (game before), so z lands in XMM5 and the n.x copy needs XMM6 where the game uses only XMM0-5; tried: cross statement order x6 and operand order x8 (identical), float locals for n.x/y/z, ns before cross (92), cross.x before diag *= t (91), `diag = (..) * t` (60), split neg local (37); w51o (header edits, all reverted, tree untouched): float nz/ny locals before or after the diag statements (37/38), cross block before `diag = -diag + 1.0f` (110), ns first (162), cross declared first (37), 3 more statement orders (37/38: the order changes which product is stored first but the second load always lands after the diag store, third product still needs the n.x copy in XMM6). The scheduler hoists exactly one n component load above the diag mulps (into XMM4); the game also hoists the n.z load above the diag store, which no source form tried moved)
// esc31: with the game inliner thresholds (driver HARNESS-LINK /d2:"-inlT56 -inlfcsw20") Normalise (0x11640)
// is called out of line and the convention matches (axis=EAX, degrees=XMM0, return slot pushed and
// loaded into EBX, caller-pop). Without them the harness inlines Normalise and the function takes the
// slot in EAX and the axis in ECX, which also moves every caller's frame. Left: n sits at +0x20 (game
// +0x40) and the game splats t before the 1.0f of `(-(n*n) + 1.0f) * t`; tried: diag = -(n*n);
// diag = diag + 1.0f; diag *= t (identical code).
HEADER_INLINE(CMatrix CMatrix::Rotation(const CVec4 &axis, float degrees))

// FUNCTION: 0x00011af0 ??4CMatrix@@
HEADER_INLINE(CMatrix &CMatrix::operator=(const CMatrix &o))

// FUNCTION: 0x00011b10 ?GetQuat@CMatrix@@  (i1p 6 -> MATCH: every element through GetX() / GetY() / GetZ(). Earlier notes: case 1 sum operand order; tried: sv44 row view only in case 1 -> case 2 flips too; sv67 case 1 row view = 12 (case 2 flips), m22+m00 swap = 6, trace m00+(m11+m22) = 6; esc283: a `d = m00; e = d + m22` block in case 1 (matrix.h) flipped case 2 too (12), removed (back to 6); row[2].z for m22 in case 1 flips the trace and case 2 (14); suspect: VC canonical order of CSE'd sums shared across cases; best score 6)
// h18c: the sums of one, two or all cases or the trace in array elements (about 100 header copies): 6 at best.
// Only the operand order of `m00 + m22` in case 1 differs. VC 7.1 reassociates and
// canonicalises these float sums, so source order has no effect (64 orderings tried); the m[i][j]
// array view gets the trace and case 2 right, the row[i].x view gets case 1 right.
// f3a (34 header variants built from a scratch copy of matrix.h, none kept): the game's three sums are
// m11+m22, m00+m22, m00+m11 (offsets ascending), ours m11+m22, m22+m00, m00+m11 (cyclic). The three selection
// compares written `a > b` or `b < a` (all 8 combinations) and as ternaries: 6; with swapped arms (`<=` / `>=`)
// 35-46, `i = 0` preset 36, Shoemake's flat `m[i][i]` form 71; case 1 as m11 - m00 - m22 23-25, 1.0f first 16,
// through row[0].x / *(float *)this 14, `trace - m11` 22, a/b locals 8, m[0][10] / *m[0] / (*(m + 2))[2] 6;
// xx/yy/zz diagonal locals at the top or after the trace test (in the compares, the cases or both) 33-72.
HEADER_INLINE(void CMatrix::GetQuat(CVec4 &q) const)

// FUNCTION: 0x00011d90 ?QuatRight@@  (i1p 22 -> MATCH: the components through the by-value accessors GetX() .. GetW();
// each result is a value of its own, which is the extra y copy. Earlier notes: h15c 34 -> 22: s.w read into a local first, z*z subtracted before y*y; about 1,300 climbed forms. Before: 1.0f load scheduled early + game's extra y copy; tried: 128 operand orders, float locals y/z, x=s.y then reassigned, r.x -= steps, ToMatrix-style yy/zz/... locals, -(yy)+1-zz: all score 34, r.y first 61; suspect: game y passed through a by-value helper param, extra movaps xmm1,xmm2; best score 34; esc671 (34 holds): the game's `movaps xmm1,xmm2; movaps xmm3,xmm1; mulss xmm3,xmm1; movss xmm1,[1.0]; subss xmm1,xmm3` reads as one variable t = s.y that is then assigned `1.0f - t * t` (the 1.0 load cannot rise because its register still holds t), but VC forwards every such copy: `float t = s.y; t = 1.0f - t * t; t -= s.z * s.z;` (also with y/z locals, `t *= t; t = 1.0f - t`, one-statement forms, r.x as the variable), inline by-value square helpers, a __forceinline (y, z) helper all build the same code (34); `1.0f - Y(s) * Y(s)` through a reference accessor is 29 with the 1.0 still loaded at entry (not kept: the layout is no closer))
// The 1.0f for r.x is loaded at the top (into xmm3) instead of after y*y, which
// shifts the register allocation. The game copies s.y twice (movaps xmm1,xmm2; movaps xmm3,xmm1).
HEADER_INLINE(CVec4 QuatRight(const CVec4 &q))

// FUNCTION: 0x00011e50 ?QuatUp@@
HEADER_INLINE(CVec4 QuatUp(const CVec4 &q))

// FUNCTION: 0x00011f10 ?Set@CRGBA@@
HEADER_INLINE(void CRGBA::Set(const CVec4 &colour))
