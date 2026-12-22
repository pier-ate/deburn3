h1a (2026-12-22): ai_016 / ai_014 / ai_003 near and mid misses

3 matched, 5 improved, 14 of 15 tried. Harness: ai_016 67 -> 69 of 83, ai_014 14 -> 15 of 20, ai_003 7 of 11
(unchanged); tuscore --cmp against the start of the batch: 0 lost, 0 worse.

va | size | status (old -> new score) | attempts | note
0x1742F0 | 0x1F6 | MATCH (178 -> 0) | 27 | AILaneLength: rules 1 + 2
0x175390 | 0x119 | MATCH (73 -> 0) | 42 | AILanePoint: rules 1 + 2
0x16F6C0 | 0x487 | MATCH (191 -> 0) | 53 | CheckNoGoZones: rule 2, then rule 3
0x178630 | 0x196 | NONMATCHING (65 -> 30) | 73 | RoadLinkReaches: latch reads + index local; left: index formed before the track load, link-1 start temps
0x1734C0 | 0x1CB | NONMATCHING (76 -> 24) | ~35 | CalcCatchupSpeed: rule 4; left: racer / car spill slots, boost scheduling
0x16E5E0 | 0x45B | NONMATCHING (80 -> 43) | ~31 + permuter | AddBox: rule 6; left: start's copy after the pushes, half in XMM2
0x171E30 | 0x6C0 | NONMATCHING (218 -> 134) | ~34 | CalculateSteerAngle: rule 5; left: racer / car register pair swapped (EAX/ECX top, EDI/EBX body)
0x178B80 | 0x197 | NONMATCHING (85 -> 73) | ~26 | AILaneAfter: shared id byte read before the test; left: side in ESI over ClearAhead (game keeps id*8)
0x175190 | 0xC0 | NONMATCHING (17 -> 17) | ~13 + permuter | next / count registers swapped; the permuter's 9 is a dead `if (next) ++from; else ++from;` (not applied)
0x169E80 | 0x217 | NONMATCHING (29 -> 29) | 7 | car / target / zero homes
0x174740 | 0x13C | NONMATCHING (62 -> 62) | 8 | game: EBX = this, track rematerialised
0x16A3E0 | 0xFB | NONMATCHING (73 -> 73) | 5 | convention: game this = EAX (kept in ESI), ours ECX
0x1772A0 | 0x619 | NONMATCHING (105 -> 105) | 6 | h1c rule 9 (ushort local, address passed) is worse here (128-150)
0x16EC70 | 0x389 | NONMATCHING (122 -> 122) | 5 | AddBox's lever does not transfer
0x178E10 | 0x4DC | NONMATCHING (44 -> 44) | 0 (not attempted) | diff read only: c0 = ESI / e0 = EDI (ours swapped), one m_racer load placed earlier; permuter candidate
Sizes are from build/batch_h1a.json; attempts with ~ are approximate.

New rules
1. Dead asm inside a loop body (`for (;;) { CONV_EXPOSE(x); if (id == 0xFF) break; .. }`) keeps the loop unrotated, so
   a top-tested game loop (test at the head, `jmp head` at the latch) comes out. Pair it with the link id / next read
   once before the loop and again at the latch. 0x1742F0 178 -> 0, 0x175390 73 -> 0. Which variable is exposed matters:
   the loop's own next-node variable matched both; `i` or `dist` in 0x16F6C0 was much worse (178 / 224). In 0x16F6C0
   the done-flag loop was right instead (145 with dead asm, 99 with the flag), and in 0x178630 the rule loses (85).
2. No node pointer or track local in a link walk: use the segment (`w = &g_roadSegs[id]`, taken after the ClearAhead
   test) and write `w->m_track->m_nodes[n].m_seg[k]` in full at each read, id before next, although the game's first
   load is the next field. 0x1742F0: a track local 141, a node pointer 46, full paths 0. 0x16F6C0: 191 -> 145.
   Same finding as h1c rule 2.
3. A member used twice as an index (`m_racer->m_seg`) goes into a named local first: 0x16F6C0 99 -> 0. The reuse of
   the existing `node` and a new local both match.
4. A `return x` block placed after a later loop in the game = one flag set in the switch arms and one test after it.
   Early returns and gotos give the exit another place: 0x1734C0 76 -> 24.
5. A long float product is reassociated; one statement per factor (`r *= sp; r *= sp; r *= k;`) keeps the order:
   0x171E30 185 -> 147. A member the game re-reads must not be cached in a local (m_9cc, 218 -> 185).
6. Take the address of an aggregate first and copy it later (`const CVec4 *p = &m->row[3]; .. CVec4 q = *p;`), and
   share one function-scope vector between two tails to get the game's frame size: 0x16E5E0 80 -> 49. Reading the tuning
   float at both uses instead of a local: 49 -> 43 (found by the permuter).

Leads (not attempted)
- UpdateCurrentSegment 0x176290 (733) and CalculateEdgePosition 0x177B90 (658), same TU, have the same link walks:
  try rules 1 and 2 there first.
- Permuter on 0x178E10 (44) and 0x1734C0 (24).

Permuter results rejected as wrong: 0x178630 at 21 (index sign-extended through char), 0x16E5E0 at 39 (float truncated through int).

Merge items: none (no shared header touched).
Behaviour bugs: none found. Split corrections: none.
symbols.csv: no new rows; existing notes for 0x1742F0 and 0x175390 still say "not decompiled; placeholder" and can be updated to matched.

Files changed: src/ai/ai_016.cpp, src/ai/ai_014.cpp, src/ai/ai_003.cpp (annotations only). No harness file changed.
