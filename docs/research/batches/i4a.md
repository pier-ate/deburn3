i4a (Opus escalation): harness repairs, then AI, audio, scoring
===============================================================
STATUS: complete. 1 new MATCH (0x125100), 3 improved, 0 lost in every changed TU.

va | insns | status | attempts | note
0x125100 | - | MATCH (13 -> 0) | 1 | i4v's finding, applied on request: Func_151490 takes (pos, t, flag)
0x151490 | - | MATCH (stays 0) | 1 | its parameter order changed with the above
0x16C4B0 | 810 | NONMATCHING 166 -> 52 | ~2950 | averages as `m_490 / n`; &m_owner->m_car kept per arm; by-value CarPosition helper
0x176290 | - | NONMATCHING 331 -> 322 | 1515 | last-node compare reads road.m_node, link-0 fields through the full path
0x177B90 | 420 | NONMATCHING 377 -> 268 | ~2300 | link walk is a plain while loop with one distance test after it
0x176AF0 | - | NONMATCHING 97 | 61 | result-store order (game stores +0x214 last): no form better
0x192EA0 | 366 | NONMATCHING 42 | 34 | setter / reference / member helper for the racer store, NodeSplit helper: 42 at best
0x1CA9A0 | 263 | NONMATCHING 10 | 370 | flag slot: extra gainSet references, pan helpers, format casts all 10
0x151B70 0x151D30 | - | NONMATCHING 8 | repair only | native globals do not move them (`mov eax; test; mov edi,eax` stop tail)
0x171E30 0x1959A0 0x152400 0x13DE10 | - | NONMATCHING 72 / 25 / 23 / 545 | 0 | diffs read, no form built
0x16FCD0 0x169D70 0x175190 0x1CC910 0x1CC130 0x154A70 0x178630 0x16EC70 0x146530 0x16A3E0 | - | not attempted

PART 1: harness repairs
- g_valueDB as a native definition (.vdbptr.nogl.cpp): ai/aituning, input/rumbletuning, score/boostbar, score/score,
  audio/vehicleaudioai, audio/audio_015 (with g_ambientFlag4A1DD0). Every score unchanged, 0 lost. They make the harness
  faithful but gain nothing: the only unmatched reader of g_valueDB in these folders is 0x13FE10 (repaired by i3a).
  No other harness file includes the changed ones (they are only named in comments).
- pinprune.py on every PINNED-OURS / ESCAPES-OURS row of the five folders (~60 builds): no gain. Dropping the StartChannel pins is
  worse, dropping AILaneRight's loses a match, 0x19D360's QueryB pins make no difference.
- Drivers i3a lists that other agents own (cameratuning, carstats, gameobj, crashprops): not built in scratch. None of their
  unmatched functions is in g_valueDB's reader list, so I expect no gain there; that is a reading, not a test.
- fullscore against build/ltcgfull_i2: only 0x192EA0 (link 30, harness 42) and 0x13DE10 (link 510, harness 545) are better in the link.

RULES
1. Two float divisions by the same local (`a / n`, `b / n`) compile to one shared reciprocal and two mulss. If the game has a
   reciprocal multiply and the XMM homes of the products are crossed, write the divisions, not an `inv` local. 0x16C4B0:
   69 -> 65 alone, part of 69 -> 52. `m_490 /= n` on the member is much worse (149 to 242).
2. `lea edi,[owner+d]` in both arms of an if, then `mov edi,[edi]` after a call: the source keeps `T **p = &owner->m_x`, set after
   the arm's own call (which reads owner->m_x directly), and reads *p once more after the join. If the arm's call also goes
   through *p, VC folds the pointer away (0x16C4B0, 110 -> 73).
3. A call argument that is a by-value position (`CarPosition(car)`) is copied after the other argument's operator* call; a named
   CVec4 local put it in the wrong slot (0x40 for the game's 0x60). Same function.
4. A walk of the form `if (r & 4) dist = x; else do {..} while (!(r & 4))` may be `while (!(r & 4)) {..}` followed by one
   `cur == start` test: check whether the first arm equals the loop's zero-trip result (0x177B90: singles 377 -> 344).

OPEN LEADS
- 0x177B90: the game has two full copies of the tail (0x178033 and 0x178092: Normalise to ret 0x1c), one per side. 32 tail forms
  (returns, goto, switch, inline helpers, different statements per arm) were all merged by VC. About 33 missing rows depend on it.
- 0x16C4B0: the game copies the reciprocal before the first multiply (`movaps xmm1,xmm2; mulss xmm1,[esi+0x490]`), ours loads the
  sum; the rest is an EAX/ECX/EDX rotation and one owner copy at 0x16ce38.
- 0x13DE10: the game multiplies v by the scale and then by the sign in two steps and reloads the level each loop. Not built.

UNSAFE CODE: none added.
BEHAVIOUR BUGS: none found. The three source rewrites were read for changed behaviour and compute the same results. In 0x177B90 the
first-node arm's result equals the loop's zero-trip result, because walkSeg == curSeg there. switchcheck: no row for the changed
functions; constset: no constant differs; argroles: 80 paired call sites, no crossed arguments.

LINK: two relinks on build/ltcgfull_i2 (build/relink/i4a holds the second).
- Second (ai_014, ai_016, audio_015, C_vt_003B1188, and i4v's vehicle/C_vt_003B1108): 3831 -> 3832. Gained 0x125100 (this batch)
  and 0x109560 (i4v's). Lost 0x3D690, which i4p and i4v also saw; i4v traced it to a renamed OpenRenderWare declaration in the
  stale snapshot object. I did not re-check that trace.
- First, without C_vt_003B1108: 3828, with 0x121D70, 0x121EB0 and 0x122270 also lost. That was my replacement set, not the code: i4v
  swapped Mat3Mul's parameters, the mangled name did not change, so new callers were linked with the old definition. Replace
  traffic/C_vt_003B1188 and vehicle/C_vt_003B1108 together when relinking against i2.

MERGE ITEMS
- include/audio/trackaudio.h: Func_151490 is now (const CVec3f *pos, float t, bool flag). All callers were changed. This edits an
  existing declaration, as the coordinator asked.
- src/traffic/C_vt_003B1188.cpp and its standins file already held another agent's uncommitted edits (or were modified before me);
  I changed one call, one signature and the 0x125100 annotation.
- gate.py --all-src reports one error that is not from this batch: src/core/loadqueue.cpp:30 (#pragma comment(linker, ..)).

FILES CHANGED
src/ai/ai_014.cpp, src/ai/ai_016.cpp
for 0x125100: include/audio/trackaudio.h, src/audio/audio_015.cpp, src/traffic/C_vt_003B1188.cpp,
  harness/audio/audio_015.drv.cpp, harness/traffic/C_vt_003B1188.standins.cpp
edited harness: harness/ai/aituning.valuedb.cpp, harness/input/rumbletuning.valuedb.cpp, harness/score/boostbar.valuedb.cpp,
  harness/score/score.p510.cpp, harness/audio/vehicleaudioai.valuedb.cpp, harness/audio/vehicleaudioai.drv.cpp,
  harness/audio/audio_015.drv.cpp
new harness: harness/ai/aituning.vdbptr.nogl.cpp, harness/input/rumbletuning.vdbptr.nogl.cpp, harness/score/boostbar.vdbptr.nogl.cpp,
  harness/score/score.vdbptr.nogl.cpp, harness/audio/vehicleaudioai.vdbptr.nogl.cpp, harness/audio/audio_015.vdbptr.nogl.cpp

No new config/symbols.csv rows.
