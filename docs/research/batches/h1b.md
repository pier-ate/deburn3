# h1b: physics/corona

Harness: 24/54 -> 28/54 at score 0. 4 matched, 8 improved, 1 tried without change, 0 lost, 0 worse
(tuscore.py --cmp against build/agent_h1b/corona.base.json after the last edit).
Not run: ltcgfull / full progress / port build / play test (outside the brief). The harness MATCHes are per-function evidence only.

va | size | status (old -> new) | attempts | note
0x18AB50 SFxFireSys::Func18AB50 | 238 insns | 213 -> MATCH | ~45 | tail is CStreak::AddSegment inlined (force = true); factors copied before the products; u assigned; loD.w first; rng/streak before rangeD
0x1820D0 FxSpawnSteam | - | 107 -> MATCH | ~40 | velocity range; CONV_EXPOSE(p); scale copied before the call and multiplied after it
0x186E70 SFxBurstReq::Burst | 206 insns | 106 -> MATCH | ~60 | velocity range; one hi/lo pair per box; rng right before set; ring slot in an `index` local
0x1824C0 FxSpawnGlass | 1119 bytes | 51 -> MATCH | ~34 | velocity and size ranges; box vectors in a block; 3-step sum; AddSegment stand-in
0x183140 FxGlassSpray183140 | 227 insns | 170 -> 6 | ~55 | velocity range + float range; left: two loop-bottom reloads in the other order
0x182920 FxSpawnImpact | 232 insns | 138 -> 22 | ~50 | velocity range; left: AddPoint call set-up (time in EDX before the pos copy)
0x184BE0 DoVehicleSub184BE0 | 433 insns | 608 -> 210 | ~38 | three ranges, inlined AddSegment, fx->rng; left: slots, first-block register rotation
0x1834E0 FxBurst1834E0 | - | 229 -> 130 | ~42 | position range, push form; left: idx `neg; lea [eax+ecx*4]`, a dead r.y^4 store
0x186030 FxCar186030 | 492 insns | 394 -> 286 | 7 | FX_RAND; left: 113 stack-slot rows. NOT exhausted
0x185360 FxCarEffects185360 | 760 insns | 604 -> 483 | 5 | FX_RAND; left: 192 stack-slot rows. NOT exhausted
0x181A80 SpawnSparksAlongLine | 372 insns | 484 -> 301 | ~26 | BEHAVIOUR FIX (below); AddSegment stand-in; factor copies; -e; left: frame 0x10 too big, rcol order, generator step. NOT exhausted
0x182CB0 FxBurst182CB0 | 269 insns | 193 -> 183 | ~18 | drift range; left: slots of the constant vectors
0x181610 DoVehicleSteam | - | 77 (no change) | ~20 | do-while form 49 costs this = EDX and loses 0x181900
Not attempted from the pack: 0x1868A0 170, 0x184590 148, 0x183EF0 99, 0x187E40 160 (and 0x17FB10, 0x1871E0 outside this session's tries).

## Behaviour bug (fixed in src)
0x181A80 SpawnSparksAlongLine ignored AddSegment's result. The game tests it (`call 0x35c00; test al,al; je +0x62e` at
+0x5F2) and leaves the segment loop when a segment is refused (too soon after the last). Ours went on with the
remaining steps. Affects the scrape / smoke / dust streaks of 0x186030 and 0x185360; worth a look in the next play build.
Not checked in game.

## New rules
1. {base, scale} ranges. The effects code keeps each random quantity as a range struct (SFxRandRange, or a float pair).
   When `base` also lives in a register, its store is dead but its 16-byte slot stays. Signature: game frame 0x10 bigger
   per range, the "difference" vector in a high slot with an unreferenced slot just below it. Fix: put the pair in a
   range (`r.base = lo; r.scale = hi - lo;`, use `Vec4Add(r.base, r.scale * t)`). 0x1824C0, 0x1820D0, 0x186E70 matched;
   0x182920, 0x183140, 0x1834E0, 0x182CB0, 0x184BE0 improved.
2. Generator step (f43g's question): write `fx->rng.Int()` on the owning object. A `CRandom *` local or an inline that
   takes a CRandom * lets VC forward the two words between steps; the game reloads both.
   0x184BE0 302 -> 216, 0x186030 394 -> 286 (FxRand(&fx->rng): 316), 0x185360 604 -> 483 (514). It is a tendency, not a law:
   in 0x186030 the steps after the first SpawnSparksAlongLine call still score better as FxRandAt (286 vs 358), and
   0x186E70 matches with a CRandom * local. Same family as h1c rule 2 (no named pointer across calls).
3. Several scalar factors stored to slots before any multiply (`movss [a]; movss [b]; movss [c]; lea; movss; shufps`):
   copy them to float locals first, then `_mm_mul_ps(v, _mm_load1_ps(&f))`. 0x18AB50 213 -> 192 (147 with rule 4), 0x181A80, 0x1820D0.
4. A Rand*InRange result read through EAX after other code: declare, then assign (`CVec4 u; u = RandPointInRange(..);`),
   not copy-initialise. 0x18AB50 192 -> 147.
5. A ring append written out in the game may be CStreak::AddSegment inlined; its `CVec4 c = colour` copy is the extra slot.
   0x18AB50 135 -> 88, 0x184BE0.
6. Plane push: `push = n; push *= dot; v -= push;` removes one movaps against `v - n * dot`. 0x1834E0 137 -> 130, 0x182920, 0x183140.
7. Slot sharing follows overlap: one early store to a vector (`loD.w = epoch` before hiB/loB) keeps two vectors out of
   one slot (0x18AB50 50 -> 7). Separate hi/lo variables per box instead of reusing one pair (0x186E70 16 -> 0).
8. A value the game copies between two GPRs (`mov ebx,edx; shl ebx,5`) can be an index local used twice (0x186E70 78 -> 16).
9. Set-up order: `float k = ..` after the constant stores (0x183140 55 -> 6); a streak / rng pointer before the last range (0x18AB50 7 -> 0).
10. A stand-in can have crossed register roles while the conv line says SAME (same register set): AddSegment's took
    pos = EAX / colour = EDX and pushed this, the game has this = EAX / pos = EDX.

## Merge items
- Shared headers: SFxFloatRange {float base, scale} (now in corona.cpp) could sit beside SFxRandRange in include/physics/corona.h.
- StreakAddSegment (corona.cpp) duplicates CStreak::AddSegment's body as a TU-local __forceinline copy: keep it in step with
  src/render/render_007.cpp. Check 0x35C00, 0x18AB50 and 0x184BE0 in the next ltcgfull run.
- Other harness copies of the AddSegment stand-in (if any) should take render_007.cpp's body, as corona.streak.cpp now does.
- Rule 2 candidates in other TUs: f43g's list of generator sites that go through a CRandom * local or parameter.
- FX_RAND is a macro on purpose (rule 2: an inline taking a pointer scores worse).

## Split corrections / symbols.csv rows
None.

## Files changed
src/physics/corona.cpp
harness/physics/corona.streak.cpp   (AddSegment stand-in = render_007.cpp's body)
harness/physics/corona.fx17ff.cpp   (AddPoint stand-in also clobbers XMM5 and EDX, as the game's body does; no score moved by it in the final form)
build/reports/h1b.txt
Scratch: build/agent_h1b/
