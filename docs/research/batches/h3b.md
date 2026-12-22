# h3b: physics/corona (continuation of h1b, h2b)

Harness: 30/54 -> 34/54 matched. 4 new MATCH, 0 lost, 4 better, 1 worse on purpose (0x1834E0).

va | size | status (old -> new) | attempts | note
0x00183EF0 | -     | MATCH (64 -> 0)          | ~110 | FxSpawnImpact's pins removed, plain locals, `n += 10` first, axisB read before -d
0x00186C20 | -     | MATCH (11 -> 0)          | ~10  | SpawnSparksAlongLine's pins removed; the frame-time / ScaleBy / plain-length hacks deleted
0x00185360 | 0xCC3 | MATCH (469 -> 0)         | ~95  | callee pins removed (slots), `size` in two statements, two clamp symbols, one helper per rumble set
0x00184590 | 0x533 | MATCH (134 -> 0)         | ~60  | callee pins removed, two clamp symbols, one helper per rumble set
0x00186030 | 0x864 | NONMATCHING (286 -> 22)  | ~105 | 6 moved rows: lea edx / add edi order at the scrape point, two fild before / after the b store
0x0017FB10 | -     | NONMATCHING (342 -> 319) | ~6   | callee pins and CONV_EXPOSE(kind) removed
0x001868A0 | -     | NONMATCHING (143 -> 138) | ~10  | permuter reached 87 with junk forms only, not applied
0x001834E0 | -     | NONMATCHING (130 -> 174) | ~26  | WORSE ON PURPOSE: CONV_EXPOSE(start) removed, 0x184590 and 0x185360 match only without it
0x0017F360 | -     | NONMATCHING (75)         | 18   | no gain
0x00180EE0 | -     | NONMATCHING (62)         | ~90  | no gain
Not attempted: 0x17E8A0 85, 0x182920 22, 0x183140 6, 0x182CB0 183, 0x184BE0 210, 0x181A80 301, 0x187E40 160, 0x1807C0 358,
0x181130 226, 0x1871E0 539, 0x181610 77, 0x181780 54, 0x17E490 14, 0x17FFF0 8. All unchanged.

## Caveat on 0x184590 and 0x185360: how the match is reached
The game keeps two identical JoltLarge tails apart in both functions. VC 7.1 merges them in every source form I tried
(~40), and keeps them only when the clamp constant 0.999999f is two different symbols. So one expansion reads the literal,
the other the .rdata object g_k384028 (0x384028, not in the LTCG float pool). The game has ONE address for both, so the
harness first said "addresses map inconsistently" (score 2). I added /OPT:REF /OPT:ICF to the HARNESS-LINK line of
corona.drv.cpp and made g_k384028 a selectany COMDAT, so the linker folds the two. The values are equal, so behaviour is
unchanged. That two symbols are involved is supported by the experiment; WHY the original had two is not known. Expansion
across modules (each with its own __real@3f7fffef) is a guess: I tried CInput::Jolt / JoltLarge in a second module (plain,
inline, __forceinline) and LTCG did not expand any of them.
In ltcgfull (no ICF by default) both functions can show an address conflict for 0x384028 unless B3_LTCGFULL_ICF=1 or an
alias is used. In the final link g_k384028 is aliased to 0x384028 by name; the literal has to land there too.

## New rules
1. CONV_STACK / CONV_EXPOSE pins of POINTER parameters in a real callee body in the same TU make the callers' vectors escape:
   `a - b` no longer folds b, slots, temporary sharing and register homes in the caller change. All of them were
   unnecessary in the harness here (conventions stay SAME). 0x183EF0 33 -> 0, 0x186C20 11 -> 6 -> 0, 0x186030 286 -> 146,
   0x185360 469 -> 282, then 250 -> 117 with FxBurst1834E0's CONV_EXPOSE(start) gone, 0x184590 134 -> 104 -> 93.
   CONV_STACK_ASM is not free either: on `start` or `pos` of 0x1834E0 it costs 0x185360 its match (0 -> 193 / 204).
   Suggested: a tree-wide sweep, one pin at a time, scoring the CALLERS.
   Exceptions: FxSpawnSteam's CONV_EXPOSE(p) is needed (0x1820D0 is lost without it).
2. Two identical inlined tails that the game does not merge = they read two different symbols of one value (see the caveat).
3. `d = a - b`: VC loads b separately when b escapes and folds `subps x,[b]` when it does not; the operand loaded first gets
   the lower slot when the reference counts tie. A missing fold is an escape problem, not a spelling problem (30+ forms).
4. `x = r * k; x += c;` in two statements keeps the x87 `fadd c` after the following pushes; `r * k + c` hoists it
   (0x186030 100 -> 84 with two sites, 0x185360 282 -> 254).
5. A by-value result used both as a value and by address goes in a CVec4 of its own, not back into a longer-lived one
   (0x186030 `scaled`: frame 0xa8 -> 0x98, 84 -> 42).
6. Per-set arguments through a helper `(float amount, int player)` load the player after the amount (0x185360 117 -> 111).
7. After removing pins re-test the generator-step form: 0x185360's last smoke step went from FxRandAt back to FX_RAND.
8. `const CVec4 *axis = car->m_vec; axis->Dot(-d)`: read the pointer before an out-of-line operand call (0x183EF0 63 -> 61).

## Checks
Run on the final files: `progress.py --force --no-map physics/corona.cpp` (34/54, no DRIFT, no error), `tuscore.py --cmp`
against the batch start (4 GAIN, 0 lost, 0x1834E0 the only worse row), gate.py h3b (0 errors, 1 magic-offset warning in
FxTrailSparks), and corona.cpp compiles alone with /DB3_MVP.
No DATA? line on the four new matches. Conventions SAME in the runs that printed them.
Not run: ltcgfull, play build (MVP link), PC port build, tests.

## Merge items / for the coordinator
- ltcgfull: the pins had been added in places to hold stack conventions in the whole-program link (0x181A80, 0x183140,
  0x1834E0, 0x188600, 0x182920, 0x186030). Check these and the four new matches in the next full run.
- g_k384028 (0x384028, 0.999999f) is declared in corona.cpp; it belongs in include/core/rdataconst.h.
- Vec4LengthPlain: corona.cpp no longer uses it, but src/camera/C_vt_003AA0C4.cpp calls it, so its #ifdef B3_MVP body stays
  in corona.cpp (rewritten from memory as `return v.Length();`; compare with HEAD). harness/physics/corona.drv.cpp still
  defines an unused Vec4LengthPlain.
- src/vehicle/playercarrumble.cpp 0x1176F0 / 0x117870 expand several JoltLarge calls: try rule 2 there.

## Split corrections: none. symbols.csv rows: none. Behaviour bugs: none found.

## Files changed
src/physics/corona.cpp, harness/physics/corona.drv.cpp (HARNESS-LINK line), harness/physics/corona.rdata.nogl.cpp.
include/physics/corona.h unchanged.
