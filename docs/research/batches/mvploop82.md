mvploop82 (MVP round 82, 2026-10-10)
Work dir build/agent_mvploop82 (checkins.txt, run.sh/runo.sh, keys_loop.txt, initaudit.py + initaudit.txt,
size_audit.txt, try1.txt, r1/r2/r3 and o1-o4 logs, link1-3.log). Links: build/mvp_82 (start), build/mvp_82b (a
reverted experiment), build/mvp_82c (final).

va | size | status | attempts | note
0x001994D0 CAwardTracker::Credit | 0x5AD | NONMATCHING (new, harness-visible) | 1 | was a trap in the MVP link; drafted from the disassembly in src/score/score.cpp (end of file, under inline_depth(0)); ours ends `ret 0xC` (LTCG dropped a stack slot: one param lands in a register; the game keeps thiscall ret 0x10); not iterated
0x00061CF0 Func_61CF0 | - | NONMATCHING (unchanged) | 1 | suspected wrong base (rs+0x17C8); WRONG suspicion, reverted (see below)

MATCH ACCOUNTING
- score/score.cpp 46/67 -> 46/68 (Credit added as attempted; none lost). frontend/loadscreen.cpp 35/44 (text identical
  to the start). Whole tree 2481 at the end (2476 at the start; the difference is the concurrent M26/M27 rounds).

