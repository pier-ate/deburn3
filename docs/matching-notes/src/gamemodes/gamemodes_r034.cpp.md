# Matching notes: src/gamemodes/gamemodes_r034.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The save-flow owner's Init (0x22EF0, slot 0 of g_saveFlow's class, vtable 0x3AAE28) and the game's status table (0x22F60-0x23B00, vtable 0x3AAE48),
which adds six locks (types 4 and 0x1D-0x20) and three physical buffers to CStatusTable (game/statustable.h). Placeholder names.
Row 34 of config/xcu/header_profiles.csv. Part of C_vt_003AAE48.cpp until dp1:
the game's status table g_statusTable (0x3F9CC0) stands right behind this row's header vectors (0x3F9C50-0x3F9CBF) and in front of row 35's.

## 0x00022F60 C_vt_003AAE48::V00

FUNCTION: 0x00022f60 (MATCH since h9c, 335 -> 0: every entry through one inline setter in the order busy, value, owner,
size; the equal-step runs are loops the compiler unrolls (335 -> 300); each user of buffer 1 has its own base local loaded
from m_buffers[1], so base + offset sums are not shared between the groups (300 -> 0). Older notes: w60f: no change (335, analysis only: the first diff is at the 146..150 run, where the game keeps each entry's {busy, owner, value, pad} stores together and shares a size register (`mov edx,0x80000` for L146.pad) while ours hoists the three `lea` value stores (0x930 / 0x940 / 0x950) above every edi store; the raw per-entry order is already what the source has, so this is the scheduler's tie-break on the shared zero register edi, not statement order); w49h: no change (335; conv agrees; frame 8 vs 0x14: ours spills three table constants (ebx -1, ebx, ebp) to [esp+0x18..0x20] at the end where the game keeps them in registers, a register-pressure difference of the late runs); w18d 382 -> 335: the run 7..14 as InitLockHead (owner, busy) calls: an inlined helper keeps its stores together and in order, where raw `L[i].owner/.busy` lines are sorted by source register (values, sizes, ebx, edi) by the scheduler: 382 -> 335 for the 7..14 run alone; the game's 7..14 values use EBP as lea temp (ours EAX: the 0x4800 constant's web is live there in the game), pads-before-values 362. Per-entry helpers in the game's field orders for 146/147/148/150 (BOVP/BVOP/VBOP) were worse (356; InitLockEntry with the wrong order 369); the next real difference is the 142/143 group, where ours hoists the 0x9d800 size register and L143's value above L142's owner store (game: value, busy, owner, busy, owner, then `mov ebx,0x9d800`), which shifts everything after it (16..21, 24..33, 66..71 are the same hoisting of lea+value stores). Before: esc446 440 -> 382: the entries the game stores in per-entry order (1-5, 1E-20, 15, 144, 151, 149, 23) go through the inline InitLockEntry helper, which keeps each entry's stores together (raw stores get bunched by constant); left: the 7..14, 16..21, 24..33, 66..71 runs where the game shares a constant register and interleaves entries, and frame 8 vs 0x14; tried: raw per-field order from the asm, int vs pointer base locals, loops for the 5 runs, helper for EVERY entry (445: strict per-entry order everywhere), helper value-first (412), helper via a CLock temporary copy (1745))
Slot 0: allocates the three physical buffers and lays the lock table out over them. Entries
are {busy, owner, size, ptr} (the CLock view, starting at +4): owner -1 = anyone, 1 and 2 = the
two modes.

The three users of buffer 1, each with its own base (h9c: with one shared base the compiler reuses
the base + offset sums across the groups; the game recomputes them).

## 0x00023B00 C_vt_003AAE48::GetValue

p5x: its vtable 0x3AAE48. Slot 5 is GetOwnerValue 0x23AB0 (declared outside the vtable, gamemodes/statustable_aae48.h); the base's slots 0
and 1 stand only in the base's own vtable, which nothing uses.
