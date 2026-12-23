i1n: networking (src/net, src/online, src/cg1/online)

va | size | status | attempts | note
0x1B7AB0 | 0x207 | MATCH (153 -> 0) | ~270 generated | BEHAVIOUR of the original: the second loop tests message 10+i but clears the pending bit of message i
0x100950 | 0x1AE | MATCH (99 -> 0) | ~470 generated | clock re-read by an inlined NetStampNow at each use
0x102730 | 0x8C | MATCH (53 -> 0) | ~480 generated | flag cleared through a reference; MATCH_VOLATILE removed
0x103660 | 0x1FC | MATCH (13 -> 0) | ~380 generated | fractions as a by-value vector assigned to a declared local; parameter order now (msg, tag, out1, out2)
0x102CA0 | 0x32C | MATCH (74 -> 0) | ~980 generated | clamp in place returning a reference
0x1B8390 | 0x155 | MATCH (55 -> 0) | ~230 generated | per-entry test as an inline that sets the caller's slot by reference
0xFE6F0 | 0x69 | MATCH (36 -> 0) | ~145 generated | test as an inline with three separate false returns
0x1019B0 | 0x2D7 | MATCH (98 -> 0) | ~160 generated | ring always indexed, rows through a reference
0xFF830 | 0x33A | MATCH (119 -> 0) | ~770 generated | locals + MatrixAxisAngle's parameter order (m, axis, angle, pos)
0x1014F0 | 0x208 | MATCH (39 -> 0) | ~90 | CPoseMatrix::Unpack's parameter order; snap byte through a named reference
0x103950 | 0x614 | NONMATCHING 152 -> 11 | with 0x103150 | XMM0/XMM1 swapped in the last component only
0x103150 | 0x510 | NONMATCHING 169 -> 28 | ~650 generated | same, plus w copied to ECX in the last component
0x103FB0 | 0x2E6 | NONMATCHING 39 -> 26 | ~390 generated | from UnpackPosition; left: movzx edx,al for bit 1 of f2c and the tail registers behind it
0x102610 | 0x11E | NONMATCHING 99 | ~430 generated | typed list / helpers: 114 at best; the game keeps the states pointer in EBP across the loops and bases the last loop at sentIds (+0x540)
0x0FBE20 | 0x5D | NONMATCHING 32 | ~170 generated (both) | progressive shifts, loops into arrays, 64-bit, unions, memcpy, a helper shared with SetAddress: none better
0x0FBE80 | 0x60 | NONMATCHING 42 | see 0xFBE20 | `ip >> 16` split first gives 40 with a worse shape: not used. Same byte pattern in 0x1B6E10: one form will fix three
0x1BEA60 | - | NONMATCHING 31 | ~140 | all 24 OnPacket parameter orders x value types x two shapes: 31 best
0x1BB6B0 | - | NONMATCHING 49 | ~100 generated | typed rows, row / loop / find helpers: 49 best; game tests [ecx+edx+0x1c0] first, then lea esi,[ecx+edx]
0xB4770 | - | not attempted | - | read only: caption re-read into EDI and texture spilled to [ebp-0xC]
0xFDBA0 | - | not attempted | - | read only: see leads
Not reached: 0xFA840 0xFD830 0x1B6E10 0x1020A0 0xFB900 0xFBF50 0xFC710 0xB4930 0x1BBAE0 (only read).

NEW RULES (docs/research/ltcg-matching.md candidates)
1. The order of `lea` / `mov` for a call's register and stack arguments shows the callee's parameter order, and a wrong
   order also rotates EAX/ECX/EDX in code far behind the call. Try all orders of a callee whose set-up rows are `!o`:
   0x1014F0 (24 orders of Unpack 39 -> 8), 0xFF830 (24 orders of MatrixAxisAngle 15 -> 8, then 0 with rule 3).
2. A struct copied or clamped twice into ONE local (`out = Max(v, lo); out = Min(out, hi)`) shows as the same stack slot
   being the second helper's operand and result; nested calls or by-value returns give separate slots (0x103150 169 -> 77).
3. Values that share one slot in two branches are one variable declared outside both (0xFF830: aPos, 15 -> 7); a matrix
   whose slot is also the result's is built in the result itself.
4. A loop pointer biased to the middle of an element (+0x20) and a second search loop that re-derives its base from the
   object mean the array is always indexed (`v->m_ring[i].x`), with no element pointer local (0x1019B0 98 -> 0). Row
   copies through one load of the destination pointer = a helper taking the destination by reference.
5. A `return false` block that stays behind the first test (not sunk to the end) = an inlined helper with several separate
   `return false` statements, called as `return Helper(this);` after the owner's early return (0xFE6F0 36 -> 0).
6. A slot that is spilled although only one inline writes it = passed to that inline by reference (`int &slot`, `bool &ok`):
   0x1B8390 55 -> 6, 0x102730 53 -> 0 (replaced a MATCH_VOLATILE). `for (i = 0, e = arr; ..)` against `e = arr` before the
   loop decides which of the two is set first (0x1B8390 6 -> 0).
7. A store that sits before the `add esp` of the preceding call = written through a named reference (0x1014F0 8 -> 0).
8. A global loaded again on both paths of a join = re-read through a small inline at each use, no local (0x100950 99 -> 0).
9. `neg` before `subss` in an inlined float split: the integer part is still used in the source although it is dead in the
   result (`(whole << 16) + ..` cut to a word): 0x103150 46 -> 28.
10. A second loop that tests element 10+i but writes element i shows as different displacements (0x1B7AB0).
Method: climb a source generator on a cut-down TU (only the target, its callers and callees keep their bodies): 1 s a build.

SPLIT CORRECTIONS: none.

MERGE ITEMS
- none needed for headers. The PC port online play: 0x1B8390 / 0x1B7AB0 / 0x1019B0 / 0xFF830 are rewritten with the same
  behaviour; no port/ override names them (grep of port/ for MatrixAxisAngle / Unpack: none).
- Lead: 0xFDBA0 link 82 against harness 37, 0xFD830 harness 110 against link 65: look at the harness first for 0xFD830.
- Lead: include/vehicle/collisionhull.h Vec4Max / Vec4Min copy their references into pointers before the asm; naming the
  parameters in the asm (as MaxOf / MinOf here) is what the packers need for global operands. Not changed (other users).

BEHAVIOUR BUGS: none in ours. The original's own slips kept: 0x1B7AB0 (above); src/cg1/online/C_vt_003AC7CC.cpp:131 prints
one byte past an address (already documented there).

SYMBOLS: none new.

FILES CHANGED
src/net/C_vt_003AC6E8.cpp
src/net/net_014.cpp
src/cg1/online/online_001.cpp
harness/net/C_vt_003AC6E8.drv.cpp   (two parameter orders; only this TU uses it)

LINK (one relink against ltcgfull_h20): all 10 new matches also match there, 0 lost; 0x103150 169 -> 28, 0x103950
152 -> 11, 0x103FB0 39 -> 26; 0xFF650 4 -> 4. The tool also prints 0x186030 gained and 0xCF0D0 lost: neither object was
replaced here; both sources were changed by the landed batches i1p / i2x after the snapshot (0xCF0D0's signature changed,
so I read its row as the new annotation not finding the old object's symbol; not checked further).

CHECKS: progress --force per TU: 52/58, 14/14, 43/44, no DRIFT; tuscore: 10 gained, 3 better, 0 lost; annbind clean;
websubst_check 0 bad; switchcheck, argroles, constset 0 rows for the three TUs.