GOAL 1: full-loop regression check (build/mvp_82 = current default link with round 81's sizeof-bounded initialisers)
r1: run 20261010_185435_b3_mvp_22, 860 s, keys keys_loop.txt (RT race 1, A every 22 s from +200 to +640, RT race 2
from +560), numLaps=1 pokes at race+3 and race+565. rc 0, no fault, 19 silenced traps.
  boot -> intro skip -> title -> profile -> main menu -> race: OK (macro).
  race 1: HUD (POS, SCORE, LAP 1/1, mph, boost bar), takedown shot (199.png), finish ~race+165.
  CONGRATULATIONS / YOU FINISHED 1st / BEST LAP 2:30.28 RECORD / LONGEST ONCOMING 382ft (331.png).
  RACE RESULTS (350.png): NEW CAR UNLOCKED, 5 NEW AWARDS UNLOCKED, CONTINUE/RESTART/QUIT, BURNOUT POINTS 1,370,
    TAKEDOWNS 2 (known difference since round 52/55: the original shows CONTINUE/RETRY and no unlock rows).
  AUTOSAVE "Autosave successful" (377.png). BURNOUT POINTS rows + totals (422.png).
  TAKEDOWN BREAKDOWN (469.png): AFTERTOUCH/SIGNATURE/STANDARD/TOTAL all 0 although RACE RESULTS says TAKEDOWNS 2
    (original o65 335.png: STANDARD 1 / TOTAL 1 for one takedown) -> REAL BUG, fixed below. The empty badge outline on
    the SIGNATURE row is old (round 65 416.png has it; the original has none).
  RACE / SELECT OPTIONS (517.png) -> race 2 loads LAP 1/3 (616.png) -> drives with RT (714.png: ONCOMING 250, 143 mph)
  -> race 2 FINISHES: CONGRATULATIONS 1st, BEST LAP 5:13.76 RECORD, LONGEST ONCOMING 480ft (853.png). New vs round
    69/73 (race 2 used to stop at the red X rows / a rival that did not swerve): the whole two-race loop now completes.
  Nothing regressed from round 81's initialiser change in what the shots show (HUD, menus, results, effects).
  Not verified: the 5:13.76 "RECORD" on race 2 (same track as race 1's 2:30.28 record?): may be a records-table issue
  or a different track; not compared with the original.

FIX: the takedown award CAwardTracker::Credit 0x1994D0 (was a trap)
- Trace (original): o1 watch on g_frontEndRequest+0x38/+0x40 -> Func_61CF0 0x61DD0 adds the race counters;
  o3 watch on those (0x73B95C..64 = racer0 0x73A1D0 + 0x16D0 + 0xAC..) -> written only by CRacer::Retire 0x18E050's
  `rep movsd` snapshot of CRaceProgress (racer+0x10D0) at the finish; o4 watch on CRaceProgress+0xBC..0xC4
  (0x73B35C..64) -> `inc [eax+0x1194]` at 0x199884 in 0x1994D0. Ours: `?Credit@CAwardTracker@@...` is trap id 12
  (va `?`), so no takedown was ever counted by kind, and its points/boost bookkeeping never ran either (BURNOUT
  POINTS' TAKEDOWN BONUS row was 0 in every round; the original's o2 dump had 150).
- Credit (score.cpp, harness-visible, FUNCTION 0x1994d0): the takedown message (0x93 standard, 0x94..0x9C traffic kind
  by the driver's +0x173, 0x9D racer, signature zones g_takedownZones 0x3A4BC0 (67 x 16 bytes: track id, section
  range from CWorldStream::SectionOfB) and cars g_takedownCars 0x3A4FF0 (8 x 24: region, variant, model id),
  aftertouch 0xA9, the flagB kind from g_slamMessages 0x3A4B38), CScoreCombo::Post, the kind counters racer+0x118C
  (flagB) / +0x1190 (signature, plus the 0x1178 bit) / +0x1194 (standard), the quick (1 s) and long (30 s) chain
  awards (g_takedownChainPoints 0x3F7508), the revenge award (Post(0xA7) expanded in place, as the game does), and
  the points into CRaceProgress +0x4C/+0xAC when the mode's ScoreFlags() & 3.
- Harness: the driver's Credit stand-in is removed; callees/data in the new harness/score/score.credit.cpp.
- WRONG TURN (recorded so nobody repeats it): I first read Func_61CF0's loop `mov esi,0x73b924; sub esi,ecx; lea
  eax,[ecx+0x28]; ... [esi+eax]` as base 0x73B924 (rs+0x17A0); with eax = block+0x28 the base is 0x73B94C =
  rs+0x17C8, which is what src had. Edit reverted (r2 on build/mvp_82b showed garbage rows).

FIX RESULT (r3: build/mvp_82c, run 20261010_195223_b3_mvp_22, 370 s, rc 0, no fault)
- Credit is no longer a trap (traps.csv has no Credit row) and was hit twice: race+19 s a rival (racer 0x673150) took
  down the PLAYER (racer0 0x6698B0 = g_raceState 0x669864 + 0x4C), race+22 s a rival took down a rival. The player
  made no takedown in r3, so the summary rows (req+0x28.. = 0, 0x50, 0x69, 0x226; takedown rows 0/0/0) are consistent
  but STANDARD > 0 is NOT yet shown. Next round: a run where the player scores a takedown (r1's route got 2), and
  compare TAKEDOWN BONUS / STANDARD with the original.

GOAL 2: initialiser audit (build/agent_mvploop82/initaudit.py <link> -> initaudit.txt)
- mvpsizecheck.py with probes (build/agent_mvploop82/size_audit.txt) filled sizeof_cache.json; g_unitX and g_axisPosY
  are 16 in it now. But they were never over-copied: data_init_obj bounds n by the ORIGINAL's next known global too
  (g_unitY at 0x408F20, g_axisNegY at 0x413110), so it copied 16 bytes. The n=48/n=64 came from data_zero_report's
  own sizing (gap to our next public symbol, cap 64), which also listed g_saveLoadResult (int, original value 0 in
  its 4 bytes) as STILL ZERO with n=52. Fixed: the report is bounded by known_sizes() / decor_size like the
  initialisers (tools/mvplink.py). mvp_82b/82c reports: g_unitX n=16, g_axisPosY n=16, no g_saveLoadResult row.
- Audit of the 204 src-defined globals with an original address (both generated initialisers): 1 with no size bound
  (g_pD3DDevice, decorated 3PAXA, gap 4: harmless; pointer decorations are not sized because arrays decorate the same way),
  27 where the gap exceeds sizeof and sizeof now bounds the copy: global, our gap, original gap, sizeof:
  g_2dState8F 4/4/1; g_3F7278 0x34/0x18/4; g_audioDevice 0x3C/0x5EDC/4; g_blendFrom3 0x58/0x2C/4; g_boostRate 0x1C/0x14/0x10;
  g_boundsMin0 0x18/0x30/0x10; g_crashKickScale 0x178/8/4; g_driveNames 0x38/0xC/0xA; g_envSunKeys 0xD4/0xA60/0x6C;
  g_feGlyphUv 0x70/0x90/0x40; g_feMovieFadeB 0x2C74/0xE0/4; g_fe_550E8C 4/0x30B8/1; g_fe_55494A 3/0xA/1;
  g_fe_55496A 4/0x26/1; g_fe_5559A4 2/0x3B6/1; g_fe_56ECD8 0x10/0x80/8; g_fe_56FC40 0x25C/0x60/4;
  g_flareSkyVScale 0x330/0x14/4; g_hudGridLeft 8/0x1C/4; g_onlineRaceEvent 0x648/0x700/8; g_promptIconSize 0x10/0xA8/8;
  g_saveLoadResult 0x34/0x34/4; g_sparkFlags 4/0x24/3; g_sparkKinds 0x1B4/0x238/0xC; g_splineBasis 0xAC/0xC50/0x80;
  g_titleKeySet 4/4/1; g_vehicleSoundLayerMin 0x84/0x28/4.

NEW RULES
- (MVP) A src-declared function with no definition and no symbols.csv address is a silent trap (traps.csv row with an
  empty va, e.g. trap 12 CAwardTracker::Credit): every feature behind it is missing with no fault. When a counter or
  row stays 0, watch the original's writer (--watch) and check whether that function is a trap in ours.
- (reading asm) `mov esi, A; sub esi, ecx; lea eax, [ecx+K]; ... [esi+eax]` addresses A + K, not A.

SPLIT CORRECTIONS: none.
MERGE ITEMS
- score.cpp's local struct CAwardTracker (fields +0/+1/+8) and the data externs at the end of score.cpp (g_takedownPoints
  0x3F746C, g_revengePoints 0x3F7470, g_aftertouchPoints 0x3F7474, g_takedownSlamPoints 0x3F7478, g_takedownChainPoints
  0x3F7508, g_takedownChainWindowA/B 0x3F7410/14, g_slamMessages 0x3A4B38, g_takedownZones 0x3A4BC0, g_takedownCars
  0x3A4FF0) could move to include/score/combo.h. Name clash avoided: score.cpp's B3_MVP block already has
  g_slamPoints[4] at 0x3F7448.
- For the tool owner: tools/mvplink.py data_zero_report bounded by sizeof (report only).

PROPOSED config/symbols.csv ROWS
0x001994D0,CAwardTracker::Credit,func,thiscall ret 0x10,high,mvploop82,takedown award: message kind; kind counters racer+0x118C/0x1190/0x1194; chains; revenge; points into progress +0x4C/+0xAC
0x003F746C,g_takedownPoints,data,int,high,mvploop82,1000: points for a takedown (Credit 0x1994D0)
0x003F7470,g_revengePoints,data,int,high,mvploop82,350: revenge bonus (Credit 0x1994D0)
0x003F7474,g_aftertouchPoints,data,int,high,mvploop82,150: aftertouch takedown (message 0xA9)
0x003F7478,g_takedownSlamPoints,data,int,medium,mvploop82,250: flagB takedown points
0x003F7410,g_takedownChainWindowA,data,float,medium,mvploop82,1.0 s quick-chain window
0x003F7414,g_takedownChainWindowB,data,float,medium,mvploop82,30.0 s long-chain window
0x003F7508,g_takedownChainPoints,data,int[8],medium,mvploop82,chain award points (quick [0..] / long [3..])
0x003A4B38,g_slamMessages,data,u8[5],medium,mvploop82,flagB takedown message by count
0x003A4BC0,g_takedownZones,data,struct[67],medium,mvploop82,signature takedown zones: track id + section range -> message (16 bytes)
0x003A4FF0,g_takedownCars,data,struct[8],medium,mvploop82,signature takedown on traffic models: region/variant/model id -> message (24 bytes)

FILES TOUCHED
- src/score/score.cpp: CAwardTracker fields; CAwardTracker::Credit 0x1994D0 + its data externs (end of file).
- harness/score/score.drv.cpp: the Credit stand-in removed; harness/score/score.credit.cpp (new): Credit's callees/data.
- src/frontend/loadscreen.cpp: edited and reverted (text identical to the start).
- tools/mvplink.py: data_zero_report sized by sizeof (report only).
- build/map/sizeof_cache.json (refreshed by mvpsizecheck probes).
- docs/research/mvp-link.md (Round 82), build/reports/mvp_loop.txt (ROUND 82).
- No M26/M27 file touched (score.cpp is neither).

EMULATOR RUNS (port 1246; build/agent_mvploop82/checkins.txt; no xemu left after any run)
- r1 build/mvp_82 860 s: run 20261010_185435_b3_mvp_22 (full loop).
- o1 ORIGINAL 300 s: 20261010_190955_b3_mvp (watch req+0x38/+0x40/+0x35E).
- o2 ORIGINAL 300 s: 20261010_191755_b3_mvp (break E6F60, req dumps).
- r2 build/mvp_82b 340 s: 20261010_192326_b3_mvp_22 (the reverted experiment).
- o3 ORIGINAL 240 s: 20261010_192950_b3_mvp (watch counters -> Retire snapshot).
- o4 ORIGINAL 200 s: 20261010_193414_b3_mvp (watch CRaceProgress counters -> 0x199884 in Credit).
- r3 build/mvp_82c 370 s: 20261010_195223_b3_mvp_22 (Credit live, no fault).

GALLERY
- build/xemurun/runs/20261010_185435_b3_mvp_22/853.png: "Round 82: race 2 finishes - the two-race loop completes (CONGRATULATIONS, 1st PLACE)"
- build/xemurun/runs/20261010_185435_b3_mvp_22/714.png: "Round 82: race 2 driving, ONCOMING 250, 143 mph"
- build/xemurun/runs/20261010_185435_b3_mvp_22/469.png vs build/xemurun/runs/20261010_070545_b3_mvp/335.png: "TAKEDOWN BREAKDOWN, ours all 0 (before the Credit fix) vs the original STANDARD 1"
- build/xemurun/runs/20261010_185435_b3_mvp_22/377.png: "AUTOSAVE successful"
