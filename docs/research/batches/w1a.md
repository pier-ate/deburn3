# Batch w1a: vehicle/playercarrumble, vehicle/surfaces, vehicle/crashprops (2026-11-17)

Result: +1 harness MATCH (0x118E60, 2989 bytes). playercarrumble 38/58 -> 39/58; surfaces and crashprops unchanged
(crashprops 17/21). Tree 3443 -> 3444 matched. No MATCH lost, no behaviour change (the edit only reshapes how two
two-element struct arrays are copied; the same six dwords per element are copied in the same order).

## Functions

| va | size | before -> after | status |
|---|---|---|---|
| 0x118E60 CCarSimState::operator= | 2989 | 40 -> 0 | MATCH |
| 0x11A8F0 CCarSlot9Base::Func_11A8F0 | 693 | 6 -> 6 | NONMATCHING (the `mov ecx,eax` copy before the [+0x1440] store) |
| 0x117520 UnpackQuat | 458 | 17 -> 17 | not retried (esc292/esc580 exhaustive; XMM tie) |
| 0x10CD10 Func_10CD10 | 1191 | 8 -> 8 | not retried (esc436/569/658 exhaustive) |
| 0x11F890 Func_11F890 | 884 | 91 (tryfn) -> 91 | NONMATCHING; `*p40 = *p30 = t` chain tried: 98, reverted |
| 0x10DD20 CSlotCar::Func_10DD20 | 2015 | 214 -> 214 | NONMATCHING; namesearch INSENSITIVE, declaration order lb/la no change |
| 0x122D00 CarGatherContacts | 756 | 187 -> 187 | NONMATCHING; 2-byte id struct form for the surface byte store: no change |
| 0x109EA0 Func_109EA0 | 1435 | 146 -> 146 | NONMATCHING; imp declared before push: no change |
| 0x11BC60, 0x10F8D0, 0x110420, 0x114910, 0x111750, 0x113890, 0x123790 | | | read, notes already exhaustive; not retried |

## What worked (0x118E60)

The two `CCarSimSlot[2]` loops (sF00, sF30) copied through the slot's inlined, reference-taking `operator=` made the
loop's two induction pointers anchor on field 1 (dst, +4) and field 3 (src, +0xC) with the odd field addressed as
`[eax+edx]`. The game anchors on field 0 / field 2 (field 0 is the `[eax+edx]` one). Writing the six field copies
out in the do-while body (`sF00[i].i00 = o.sF00[i].i00; ... .i14`) gives the game's code: 40 -> 20 with the first
loop, 0 with both. esc654 had tried a for loop, the implicit operator=, a pointer do-while, a dst pointer + index, a
2-D loop, a trivial slot, 3+3 sub-structs and an out-of-line operator=; the explicit statements through the array
element were not among them. The header's `CCarSimSlot::operator=` stays (nothing else uses it now; left alone because
include/ is off limits in this wave).

## Rule candidate (for ltcg-matching.md / RULES.md)

- (w1a, 0x118E60) A counted loop (do-while, N=2) over an array of small structs that the game copies as six dword
  moves: write the member copies as explicit `a[i].f = b[i].f` statements in the loop body, not `a[i] = b[i]` through
  an inlined user-written operator=. The inlined member call changes which field the strength-reduced src/dst pointers
  anchor on (field 1 / 3 instead of 0 / 2, and the `[reg+reg]` odd access moves), a pure operand difference with
  identical instruction counts.

Negative results (this batch):
- 0x11A8F0 / 0x11F890 (`mov ecx,eax` copy of [+0x1390] before the [+0x1440] store): a 4-byte struct `SInt4` with a
  user-written reference-taking `operator=` for both copies: 6 -> 38 (worse); for the second store only: 6 (same).
  A chain `*p40 = *p30 = t` in 0x11F890: 91 -> 98.
- 0x122D00 / 0x11BC60 (the game's `lea eax,[eax+edx*2]; mov byte [eax],0x26` vs ours folded `[eax+edx*2]`): the byte
  store as `((CIdCell *)m_8)[n].surface = x` with `struct CIdCell { char surface, flag; }`: no change (187). Cause
  still open; the lea is emitted for a pointer the game has computed as a separate value.
- 0x10DD20 (stack slots): `namesearch.py ... --solve-only --slot 16` INSENSITIVE (5 builds, all 214), and swapping
  the declaration order of la / lb changes nothing. The game's frame: lb at +0x20 (sharing with the first
  TransformPoint return temp), la +0x40, copy-ctor temp +0x50, inv +0x60, a second copy temp at +0xC0; ours has the
  temps at +0x30/+0x40 and la/lb/inv at +0x50/+0x60/+0x70. This is a lifetime/scope packing difference, not names.
- 0x109EA0: declaring `CVec4 imp` before `CVec4 push` does not move the imp/push slots (declaration order is not what
  VC uses for these address-taken 16-byte locals).

## Files changed

- src/vehicle/playercarrumble.cpp: CCarSimState::operator= (the two do-while bodies) and its FUNCTION comment
  (NONMATCHING note replaced by the MATCH note). All other edits tried were reverted.
- progress.py regenerated docs/images/progress.svg and docs/progress-history/* (automatic map update).

## Merge items

- RULES.md line (above).
- config/symbols.csv: none new.
- include/vehicle/carstate.h: CCarSimSlot::operator= is now unused by 0x118E60; may be removed or left (the comment
  above the struct says the game copies the arrays in a counted loop; the user-written assignment is no longer needed).

## Follow-ups

- The remaining low-score functions in these TUs all have long exhaustive notes (esc292, esc436, esc569, esc585,
  esc622, esc626, esc658, esc678); none moved with the forms tried here. The two `lea reg,[reg+idx*2]; mov byte
  [reg],imm` rows (0x122D00, 0x11BC60) and the `mov ecx,eax` copy (0x11A8F0, 0x11F890) are the same two idioms
  across four functions: a cause found for one fixes several.
