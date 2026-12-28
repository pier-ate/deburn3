# Matching notes: src/vehicle/localplayercar.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003B1160. Part of playercarphysics.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

m43y (b6x's rule): members of the game's big objects. As a global of its own g_fe_5A3759 is a register candidate of 0x11D460 in the
whole-program link and turns the two loads at 0x11DBB4 round.

esc65: this body is aligned (and esp); called directly from it, CMemStream::Write/Read 0x1C9500/0x1C9580
lost their this=EBX in the final link (esc57). Wrappers that hold no aligned object.

m43x: d += v over x, y, z only (w keeps its value). Called once per arm of 0x118410's push: each arm has a sum of its
own, and the two sums share one stack slot with fwd and pos as in the game.

esc685 (esc568 wrappers): the crash-start calls of this TU sit in aligned (CVec4-holding) bodies; made from
those bodies they re-homed the EBX `this` of CSlotCar::Func_10DD20 0x10DD20 (and Func_10DCA0's ESI) on the
stack in the whole-program link.

w43b: the rumble tail of 0x117870 (the tuning sets are the ValueDB variables of Input/rumble.cfg, input/rumbletuning.cpp;
0x41A4D4..0x41A4E8 and 0x7547C4/0x7547C8 are two more jolt sets registered elsewhere).

The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). (m43y: `x` by reference in one of the helpers turns a tie of symbol
numbers in SuspensionStep the right way round, the operands of `dt * rate` at 0x124D73; all by value scores 2.)

m43y: the steering angle is read by value from a vector member, so the square multiplies one copy by itself (`mulss xmm0,xmm0` at 0x124C3B), as in
0x1792F0 and 0x117520. A plain float gives `mulss xmm0,xmm1`.

m43x: SpawnDebrisPiece 0x12FA40 (src/physics/partdamage.cpp) as the game expands it in SuspensionStep: the same statements. The constants of the
call fold the piece class test (`c`, 6..10) and the parts for `one` != 2.

case 1 and default are separate labels with the same body: the game keeps the `dec; je` test for 1 (0x1245DE; esc492)

`if (1.52587890625e-05f > D->m_17c)`
esc630: 1/65536 (0x384208 = 0x37800000, read at 0x124787); was 0.01f

i7v: the wheel record (its contact normal at +0x840) is indexed at every use, no walked pointer (372 -> 357)

`int w;`
m12v: one counter for all three wheel loops (one stack slot in the game)

esc490 behaviour fix: the impulse normal is the car's up row (ECX = [esp+0xa4] = m_matrix + 0x10
at 0x1243AD), not the wheel's contact normal.

0x1243DB: a crashed car's hard landing on a front wheel damages the parts (esc490: was left out).

`CVec4 &force = imp[w];`
m43x: named first, the game steps this pointer first (0x124C18)

h18v: indexed from the car at every use, no wheel pointer local (494 -> 465)

`if (w & 1) {`
m43y: each arm sets the whole vector (the right wheels mirrored); VC joins the equal beginnings

`CVec4 *r0 = &wm->row[0];`
i3v: through row pointers the stores keep the source order, as in the game

0x124F53 (esc490: was left out): a state-2 wheel is tilted 20 degrees about z.

## 0x00117240 PackQuat

