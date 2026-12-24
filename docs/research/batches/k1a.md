k1a (Opus): AI, audio, scoring, input
STATUS: complete

1 new MATCH (also in the link), 4 improved, 15 functions built, 0 lost.
Whole-program relink on build/ltcgfull_i9 with ai_016 and ai_014 replaced: 3,928 -> 3,929, gained 0x177B90, lost none. Output: build/relink/k1a.
Forms = generated variants really built. The brief asked for about 40 per function; the small spec runs stayed under that, the climbs on the
large functions (0x176AF0, 0x175B10, 0x176290, 0x16D420, 0x16EC70) and the 0x152CC0 / 0x1792F0 / 0x16C4B0 / 0x13FE10 sweeps went over it.

va | insns | status | before -> now (harness; link) | forms | note
0x177B90 | 420 | MATCH | 20 -> 0; 37 -> 0 | 32 | EdgeLaneCheck takes both nodes as unsigned short; the loop tail passes the next node by its full member path
0x176290 | 537 | NONMATCHING | 117 -> 100; 322 -> 100 | ~600 | one `next` variable for the links of both end-of-track arms (function scope), segment stored before node in both, slot1 read before slot0. (The 322 in i9 is the snapshot's older body: j1a's 117 landed later.) Left: dnode's xor/mov (unsigned short gives it: 110), hop row pointer, end-of-track slots, rotation at the last FindClosest calls
0x175B10 | 363 | NONMATCHING | 82 -> 54; 82 -> 54 | ~1,600 | last walk on one row pointer, slot1 before n1. Left: slots of dseg / next exchanged (12 rows), planner's node loaded before the jne, cmp of two loaded registers
0x176AF0 | 467 | NONMATCHING | 97 -> 76; 97 -> 76 | ~1,570 | LaneEdgeSetup takes the side and first node by reference (the game compares and pushes its own copies after the lane step), m_214 stored after the three floats, inline setters for the road step and the last lane choice
0x16D420 | 1174 | NONMATCHING | 640 -> 484; 693 -> 544 | ~600 | SweepStep works on the caller's `side` by reference, one subtraction per arm through the full member path, node count in a local; B summed in three statements; frame now 0x64 like the game. Left: five vectors per half permuted (game: d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60; ~93 slot rows); flags call at the loop head and in arms 4 and 8
0x16EC70 | | NONMATCHING | 34 | 1,290 | matrix block, rel, cover: no form below 34
0x16C4B0 | | NONMATCHING | 52 | 141 | side sums / inverse length: 52 or 56+
0x152CC0 | 86 | NONMATCHING | 4 | 81 | first push of each group of three loads the value before the handle
0x1792F0 | | NONMATCHING | 9 | 248 | XMM6 / XMM7 exchange
0x13FE10 | | NONMATCHING | 39 | 136 | gain struct with inlined setters, arrays: 259+
0x169540 | 406 | NONMATCHING | 39 | 25 | end time of case 2: helpers, references, ternaries 39 or 144-416
0x1987A0 | 126 | NONMATCHING | 26 | 28 | inlined award step without the exposed points: 44-84
0x198E60 | 81 | NONMATCHING | 9 | 24 | hit counter at +0x68 as an object with an inlined Add: 56-89
0x136610 | 312 | NONMATCHING | 28 | 8 | bank before id, by value / reference, id by index: 28 or 88
0x194A80 | 264 | NONMATCHING | 8 | 11 | grade sum as +=, helpers, int copy of the old time: 8-55
Read against the game, not built: 0x13FA60, 0x1935F0, 0x154A70, 0x1CC130, 0x1CC910, 0x16FCD0, 0x171E30, 0x178E10, 0x178630, 0x169E80, 0x146530,
0x13DE10, 0x14A710, 0x192EA0. Not opened: 0x145F60, 0x16AAC0, 0x149B30, 0x149DB0, 0x155FD0, 0x1CBE00, 0x151D30, 0x151B70, 0x16A3E0, 0x169D70,
0x1CA9A0 (matched by k1t meanwhile), 0x175190.
0x194A80: a spec on it must use --cut 0: cut down, the same source scores 111.

RULES
- An inlined helper's behaviour depends on its parameter types together with how the caller writes the argument. When a block re-reads
  memory the game keeps in a register, or the reverse, sweep {by value, const reference} x {local, full member path}; a missing one of the
  pair hides the gain (0x176AF0: by value 108, by const reference 76; 0x177B90: unsigned short nodes with the direct path 0).
- One function-scope variable reused by several arms (`next`) moves stack slots and registers that separate arm-local ones cannot (0x176290).

BEHAVIOUR: no bug found in the functions opened; storec, constset, argroles and switchcheck give no row on the five changed functions.
CHECKS: tuscore --cmp against the baselines: ai_016 75/83, 1 gained; ai_014 16/20; ai_003, race_001, vehiclemodel, score, C_vt_003AD188 unchanged; 0 lost.
  vehicleaudio unchanged too. audio_019 (comment only) had no baseline saved: 6/7 at 0, 0x152CC0 still 4. annbind clean, gate 0 errors, 0 warnings.
  Not relinked after the relink: StepOntoRoad (inline, 0x176AF0) now stores through the SPlannerRoad view in place of raw offsets; harness scores the same.
  A stray `git status` (read-only) was run once in a check command, against the no-git rule; nothing was changed by it.
UNSAFE FORMS: none added. HOPPED_FLAG (unset flag, guarded) and the MATCH_VOLATILE reads in the walks were there before.
MERGE ITEMS: none. SYMBOLS: none.
FILES: src/ai/ai_016.cpp, src/ai/ai_014.cpp; comments only: src/ai/ai_003.cpp, src/score/score.cpp, src/audio/audio_019.cpp,
  src/audio/C_vt_003AD188.cpp, src/audio/vehicleaudio.cpp
