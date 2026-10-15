esc90_close (Opus, near-miss scores 13-22)

va | size | status | attempts | note
0x1BA00 | 133 | MATCH (13 -> 0) | 2 | RecordBestA: the scan's "already beaten" exit is `beaten = true; break;` + `if (!beaten) {car lookup}` + one final store. The early `return` inside the loop put both callee-saved pushes in one block (fixed EBX,ESI order); the game pushes ESI (car lo load) then EBX (loop temp) in separate blocks. Index form `best[i]` (the pointer walk put `lea edx` before `xor ecx`).
0x1BAF0 | 133 | MATCH (13 -> 0) | 1 | RecordBestB: same fix. profile/profile_001 36 -> 38/47.
0x21790 | 268 | NONMATCHING (4 rows, unchanged) | 5 | &g_dvdDevice CSE'd into ESI across the Init call (3 uses). New data point: re-reading `g_defaultDevice = *(CDvdDevice **)(p+0x7BFC)` drops the CSE (2 uses left; 0x7BFC store becomes the game's immediate) but adds a load, 8 rows. Inline helpers for the callback pair / g_defaultDevice store, a slot-pointer form: no change (4, 4, 10). Reverted.
0x120800 | 125 | MATCH (13 -> 0) | 3 | (1) the frame: both probe vectors are 16-byte aligned 3-vectors (CVec3A, as physics_001's 5 calls of the same 0x1270D0 use); the CVec3 temporary was 12 bytes and packed below the CVec4, so the frame was 0x10 smaller. (2) `test ecx,ecx; setne cl` before the push: the game's parameter is already a bool; carview.h/playercarrumble's stand-in (other agents' files) say int, so it is read as `*(bool *)&arg` (merge item). traffic/traffic_001 8 -> 9/13.
0x125100 | 626 | NONMATCHING (4 rows, unchanged) | 0 | Read only: the tail (scale reload after the world-time store, `cmp byte [esi+0x215],1` in memory) is the p591/permuter list; no new lead in budget.
0x121EB0 | 207 | NONMATCHING (9 rows, unchanged) | 3 | Frame 0x30 too big: ours gives the two Mat3Mul results separate hidden slots (game shares 0x70). Not the stand-ins: Mat3Mul's asm moved to a noinline helper (9), a real leaf Mat3Transpose (11); a diagonal-store inline helper with a pointer param and `{}` scopes (9). All reverted.
0xFCC90 | 106 | MATCH (7 -> 0) | 2 | (1) dead `test dl,dl` = `if (b) limit = X; else limit = X;` (two equal arms the compiler merges after the test); (2) `sbb al,al; inc al` = one `bool late` assigned in both arms and returned once (a `return` per arm gives `sbb eax,eax; inc eax`). net/netsession 15 -> 16/24.
0x340E0 | 78 | NONMATCHING (6 rows, not changed) | 0 | Header-owner item, known: core/vec4.h's Lerp asm goes through pointer locals, so the out-of-line copy takes b in ECX; naming the params in the asm (matches, build/agent_e2/scratch/lerp.cpp) is the shared header's call.
0x1A2770 | 227 | NONMATCHING (8 -> 2 rows) | 4 | `numFixed > 0` (unsigned char) gives the game's `jbe`; an `entries` local per iteration drops the dead `add eax,ebx` the twice-written member chain left. Left: SIB order [ebx+eax] vs the game's [eax+ebx] (int arithmetic both ways, key pointer, entry pointer/copy, keyB first, tables->entries: all 2 or 8). world/trafficmodels 34/66 kept.
0x5FD30 | 560 | NONMATCHING (6 rows, not changed) | 0 | esc33 "game keeps the earlier copy" case (case 0/1 shared tail); per the rule, not retried.
0x1BBAE0 | 52 | NONMATCHING (10 rows, not changed) | 0 | Analysis: ours hoists the g_lobbyMsgCount store above `*text = ..`; the game keeps source order (text, count, size) as if the count escaped. Escaping it in the driver is known to cost SetHandler (src note C_vt_003AC6F8.cpp:154). Suspect: count and g_lobbyMsgs (0x49F0C8, count at +0x968) are one aggregate whose address escapes through the message handler's buffer pointer; needs the struct (header item).
0x29F30 | 235 | NONMATCHING (8 rows, not changed) | 0 | Analysis: case 1 returns the low byte of b (`mov al,[esp+0x18]`); 0x1979E0 returns nothing. No lead.
0x2EBE0 0x101120 0x15B100 0x1637C0 0x192D70 0x197680 0x1B0500 0x1BEF30 0x20B30 0x26A70 0x278B0 0x2A440 0x405F0 0x40660 0x4EDC0 | - | not attempted | 0 | Out of budget. Diffs (row counts 6-17) are in build/agent_esc90_close/d_0x*.txt (`python build/agent_esc90_close/blocks.py 0x<va>`). 0x197680 was not collected.

