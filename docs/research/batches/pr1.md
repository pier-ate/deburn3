pr1: race state of the port, main 7dbf7534b (deburn_wavei.exe) vs 2026-12-04 (deburn3.exe, = ceae7e60d)
STATUS: finished 2026-12-24

VERDICT: safe to give to the user after the port-side fix in section 4 (a dimmed row on the PC DISPLAY page; cosmetic,
trial-built and checked). No race regression found: the stored baseline (the old exe) was the less accurate one.
The porttest baseline has to be re-recorded from the new exe, or it keeps reporting this difference.

1. GROUND TRUTH
   The original in xemu (port 1341), the race cars' matrices (rows 0-3, x y z) at race steps 1..1500 (xemurun --peek),
   against B3_STATELOG=1 / _V=1 of the exes, same inputs (RT held, no pause). First race step with any bit different
   from the original:
     race       car 0   car 1   car 2   car 3   car 4   car 5
      old exe    587      4      622      6      607      2
      new exe    587    592      625    590      607    590
     road_rage  old 587/275/303/603, new 587/275/303/603 (cars 0-3; the same steps)
     crash      car 0: old 7, new 181
   Race: the new exe's matrices equal the original's bit for bit for all six cars through step 586 (9.8 s); the old exe's
   do not from step 2 on. deburn_wavei.exe itself was run last and gives the same row as my own build of 7dbf7534b.
   After about step 587 both exes leave the original, and a contact turns that into metres. That drift is in the old exe
   too (cars 0 and 4 at the same step), so it is not new. Its cause was not investigated.

2. THE CHANGES THAT MOVE THE RACE STATE
   222 commits touch src/ or include/ (c6887d883 .. cb60133ec); bisected by building the port. The whole state line was
   compared (hash, traffic count, parts, extra). Two changes:
   A. 2635b3d97 (i3v), from race step 2. Verdict (a) game-accurate, measured: it moves cars 1, 3 and 5 from steps 4, 6, 2
      to 592, 590, 590 against the original. Its parent 54b3681b9 has the old behaviour. From this commit to
      7dbf7534b the state line is the same at all 1499 common steps, so nothing later changes this race.
      By reading, the arithmetic changes are in src/vehicle/playercarrumble.cpp (Func_11D460 and SuspensionStep: order of
      products and sums in the tyre, drag and wheel-spin code); surfaces.cpp and crashprops.cpp change declaration
      order and scopes; vehicle_012.cpp's hunk was not read for this. Not split further by a build.
   B. 7821c0195 (h3g), from step 771 (12.7 s), cars 2 and 5. Verdict (a), by matching evidence only: it starts after both
      exes have left the original, so section 1 cannot judge it. Parent 1277d7852 = old behaviour. The commit rewrites
      camera PlaceAt 0x162A90 (the corner rays now start at the far end), Func_1659A0, Func_1645A0, Func_164DB0 and
      FlowSegDist 0x164480's parameter order (its one call was changed with it); all five and 0x15F0A0 are harness MATCH in
      main's build/progress.json. Which of them moves the cars was not isolated.
   Commits built and run (index: commit): 0 c6887d883, 13 b1b101df0, 20 c20fcecc9, 23 fa4d2ce95, 25 f9a5c4816, 26 1277d7852,
   27 7821c0195, 55 e88a8bd6b, 110 44d4b3f65, 123 8e6656628, 126 eaee44a69, 127 2ef5e66d2, 128 b3a3bda70, 130 7cb372eed,
   131 54b3681b9, 132 2635b3d97, 133 296c0791a, 137 868cdffb3, 165 4d4e1e6f9, plus ceae7e60d and 7dbf7534b.
   Limit: this is one race (one track, one input script). A change that only shows elsewhere would not be found by it.

3. PICTURES (porttest --full on the new exe: 13/13 runs PASS, no trap, no NaN text in the logs)
   Against xemu: 0 FAIL (58 EXACT, 90 CLOSE, 3 KNOWN over both references). All 20 FAILs are against the old baseline.
   Looked at old / new / original side by side:
     burning lap and Grand Prix event pages: the Crash Nav route line is drawn now, as in the original (was missing)
     split screen and Eliminator: tyre smoke / dust is drawn now, as in the original (was missing)
     race at 20 s and 25 s: normal handling, HUD and road; the cars stand elsewhere than in the original (the drift above)
     crash results: $92,185 new, $92,768 old, $84,074 original (KNOWN drift)

