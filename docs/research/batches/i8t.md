Batch i8t: the harness-to-link gap (worktree D:/Projects/b3-alloc, snapshot ltcgfull_i6 = 3,881)

RESULT
Final relink i8_r6 against the null relink: 9 gained, 1 lost (0xB4B10, a known load-order tie, see "Open points").
  gained: 0x526C0 0x6C410 0x6E730 0x6EEE0 0x923F0 0x11A8F0 0x1A99F0 0x1AA990 0x1B3190 (all nine from the assigned list)
  better: RenderBloom 0x3E520 879 -> 547
No function newly matches in its harness; none lost there. No full ltcgfull run was made (as briefed).

RELINKS (6 of 8 used; rows compare with i8_null's json)
  i8_null  no change: 0 gained, lost 0x1314D0 against the snapshot (relink noise)
  i8_icf   /OPT:ICF only: +5 (0x6C410 0x6E730 0x6EEE0 0x923F0 0x1B3190) -2 (0x1516C0 0x1A9930)
  i8_r3    ICF + EXPORT g_hudWidget3FD4A0 + audio_015, entitymgr, playercarrumble: +8 -1 (0x1B64E0)
  i8_r4    r3 + environment: +9 -1 (0x1B64E0)
  i8_r5    r4 without the EXPORT: +8 -1 (0x1B64E0). r4 against r5 = the export alone: 0x526C0 gained, nothing lost
  i8_r6    r4 + water: +9 -1 (0xB4B10; 0x1B64E0 matches again)

CHANGES (file: what, evidence)
1. tools/ltcgfull.py, tools/relink.py: /OPT:ICF is the default; B3_LTCGFULL_ICF=0 = the old link. MERGE NOTE: a relink of a
   snapshot made before this (up to ltcgfull_i6) needs B3_LTCGFULL_ICF=0 for a null result; the next full run is a new baseline.
   Evidence that the original was linked with ICF (strong, not proof): 2,597 named game functions below 0x210000 have
   2,597 distinct bodies with branch and call targets resolved (build/agent_i8t/twinsgame.py).
2. include/debug/entitymgr.h, include/debug/entitymgr_types.h: the placeholder V0() bodies of the CEntType* / SEnt* stand-in
   classes now differ, so ICF does not fold their vtables (0x1A99F0 gained, 0x1A9930 kept).
   MERGE NOTE / PORT: this changes existing inline bodies in a shared header, and the bodies are INVENTED (they store a small
   constant into the object, e.g. pad[0] = 1). I did not check whether slot 0 of these classes is ever called in the port;
   if it is, the store is wrong there. The real slot 0 bodies should replace them when known.
3. src/audio/audio_015.cpp: kLoudSoundId / kQuietSoundId of 0x1516C0 at file scope (the game has the id twice, 0x39CBA0 and
   0x39CBA8; ICF folds equal function-local static consts).
4. src/vehicle/playercarrumble.cpp: CONV_STACK_ASM(car) in AcquireTuning 0x11A810.
5. src/world/environment.cpp: ResetLighting 0x188CF0 uses CONV_ALIGN16_OBJ() instead of CONV_ALIGN_NEED().
6. src/render/water.cpp: EndOutOfLine(), a forceinline helper around D3DDevice_End under inline_depth(0), used at the three
   sites of RenderBloom and the one of CompositeView.
7. config/data_cppescape.csv: 0x003FD4A0,g_hudWidget3FD4A0 (evidence: r4 against r5). The relinks passed it as an EXPORT
   flag, because relink.py takes the snapshot's exports; the csv row itself has not been through ltcgfull.py yet.

FUNCTIONS (va | list | harness | link before -> after | link status | cause / note)
0x6C410  | A | MATCH | conflict -> 0 | MATCH | ICF twin at 0x6C720
0x6E730  | A | MATCH | conflict -> 0 | MATCH | ICF twin at 0x6EBA0
0x6EEE0  | A | MATCH | conflict -> 0 | MATCH | ICF twin at 0x6F0C0
0x923F0  | A | MATCH | conflict -> 0 | MATCH | ICF twin at 0x93890
0x1B3190 | A | MATCH | conflict -> 0 | MATCH | ICF twin at 0x24B90 (DvdFGets / DvdFFlush)
0x1A99F0 | A | MATCH | conflict -> 0 | MATCH | 0x1A9C40 = three element constructors folded; change 2 keeps our vtables apart
0x17EE00 | A | MATCH | conflict, unchanged | open | false conflict: one-past-the-end loop bound of one array equals the next
         stand-in's address (orig 0x3F731C and 0x549E30). A layout/scorer effect, no source fix
0x11A8F0 | B | MATCH | 18 -> 0 | MATCH | callee AcquireTuning took car in EAX in the link (its pin was only in the driver).
         AcquireTuning itself 23 -> 18 in the link, 18 in the harness (NONMATCHING)
0x526C0  | B | MATCH | 12 -> 0 | MATCH | the hud widgets are real .data objects; exporting any one of them is enough
0x1AA990 | B | MATCH | 14 -> 0 | MATCH | CB3World::Release padded because ResetLighting was an 8-aligned (W) callee on main's
         aligned path; with a 16-class object ResetLighting keeps its early push esi and Release no longer pads
0x3E520  | C | MATCH | 879 -> 547 | open | D3DDevice_End was expanded at three sites, called in the game: fixed. CompositeView
         0x3DA90 38 -> 38. Left: 1,325 insns against 1,320, register roles from the first state chain on (EBX/EDI hold 1).
         Leads, not tested: w5d's SetRenderTargetFast EBX through 0x1AE6F0, and the g_rwXb* cache globals, undefined in the link
0x14B600 | C | MATCH | 456 | open | one register: BuildLangDir 0x1CC130 (NONMATCHING 22, cg1/audio/audioengine) takes name in
         EBX, the game in ESI; MakeSoundPath 0x1CC260 forwards it. Reproduced with 6 TUs. About 370 source forms of
         BuildLangDir tried, none below 22. Comes with that function
0x117870 | B | MATCH | 1 | open | GatherWalls 0x1AB820 (NONMATCHING 211) takes this in EAX, game ECX. Comes with it
0x26A70  | B | MATCH | 23 | open | 0x111750 (NONMATCHING 37) takes mgr in EDI, game ESI. Comes with it
0x14170  | B | MATCH | 6 | open | shared cause with 0x214B0: DrawFontString 0x1C1250 is an 8-aligned callee in ours, not in the
0x214B0  | B | MATCH | 63 | open | game. An unaligned CVec2 in render2d_005 gives 0x214B0 63 -> 4, but DrawFontString 0 -> 212 or
         worse (222-228 with a 16-class object as in change 5). Not kept: it trades a match
0x1A9C50 | B | MATCH | 7 | open | add esp not merged after the first BuildEffectDome 0x32020 call. Needs three objects in the link:
         assets_001 (main), gamemodes_013, hud_009 (wb.py: 20 -> 7 = the snapshot's score). Not taken further
0xFAC70  | B | MATCH | 20 | open | needs FeViewPassA/B 0x41480/0x41EC0 as aligned callees; NEED or a 16-class object in them: 20,
         an object in FeEndView itself: 51-55. A dead CVec2 in those two bodies crashes the linker
0x66C40  | B | MATCH | 2 | open | link-order tie: 0 in every sublink of 9-34 TUs
0x5F4A0  | B | MATCH | 2 | open | load-order tie (esc593)
0x2AEA0  | B | MATCH | 7 | open | layout tie: 2 in small contexts; exporting its globals changes nothing
0xB9620  | B | MATCH | 8 | open | m_handle store one position early; exporting every global it reads changes nothing
0x13B480 | B | MATCH | 9 | open | NOT STUDIED beyond reading the diff: store order around [ecx+4] / [ecx+8]
0x1434E0 | B | NONMATCHING | 32 | open | reproduced with audio_014 + valuedb; exports of its cfg/group pointers and g_valueDB: 32-163,
         none better
0x1BEA60 | B | MATCH in wave-i (i7s), older form here | 31 | not attempted | OnPacket 0x1BED00's register order; online_009 is another agent's

CHECKS
- Harness, progress.py --force + tuscore --cmp: audio_015 45/48, entitymgr 35/39, playercarrumble 48/56 (0x123FD0 372 -> 345),
  water 17/20 with 0x3E520 and 0x3DA90 at 0: 0 lost each. environment: 17/17 at 0 after the change (no earlier baseline saved).
- The src TUs that include entitymgr.h, except those under frontend/online and frontend/screens, rebuilt: no status lost.
- This worktree's progress.json shows 12 matches fewer than wave-i's. None is in a file I changed or a TU including entitymgr.h.
  0xCF820 and 0x3AAD0 are stale entries (both 0 when rebuilt); the other ten I did not rebuild.
- switchcheck on the five TUs: SAME. argroles on the five: no CROSS/ADJ row. constset on the five: one row, 0x41EC0 (NONMATCHING,
  not touched). annbind: exit 0.
- The port was not built.

OPEN POINTS
- No relink had 0 lost. 0x1B64E0 (two independent loads swapped, 12) is lost in r3-r5 and matches in r6; 0xB4B10 matches in
  r3-r5 and is lost in r6. Both are on record as order ties (i3s, f42l, esc593), so I read them as noise, but I did not find
  what flips them. A full run after the merge decides.
- Relinks replace only the named objects, so the other objects still carried the old entitymgr.h bodies.

RULES (for ltcg-matching.md / RULES.md; not written there, the docs are yours to merge)
1. Link with /OPT:ICF: the game has no two identical functions. Consequences for source: equal function-local static consts
   fold (put them at file scope if the game has both), and placeholder classes with identical virtual bodies share a vtable.
2. Early callee-saved push without a W callee: a deleted 16-class object (CONV_ALIGN16_OBJ, CVec4) gives the entry push like
   CONV_ALIGN_NEED, but the caller does not pad for it (0x188CF0 / 0x1AA990). Shown on this pair only; it did not help
   0x1C1250 or 0x41480 / 0x41EC0. Other CONV_ALIGN_NEED users whose callers pad only in ours are candidates.
3. A d3d8ltcg inline body the game calls out of line: call it from a `static __forceinline` helper under
   `#pragma inline_depth(0)`. This solves w5d's item 2 for RenderBloom, which declspec(noinline) and -inlT did not.
4. A convention pin that lives only in a harness driver is lost in the link: put it in the function (0x11A810).

Unsafe forms added: none known apart from the invented V0 bodies (change 2). Behaviour bugs found: none.
Split corrections: none. symbols.csv rows: none.
Tools (scratch, build/agent_i8t/): sl.py + var.py (faithful sublinks with source variants), wb.py (finds the objects a link
difference needs), esc.py (exports each symbol a function reads), callees.py (entry conventions per callee).
