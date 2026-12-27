# Matching notes: src/core/vec4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000115C0 HEADER_INLINE

f41a: the names carry the float overload's signature (`@M@Z`): the whole-program link also holds the CVec4
overloads (??XCVec4@@QAE?AU0@ABU0@@Z in radialblur's object, ??DCVec4@@QBE?AU0@ABU0@@Z), which made the short
names "ambiguous" in tools/ltcgfull.py.
FUNCTION: 0x000115c0 ??XCVec4@@QAE?AU0@M@Z

## 0x00011900 HEADER_INLINE

FUNCTION: 0x00011900 ?Rotation@CMatrix@@  (h15c 37 -> 0: the three cross products set through the inline CMatrix::SetXYZ. Before, 37 (w7a, was 96): frame and splat order now the game's (diag reuses the n*n local, `diag *= t`, ns = n * s as a separate local); left: ours loads n.z after the diag store (game before), so z lands in XMM5 and the n.x copy needs XMM6 where the game uses only XMM0-5; tried: cross statement order x6 and operand order x8 (identical), float locals for n.x/y/z, ns before cross (92), cross.x before diag *= t (91), `diag = (..) * t` (60), split neg local (37); w51o (header edits, all reverted, tree untouched): float nz/ny locals before or after the diag statements (37/38), cross block before `diag = -diag + 1.0f` (110), ns first (162), cross declared first (37), 3 more statement orders (37/38: the order changes which product is stored first but the second load always lands after the diag store, third product still needs the n.x copy in XMM6). The scheduler hoists exactly one n component load above the diag mulps (into XMM4); the game also hoists the n.z load above the diag store, which no source form tried moved)
esc31: with the game inliner thresholds (driver HARNESS-LINK /d2:"-inlT56 -inlfcsw20") Normalise (0x11640)
is called out of line and the convention matches (axis=EAX, degrees=XMM0, return slot pushed and
loaded into EBX, caller-pop). Without them the harness inlines Normalise and the function takes the
slot in EAX and the axis in ECX, which also moves every caller's frame. Left: n sits at +0x20 (game
+0x40) and the game splats t before the 1.0f of `(-(n*n) + 1.0f) * t`; tried: diag = -(n*n);
diag = diag + 1.0f; diag *= t (identical code).

## 0x00011B10 HEADER_INLINE

FUNCTION: 0x00011b10 ?GetQuat@CMatrix@@  (i1p 6 -> MATCH: every element through GetX() / GetY() / GetZ(). Earlier notes: case 1 sum operand order; tried: sv44 row view only in case 1 -> case 2 flips too; sv67 case 1 row view = 12 (case 2 flips), m22+m00 swap = 6, trace m00+(m11+m22) = 6; esc283: a `d = m00; e = d + m22` block in case 1 (matrix.h) flipped case 2 too (12), removed (back to 6); row[2].z for m22 in case 1 flips the trace and case 2 (14); suspect: VC canonical order of CSE'd sums shared across cases; best score 6)
h18c: the sums of one, two or all cases or the trace in array elements (about 100 header copies): 6 at best.
Only the operand order of `m00 + m22` in case 1 differs. VC 7.1 reassociates and
canonicalises these float sums, so source order has no effect (64 orderings tried); the m[i][j]
array view gets the trace and case 2 right, the row[i].x view gets case 1 right.
f3a (34 header variants built from a scratch copy of matrix.h, none kept): the game's three sums are
m11+m22, m00+m22, m00+m11 (offsets ascending), ours m11+m22, m22+m00, m00+m11 (cyclic). The three selection
compares written `a > b` or `b < a` (all 8 combinations) and as ternaries: 6; with swapped arms (`<=` / `>=`)
35-46, `i = 0` preset 36, Shoemake's flat `m[i][i]` form 71; case 1 as m11 - m00 - m22 23-25, 1.0f first 16,
through row[0].x / *(float *)this 14, `trace - m11` 22, a/b locals 8, m[0][10] / *m[0] / (*(m + 2))[2] 6;
xx/yy/zz diagonal locals at the top or after the trace test (in the compares, the cases or both) 33-72.

## 0x00011D90 HEADER_INLINE

FUNCTION: 0x00011d90 ?QuatRight@@  (i1p 22 -> MATCH: the components through the by-value accessors GetX() .. GetW();
each result is a value of its own, which is the extra y copy. Earlier notes: h15c 34 -> 22: s.w read into a local first, z*z subtracted before y*y; about 1,300 climbed forms. Before: 1.0f load scheduled early + game's extra y copy; tried: 128 operand orders, float locals y/z, x=s.y then reassigned, r.x -= steps, ToMatrix-style yy/zz/... locals, -(yy)+1-zz: all score 34, r.y first 61; suspect: game y passed through a by-value helper param, extra movaps xmm1,xmm2; best score 34; esc671 (34 holds): the game's `movaps xmm1,xmm2; movaps xmm3,xmm1; mulss xmm3,xmm1; movss xmm1,[1.0]; subss xmm1,xmm3` reads as one variable t = s.y that is then assigned `1.0f - t * t` (the 1.0 load cannot rise because its register still holds t), but VC forwards every such copy: `float t = s.y; t = 1.0f - t * t; t -= s.z * s.z;` (also with y/z locals, `t *= t; t = 1.0f - t`, one-statement forms, r.x as the variable), inline by-value square helpers, a __forceinline (y, z) helper all build the same code (34); `1.0f - Y(s) * Y(s)` through a reference accessor is 29 with the 1.0 still loaded at entry (not kept: the layout is no closer))
The 1.0f for r.x is loaded at the top (into xmm3) instead of after y*y, which
shifts the register allocation. The game copies s.y twice (movaps xmm1,xmm2; movaps xmm3,xmm1).