4. REGRESSION (port only): PC SETTINGS > DISPLAY, 9th row (PERFORMANCE OVERLAY): value box and text dimmed
   Commit 2ef5e66d2 (i2w), CB3VOptionsSelectComponent::Slot0 0xEFF90 (bisected: parent state fine at eaee44a69).
   src/ is right, do not change it: with selection -1 the game goes on to 0xF0382 and recolours m_lists[2][-1] and
   m_lists[3][-1], which are row 9's m_lists[1][8] and m_lists[2][8], from the item record in FRONT of the table. The
   port's page has 9 rows, and in front of its table lie m_list and the vtable pointer, whose bytes read as "disabled".
   Fix, port/frontend/pcsettings.cpp line 191:
     old:     SMenuBody m_body[9];
     new:     SMenuBody m_before;                 // always zero: the widget's first tick reads the row in front of the table
                                                  // (0xF0372 with selection -1) and recolours row 9 from its m_0e
              SMenuBody m_body[9];
   Trial build: the row is solid again (race DISPLAY page, mean difference to the baseline 0.714 -> 0.076; looked at),
   the other four pages unchanged, race state equal to the new exe at all 1499 steps.

5. g_iEaThreadRun 0x3C5E24: the XBE has -1, src/ gives 0
   No effect today: EaNetStart stores -1 before the thread starts, and EaNetStop only tests > 0 (0x21C900 jle), so 0 and
   -1 behave the same. Fix for the data, src/eaonline/eaonline_21c5c0.cpp line 33 (not built):
     old: int g_iEaThreadRun;
     new: int g_iEaThreadRun = -1;

6. Trap on COnlineScreen3ABF84::ApplyIncrease (called by Slot3 0x96B30, target 0x8A2F0)
   Not new (already listed in docs/research/pc-port.md). src/ defines 0x8A2F0 as C_vt_003ABF04::Slot3(int)
   (src/frontend/screens/C_vt_003ABF04.cpp:157), a declared virtual, so it keeps its name. Both are thiscall with ret 4 and
   `this` is not used (0x8A2F6 clears ECX). Fix, port/online/eagaps.cpp, before the line "// the kernel imports above":
     // 0x8A2F0: C_vt_003ABF04's slot 3 (`this` unused), called directly by COnlineScreen3ABF84::Slot3 0x96B30
     #pragma comment(linker, "/alternatename:?ApplyIncrease@COnlineScreen3ABF84@@QAEXH@Z=?Slot3@C_vt_003ABF04@@UAEXH@Z")
   Trial build: links, and the map puts both names at the same address. Not exercised: it needs an online session.
   The web build needs its own alias (port/web/platform/srcaliases.cpp), not looked at further.

7. OTHER CHECKS (66 still-NONMATCHING race functions that changed)
   fieldcheck, branchmap, argroles, constset, --tunables, switchcheck: no wrong value found. About a dozen were read by diff;
   the others only went through the tools. 0x19F560's new g_trafficFrames[behind] is right (0x19FA05 loads the byte at
   +0x44, 0x19FA31 indexes with it). 0x176290 no longer reads an uninitialised value; 0x11AEF0 returns the count.
   Fragile, correct in this build: src/physics/physics_002.cpp:1212-1213 (Func_12A8B0) keeps pointers to two temporaries.
   Another compiler or option set may reuse their slots; the port could use the file's own #else form:
     span = Vec4Sub(PartPos(b), PartPos(a));
   datawrong.tsv WRONG rows not resolved: the EA ones, 0x1B3190, 0xB9180, 0xE3B70, 0x17EE00.

8. WHAT I TOUCHED
   No src/ change, no commit, no stash. D:/Projects/b3port-clean: checkouts moved for the bisect and put back to 725e1a4ec;
   the two trial edits were undone, no tracked changes left. Scratch in its build/pr1/ (object cache 72 MB or more, can be
   deleted) and build/port/deburn_pr1_{c001,new,fix}.exe. deburn_pr1_base.exe was deleted with the bisect exes by a too wide
   pattern; it was my own build of ceae7e60d (rebuildable). deburn3.exe and deburn_wavei.exe untouched.
   wave-i's build/reports/switchcheck.tsv was rewritten by a partial switchcheck run (generated file: re-run if needed).
