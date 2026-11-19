# f9b: finishing round, nine functions scoring 26-60

2026-11-19. 1 MATCH, 2 large improvements, 0 lost (per-TU `tuscore.py --cmp` against the scores saved
before the first edit; ltcgfull not run, as briefed). A harness MATCH is per-function evidence only.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x15B750 | 1261 | 57 -> 0 | MATCH (harness) | ~110 variants | camera/C_vt_003AA118 Update: four levers, below |
| 0x3A840 | 655 | 51 -> 6 | NONMATCHING | 92 variants | render/render_010 LightVolumeDrawInstances: transpose shuffle order + add-tree shape |
| 0x18E2F0 | 229 | 27 -> 18 | NONMATCHING | 85 variants | vehicle/vehiclemodel FindFreeRoadNode: one `int k = next` index local |
| 0x17FFF0 | 973 | 36 -> 36 | NONMATCHING | 0 builds | physics/corona: 8 moved rows, pure x87 / integer scheduling; nothing new to try that esc248/esc331/esc335/esc346 had not (source untouched) |
| 0x15D340 | 876 | 37 -> 37 | NONMATCHING | 1 | camera/C_vt_003AA0C4: `pull * Length(d)` as the argument calls Neg first (79); reverted, note added |
| 0x116A10 | 668 | 43 -> 43 | NONMATCHING | 0 builds | vehicle/vehicle_006: the remaining rows are the b.y / c.y add positions esc530 already swept (source untouched) |
| 0x169E80 | 535 | 31 -> 31 | NONMATCHING | 1 + regwebs | ai/ai_003 Steer: three-way home tie (zero EDX / car EBX / target EDI in the game); note added |
| 0x43FC0 | 426 | 49 -> 49 | NONMATCHING | 0 builds | render/render_019: read only; esc499/esc515 covered the one-load `pos.y` forms (source untouched) |
| 0x1634A0 | 396 | 60 -> 60 | NONMATCHING | 44 variants | camera/cameratuning RoadWalk: none below 59; note added |

## What worked

### 0x15B750 (57 -> MATCH)
Each of the four is needed:
1. The pose product through a named temporary, `CMatrix r = m * q; q = r;`, exactly like the three turn
   blocks above it. `q = m * q;` reads the product through the returned pointer (`movaps xmm0,[eax]`), the
   named form reads the stack temporary as the game does (57 -> 45).
2. The three angle products (`rx`, `ry`, `rz`) written BEFORE the in-place scales, and the wave locals
   declared in the game's zero-store order (a14, a28, a20, a24, a18, a1c). VC emits the a20 product ahead
   of the angle loads either way, but only with the angles first does the pitch product's `m_to` load come
   early, which leaves XMM4 for the scales (45 -> 11).
3. The z shift as its own local (`float shiftZ = m_to * a18;`) while x, y and the m_10 push stay scaled in
   place. a18 then has one reference fewer than a1c and a20, and the three equal-count slots come out in
   the game's order (a18 0x18, a1c 0x1c, a20 0x20). Before that, a18 and a1c were swapped and no
   declaration order, scale order or use order moved them (11 -> 2).
4. The declarations of a18 / a1c in the game's zero-store order (2 -> 0).

The old `a14 = rx;` dead write-back is not needed and was removed. No helper calls added or removed.

### 0x3A840 (51 -> 6)
`_MM_TRANSPOSE4_PS` (xmmintrin: t0, t2, t1, t3) replaced by the transpose written out with the two 0x44
shuffles first (t0, t1, then the 0xEE pair). The copy of a2 is then made while a1 is still live, so the loop
body needs a sixth register (XMM5), only rows 2/3 are hoisted (XMM6/7) and the loop-head pad agrees: the
"row 0 hoist" that esc109 / hk3_11 / esc370 could not move. The sum as `(r1 + (r3 + r2)) + r0` gives the
game's copy / in-place choice for the four row shuffles.
Left, 6 rows: the game adds INTO the copies (`addps r2,r3; addps r1,r2; addps r0,r1`, i.e.
`r0 + (r1 + (r2 + r3))` evaluated left operand first) and loads row 0 before row 1. All 8 operand orders of
the add chain were built: the shuffles are forwarded into the add tree and evaluated right operand first
with the left operand as destination, so no intrinsic tree gives "r2 evaluated first AND destination".
Statement forms, CVec4 `+=`, Vec4Add and a TU-local class with member or free `operator+` all compile to
the code of the intrinsic tree of the same shape.

### 0x18E2F0 (27 -> 18)
The segment index as one `int k = next;` local used by both `&g_roadSegs[k]` and the flag read. VC keeps
the zero-extended index and uses `[k*8 + ..]` twice, as the game, instead of sharing `next*8` through
`shl eax,3`. Using k for only one of the two uses changes nothing (27).