FUNCTION: 0x00117240 PackQuat
esc657: MATCH with t as a `double` local holding `azimuth * 0.63661975f` (the same pooled literal as p, as the
game's two reads of 0x3B1A4C) and `(float)t * (k * 2)`: a double local is computed in x87 at its own statement
(`fld az; fmul K` between p's two mulss) and the float cast keeps `fimul` (a double product is fild + fmulp, 7;
a float t with the literal is forwarded into j after the 2k store, 23; the opaque g_k float swapped fld/fmul, 6).
History (esc289: 15 -> 6 with the polar scale as literals through a float local `p` (literal * literal in one expression folds into one multiply; the opaque g_k form loads into a register): left: the x87 `fld az; fmul 2/pi` has its operands swapped (ours fld g_k; fmul az); the literal for t (which would fold as the memory operand) moves the x87 chain after the 2k store and uses fild+fmulp instead of fimul (score 23), tried literal t inline/before k/with (k*2)*t, k+k, (float) cast, t *= 2k, azimuth *= lit, unsigned j; esc259: 46 -> 15 with the pool constants as g_k externs (ddc's D_ form) and 1.0 read once into `one`; left: the tail computes 511 * (2/pi) first and multiplies polar last (game: polar * 2/pi * 511 left to right), tried p = polar * k first 17, 511 literal 17, all literals 21, t first 15; earlier: prologue, abs/sign/length block and the clamp/atan chain match; differs: the -1.0 clamp bound is loaded before the 1/len multiply in the game (xmm3, ours later in xmm2, so the clamp temps swap xmm3/xmm4/xmm2) and the final x87 chain is `fld az; fmul 2/pi; fimul 2k` where ours is `fild 2k; fld az; fmul 2/pi; fmulp`; tried: len>=/len< branch order (len< matches the layout), float cast vs int operand for 2k, named ring int, named t; esc300: `g_k3B1A4C[0] * azimuth` and `t = azimuth; t *= g_k` both 6 (cl canonicalises the x87 operands), t inline in j 19; esc569 (6 unless noted): `const float &c` / `const float *c` / value local c for the constant, `t = g_k; t *= azimuth`, an azimuth copy, k2 = k*2 / k+k first, a block-scope extern, a scalar extern const / non-const float (both operand orders), `(g_k3B1A4C - 1)[1]`, p through g_k too (17), literal t with g_k p (27), static const local (23), (double)t (13), permuter 600 s mix 215 variants; best score 6)
Packs a unit quaternion into 32 bits (UnpackQuat is the inverse): bits 0..9 |w| * 1023, bits 10..13 the signs of
x, y, z, w, and above bit 14 two angles of the direction (x, y, z)/|xyz| on a square-root grid
(k = the polar angle in 0..511, then a position within the 2k+1 steps of that ring).

esc657: a double local (x87 at its statement), narrowed for the ring multiply. m43x: `long double` (the same 8 bytes
in VC 7.1) and not `double`: a `double` local counts as an 8-aligned object, which makes LTCG compile the caller
0x118410 in its stack-alignment mode, where the pops after cdecl calls are not joined (the game joins them, 0x118CD0).

## 0x00117520 UnpackQuat

FUNCTION: 0x00117520 UnpackQuat
(k2v 17 -> MATCH: every square through the by-value accessors, w's too. Earlier notes: esc292: variable re-use forms all 17 (zz written into ww, cos/sin results into a/b, q.w assigned directly), r *= ca for y 34; ~12 SSE ops:x*sin/y*cos multiply order and temp regs for x*x/y*y (orig xmm7 temps, y copy after comiss), ww squared as mulss xmm3,xmm3; tried: named q.xyzw fields, ka split, k2 hoist, ww forms, x/y source order, x/y float locals (41), ww=q.w*q.w, zz as if/else or -= steps, by-value inline square helper for w/x/y (all 17); esc124: sb*r/ca*r operand order, ww = q.w*w (17), ww first in zz (51); suspect: XMM interference tie, not source shape; esc580: permuter --gen mix 600 s (465 variants) 17; left: the game multiplies r*sb before r*ca, squares w as `mulss xmm3,xmm3` and builds x*x/y*y in XMM7; best score 17)
f42a (17, 30 forms, build/agent_f42a/gen_117520.py, gen2_117520.py): reading: the game's y product stays in XMM0
(r's register) until `movaps xmm5,xmm0` after the comiss, so x*x / y*y need XMM7; ours copies y to XMM5 at once
and squares in XMM0. x / y as float locals with q.x / q.y stored after zz, before zz, or y only / x only
(27-57), `r *= ca` with q.y = r before or after zz (34-41), y's statement first (27-37), `sb * r` / `ca * r`,
zz as `-=` steps, named xx / yy squares (17, same code); w forms: q.w assigned first and re-read, ww before
the q.w store, `ww = w * w` (17), one variable for w and ww (32). Leave out of near-miss pools.
Unit quaternion from a 32-bit packed rotation (the packed word arrives in EDI, the return slot in
EAX): the top 18 bits hold two angles (a square-root grid), the low 10 bits |w|, bits 10..13 the
signs of x, y, z, w.

## 0x001177B0 CVehicle::InitRacerSlot

FUNCTION: 0x001177b0
(esc244, ddc: the [+0x3A78] store written before the [+0x4ACC] one, right after +0x3A74; the scheduler sinks
both. Earlier: one swap, the game stores [+0x3A78]=0.0 before [+0x4ACC]=(int)m_217, ours after; tried: local slot, int copy local, 4ACC after 3A78/after memset/after 13FC/between 3A7C and 3A78 (39), int slot copy right after the if stored after 3A78, 3A78 before 3A7C/first/next to 3A74, 3A78 as int, memset before 3A78 - every late 4ACC store also moves the movsx late (21+); suspect: memset vs explicit clear loop or a struct-typed block at 0x3A78; best score 6)

## 0x00117870 Mvp_PlayerCarUpdate_117870

FUNCTION: 0x00117870 Mvp_PlayerCarUpdate_117870
MATCH h10v (395 -> 0): &g_game.input passed at each call instead of a local, amount / time / fade by value and
largeAmount[player] indexed at every use (426 -> 320, the game's lea); the last two jolt sets compare the amount itself
(RumbleJoltLargeAmount, 295); g_feFade.m_screen escaped in the driver again (161: the game reloads it after the +0x4AC1 byte
stores); the boost-start arms in the game's order (0). Notes from before the match (superseded): (w48g 437 -> 395 (insns 379 of 392):RumbleJoltLarge takes amount/time/fade as `const float &` (the game loads each tuning global where it is used: amount after the three gates and the pad check, time after the compare, fade after the amount store; by-value parameters hoist the amount load above the first gate) and copies the amount into a local right after `CanRumble` (`float a = amount;`: with the bare reference the clamp re-reads the global after the stores, 414; the local gives the game's single amount load, 398), stores time, then level = a, then fade, then clamps `level > 0.999999f` (the game's re-read of [ecx] for the clamp at the kerb and boost sites; at the 0x41A4E0 site it compares xmm0 directly). Still open: the game keeps `&largeAmount[player]` in ECX (`lea ecx,[eax*4+0x4aed78]` after the compare; stores of amount and the clamp go through it, time/fade through [eax*4+..]) at all five large-jolt sites: ours addresses the array directly in every form tried this wave (`float *level`, `float &level`, pointer arithmetic, level declared inside the if, compare through the array and stores through a pointer; a mini case without /GL builds an LEA only when the pointer escapes); the boost site's time store comes after the clamp compare in the game (xmm1 holds time from the early load); layout: the game places the `else` (boost-start hold) block after the 0x1015 & 8 block and reloads EDI = g_feFade.m_screen after every `+0x4AC1` byte store (a char store through `this` kills the cached global: harness escape of g_feFade.m_screen gives 671, reverted); older (f31a 444 -> 437): RumbleJoltLarge stores time, amount, fade; the out-of-line CInput::JoltLarge 0x17F60 stores time, fade, amount. Earlier notes: ours loads amount (and fade) above the gates and addresses the array directly. `const float &` parameters give the lazy loads (397) but reload the amount after the largeTime store (fixed by the `a` local above). A CInput::Jolt-style wrapper (type switch inside) scored 453 / 641. w43b 1525 -> 444: was a reduced draft; now the wall gather (SDebugWallBuffer::GatherWalls 0x1AB820, pinned this=ECX), the kerb jolt in a BARE `for` over the wheels (bound re-read: 590), the kerb jolt twice by wheel parity (`if (i & 1) RumbleKerb(..,1) else RumbleKerb(..,3)`: the game has the large-jolt block twice, the arms differ only in a mask the compiler folds: 575 -> 444; a `mask = (i & 1) ? ..` ternary gives arithmetic, not arms), boost jolt (the game passes +0x3C841C as the amount and +0x3C8418 as the time) / boost-start hold, and the two jolt sets of the +0x1015 & 8 block; harness: the driver pins the function (this=ECX, arg pushed) and g_feFade.m_screen is no longer escaped in playercarphysics.fc60.cpp (the game keeps it in EDI from before the wheel loop: 652 -> 601, 0x11FC60 and the other MATCHes unchanged); left: the game loads the jolt time AFTER the three gates (ours hoists the load above them), xmm2/xmm3 swapped (game zero = xmm3, 0.999999 = xmm2), ours `mov ecx,1` CSE of the constant 1 shared by the `!= 1` compare and the +0x4AC1 store, the edi reload after +0x4AC1 = 1; the 0x41A4D4..E8 / 0x7547C4/C8 jolt variables are unnamed (not in config/subsystems/vdb_entries.csv); was: reduced draft, harness-visible since p565; left out: the contact gather and rumble tail)
Slot 0 of C_vt_003B1160 (this=ECX, dt bits on the stack, ret 4): the player car's per-frame update: the wall
gather 0x1AB820, the crash or driving step, slot 7, then the pad rumble: the kerb jolt (a wheel on a rumble strip
above 20 mph), the boost jolt / boost-start hold, and two more jolt sets while a flag of the damage block is set.

Two more jolt sets, statics of this function (q34x); LTCG lays out those with a value last one first, the zero ones in .bss.

## 0x00117F90 CVehicle::Func_117F90

FUNCTION: 0x00117f90 (f4a 14 -> MATCH. (1) The two packs: the converted value in an unsigned char local that is tested twice (`if (!(thr < 1) || !(thr >= 1))`, always true, folded late): with one use VC forwards the conversion into the add and rewrites `b + (uchar)(x * 31.0f)` as `b - (uchar)(x * -31.0f)` (esc262); a second use keeps the add and +31.0 / +7.0 (14 -> 8; lab build/agent_f4a/neg3.cpp; `unsigned` local the same; `thr ? thr : 0` 62, Max(thr, 0) 68, value before the pk pointer 54). (2) The draft test reads the followed racer THROUGH the progress pointer (one `prog` set in the condition, used for m_followed and TimeSinceMarkC): two uses keep `add eax,0x10d0` where the game has it, above the compares (8 -> 0; the progress cast repeated per use 8, an inline bool helper 55-56). Earlier notes: esc262: the add->sub rewrite happens for every cast type, operand order, int/float temp and for `- (int)(x * -K)` written out (lab build/agent_esc262/neg.cpp); only a non-const global K keeps add, loaded first; esc259 27 -> 14: the gear bits in an unsigned char local set to 7 when gear < 0 (mov cl,7, ddc's form) and (int) casts on the two packs; left: the two `sub cl/dl,al`: VC rewrites `b + (int)(x * 31.0f)` as `b - (int)(x * -31.0f)` (our pool holds -31.0, checked in case.dll), the game keeps +31.0 at 0x3B1E24 and adds; an opaque g_k3B1E24/g_k3B1708 stops the rewrite but loads the constant first (fld k; fmul [m], 23, ddc's 22 form); and the TimeSinceMarkC `add eax,0x10d0` placement; esc40: the Button16 reload is fixed: the call goes to the plain CPad::ClampedButton16 0x211B0 (R6e), and 0.1f stays in xmm2 across it as in the game (no inline_depth(0)); left, also present with inline_depth(0) as of esc40: Receive 0x18FFB0 gets this in ESI (game EAX, stand-in convention), two `sub cl/dl,al` where the game adds, `(int)(m_1408 * 127.0f)` goes through _ftol (game mulss + cvttss2si), and the TimeSinceMarkC 0x198210 call pushes this (game EAX=this); tried earlier: reload of racer locals, CCarControls pointer vs member bytes, unsigned ftol casts; sv27_07: (char) cast on the steer store - same score 33; suspect: ftol paths are an unsigned-char/bitfield packet type, see CControlPacket in carcontrols.h; esc150: the steer byte stored as signed char gives the game's mulss+cvttss2si (33 -> 27; float->unsigned char goes through x87 _ftol, float->signed char through cvttss2si); still `sub` for the game's `add` in both 5/3-bit packs (tried value-first, `&=` then `+=` (66), uchar local, (int) casts: all keep sub), `mov ecx,7` for `mov cl,7` (tried ternary, uchar gear with else (33)), TimeSinceMarkC `add eax,0x10d0` not hoisted (tried &m_progress[0], CRacerMark local (34)); best score 27)

The progress pointer is set once the mode asks for the draft test and serves both the followed racer's
times and TimeSinceMarkC (f4a: its two uses keep `add eax,0x10d0` above the compares).

## 0x00118410 UpdatePlayerControls

FUNCTION: 0x00118410 (m43x 238 -> 23 -> MATCH, also in a whole-program relink, with CVec4::Dot 0x13C60 in core/vec4.h as a caller-pop
call (`float __cdecl Dot(..) const`): the game carries Cross's `add esp,4` over both Dot calls to 0x118BB6. What solved the rest is in
docs/research/ltcg-matching.md "m43x". Older:
h10v: one `q` and one `rot` at function scope, each used in two arms, give the game's frame. w16d, BEHAVIOUR FIX: the second steer-assist rotation
(`m_3A78 += lim * -0.5f`, |d| <= 17) turns about the car matrix's row 2 (0x11900 with [car+0x204] + 0x20), not the world up vector. esc445,
BEHAVIOUR FIX: the steer-assist angle is measured against the car's velocity direction (+0xC0), not the quaternion's fwd row)
The per-frame control update of a player car: pad -> CCarControls (or the replayed/recorded packet), the boost
and music hooks, then the steer-assist rotation of the velocity. car on the stack, ret 4.

`if (car->m_boost < krMinBoostToShow) {`
m43x: nested, so `showIcon = false` stands twice here (its byte goes first in the frame)

esc218: CPad::Button17/Button18 (0x21080/0x210E0) and the header Button16, expanded here by LTCG. Their
clamp is behind an inline return, so the > 1 path is not threaded to the `or` (an in-body `if (v > 1) v = 1;`
is: the game keeps `comiss; jbe; movaps xmm0,xmm5` and then compares).

`memset(&car->m_controls, 0, sizeof(car->m_controls));`
esc218: all 0x20 bytes (8 stores in the game)

m43x: first `hold`, then one test of it (was gotos): VC knows `hold` and `replay` in each arm and jumps straight to
the right place, which puts the `4` arm behind the jump at 0x118984 as in the game.

`CMatrix m;`
m43x: the whole matrix copied (the copy itself is optimised away): rows 0 and 2 are loaded

b1x behaviour fix: the matrix turns by this frame's step (XMM0 still holds it at 0x118D76); the sum is only the
17 degree limit's (0x118D30..0x118D5F) and the new m_3A78 (0x118DF5). Ours turned by the whole sum every frame.

## 0x00118E60

FUNCTION: 0x00118e60 ??4CCarSimState@@QAEAAU0@ABU0@@Z
w1a: MATCH (esc654 40 -> 0): the two CCarSimSlot[2] loops copy the six fields as explicit `s[i].iNN = o.s[i].iNN`
statements in the do-while; the slot's inlined operator= (a reference-taking member call) moved the induction
pointers' anchors to field 1 / field 3 where the game's sit on field 0 / field 2.
The member-wise copy of the 0x1040-byte simulation state (0x118E30 saves it, 0x119C00 restores it). Behaviour fix
(esc654): the MVP draft was memcpy(dst, src, 0xF88) and left +0xF88..+0x1033 (the part target, mode and flag
bytes) uncopied.

## 0x00119C00 CVehicle::Func_119C00

FUNCTION: 0x00119c00
esc654: MATCH kept with the plain flag test once 0x118E60 became the real CCarSimState::operator= (see below).
esc562: 1 -> MATCH with an always-true `&& this` after the flag test (esc560's always-true-test lever on `this`:
esc46_sib found a test on a direct field of `this` gives the game's SIB order). Also tried in esc562, all 1: `!= 0`,
bool local + early return, `&sub`/`&ps`/`&state`/`&i` guards, a typed CCarObject view of the loop (0x115FC0's form),
i at function scope, an m_1580 local; `&ps &&` in the loop condition 58, `if (sub)` 31.
History (one instruction: the loop's `lea eax,[ecx+edx+0x4b2]` is [edx+ecx+0x4b2] here (base/index swapped); tried: ptr+int, int+ptr, array index, (char*)(i+K)+ptr, store/local order for g_60EA24 (fixed by escaping it in the driver); hk1_02: count local + do/++i (34), for with count local (1), unsigned i (4), ps local in body (50), for with (int) cast bound (1); hk1_02 session 2: signed-char bound in cond (1), while with re-read bound (1), ptr+0x4B2+i / 0x4B2+i+ptr / ptr+(i+0x4B2) with no ps local (1), ps as char* from the start (50), unsigned char ps (50), count local with guard (43: the game rotates the loop with a jmp into the bottom test)
esc46_sib: the order is set by the branch around the loop, not by the loop: the same loop gives the game's [i+ptr] with no
enclosing if, or an if on a direct field of `this` or on `ps[0]`, and ours under any if on this->x1580->flag (13 written forms:
helper/inline accessor/bool local/early return/else arm), a global, or another loaded pointer. Also ruled out: index
helpers with the index parameter first, a loop helper taking (i, car), a `car` copy declared after i, dead loads, for/do,
unsigned i, struct member arrays. Loading ps before the branch gives the game's SIB but hoists the load (27 lines). See
ltcg-matching.md esc46_sib. sv39_01 also tried, all score >= 1: i at function scope + for, m_racer member condition (2),
early return (5), `0 < count`/`count > i` (3), ps+0x4B2+i, (int)(i+0x4B2+ps), reused ps local (10), per-pass dmg local (18),
forced-inline loop helper (breaks other functions); sv63_02 also tried, all >= 1: no sub/ps locals (3), for with
indexed compare+store, racer pointer local, `p = ps + 0x4B2; p += i`, (char *)(i + int + 0x4B2), while loop, `!= 0`
condition + `++i <` test, `p = ps + 0x4B2; p[i]` (14); esc316: the driver must escape g_60EA24 (= g_raceClock.m_newRate, a field of an
address-taken object; un-escaped by esc305 it scored 9); raw `*(char **)` / int leaves for the pointer in the loop or
in ps, i first or last: all 1. Same SIB class as 0x115FC0, 0x12BEB0 (and the lea in 0xE6F60); esc559: the Func_118E60
stand-in as a call-free SSE copy + CCarStateBlock::operator= like the game's 0x118E60 (no opaque g_clob): still 1,
reverted; permuter --gen mix 600 s: 1; best score 1)

esc654: with the real CCarSimState::operator= (0x118E60) as the callee the plain test gives the game's
`[ecx+edx+0x4b2]`; esc562's always-true `&& this` only compensated for the old clobber-all stand-in (with the
real callee it swaps base and index back)

## 0x00119C90 CVehicle::Func_119C90

q30x: the local player's car: its virtual functions, written out (vehicle/cartables.h).
