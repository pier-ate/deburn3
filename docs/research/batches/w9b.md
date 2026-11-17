# w9b report

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x18F060 DrawTagSprite (vehicle/vehicle_012.cpp) | 3489 | NONMATCHING | 1196 -> 931 (orig 723 insns, ours 725) | ~25 builds |
| 0x11C7C0 CPlayerCar_TyreBicycle (vehicle/playercarrumble.cpp) | 3225 | NONMATCHING | 1124 -> 1115 | 5 builds |

No MATCH lost (tools/tuscore.py --cmp: vehicle_012 1 changed / 0 lost, playercarrumble 1 changed / 0 lost; 2/4 and 39/58 unchanged).

## 0x18F060: what was wrong (in order of effect)
1. Harness conventions (the task's first item). `conv verdict` was "differ" for SetupStyledText/B and 0x11000.
   - The opaque stand-ins of SetupStyledText 0x1C1BF0 / SetupStyledTextB 0x1C4EE0 are gone: the new case file
     harness/vehicle/vehicle_012.r2d5.cpp includes the real src/cg1/render2d/render2d_005.cpp (render2d005_real.h,
     `#define SetupRect SetupRect_r2d5_unused` so tag.cpp's SetupRect stand-in stays). Both and SetupFontText 0x1C1B20 now
     show SAME (eax edx edi xmm2, ret 0x14). 1196 -> 1103. (esc352 found the same conventions but a worse score; that was
     at 1882, against a draft that has since been rewritten.)
   - 0x11000 (`vector constructor iterator`, ??_H): harness/vehicle/vehicle_012.vctor.nogl.cpp (a non-/GL caller, the
     render_007.vctor.nogl.cpp pattern) gives it the game's stdcall form (ret 0x10). 1103 -> 1086; verdict now "agree".
   - EitherMet 0x1941C0 and CurrentEvent 0x19A030 in vehicle_012.tag.cpp are the real bodies instead of opaque-call
     stand-ins (the game's callees write no XMM, so the game keeps 1.0 / alpha in XMM2/XMM0 across them; the opaque
     calls forced a stack spill of alpha after every assignment). With the real callees `float alpha = 1.0f` at the top
     is the better form (931); with the stand-ins "alpha assigned after the switch" was (1047 vs 1123).
2. Source structure (src/vehicle/vehicle_012.cpp):
   - aspect: `window.x = window.x * (invWindow.y / w) * h;` in place (the game stores it into viewWindow.x's slot; the
     parenthesised right operand makes VC load invWindow.y first, divss, then * window.x, as the game; `invWindow.y / w
     * window.x` loaded window.x first). 
   - switch case order 1, 2, 4, 5, 3 (the game's jump table targets 0x18F48A, 0x18F4B3, 0x18F5DE, 0x18F529, 0x18F5AB are
     in that physical order, case 3 last, sharing the col1 store with case 5): -78.
3. Tried, not kept: sx / sy as references into vp (the game stores them in vp.x / vp.y, 960 vs 931), a copy of the
   TransformPoint result into vp (`vp.v = ...`, frame +0x10, 1125), a local copy of b (no change), z as reference
   (no change).

## 0x18F060: what is left (931)
- Frame 0x1C4 vs 0x1B4: slotmap.py shows every big object in another place (game col1 0x70 / ours 0x60, spr / out copy
  game 0xC0.. / ours 0xE0.., p and clip game 0x100 / ours 0x124, the matrices 0x134 / 0x174 vs ours 0x144 / 0x184), i.e.
  one 16-byte object more in ours below the matrices; 135 stack-slot rows, most of the rest follow from it.
- Registers: game keeps tags in EBX from the prologue (`mov ebx,[ebp+8]`) and loads b into ESI after the TagTransformPoint
  asm; ours homes b in EBX (prologue) and tags in ESI.
- The game copies the view matrix (rep movsd) BEFORE the int->float conversions of width/height; ours puts the two
  cvtsi2ss first (a source reorder of the locals changed nothing).
- w, h and inv = 1/z live in XMM6 / XMM5 / XMM3 across the cw/sx/sy math in the game; ours spills them (this is where the
  `!r`/`!i` rows at +0x20C..+0x2D4 come from).

## 0x11C7C0: finding (1124 -> 1115)
The game's four trig values (sin/cos of the wheel yaw, sin/cos of the steer angle) are ONE CVec4: slots 0x30..0x3C are
the members of a constructor temporary (sin yaw, cos yaw, sin steer, cos steer; each `fstp [0xC4]; movss xmm1,[0xC4];
movss [0x30],xmm1`), slots 0x60..0x6C its memberwise copy (`mov edx,[0x34]; mov [0x64],edx; movss xmm4,[0x64]` =
the integer-move copy and reload). Not an inlined helper with reference params as w8d guessed. Source:
`CVec4 trig = CBicycleTrig(Cos(steerRad), Sin(steerRad), Cos(yaw), Sin(yaw));` with a CVec4-derived constructor that lists
its arguments in reverse (they are evaluated right to left, which gives the game's order: sin yaw, cos yaw, sin steer,
cos steer), then `s = trig.x, co = trig.y, ss = trig.z, cs = trig.w`. A CVec2 pair or plain locals give nothing
(1132 / 1124). Left: the game stores each fstp result straight into the temporary's member (ours stores them later
through registers), the loop-entry stores (`mov [esp+0xA0],ecx; mov [esp+0x9C],edx`), frame 0x124 and the register
allocation of the loop body. Next step: make the temporary's members receive the `fstp` results directly (an
`__forceinline` Sin/Cos that writes through a pointer, or a ctor taking `const float &`), and re-diff.