New rules (docs/RULES.md esc90 line; docs/research/ltcg-matching.md "esc90_close"):
- Push order of shrink-wrapped saves follows the blocks: a scan loop's found-exit written as `flag = true; break;` + `if (!flag) {..}` + one shared tail gives the game's ESI-then-EBX order; a `return` inside the loop put both pushes in one block (EBX, ESI). 0x1BA00, 0x1BAF0.
- Dead `test dl,dl` on a bool param = `if (b) x = K; else x = K;` (equal arms, merged after the test). 0xFCC90.
- `sbb al,al; inc al` = one bool variable assigned in each arm and returned once; `return` per arm gives `sbb eax,eax; inc eax`. 0xFCC90.
- Frame 0x10 too small with a 12-byte vector temporary = the game's temporary is a 16-aligned 3-vector (CVec3A). 0x120800.
- `test ecx,ecx; setne cl` before pushing a bool argument that the game pushes raw = the caller's parameter is already bool. 0x120800.

Split corrections: none.

Merge items for header owners:
- include/traffic/carview.h `CCarView::Func_120800(int arg)`: the game's parameter is bool (0x120865 pushes it to CarMgrCall's bool unconverted). Change it to bool together with harness/vehicle/playercarrumble.p429.cpp's stand-in (vehicle agent's file) and src/vehicle/playercarrumble.cpp:2258's caller; then drop the `*(bool *)&arg` in src/traffic/traffic_001.cpp.
- CVec3A (16-aligned CVec3) is now defined privately in both src/physics/physics_001.cpp and src/traffic/traffic_001.cpp; a shared definition in include/traffic/carview.h next to CVec3 would serve both (physics owner).
- include/core/vec4.h Lerp: unchanged known item (0x340E0).
- g_lobbyMsgs/g_lobbyMsgCount (include/cg1/lobbyclient.h): try one aggregate (0x1BBAE0 analysis above).

Proposed config/symbols.csv rows: none (no new addresses).

TU counts (progress.py --force per touched TU; before from build/progress.json at start):
profile/profile_001 36 -> 38 / 47
traffic/traffic_001 8 -> 9 / 13
net/netsession 15 -> 16 / 24
world/trafficmodels 34 -> 34 / 66
app/discerror 2 -> 2 / 3 (edits reverted, annotation extended)
traffic/C_vt_003B1188 15 -> 15 / 28 (src and harness edits reverted)
All other assigned TUs untouched (same counts). No harness includes the edited src files. No MATCH lost.

Files changed:
src/profile/profile_001.cpp
src/traffic/traffic_001.cpp
src/net/netsession.cpp
src/world/trafficmodels.cpp
src/app/discerror.cpp (annotation only)
docs/RULES.md
docs/research/ltcg-matching.md
(src/traffic/C_vt_003B1188.cpp and harness/traffic/C_vt_003B1188.standins.cpp were edited and reverted to their original text.)
