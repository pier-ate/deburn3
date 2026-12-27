# Matching notes: src/fx/crashpickups.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

fx/crashpickups. Part of crashcount.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0017C170 CEnvSlot::Update

h17c 98 -> 92: SphereBoxClass takes (sphere, box), the order this call sets them up in (0x17C2E8). 28 more forms of i, its
exposure, the flags, the matrix copy: no change.
m4p: 39 more forms of the entry test and the loop; the entry test stays `cmp ecx,eax`. i as the only loop variable gives the
game's `test`, but then `mov [i],0` (89) or a second increment at the end (15).
FUNCTION: 0x0017c170 ?Update@CEnvSlot@@QAEXM@Z
m10l MATCH, 73 -> 3 -> 0: l1t's two counters and volatile store below, plus the counter's zero written with memset (a zero the compiler does
not know as a constant, so the entry test is `test ecx,ecx`; with `i = 0` it is `cmp ecx,eax`). memset on cur instead of i 6,
the test in the for statement 6, a plain store instead of the volatile one 286.
Before (l1t: 73 -> 3 found but not used (a volatile store, kept only for a match):
no CONV_EXPOSE(i); a second counter `cur` (0 at entry, `int i = cur;`) is what g_slotCars[] and the else arm use, everything else
reads i; loop end `cur = i + 1; int num = numRacers; *(MATCH_VOLATILE int *)&i = cur; if (cur >= num) break;`. The one row left is the
entry test: game `test ecx,ecx`, that form `cmp ecx,eax` against the zero register (about 25 ways to write the test and the
two zeros). m3v: the plain form of it is `int i = 0; for (int cur = 0; cur < numRacers;) { .. cur = i + 1; *(MATCH_VOLATILE int *)&i = cur; }`, 3 too;
the row stays as long as a named variable holds the zero (24 more entry forms), and is the game's only when i itself is the loop variable. The volatile store alone (`for (..; *(volatile int *)&i = i + 1)`) has the game's entry test and gives 15. i7b 84 -> 73, harness and link: the other car's pointer through `car ? car : 0` (found by i8a's sweep), which puts i and the flag bytes in the game's slots. Left: the car matrix pointer in EAX with ECX as the copy register (ours ECX / ESI). i5b 92 -> 84, source unchanged: the harness links the real NormaliseLook and SphereBoxClass, whose stand-ins kept the locals' addresses. h19c, 92 holds, about 200 forms: the CONV_EXPOSE(i) pin is
what puts i at 0x10 and cm in ECX. Without it (243) those rows are the game's, but VC walks two pointers for i * 48 and
i * 3. A second store to i inside the loop stops that: `i = numRacers; break;` for case 8's return gives 70, but the game
has a plain `je` to the epilogue there (0x17CA57), so it is not used; loop forms, getters, an inline body, i++ per arm: 243
or worse. h16c 123 -> 98: the 2.5 arm comes first (the game loads 2.5
before the g_fe_5A3759 jump, 0x17C2D6), and the NormaliseLook stand-in takes its argument on the stack as the game's.
Left: i in [esp+0x10] with the two flag bytes above it (game i 0x14, bytes 0x12 / 0x13), cm in ECX because i stays live in
EAX (the game reloads i at the loop end); 45 more forms of the flags, the distance, the car position and i: 98. h15c 144 -> 123: the matrix pointer read again inside the
distance test, its rows copied through a row pointer, sphere.w stored in each arm; left: cm in ECX for the game's EAX,
i's slot, the two flag bytes' slots; about 1,000 climbed forms. h12c: local names do not move the score (namesearch); h10c 190 -> 144: inline_depth(0) on the TransformPoint
call alone, its result's x, y, z copied through the returned pointer inside the same full expression (comma form):
the game's `movss xmm0,[eax]; movss [esp+28],xmm0` pairs. Left: cm in ECX with &row[3] spilled (game cm EAX, copy temp
ECX, `[eax+0x30]` read again), and sphere / carPos in each other's slots. ~200 forms of the car position copy, the
length, the four rows (views, casts, inlines, a fresh read of car+0x204: worse) and the radius store: 144 at best. w33c (208 unchanged): the centre copy as `const CVec4 &centre = TransformPoint(..); *(SXyz *)&sphere = *(const SXyz *)&centre` (a local 3-float struct, to get the game's x,y,z copy) gives dword copies from the slot ([esp+0x48..0x50] via ecx/eax/edx, 223, +3 insns), not the game's `movss xmm0,[eax]; movss [esp+0x28],xmm0` through the returned pointer: that needs the copy expanded inline on the call's EAX result, which inline_depth(0) prevents; the first-block register split (game cm EAX, &row[3] = EDX not spilled, mat.row[3] re-read from [eax+0x30]; ours cm ECX + spill) is the only other large row group; older: w16c 233 -> 208: the point (m_00) is re-read at every use instead of a `pt` local (the game reloads it after each call; 233 -> 222); `sphere = TransformPoint(..)` assigned to a CVec4 declared in the loop body (the hidden return slot then sits at [esp+0xb0], frame 0xb4 = game, 222 -> 190; a `CVec4 c = ..` + x/y/z copies read the slot directly, 225, and a `.x = c.x` through a const reference the same: the game copies x,y,z with movss through the returned EAX, which needs the copy inlined and inline_depth(0) stops that, even for __forceinline); radius written `if (kind == 4) 1.3 else if (session == crash2P) 2.7 else { 2.5; if (g_fe) 2.7 }` = the game's blocks (208, the jump-offset rows hide the gain); left: the game keeps cm in EAX with ECX as the copy temp (ours cm ECX, temp ESI, &row[3] spilled to [esp+0x18]); slot order (game sphere 0x20, carPos 0x30, lenV 0x40; i at 0x14 with flagA/flagB bytes at 0x12/0x13 below it, ours i 0x10, bytes 0x16/0x17): hoisting the flags to function scope or `CVec4 sphere` first changed nothing; the call to the esc685 wrapper CrashStartCall stays a call under inline_depth(0): a direct Func_10DCA0 call gives the game's three pushes (208 -> 185) but esc685 measured that direct call losing in the final link; the second ENV_AWARD of case 4 stores the breaker flag after the car load in the game, before it in ours; stmtsweep: only mat-row order variants (186, shifts the &row[3] CSE, not the game's order); first draft, all 9 kinds written, frame 0xb4 = game; registers differ: the game keeps the slot car in EDI and this in EBX, ours loads the car through a pointer table and uses ESI/EDI differently, so most lines shift; tried: inline_depth(0) with open-coded Length and ENV_AWARD macro, .v row copies instead of operator= / rep movsd; esc437 323 -> 212: CONV_EXPOSE(i) (the game keeps i in [esp+0x14] and rebuilds i*48 each pass, ours had strength-reduced it into two pointer IVs) 230, the point pointer m_00 read in each arm after the m_08 test 212; tried esc437: CMatrix mat declared before CAabb box (212, same); left: our frame is now 0xa4 vs the game's 0xb4, box/mat slots swapped (game mat 0x50, box 0x90), carPos's &row[3] kept in a slot where the game reloads cm)
Per racer: while the slot is idle and the racer's car is within 15 units of the slot's point, tests the
car's box against a sphere around the point (transformed into the car's frame); on a touch it arms the
slot (m_08/m_09, racer index in m_0A, a 0x1D record in the racer's effects) and awards by the point's
kind (0 boost, 1..3 cash bonus, 4 HBreak, 5/6 multi, 7 CBreak, 8 steal). While armed it only keeps
the racer's flag 0x4AC4 set for 30 units of time.

m10l: i and cur always hold the same racer index; i lives in memory (the game's [esp+0x14]), cur in a register.
The memset is the zero of `i = 0` (see the note above).

`delta.v = _mm_sub_ps(carPos.v, ((SEnvPoint *)m_00)->pos.v);`
w16c: m_00 is re-read at every use (the game never keeps it)

h10c: depth 0 for this call alone (the game calls TransformPoint but expands the copy of its result)

matching: the always-equal test (i8a's sweep) only moves registers; the value is the car

`struct SModelFxUVInit : SModelFxUV { SModelFxUVInit(float au, float av) { u = au; v = av; } };`
(q34x) LTCG runs this constructor itself

## 0x0017CBB0 CModelFx1::Update

FUNCTION: 0x0017cbb0 ?Update@CModelFx1@@QAEXH@Z (MATCH, k1b 29 -> 0: `off` assigned twice. Older: h9c: about 135 more forms, none better (`centre +=` 33); f43j 35 -> 29: the matrix is ASSIGNED
(`CMatrix m; m = qp->ToMatrix();`), not initialised, and row 0 is read through a reference: the call's return
slot is m itself, operator= copies through the returned pointer and only row 0's copy survives (rows 1-3 are
dead stores) = the game's `movaps xmm0,[eax]; movaps [esp+0x110],xmm0`; a CVec4 copy of the row (`right.v =
m.row[0].v` 52, init 52), a temporary's row (52), by-value helpers (68-101), a const reference to the
temporary's row (68) all give `right` its own slot. Left: the 1.4f store before the lo store and the right load
after it (xmm3/xmm4): hi/lo/left/rgt statement orders 37-86, a k local, Vec4Add/Sub for hi/lo, initialised
CVec4s, an `off = right * 1.4f` local (68) all 29 or worse. esc194 254 -> 35: CONV_STACK(player) loaded the
parameter in the entry block (the game reads it at its use; it is on the stack anyway, ret 4); centre/right as `.v`
copies (movaps); `right * 1.4f` (CVec4::operator*, the `float t` store + load1) instead of _mm_set1_ps; the UV
pairs are 8-byte structs (the game copies them with integer moves); the ToMatrix result in a named CMatrix; vertex
stores in index order; left: the game copies row 0 onto the matrix's own slot (+0x110) where ours reads the matrix,
and the first 1.4f store sits earlier (xmm3/xmm4 swap); tried: right declared first, _mm_store_ps copies,
CMatrix assigned, CVec4 copy-ctor forms, initialised hi/lo/left/rgt, the old v0,v3,v1,v2,v4,v5 order (31-46 lines vs 19))
Draws two triangles (box corners hi/lo and the player's right vector +-1.4) with the debug-draw states.

(dp1: from crashcount.cpp, two files later; the addresses follow this file's header vectors, which end at 0x415EC0)
