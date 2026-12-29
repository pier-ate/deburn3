# Matching notes: src/world/vehiclefire.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00189D50 SFxFireSys::Spawn

FUNCTION: 0x00189d50 ?Spawn@SFxFireSys@@QAEXPAUCVec4@@MM@Z (MATCH since h9c, 39 -> 0: `scaled` and `fade` as named products, seg read before vel is written, the colour stores through a pointer (they keep seg->time in front of them); h5p 176 -> 39: the alpha range is a base and scale pair set through const float refs (its scale is the 4-byte local under dirScale: the 0x10 frame difference), off and q2 stored together by an inline whose arguments are the product and the call, `while (n)`, the first random in a named local, loD and vel at function scope. Left: scheduling only (hiD.y and the accumulator pointer stores, the raw random and seg->time reads, seg->v before the alpha store); CStreak::AddSegment's body inlined (effectsmanager.cpp StreakAddSegment) and every store order: also 39. History: w49ai (slotrefs.py, game vs ours): the 0x10 frame difference is a 4-byte local: the game keeps alphaScale at [esp+0xAC], directly under dirScale ([esp+0xB0]), i.e. in the named-local region, ours in the low spill region ([esp+0x24]); declaring alphaScale at function scope changed nothing (176); frame order ascending in the game: hiA 0x70, loB 0x80, hiB 0x90, alphaScale 0xAC, dirScale 0xB0, loA 0xC0, vel 0xD0, q2 0xE0, off 0xF0, rangeA 0x100/0x110, rangeD 0x120/0x130, rangeB 0x140/0x150; ours hiA 0x70, hiB 0x80, loA 0x90, dirScale 0xA0, loB 0xB0, vel 0xC0, off 0xD0, q2 0xE0 (the game has off above q2, loB below hiB, loA above dirScale: reference counts differ, ltcg-matching.md "w6a: stack slot order"); esc555 269 -> 176: the list fields through the CStreak pointer (game EDI = streak, [edi+0x1c..0x34] = lists[1]) 261, p written back into q1 (the game stores q1 + pos into q1's slot [0x30]; 288 when esc439 tried it, 214 now) 214, seg->alpha first 179, dirScale declared and stored before hiD 176; left: frame 0x174 vs 0x184, off = q1 * dirScale computed before the q2 copy in the game (off moved above the q2 call 184, vel next to off 239); esc439 370 -> 281 with a BEHAVIOUR FIX: x = (rand*0.4 + 0.8) * (intensity*dt) and hiD.y = 1.0 (the draft had folded the 0.8 into hiD.y: 349), dirScale.x/z stored first in the kind loop (311), q2 assigned like q1 (the game copies it out of [eax] now: 281); left: the game keeps epoch, x and dirScale in stack slots (ours xmm4/xmm7/xmm6), computes off before the inline RNG and stores it, frame 0x184 vs 0x144; tried: p written into q1 (288), off = q1 * dirScale via operator* (288). esc179: Rand*InRange called directly, q1/w assigned (game reads EAX), 375->370)
this=EAX (g_fxFireSys; the generator is at +0xF0), pos/intensity/dt on the stack, ret 0xC; caller
CB3EffectsManager::DoVehicleFire 0x181780. Per kind: the segment count is the fractional accumulator plus
rate * random * intensity * dt; each segment starts at pos plus a random box point and flies with that
point scaled per axis plus a random push, with a random alpha and a random (u, v, width, time) vector.

esc439 BEHAVIOUR FIX: the game adds 0.8 to the scaled random (fadd [0x3A5600] before the
intensity*dt multiply) and hiD.y is 1.0 (two stores of [0x3B168C]); the draft had folded the 0.8 into hiD.y

`dirScale.x = k->dirScale;`
esc439: the game stores these first

`unsigned raw = rng->Int();`
stepped here, converted after the vector draw (h10c)

w45b: ySquash by const reference (the game reads rec->ySquash where the product needs it, after the sin / cos
of the angles, not into a register at the call).
w48i: the direction is written into the caller's vector, which is then scaled in place and (streak loop) turned
into the world position in the same vector: the game has one 16-byte local there.
h18c: d.z in two steps gives the game's order of the three products (0x18A605-0x18A636, 0x18AA6B-0x18AA78).
j1v: t is the caller's: with a local per expansion the two loops of 0x18A170 gave t and the by-value result each
other's slots.