## New rules (one line each for RULES.md / ltcg-matching.md)
- (w9b) A harness repair must come before structure: an opaque stand-in for a game callee that writes no XMM register
  forces the caller to keep float values (alpha) in memory; the real (inlinable) body of a small leaf callee gives the
  game's register use (0x18F060: stand-in EitherMet/CurrentEvent -> real bodies, with `float alpha = 1.0f` at the top
  931 vs 989 for the late assignment; with the stand-ins the order was reversed: re-test the draft's forms after each
  harness repair).
- (w9b) `a / w * b` and `b * (a / w)` differ in operand load order in VC: the left-deep tree loads the LEFT-most leaf
  first. To make the game's `invWindow.y` load first write `window.x * (invWindow.y / w) * h` (0x18F060 prologue).
- (w9b) A switch's physical case order is the source order: read the game's jump-table targets (xbedata --as ptr) and
  write the cases in ascending target order, not numeric order (0x18F060: 1,2,4,5,3, -78).
- (w9b) Four trig values stored to 4-byte slots and copied with integer moves into another four consecutive slots, then
  reloaded with movss = a CVec4 built from a temporary (`CVec4 v = Derived(a, b, c, d)`) and read by member; constructor
  arguments are evaluated right to left, so list them reversed to run the calls in field order (0x11C7C0 1124 -> 1115).
- (w9b) 0x11000 `vector constructor iterator` needs a non-/GL caller in the harness (a `.nogl.cpp` with an array of a
  struct with a user constructor), else LTCG gives it EAX/ECX register args (render_007.vctor.nogl.cpp pattern).

## Behaviour fixes
None found.

## Merge items
- None for headers. Every new harness file is per-TU (vehicle_012.r2d5.cpp, vehicle_012.vctor.nogl.cpp); other TUs with
  the SetupStyledText/B stand-in DIFF (`python tools/standinaudit.py --conv`) could take the same r2d5 case file.
- The vehicle_012.tag.cpp comment about esc352 (kept the opaque SetupStyledText) is superseded.

## Files changed
- src/vehicle/vehicle_012.cpp (DrawTagSprite body + its FUNCTION note)
- src/vehicle/playercarrumble.cpp (CBicycleTrig, CPlayerCar_TyreBicycle's trig line + note)
- harness/vehicle/vehicle_012.tag.cpp (stand-ins SetupStyledText/B removed, real EitherMet/CurrentEvent)
- harness/vehicle/vehicle_012.r2d5.cpp (new), harness/vehicle/vehicle_012.vctor.nogl.cpp (new)
- docs/research/batches/w9b.md (this report)

## Follow-ups
1. 0x18F060: frame (one 16-byte object less below the matrices), tags=EBX / b=ESI, matrix copy before cvtsi2ss,
   w/h/inv kept in XMM. Try the slot-count lever (w6a): the TransformPoint result temp and vp differ by one slot.
2. 0x11C7C0: direct fstp -> member stores for the trig temporary, then the loop-entry stores.
3. Other TUs calling SetupStyledText/B with the old stand-in: add the r2d5 case file.