## Rules worth keeping (merge items for docs/RULES.md / ltcg-matching.md)

- (f9b) Stack slots with EQUAL reference counts: a declaration, statement or use reorder does not move
  them, one reference more or less does. A value scaled in place (`a *= k; use(a)`) has one more reference
  than the same value through a named product (`float p = k * a; use(p)`); choosing which of several
  equal-count locals gets the named product orders their slots (0x15B750: a18 / a1c swapped until a18 alone
  got `shiftZ = m_to * a18`, 11 -> 2). Extends w6a.
- (f9b) A matrix product the game reads from its stack temporary after the call (`movaps xmm0,[esp+N]`)
  where ours reads `[eax]`: `CMatrix r = a * b; q = r;` instead of `q = a * b;` (0x15B750, 57 -> 45; the
  retslot.py "slot" class).
- (f9b) A run of independent float products: VC emits the first statement's product first and hoists the
  loads of the later ones, so which group is written first decides which products share the low XMM
  register. Sweep the group order (angles before scales) before the order inside a group
  (0x15B750, 45 -> 11).
- (f9b) 4x4 SSE transpose: the order of the four first-stage shuffles decides the register count.
  t0, t1 (both 0x44) then t2, t3 (0xEE) needs one more register than xmmintrin's `_MM_TRANSPOSE4_PS`
  (t0, t2, t1, t3) and so changes how many loop-invariant rows get hoisted. In an `_mm_add_ps` tree VC
  evaluates the right operand first and adds into the left; statement order of single-use `__m128` locals
  is ignored (0x3A840, 51 -> 6).
- (f9b) An array element addressed twice through a narrow index (`&tbl[c]` and `tbl[c].f`, c an
  unsigned char): one `int k = c;` local used at both places gives two `[k*8 + tbl]` operands; without it
  VC shares `c*8` through a `shl` (0x18E2F0, 27 -> 18).

## Merge items

- None for shared headers. No stand-in or driver was changed.
- No config/symbols.csv rows.
- docs/RULES.md / ltcg-matching.md: the five rules above.
- PROGRESS.md: f9b, 0x15B750 MATCH (+1261 bytes in the harness), 0x3A840 51 -> 6, 0x18E2F0 27 -> 18.

## Files changed

- src/camera/C_vt_003AA118.cpp (0x15B750 body + annotation: NONMATCHING removed, history comment)
- src/render/render_010.cpp (0x3A840 loop body + note)
- src/vehicle/vehiclemodel.cpp (0x18E2F0 `int k` + note)
- src/camera/cameratuning.cpp, src/camera/C_vt_003AA0C4.cpp, src/ai/ai_003.cpp (notes only)
- Not touched: src/physics/corona.cpp, src/vehicle/vehicle_006.cpp, src/render/render_019.cpp, every
  harness file and header.

Helper calls added or removed: none (a `static __forceinline TurnMatrix` helper was tried in 0x15B750
and removed again; `_MM_TRANSPOSE4_PS` in 0x3A840 is a macro, now written out).

## Follow-ups

- Run ltcgfull for 0x15B750 (not run here, as briefed). The function is a virtual with no helper changes,
  so no convention risk is expected.
- 0x3A840 at 6: needs a form where the row shuffles are evaluated in statement order (r0, r1, r2, r3) with
  the left operand as destination. Not found among intrinsics, CVec4 operators or a wrapper class; a
  permuter run on this small window is the cheap next step. Also the row 0 / row 1 load order (mul order
  a0, a1 vs a1, a0 gives the same code).
- 0x18E2F0 at 18: k should stay in EBX across the m_nodes load (ours EAX, with `lea ebx` one row early) and
  n / n*10 are in EDI/ESI (game ESI/EDI).
- 0x1634A0: the backward loop's "hoisted" m_dist load is two identical leading instructions of the two
  arms merged after register allocation; it needs the else arm's base in EDX and index in EBP. No source
  form found; a source-level hoist CSEs m_track (88).
- 0x169E80: AIBehaviour_CanOvertake takes b in EDX, so EDX must be free in the last block; the game's zero
  register (EDX) dies before it while our target (EDX) is still read there. A form in which the target is
  not the first of the three candidates to be coloured is what to look for.
- 0x15D340: the game stores Length's result straight into the scale temporary's slot and still calls Length
  before Neg; `pull * Length(d)` as a direct argument reverses the two calls.
- The slot rule (first rule above) is worth a sweep over slotscan.py rows whose swapped slots have equal
  reference counts.

Scratch: build/agent_f9b/ (variant generators and outputs; safe to delete).