The fire system's random generator, derived at each use (h9c: a local kept across the function costs a register).

## 0x0018A170 SFxCarRows::Func18A170

FUNCTION: 0x0018a170 ?Func18A170@SFxCarRows@@QAEXPAUSFxFireSys@@PBUSFxCarVec30@@PAUCVec4@@@Z
(j1v 87 -> 0: the sin / cos vector is one variable of the function, handed to both SphereDirInto expansions (8), and the spark
slot's life read into a local inside the `best` test (0). Older notes: h19c 295 -> 87:
frame 0x214 as in the game with three separate weight vectors (row a, row b, the skew; one shared `wgt` had cost 32 bytes)
and `p` at function scope; CombineAxes takes the weights as a vector (x copied first, 0x18A6E0). Left: the slots of the
trig vector and its copy (game 0x70 -> 0x50, ours 0x50 -> 0x70) and of the loop counters, two jumps to padded loop
heads, XMM1 / XMM2 in the spark slot scan; 550 forms of the trig helpers, the scan and the locals' scopes: 87.
h18c 399 -> 295, instruction count = the game's: the axes are one struct, loaded one by one with their product for the box position, the
box rows are the products and the axes are read back from them; the skew goes into `wgt`; one `out` for velocity
scale, velocity and the sparks' direction, copied to `vel` after the interval test; CombineAxes; the trig vector is a
by-value CVec4. Left: nearly only stack slots. Frame 0x1F4 against 0x214: the game keeps p (0x10) apart from wgt (0x30, which
it shares with TransformPoint's result) and out (0xA0) apart from the row-1 product (0xB0, q2's slot); ours shares p / wgt
and out / product. No effect: names of ten locals, p / q1 / q2 at function scope, the box set-up as a helper or in a
block of its own, the world position through a named copy. And XMM1 / XMM2 swapped in the spark slot scan. h16c 427 -> 399:
the box position reads the matrix rows, not the copies, and the copies are three vectors taken z first (about 900 climbed
forms; the skew written into `wgt`, whose slot the game uses, is still +6). h14c 525 -> 427: the
car's axes copied into a three-vector struct and scaled there after the box position (its unread y copy keeps a slot, game
0x1E0 / 0x200), the spark count unsigned with a counted loop, `l > 0` with the empty slot in the else, the velocity in two
steps; ~3,000 forms. Left: frame 0x1E4 against 0x214, the skew in the weights' slot. h12c 596 -> 525: the weights written whole
for each use, the world position as nested Vec4Add calls (arguments evaluated right to left, as in the game), q1 and
range1 used again for the sparks, a walked slot pointer; 2,100 climbed forms. Left: frame 0x1C4 against 0x214, the
skew in the weights' slot, vel copied once more after the interval test. h9c 653 -> 596:the generator derived at each use instead of one local (653 -> 624) and `count` read before the streak index (-> 596); orders of the scalar stores give 590 at best; w53b 653 unchanged: tried (reverted) the box weights and the skew as expression temporaries through a `Vec3Weights(x, y, z)` forceinline helper 671 (temporaries get slots 0x34 / 0x84 / 0x34, the game one slot 0x24 for all three), and ONE named weight vector with all three lanes rewritten at each of its three uses (weights for pa, for centre, the skew) 664 (insns 501 vs 496; the opening 40 instructions then agree with the game's apart from slot addresses: wgt/half/centre at 0x04/0x24/0x74 here, 0x24/0x84/0xB4 in the game, frame 0x1F4 vs 0x214, so two 16-byte locals the game has are still missing); w48i 747 -> 653 (insns 496 = the game's, frame 0x1F4 vs 0x214): the direction is ONE vector written through a reference (SphereDirInto(p, ..), the by-value SphereDir returned a second slot and a copy), scaled in place (`p *= rad`, `out = p * velScale`) and turned into the world position in the same vector (`p = TransformPoint(box, p)`: the game's dword copy lands in the slot the three scalar stores wrote, [esp+0x10]); the sparks loop likewise (`sv`); 747 -> 705 -> 653; `seg->inner = 0` stored before `seg->outer = q2.x` as the game does (747 -> 742); tried: the skew vector reusing wgt's slot as the game seems to (0x24 in both uses) 685 (reverted); `seg->time` moved before the pos stores: no change, VC sinks the time store (xmm2) to just before `v`, the game stores it right after pos[2]; left: frame 0x1F4 vs 0x214 (two 16-byte locals fewer than the game), the wgt/half/centre slots (game wgt 0x24, half 0x84, centre 0xB4), the t-copy slot (game 0x50, ours 0x20), prologue scheduling (the game loads b after the first product; 1.0 is loaded early into xmm4), `l <= 0.0f` in the spark slot scan is `comiss xmm1,[0.0]` in the game and a hoisted xorps register in ours; earlier w45b 762 -> 747 (insns 492, game 496, frame 0x204 vs 0x214): SphereDir / SphereDirOf take ySquash as `const float &` (the game loads rec->ySquash at the product, after the sin / cos; by value it sat in xmm1 across them) and the products are `t.x * t.w`, `t.y * t.w` (762 -> 753 -> 747; the `t.w * t.x` form puts t.x in a register); the guarded statics already match (0x754B74 bits, 0x754B70/6C loads agree); left: the `world` sum (pos + cx + cy + cz) is scheduled after the ax scale in ours, the game stores it (0x134) before; the game's dir `d` shares the low slot 0x10 with the trig arg copy (ours its own 0x180); frame 16 bytes short; hi1/lo1/range constants built in other slots; tried: swapped d.y operands (same score); earlier esc461: CONV_STACK(vecs), conv now SAME (ours took vecs in EAX), 875 -> 858; tried esc461: two scoped wgt temporaries (865), `static float s = PI / 10.0f` (folded, no guard emitted: the game's guarded statics need a non-constant initializer, untried: a const float variable); esc179: RandPointInRange called directly and assigned at all three sites, 917->875)
NONMATCHING: logic follows the disassembly (frame 0x1c4 vs the game's 0x214, ~490 diff lines, convention and call
targets agree). The game builds each CVec4 scalar-splat/axis through different stack slots and keeps ~5 more
16-byte locals (the ranges' hi/lo and base/scale kept as separate objects, X/Z axes copied out of the matrix);
the guarded function statics (0x754B70/6C, bits of 0x754B74) are compile-time constants here. Tried: single
weight vector, SphereDir with a by-value trig struct, hoisting the angle range 1 constants out of the record
loop, axis locals separate from the matrix. Not tried: per-axis scale helpers (operator*= forms), static guards.
this=ECX (the car box rows a, b), sys/vecs/v on the stack, ret 0xC; caller CB3EffectsManager::
UpdateCrashingVehicleEffectsPoints 0x181900. Builds a world-space box from rows a/b and the car basis, fills five
streak rings with segments on a shell inside it, scatters 1-4 sparks into the fire object's five slots,
then notifies the track audio. The two function-local floats are guarded statics in the game (0x754B70/6C).

`CONV_STACK(vecs);`
esc461: the game reads vecs from [ebp+0xc] (ours took it in EAX): 875 -> 858

`hi1.x = g_k39BF24; hi1.y = g_k39BF24;`
the game reads pi from the .rdata object 0x39BF24 (esc208)

`CVec4 trig;`
both loops' sin / cos vector (j1v)

`static float s_pitchLo = g_k39BF24 / 10.0f;`
0x754B70 (pi/10, from 0x3B1DAC; esc208: was 0.314159f)

`static float s_pitchHi = g_k39BF24 * 2.0f / 5.0f;`
0x754B6C (2pi/5, from 0x3B1DA8; esc208: was 1.25664f)

`float best = 3.40282347e+38f;`
FLT_MAX (0x7F7FFFFF at 0x3B172C; esc208: was 3.40282e+38f)

`float life = slot->life;`
j1v: read again here (VC merges the loads): the game's XMM1 / XMM2

`SFxFireSys g_fxFireSys;`
0x0060E200 (dp1: from effectsmanager.cpp; it stands behind the data of world/environment.cpp)
