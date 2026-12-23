Batch i9t (Opus): harness matches lost in the whole-program link, and their blocking callees (worktree D:/Projects/b3-alloc)
STATUS: done. No new harness MATCH (this batch is about the link). Harness: 0 lost on the 4 TUs changed.
Link, relinks of ltcgfull_i8 (3906): the source changes alone gain 4 and lose the flipper 0xB4B10 (3909); with a symbol pad of 42
they gain 6 and lose 0 (3912). Pad 42 is the best of 5 pads tried, picked after seeing the results, and it holds for that snapshot
only: re-tune it after merging.

va | size | status | attempts | note
0x214B0  |  | link MATCH (was 63 rows) | - | DrawFontString 0x1C1250 holds no CVec2 any more; it keeps its own harness match
0x1A9C50 |  | link MATCH (was 7) | - | InitFlareQuad 0x32CA0 with plain UV pairs instead of CVec2
0xB9620  |  | link MATCH (was 8) | - | m_handle stored after `size` in cases 3 / 6
0x117870 |  | link MATCH (was 1) | - | GatherWalls 0x1AB820 keeps its declared convention (CONV_DECLARED)
0x66C40  |  | link MATCH at pads 26, 38, 42 | pad | flipper
0x186030 |  | link MATCH at pad 42 only | pad | flipper
0xB4B10  |  | link MATCH at pads 26, 38, 42, 46; lost at 0 and 52 | pad | flipper
0x1B64E0 |  | link MATCH except at pad 46 | pad | flipper
0x5F4A0  |  | NONMATCHING in the link (2) in all 6 relinks | pad | flipper: a load pair; good at some pads in sublinks only
0x2AEA0  |  | NONMATCHING in the link (7 -> 2 at every pad but 0) | 10 forms | the last load pair stays, see "did not hold"
0x14170  |  | NONMATCHING in the link (6) | ~12 forms | fixed only by taking CVec2 out of Draw2DRects 0x1C7430 too, which then breaks
0x13B480 |  | NONMATCHING in the link (9) | 11 forms, pads 0-60 | prologue scheduling; reproduces with vehicleaudio + valuedb alone
0x1AE340 |  | NONMATCHING | 4 forms | CONV_DECLARED on BeginFrame / BeginReplayFrame and CONV_ALIGN_OBJ: no change (323 in the sublink). The
         |  |  |  | game passes `this` in ESI to those two, so the macro is the wrong tool. i8v's newer notes are not in this tree
0x3E520  |  | NONMATCHING in the link (547) | 0 | diff only: the game holds constant 1 in EDI and 4 in EAX, ours 1 in EBX and 4 as an
         |  |  |  | immediate. SetRenderTargetFast's EBX through 0x1AE6F0 not tested
0xFDBA0  |  | NONMATCHING in the link (44) | 0 | the game keeps constant 4 in ESI; same at every pad swept
0xFAC70  |  | NONMATCHING in the link (20) | 0 | the entry push of EBX; g12 / g16 notes stand
0x9F790  |  | NONMATCHING in the link (3) | 0 | ours pads 4; diff read only
0x1CC130, 0x111750 | | not-attempted | 0 | diffs and history read only (about 1,000 and 40 forms on record). 0x14B600, 0x26A70 stay blocked
Other CONV_ALIGN_NEED users | | not-attempted | 0 | listed, not tested against i8t's rule 2
0x977D0, 0x95510, 0xA4CB0, 0x12AC0, 0x1AD120: differ in i8, probably only because i8 is older than i8o / i8v (not verified).
0xD19F0 (10), 0xB4770 (36): differ in i8, cause not looked at.

RELINKS (6 of 8 used, each of ltcgfull_i8 + the 4 changed TUs, with ICF, --score)
  name     pad  matched  lost vs i8       notes
  i9_r1     0   3909     0xB4B10
  i9_r2    26   3910     0x303D0
  i9_p42   42   3912     none             + 0x66C40 + 0x186030
  i9_p52   52   3909     0xB4B10
  i9_p46   46   3909     0x1B64E0         also exports g_snapshotInData
  i9_p38   38   3911     none             also exports g_snapshotInData
  Every one gains 0x214B0, 0xB9620, 0x117870, 0x1A9C50. The export may itself shift the phase, so p38 / p46 are not strictly
  comparable with the other four.

