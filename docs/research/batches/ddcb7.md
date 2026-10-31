ddcb7 report

va | size | status | attempts | note
0x165750 | 0xeb | NONMATCHING (skipped) | 0 | ddc copy is itself NONMATCHING (same score 8 notes)
0x165840 | 0xf2 | NONMATCHING (skipped) | 0 | ddc copy itself NONMATCHING
0x164C80 | 0x129 | MATCH | 1 | ddc body ported; required ddc's CFlowRay (m_origin = this, Reach(dir,pos)), Reach body, no CONV_STACK(query)
0x164200 | 0x193 | NONMATCHING (skipped) | 0 | ddc copy itself NONMATCHING (score 14)
0x1A8EE0 | 0x156 | MATCH | 1 | ddc body (carAhead via GetTrafficCar(GetTrafficCar(id)->ahead), early return on null)
0x10E610 | 0x7b | NONMATCHING (skipped) | 0 | ddc copy itself NONMATCHING (score 12)
0x19AE10 | 0x2c5 | NONMATCHING (skipped) | 0 | ddc copy identical to ours apart from field renames (score 56)
0x19C1F0 | 0x53 | MATCH | 1 | ddc body (l = (CJunctionLaneSetFull*)m_lanes; maxP first; GetTrafficCar(c)->pathParam)
0x19C4A0 | 0x19d | MATCH | 1 | ddc body with new LaneCarPast helper (GetTrafficCar, paramLimit local)
0x19BF30 | 0x2bd | MATCH | 1 | ddc body (minP/maxP before path; GetTrafficCar chains; from/at/to float locals)

Side effect: 0x164DB0 CFlowRay::Reach (NONMATCHING) now uses ddc's roles (this = origin, dir=ESI, pos), score 52 -> 51; annotation rewritten from ddc's.

race_001: HEAD 23 -> now 24 (of 41)
traffic_004: HEAD 2 -> now 3 (of 4)
world_008: HEAD 1 -> now 4 (of 7)
crashprops / trackbloom: unchanged (16/21; 1/2). crashprops and camera/C_vt_003A93D0 re-checked with progress.py (no change).

Rules learnt:
- Reach 0x164DB0: `this` is the ray origin (stack [ebp+8]), dir in ESI: caller passes b as the CFlowRay* and a locally negated CVec4 as dir (`CVec4 dir = -CVec4(query[1])`); this fixed 0x164C80.
- Calling GetTrafficCar(x) twice-nested (GetTrafficCar(GetTrafficCar(c)->ahead)) and early `if (!car) return;` gives the game's test eax,eax shape (0x1A8EE0, 0x19BF30, 0x19C1F0).
- Declaring minP/maxP before the `path` pointer, and keeping m_queued[lane] reads in place (no q local), matches StepLane.

Merge items: none (no header changes). ddc renamed CTrackBloom fields (m_00->m_loadDone, m_04->m_buffer, pad01[0]->m_relocated) in its trackbloom copy: header change, not applied (function not matching anyway).

Symbols: none.
Pack gaps: ddc Reach/CFlowRay role change was not flagged by the pack (it listed Reach as `this=ESI`).
