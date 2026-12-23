i8a (Opus escalation): AI, audio, scoring + dead-test sweep of the whole tree
============================================================================
COORDINATOR NOTE: landed with two differences. 0x13FE10 was put back (39): its new statement order has no known cause and is worse
in the link (90 -> 105). 0xD6980's lead from the sweep is applied: MATCH, also in the link. The others went to the files' owners.
STATUS: finished. 0 new MATCH in src/; 4 functions better in the harness, 0 lost. One new MATCH as a sweep hand-off (0xD6980, another
agent's file, not applied).

CHANGED FUNCTIONS (harness scores from progress.py --force + tuscore --cmp; link scores from relink i8a on ltcgfull_i6)
va | file | harness | link | forms | note
0x1935F0 | src/score/score.cpp           | NONMATCHING 41 -> 3   | 101 -> 35 | ~900   | rule 1. Left: `lea esi,[eax+edx]` in the reset loop (ours
           [edx+eax]); ~500 loop forms, index orders and dead tests do not move it.
0x13FE10 | src/audio/C_vt_003AD188.cpp   | NONMATCHING 39 -> 21  | 90 -> 105 | ~1,500 | order of the field stores only. WORSE IN THE LINK: keep it only if
           the harness score is what counts; undo = the block between CONV_EXPOSE(vol) and the first RegisterFloat. Setter
           helpers (the setter idea) were in the pool: none is in the best form. Left: which of the first eight gains goes into
           which place, and +0x08 before +0x69.
0x171E30 | src/ai/ai_016.cpp             | NONMATCHING 72 -> 60  | 72 -> 60  | ~600   | first row: the game copies the car pointer (`mov edx,ecx`) for the
           speed test. Not found. Now: slide test on one car pointer with early returns, car read again for the velocity.
0x175B10 | src/ai/ai_016.cpp             | NONMATCHING 100 -> 82 | 100 -> 82 | ~1,650 | first row: +0x1D4 loaded before the compare with dseg; then dseg / next
           in swapped slots. Now: the four walks differ slightly (node read first / plain node read / `unsigned next` /
           next read before slot).

UNCHANGED (score | forms this batch | first differing row and its cause)
0x177B90 37 | 241 | `this` goes to EAX after the node address in the first RoadLaneCheck call; NearLaneCheck then widens `from` first and spills it
0x178E10 44 | 584 | ESI/EDI swapped for the +0xC0/+0xE0 pointers; the second m_racer load is scheduled before the p140 push
0x16FCD0 6  | 382 | stack slots follow the first store through each pointer; a-first stores give 9
0x16C4B0 52 | 245 | EAX/ECX/EDX rotated from +0x354; only the diff was read
0x192EA0 7  | 0   | `lea edx` before `mov eax,[ecx+8]`; read only
0x149B30 6  | 0   | the two loop pointers' initial stores ([esp+10] streams, [esp+14] filters) in the other order; read only
0x14A710 96 | count unknown | directed order repair (dir14.py): 95 at best, not applied (one point, no cause). Its log ends without the
           final line, so the run stopped early and does not show that the idea is exhausted. First row: which constant is in XMM0 at entry, follows the store order
0x176AF0 97 | 0   | diff read only: +0x1D8 loaded before the segment's +4; the +0x216 / +0x218 stores rotated in EAX/ECX/EDX
0x13DE10 66 | 0   | read: the game loads m_row[u] as a byte (`mov al` + `movsx`), ours folds it to one movsx (two places)
0x146530 69 | 0   | diff read only: slots 0x10/0x14 and 0x30/0x50 swapped
0x169540 424| 0   | the game puts the block after the switch behind case 2's StartPass arm and case 5 last; not rebuilt
0x195DD0 489| 0   | slots of w.x / w.y swapped, operand order of C + D; a spec is ready (build/agent_i8a/ops.py) but was not run
0x16A3E0 9 (158 forms), 0x1CBE00 6 (471), 0x1792F0 9 (420), 0x198E60 9 (270), 0x1CA9A0 10 (301),
0x178630 14 (296), 0x1CC130 22 (309), 0x152400 23 (585): `P ? E : E` sweep, no gain; no cause worked out for the last four
0x175190 17 -> 16 possible | ai_016.cpp `unsigned char id = done ? n->m_seg[link] : n->m_seg[link];` | not applied (one point)
0x1CC910 17 -> 16 possible | audioengine.cpp `float out = looped ? (E) : (E)` | not applied (one point)
Not attempted: 0x16AAC0, 0x1987A0, 0x154A70, 0x136610, 0x169E80, 0x16D420 (so its MATCH_VOLATILE reads were not
reviewed).

DEAD-TEST SWEEP (`X = expr ? expr : 0`, pointers only; scratch copies, NOT APPLIED)
Coverage: 204 functions at score <= 60 (12 of them again in the full TU), 61 at 61-250, 23 at 251-900. All rows: 0 extra instructions.
"confirmed" = a second fresh build gave the same score. Line numbers are those of the worktree when the sweep ran.
0xD6980  | 11 -> 0 MATCH, confirmed | frontend/widgets/C_vt_003AB4D0.cpp:2418 | (s->spr[0] ? s->spr[0] : 0)->pos = s->spr[1]->pos + d;
0x9D580  | 109 -> 8, confirmed   | frontend/online/C_vt_003ABE7C.cpp:938   | const UTF16 *fmt = (g_textBank->strings[0x72]) ? (g_textBank->strings[0x72]) : 0;
0xA16E0  | 14 -> 8, confirmed    | frontend/online/C_vt_003ABF34.cpp:1205  | CNetPlayer *player = (g_netSession.m_players[i]) ? (g_netSession.m_players[i]) : 0;
0x17C170 | 84 -> 73, confirmed   | fx/C_vt_003B122C.cpp:230                | char *oc = ((char *)g_slotCars[other].car) ? ((char *)g_slotCars[other].car) : 0;
0xD8530  | 169 -> 161, confirmed | frontend/widgets/C_vt_003AB4D0.cpp:1735 | (img ? img : 0)->uv0 = g_feIconUVs[0].uv0;
0xC1BD0  | 20 -> 17, confirmed   | frontend/widgets/C_vt_003AB540.cpp:264  | (table ? table : 0)->rowData[0].flag = false;
0x112E70 | 119 -> 117            | vehicle/surfaces.cpp:1466               | (end ? end : 0)->x = ...
0x9E880  | 14 -> 13, confirmed   | frontend/online/C_vt_003ABE7C.cpp:773   | the same `fmt` form
Dropped: 0x12B390 372 -> 362 (four more extra instructions). The sweep compiled files other agents were editing: re-score before applying.

RULES
1. A constant (0 or -1) hoisted into EBX in ours but not in the game means the game has another variable in EBX up to that point. Keep that
   variable alive with a conditional whose arms are equal, `(P ? E : E)`: it leaves no instruction and works for any type, unlike
   `X ? X : 0` (pointers only). 0x1935F0: `(canRetire ? X : X) != 0`.
   Limits: over the eleven near misses / larger functions swept (~3,600 forms) the form gave at most one point elsewhere, so it answers this
   symptom, not register swaps in general. Arms with loads used elsewhere can leave instructions: check the count.
2. Two id fields cleared as eight 0xFF bytes in a loop give `or eax,-1` and two dword stores; two int stores of -1 take the shared -1.
   With rule 1 and the plain loop: 190 -> 3 (0x1935F0; h15a had tried the loop alone, 190).

FORMS THAT NEED A LOOK
- 0x1935F0: the dead conditional reads one field under both arms; it has a comment, defined behaviour, no guard needed. i7a's dead test on
  `was` is gone. One MATCH_VOLATILE read of g_frameTime was added (commented; one load, as in the game).
- 0x175B10: MATCH_VOLATILE on the node in WalkToDriver (the game's load at 0x175BBD); the one on the node in WalkToDriverAgain is removed.
- 0x171E30: MATCH_VOLATILE on the racer's car (the game's load at 0x171E99). The game has one such load; ours takes the matrix from the
  earlier car pointer, so this is a scheduling form and not proof of the original.
No dead temporaries or uninitialised reads were added.

CHECKS
- progress.py --force + tuscore --cmp on score/score, audio/C_vt_003AD188, ai/ai_016: 0 lost.
- TUs whose harness includes a changed file (race/race_001, vehicle/vehiclemodel, score/score) rebuilt: no MATCH lost. Their NONMATCHING
  scores were not compared (no baseline was saved before the change).
- Relink i8a (snapshot ltcgfull_i6, three objects replaced): 3881 -> 3881, lost only 0x1314D0 (the
  known false alarm), gained 0x1959A0 (score.cpp; the snapshot's score.cpp is older than this batch, so the gain may not be from my edit).
- gate.py i8a: 0 errors, 0 warnings.
- constset, storec: no rows for the four functions. argroles: no crossed arguments (it had call sites for one of the four). annbind: clean.
  switchcheck on 0x169540: one weak ARMS? row.
Behaviour bugs found: none. Merge items: none. symbols.csv rows: none. Split corrections: none.

FILES CHANGED: src/score/score.cpp, src/audio/C_vt_003AD188.cpp, src/ai/ai_016.cpp. No harness/ or include/ file.