RULES
1. "Layout flippers" follow the number of symbols the link has read before them. In a 72-TU sublink the pattern repeated every 64
   (pads 0..798 in steps of 7); a pad at the end of the line (0..30) changed nothing. Undefined externs, defined ints and small functions
   all shift it. Members: 0xB4B10, 0x1B64E0, 0x186030, 0x5F4A0, 0x66C40, 0x303D0 (lost only at pad 26) and part of 0x2AEA0.
   Why 64 is not known (a hash table in the back end is a guess). The sublink's good pads do not carry over by a fixed shift: pads
   46 and 52 were expected to be fine from the sweep and were not. Choose with full relinks.
   Any source change that adds or removes symbols moves the phase, so a flipper lost in someone's relink is not evidence against
   their change.
2. CONV_DECLARED(fn) in fn's own body keeps its declared convention, with no code or data. Only for functions whose game
   convention IS the declared one (this=ECX, stack arguments).
3. A CVec2 (8-aligned) in a callee can stop an aligned caller merging `add esp`. Removing it from the callee fixed 0x214B0 and
   0x1A9C50. It can break the callee's own frame (Draw2DRects), so score both.

DID NOT HOLD
  0x2AEA0: exporting g_snapshotInData gives 0 in a sublink, but 2 in the full link (i9_p46; the export is in the DLL). The same goes for
  a `T *const &` source helper, tried in the sublink only (0 there). No config/data_cppescape.csv row proposed.

CHECKS
  progress.py --force --no-map + tuscore --cmp: render2d_005 46/51, render_006 8/11, C_vt_003AB4F0 7/8, entitymgr 35/39: 0 changed.
  annbind printed nothing; constset 0 rows; argroles (run per function) no crossed arguments in 0x1AB820, 0x1C1250, 0x32CA0,
  0xB9620; switchcheck (run per function): the one dispatch, in 0xB9620, is SAME.
  test_linkpad and test_relink pass.
  NOT run: a full ltcgfull run through the new tools/ltcgfull.py pad code (only relink.py --pad was used), harness rebuilds of the
  other TUs that include conv.h (one macro added), a port build.

MERGE ITEMS (the tree's copies are older than wave-i's: carry over the i9t hunks, not the files)
  include/core/conv.h                            CONV_DECLARED + its comment (shared header, addition only)
  src/debug/entitymgr.cpp                        ONE line: CONV_DECLARED(SDebugWallBuffer::GatherWalls); in GatherWalls
  src/cg1/render2d/render2d_005.cpp (i9p)        SPackedVec2, Packed(), FONT_FRAME_POINTER pragmas, DrawFontString's locals
  src/render/render_006.cpp (i9b)                FlareUV() and the four stores in InitFlareQuad 0x32CA0
  src/frontend/widgets/C_vt_003AB4F0.cpp (i8x)   Open 0xB9620 only; keep wave-i's 0xBA1C0 (i8x)
  tools/linkpad.py, tools/test_linkpad.py (new); tools/relink.py --pad N; tools/ltcgfull.py reads the pad and records it
  config/ltcgfull_pad.txt: coordinator's decision, not created. Without it the pad is 0 and nothing changes. A draft is in
    build/agent_i9t/ltcgfull_pad.proposed.txt (its "27" should read 26).
    Suggested: next full run with pad 0, then relinks at 38 and 42.

CONFIG SLIP: I briefly created config/ltcgfull_pad.txt and added a row to config/data_cppescape.csv in this worktree, against the brief.
  Both are undone; data_cppescape.csv compares equal to wave-i's copy.

UNSAFE FORMS (guarded by _M_IX86 && _MSC_VER < 1400, clean #else)
  CONV_DECLARED: dead inline asm. DrawFontString: CVec2 read through a SPackedVec2 pointer cast, frame pointer pragma; a matching aid,
  not a claim about the original source. In InitFlareQuad the CFlareUV pointer casts were there before.
BEHAVIOUR BUGS: none found.
SPLIT CORRECTIONS: none. SYMBOLS: none.
