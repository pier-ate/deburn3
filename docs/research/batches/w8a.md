w8a report (audio_014, Opus escalation). 0 MATCH, 0 lost, 0 improved: both functions stay at 6. src/audio/audio_014.cpp differs from the start only in the two NONMATCHING annotations (tried lists); TU harness run: 40/53 matched before and after.

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x1434E0 CAudioGame1A90::Init | 10772 | NONMATCHING | 6 -> 6 | ~1130 further variants, none below 6 |
| 0x149DB0 EngineListenerResponse | 554 | NONMATCHING | 6 -> 6 | joint search of the three vectors' component orders, none below 6 |

## 0x1434E0 Init

Left (2 moved rows): the first horn registration's `mov edi,[g_valueDB]` is before `movss [esi+0x8c],xmm4` (crashSmall[5] = 0.8f) in ours, after it in the game (before `lea eax,[esi+0x88]`).

Read of the game block (build/agent_w8a/full2.txt): the crash/horn defaults, the `lea eax,[esi+k]; mov [esp+..],eax` address spills of the twelve later registrations, the group load (ecx = g_trafficGroup, +0x1855) and the db load (edi) are all one call-free block that the list scheduler interleaves; the cfg load (eax) is scheduled late, after the 0xA8..0xB4 stores. The game's 0x8C store sits right before its own `lea [esi+0x8c]` and after `lea [esi+0x84]`; with AssignRef on it the store jumps 4 rows too early (right after the 0x88 store), without it the load jumps one row too early. There is no position in between with any of the levers below.

Tried (all through tools/variants.py, build/agent_w8a/gen*.py):
1. Permuter, 900 s, 12 workers, `--restart-orig 0.5 --sideways 0.02`: 1031 variants, best 6 (w7b's 400 s run: 416, 6).
2. AssignRef on crashSmall[5] plus every other store of the crash/horn default block (20 pairs): 8 (with crashSmall[1]), 10, 10, 16 .. 50.
3. crashSmall[5]'s store moved after every later store of the block, plain and with AssignRef (30 variants): best 14.
4. The first horn registration written through a caller-side `CValueDB *dbh = g_valueDB;` (a copy of the helper taking the db), the local declared after each of the 22 stores of the block, plain / with `AssignRef(dbh, g_valueDB)` (with and without AssignRef on crashSmall[5]): 6 (AssignRef off) or 8 (on) at every position: the explicit position of the db read does not matter, VC hoists it by priority.
5. `&AssignRef(v->crashSmall[k], c)` as the variable pointer of the Small crash registrations (the store folded into the call, k = 5, 4, 3, 2, 1, subsets, store kept or dropped): 41 with the store kept, 890-985 dropped (the whole block reshuffles).

Conclusion: the load's slot is decided by the block's height priorities, not by anything written next to the load; the only lever that reaches the 0x8C store (AssignRef) is a step of 4 rows, the only lever that reaches the load (none found) would be a one-row step. A different dead-tuple shape on the 0x8C store (a weaker one than AssignRef's reference return) is the untried idea: e.g. an inline that returns the stored value (`float AssignV(float &d, float v)`) or the address (`float *`), neither tried here; w7b's note says a pointer-returning helper changed nothing in esc631 probe5, so not expected to help.

## 0x149DB0 EngineListenerResponse

Left (6): the game stores the vel y dword temp ([esp+0x14]) before the z one ([esp+0x18]); ours has them swapped (the price of writing vel x, z, y, which is what makes the pos/dir copies load all three dwords before the first movss).
Tried: a joint search over the component copy orders of all three vectors, vel in {xzy, xyz, yxz} x dir 6 x pos 6 = 108 builds (build/agent_w8a/genel.py, var_el3.txt): 6 only with vel xzy or yxz and dir = pos = x,y,z; vel x,y,z (the game's natural order) is 12 with every dir/pos order, the other combinations 15-60. So the two blocks are not independent but no order pair reaches 0. (For vel x,y,z the 4 `moved` rows are the dir and pos copies' `movss xmm0,[esp+0x10]`: ours loads it after the second dword, the game after the third. esc636 already found AssignRef on every listener store and CVec3f/CVec4 helpers neutral; this adds the full joint order grid.)

## Rules
None new (nothing worked). Two negative findings worth a line each if the coordinator wants them in ltcg-matching.md:
- The position of an explicit `CValueDB *db = g_valueDB;` local does not move the load when the registration helper is inlined: the call-free block's list scheduler places a hoisted global load by height, whatever its source position (0x1434E0: 22 positions, 6/8).
- Component copy orders of independent CVec3f -> CVec4 copies interact (the last vector's order changes the earlier vectors' load schedule), but a 108-build joint grid still gives no 0 for 0x149DB0.

## Merge items / symbols / split corrections
None.

## Files changed
- src/audio/audio_014.cpp: annotation text of 0x1434E0 and 0x149DB0 only (tried lists).
- Scratch: build/agent_w8a/ (gen*.py generators, parse.py, logs, var_*.txt); the variants outputs of this batch were removed from build/variants/audio__audio_014/.

## Follow-ups
- A function-level approach for Init would be to try the weaker dead tuple forms on the 0x8C store (see above) or to look for a pair of changes that moves the 0x8C store down and the load down together (e.g. AssignRef on 0x8C plus a tuple on the `lea`-source `&v->crashSmall[5]` in the registration).
- tools/variants.py runs 10-13 s per variant on this TU (about 25 s while a permuter runs): a 100-variant grid is 20-40 minutes; run the permuter and the grid one after the other.
