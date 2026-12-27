# Matching notes: src/profile/records.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0001E820 InsertRecord

(h1l: 3 and 0 share one return, 2 and 1 return on their own: with four plain returns the compiler
threads 3 and 0 past the caller's `== 2` test, which the game keeps.)

An event result row (0x30 bytes) as the merger sees it: the record row fields, then 0x14 more bytes.
(esc208: the tail was 0x18, a 0x34-byte row; the game's stride and 12-dword copy are 0x30.)

## 0x0001EDB0 SubmitEventResult

FUNCTION: 0x0001edb0
h18c 4 -> MATCH: the two racers in an array `team[2]` (separate pointer locals stay 4: VC folds them before register
allocation, an array element only later, so the other racer's pointer reuses ECX), and every read through racerPool.
Older notes (h10c: 4 after 88 forms of the slot test, the racer and its score as inlines with and without a local; only reg choice, esc317 class: register tie (skip):racer ptr/sum in edx/ecx vs ecx/edx; tried: add order, locals split, idx hoist, byte vs int index, unsigned slot local, other declared first, me before flag check, int index sum split, inverted index (30), sum via me first, raw idx byte/score reads, pool-first split, other-pointer local, non-1 arm first (102), flag loop without early return (59), unsigned loop counter (10: signed jl needed), idx helper (build fail); m35: racer pointer local + racer value first in the sum: unchanged 4 lines; sv40: sum split into two statements, ternary index, named other-index local, two value locals: all score 4; sv64: typed CRaceProgress::score/slot, !slot, other-first sum, TeamScore inline helper: all 4, ternary/if index/bool local/swapped arms worse; esc149: sum through the raw idx, other-racer pointer local, named score local (all 4), racer pointer for both arms (20); suspect: allocator tie or caller SubmitRaceRecords shape; best score 4; esc660, 19 forms: typed `me` pointer, other-index / racer-pointer / racers-base / progress-pointer locals, the sum written directly in the call in either order, unsigned index (all 4), ternary racer (34), bool index (35), aggregate copies (the 0x18510 lever) of the racer pointer (9), the other score (14), the slot byte (5), the sum or the index (4). By esc642's count the game's index value does not advance the ECX/EDX rotation and ours does; f3d: 23 more forms, all 4 unless noted: `&racers[i]` pointer local, byte-scaled racers address, mode reused as the index, progress reference, flag local, index/own-score/other-score locals in every statement order, one score local shared by both arms, inline helpers returning the index (by idx or by player) or the racer pointer; the own score loaded above the mode test 38, a switch on mode 105, a bool-returning index helper 35)
w49f: the diff is the pair (racer pointer, its score): game ptr ECX (reuses the index's register) + score EDX, ours
ptr EDX + score ECX; esc642's reading: the game's setcc index does not advance the EAX/ECX/EDX rotation (a cross-
block or 2+-use value would not), ours does. The index is computed after the g_frontEndRequest.m_online test in the game, so it
cannot be hoisted into a cross-block value; no second legitimate use of the index exists in the arm.
f38c (6 forms, all 4 unless noted): a `CRaceState *rs` local for both reads, the index held in the racer pointer
variable itself (`r = (CRacer *)(slot == 0); r = racers[(int)r]`), the pool pointer or a `score` local shared by
both mode arms, a `CRacer **` stepped by the slot test 44, typed `me` for both arms 20.
Submit this player's result for an event; true if it ranked.

## 0x0001EFB0 EventRecords

`unsigned char  date;`
+0x15 0xFF = empty (m32x: unsigned, see ResetTimeRow)

m32x: the date is an unsigned char (FillRecordRow stores up to 236, the savegame merge compares it with 0xFF), so its 0xFF is another
constant than the player's -1: two constant webs of 10 stores, not one of 20 (0x1EFE0 10 -> 0).

## 0x0001EFE0 ResetEventRecords

m8v (10 unchanged, 61 forms): the name copy as an explicit dst - src loop for rows 4 and 5 gives the same 10; equal arms are worse.
m17s (11 forms, 10 holds): copy helper variants for rows 4 / 5 10 or 102-271; real 5-row loops 719-1142.
m21s (25 forms with m20s, 10 holds): table helpers 283-501, two loops 803, a float zero 295.
m32x: 10 -> 0 with the unsigned date (tools/regorder.py --costs: EBX was avoided because the one web of -1, saving 100 * 9, could only take it).
FUNCTION: 0x0001efe0
Reset every event leaderboard: five time rows and five result rows per event get the placeholder
name, no car/colour/player and a zero value (the five-row loops are unrolled in the game).

## 0x0001F450 ResetTrackRecords

h17c: which of cases 1-3 store an int 0 and which a 0.0f, all 8 ways, for / while: 51 is the best (int, float, float).
m5s (34 forms, 51 holds): what is left is case 2's loop counter (in memory in the game, EBP in ours), a register choice that flips
after the second loop, not a merge of the case bodies.
m8v (51 unchanged, 13 forms): case 2 with `while (++i < 5)`, a const int & index, a second countdown: 51; equal arms 108 / 249; a volatile
countdown with a row pointer 110: case 2 is then right, but cases 0 and 1 put their counters in EBP.
m13v (51 unchanged, 60 builds; 18 in scratch, volatile, not kept): in cases 0, 1 AND 2 `int i = 0; volatile int left = 5; int n;
do { row = &tab->rows[i]; ..; i++; n = left - 1; left = n; } while (n);`, case 3 as it is: 162 of 162 instructions and all registers right.
Left: `left = 5` comes before `sub eax, name` (game after). `d = (int)tab->rows - (int)name; if (d) left = 5; else left = 5;` turns
that order but keeps tab in a register of its own (134).
m14v (51 unchanged, 40 builds): which loops spill their counter depends on the NUMBER of equal loops, not on their code: with 4 loops two
spill, 5 two, 6 three, 8 four (the game: three of 4). Six loops (two more in front) give the last four the game's pattern. Loops behind a
constant false condition, borders and extra cases vanish too early to count; equal arms in one loop's CopyName change all of them (93-212).
FUNCTION: 0x0001f450 (MATCH m32x 51 -> 0: SRecordRow::date is unsigned, so its 0xFF is another constant than the player's -1. Older, solved by that: h12c: 51 holds, 376 climbed forms of cases 2 and 3; cases 0 and 1 match; the game's cases 2 and 3 are two separate loops (2: counter on the stack with the bp copy temp, 3: counter in EBP with the bx copy temp and a re-made bx zero) while the compiler merges our identical bodies into one; tried: row-pointer walk, indexed rows, do-while countdown in all cases (218), do-while case 2/3 (186), shared counter local (159), countdown index case 2 and/or 3 (57-101), while-loop case 2 (51 tie); esc340: case 2 for + case 3 while (51, the loop form is canonicalised), an extra `row->value = 0` before case 3's float store (55); class: register-allocation tie between the four case loops' counters (game: cases 0-2 spill the counter and use BP for the copy temp, case 3 counter EBP + BX temp; ours splits after case 1); suspect: the case 2/3 register split comes from the copy temp (bp vs bx) and needs a different CopyName/zero-live shape; best score 51; m9v 51 unchanged, 45 forms: CopyName with equal arms, named zeros or a second tail 51-241, equal arms on case 2 / 3's zero stores 51-62, case 3 as `default` 101, a duplicate fifth case 154, the case bodies in another order 51-73)
Reset every track leaderboard: rows get the placeholder name, no car/colour/player, and the table's
worst value (the first table counts down from FLT_MAX, the others up from zero).

## 0x0001F6F0 MergeRecords

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`UTF16 g_defaultRecordName[5] = { '#', '@', '|', '^', 0 };`
0x003C83D4 (q31x: .data, so not const)

`SGameProgress g_progress;`
0x0044D680 (q33x: from game/savegame.cpp)

(q33x) Read by profiles.cpp only; the zeros written out stand between app/appstate's and rumbletuning's, so in front of its file. Which file of rows
6 to 20 is not known; this one has the other profile data there.
