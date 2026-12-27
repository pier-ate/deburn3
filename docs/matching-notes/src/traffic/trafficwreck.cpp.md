# Matching notes: src/traffic/trafficwreck.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc663/esc665: PoolCarUpdate (aligned) calls 0x123000 directly, as the game does. Wrapping this call (and
playercarrumble's) gave BindMgrObj 0x1069C0 its registers but took DetachPart 0x125A50's stack `car` away; the
cut that satisfies both is below 0x123000, at its and DetachPart's CarMgrFind calls (docs/research/batches/esc665.md).

## 0x00120F30 inline_depth

h3d 83 -> MATCH: (1) the harness VelocityAt is the real body: the stand-in's CONV_STACK(p) made pa / pb escape (90 -> 47
together with (2)); (2) the closing velocity vb - va is its own vector, so vb shares the calls' return slot; (3) j is
declared with the other vectors (47 -> 9): it escapes into operator-'s asm, so it lives through its whole scope;
(4) a reference local for the last m_force[4] add keeps its store above the speed compare (9 -> 3); (5) two adjacent
`if (!m_242C)` guards instead of a nested one (3 -> 0, AL for CL).
h1d 89 -> 83: 0x123000 is called as the member CVehicle::CrashStep (h1c), not as a __fastcall with a dummy EDX.
FUNCTION: 0x00120f30 ?PoolCarUpdate@@
Slot 0 of C_vt_003B11EC (C_vt_003B11EC::V00 in symbols.csv), this=ECX, dt on the stack, ret 4: __fastcall with an
unused EDX gives the same frame.
The per-frame update of a crashed traffic car (a pool car set up by InitCrashRecord 0x120BA0): keeps the
"in a section" state +0x242C in step with the section byte +0x216 (leaving: reset 0x104840; entering: forces
cleared 0x1213C0), sets the settled flag +0x20E for itself and its tow partner (+0x2424), then runs the wreck
step 0x123000. esc464: the tow link block (+0x2428 == 1, 0x121051-0x121383: spring between the car's and its
trailer's hitch points, ReleaseTowed 0x121400) is drafted from the disassembly (928 -> 275): vector copies as
`.v` assignments (movaps; the default CVec4 copy is integer moves), call results copied out of the return slot
(`pa.v = TransformPoint(..).v`), the entry as two full conditions; harness: real out-of-line vector bodies and
VelocityAt/Func_10F8D0/0x123000 stand-ins in trafficwreck.tow.cpp, PoolCarUpdate pinned (vtable slot, ECX).
esc465 (275 -> 89): the real Func_10F8D0 body in trafficwreck.tow.cpp (conv SAME); the game calls even the
tiny vec4.h inlines here (operator*= 0x115C0, Dot 0x13C60, LengthSq 0x38BC0, operator- 0x11570) = the body
is under `#pragma inline_depth(0)`, with operator+= written as _mm_add_ps and maths.h Abs as inline asm on a
named copy; imp.y from two named locals (else `x*-1000 + y` folds into `y - x*1000`); the m_speed test
re-reads the partner pointer; Dot is this=self row, o=other row.
Slots: {imp, n} 0x40, {call return slot, vb, closing} 0x10, {pb, v} 0x20, diff 0x30, pa 0x50, j 0x60, a 0x70,
b 0x80, va 0x90. ptrescape.py does not see CONV_STACK escapes (f10a's "not a harness effect" was wrong).

esc464: two full conditions (the game re-tests +0x242C when the first one's second half fails)

esc464: the tow link (0x121051-0x121383): a spring between the hitch points of the car and its trailer.

`if (krFlippedCos > up)`
(q38x) 0x0039B3E8 by name: final-link.md "q37x"

`float ad = d;`
maths.h Abs written out (a call under depth 0); fabsf / (float)fabs: 89 -> 126 (w61c)

## 0x001214A0 CGearbox::Init

FUNCTION: 0x001214a0
esc144: ClearState writes m_74..m_80 through an `int *` (carview.h); member stores sank them above 54/58/40 (32 -> MATCH).

## 0x00121560 CGearbox::Step

h3d (38 holds, 28 forms): the clamp as an inlined Approach(float &, ..) helper (7 bodies), up / dn stepped through a
`float &` or pointer: same code; negated tests 44, `up < w - m_result` 77, the clamp written in both arms of the gear
test 84, only `up += m_result` in both arms 54.
h8v 38 -> 2: `float w = wheel; w *= m_final * m_ratio[gear - 1];` in two statements gives up / dn the game's XMM1 / XMM2 in the
clamp (splitting `limit` or the breaker arm's `w` the same way does it too: one more float copy anywhere above turns the
register order). The two rows left are the limit / w reload order f29a found to be a harness artifact.
FUNCTION: 0x00121560
(i4v: MATCH in the harness too, the random scale through RandStep (g4). History, was NONMATCHING in the harness only (2), 0 in the whole-program relink since h8v; f16a 58 -> 38: (1) the boost-range block reads the racer's member object
through ONE pointer local (`state = racer + 0x10D0`, fields +0xC / +0xF0 / +0x121): VC folds the offsets back
onto the racer (`[eax+0x10dc]`) and leaves the game's dead `add eax, 0x10d0` in front of `test cl,cl` (58 -> 46);
(2) the downshift arm stores the int m_80 = gear - 1 BEFORE the float m_58 = 0.35f in source: VC still emits the
float store first but the `dec eax` moves above it as in the game (46 -> 38). The up/dn clamp is now the plain
`if (up + m_result < w) .. else if (w < m_result - dn) .. else` chain (same code as the old `up += m_result`
form). Left: up/dn in XMM1/XMM2 with `addss xmm1,[m_result]` in the game (ours XMM2/XMM3 and the sum in a new
XMM1; no change: operand order, At<float>(this, 0x54), a by-value RevApproach(rev, target, up, dn) helper) and
the limit (XMM4) / w (XMM0) reload order around `fstp [revCur]` after the rng.Float() arms (no change: `limit`
declared before `w`, `-1.0f * (w / limit)`; `gear--` before the stores: no change for (2)).
f18b (38 holds; 20 forms, specs build/agent_f18b/gb1..gb3.py, every one the SAME code): the clamp does not react
to its own source form. Tried: `hi` / `lo` locals, `m_result += up` / `-= dn`, `up += m_result` with `w > up`,
`up = 45; if (!boost) up = 15;`, a `rev` local or `float *rev = &m_result`, `dn` declared first, up/dn or limit
declared at the top of the function, a `float rate[2]` pair, a `target` copy of w, `w > ..` compare spellings;
and to stop a shared m_result load: the first compare through At<float>(this, 0x54) / a local / swapped
operands, `m_40 = m_38` as an int member copy, the generator through a `CRandom *` local. Reading: ours loads
m_result into a new register (XMM1) and adds `up`, so up and dn sit one register higher; the game adds the
memory operand into up's own register. Since no local form moves it, the cause is outside the clamp (not found).
f29a (38 holds; specs build/agent_f29a/gb1.py, gb2.py; docs/research/batches/f29a.md): (1) the limit / w reload
order around `fstp [revCur]` is a HARNESS artifact: the w41 whole-program link has the game's order there and
scores 36 with the clamp rows only (tools/dllcmp.py 0x121560 Step@CGearbox build/ltcgfull_w41 --game --mask);
object order in the harness link (driver or stand-ins first) does not flip it, the stand-in for 0x48760 is
already the real body. Do not tune the source for those two rows. (2) the clamp, same code (38): `up +=
m_result; if (up < w) ..` (checked row by row: VC still loads m_result into a new XMM1 and adds up), the w22d
form, `w *= ..` / `w = w * (..)` in the breaker arm, `pedal = w / limit; pedal *= -1.0f`, `-1.0f * w / limit`,
`limit` or `up, dn` declared before w. Worse: `-(w / limit)` 140, a second variable `target = w` for the rev
target (copied before or after the limit chain: 155 / 114, w loses the wheel parameter's slot).
w22d 548 -> 58: branch arms in the game's layout, the same inverted-if rule as
w12d: the rev-limit arm (`m_result >= limit - 0.001f`: the revCur/20.0f/pedal block) is the FIRST arm (548 -> 246,
the game's `comiss; jb` jumps to the revMax arm placed last); `if (boost) limit *= 1.1f; else if (m_70) limit *=
1.05f` (boost first); the knee test `if (m_result < m_knee1) .. else if (m_knee2 < m_result) <slope> else 1.0f`
(load = 1.0 is the last arm); the up/dn clamp `if (up < w) m_result = up; else { dn = m_result - dn; if (w < dn)
m_result = dn; else m_result = w; }` (two stores, no select); the upshift's `w` computed before the m_80/m_5C/
m_58 stores and without a `ratio` local; a product with a register-held parameter written parameter-first:
`wheel * (m_final * m_ratio[gear - 1])`, `pedal * (revCur * 0.10471976f)` (the game multiplies the memory pair
first, the parameter last; `a * b * wheel` made VC multiply the register first: 76 -> 58); left (all register
numbering / scheduling): `up`/`dn` in XMM1/XMM2 in the game, ours XMM2/XMM3 with the m_result load in XMM1
before the `addss` (no source form moved it: `up = m_result + up`, declaration order), the limit/w reload order
at 0x296, `dec eax` vs the 1.0f load in the downshift arm, and the game's dead `add eax, 0x10d0` (racer + 0x10D0,
a member-object pointer) before `test cl,cl` in the boost-range block (our flag-first form 58, the inverted
`if (!flag) { if (gap < range) .. } else ..` 89).
esc459 726 -> 611: boost now arrives in EDI (convention SAME): the game tests `gear` BEFORE the rng.Float() call and
calls it in each arm (x87 fmul/fsubr straight on ST0), so gear no longer lives in EDI across the call; g_frameTime
escapes in the driver (the game reloads it after the m_8C store); branch arms in the game's order (boost first,
revMax < 6000 first, t <= 0 first). Left: the game keeps pedal in XMM7 through the first half (ours reads its slot
and hoists 1.0f into XMM7), mulss operand order of w (operand order in the source had no effect: 611 both ways).
Older: boost arrived on the stack (game: EDI direct, this=ESI); the game keeps the 0.10472 constant, idle/down/shiftUp
in XMM3/6/1/2 and pedal/wheel in XMM7/XMM5, ours allocates differently (about 350 diff lines).
tried: driver call from a noinline helper outside the aligned frame, shiftUp hoisted, m_5C branch order as the game,
rng re-derived per use (a CRandom& local took EDI), rng as a reference local.
Engine/gearbox step: gear changes, engine speed and the drive force (returned in ST0). this=ESI, boost=EDI.

`float CGearbox::Step(float pedal, float wheel, int boost, int autoBox)`
m16v: parameter order, see carview.h

## 0x00121B50 CGearbox::Select

h5v (27 holds, 21 forms): plain `for` over the wheels 35, a volatile read of y with the for 46-50, the last arm as an
else 28.
FUNCTION: 0x00121b50
j1v 27 -> MATCH: y volatile but read once through a plain pointer (divss [esp+4], and still a slot load on the else path), a
plain `for` over m_ratio[i - 1] inside the count guard, and k as the outer factor (the loop loads m_ratio first). The
notes below are the history.
Convention here: this=ECX, x=XMM2, y on stack, ret 4. Ours: this=EDX (loop pointer takes ECX), y loaded to a register before the divss instead of used as a memory operand.
Game body: count read first (cmp edx,eax before push esi), count RELOADED in each loop iteration (esi), pointer walks in EDX, loop entered by jmp.
tried: stack y via CONV_STACK/volatile, a,b dummy float params to put x in XMM2 (works), y reused as the loop variable, while vs do-while, for(;i<m_count;) with indexed m_ratio (this->EAX, worse)
esc230: returns the gear index it stopped at (EAX; the callers 0x105AA0 and 0x1204C0 store it). The B3_MVP-only
second name SelectGear (a trap in the final link) is gone.
esc680 45 -> 27: the loop bound re-read through MATCH_VOLATILE gives the game's reload (`mov esi,[ecx+0x84]` per
iteration) and with it the game's registers: the entry count dies in EDX, the pointer walks in EDX and `this`
arrives in ECX (it was ESI here and in the whole program, where the callers 0x1204C0 / 0x105AA0 then homed their
own `this` in EDI: `lea esi,[edi+0x1448]` for the game's `lea ecx,[esi+0x1448]`). Left: `divss xmm2,[esp+4]`
(ours loads y first; plain y arrives in XMM0 = 38, CONV_STACK(y) shares one load = 45) and the game's
`movss xmm0,[edx]; mulss xmm0,[ecx+0x20]` operand order (ours loads m_final first in every spelling tried).
f11a (tried, not kept): y as a one-member POD by value (`struct { float v; }`, esc688) gives the game's
`divss xmm2,[esp+4]` and, with the else-path read through a MATCH_VOLATILE float, 27 -> 6 (only the multiply's
operand order left). Not kept: the callers (0x105AA0, 0x1204C0) must pass `*(PodType *)&m_9F0` to keep their
MATCH (a local `{ m_9F0 }` copy loads the float and stores it back and loses both), which is not plausible
source, and the second MATCH_VOLATILE is not the one form that matches.
f38r (66 forms, docs/research/batches/f38r.md): a plain `for (i = 1; i < m_count; i++)` over `m_ratio[i - 1]`
with no guard `if` gives the count reload, the `jmp` into the loop and the game's `movss xmm0,[edx]; mulss
xmm0,[ecx+0x20]` order by itself (35 with y in XMM0), so the volatile count is not the original's. y stays on
the stack by itself only when its two uses sit in different arms (`if (m_count > 1) { for (..) v = m_ratio[i -
1] * m_final * (x / y); } else v = y;`: 18, no volatile, but the division lands after the `jle` and x arrives
in XMM1, a convention difference the callers would pay for: not kept). Open: what keeps y off XMM0 with the
division in the entry block. Neutral for it: a one-float struct, reference / pointer locals, `x /= y`, k
before limit, (y, x) order, a memory argument or a second call in the driver. The dummy a / b parameters are
not needed for x = XMM2 (`Select(float x, float y)` scores the same in every form; carview.h merge item).
