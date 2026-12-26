p6x: the functions that match in ltcgfull but not in tools/finallink.py's link; then library members (2026-12-26)
Full text: docs/research/final-link.md "p6x". All 14 assigned functions repaired in the link; no file under src/, include/ or harness/ changed.

va       | before (p6a) | after (p6f / p6h) | cause
0x33130  | differs      | matches | 1  /ENTRY option
0x33740  | differs      | matches | 2  exports ignored under /SUBSYSTEM:XBOX
0x3C390  | differs      | matches | 1
0x3D500  | differs      | matches | 1
0x3D620  | differs      | matches | 1
0x3D890  | differs      | matches | 1
0x42BC0  | differs      | matches | 2
0x1891F0 | differs      | matches | 2
0x151D0  | differs      | matches | 1
0x1C9200 | differs      | matches | 1
0x1C92C0 | differs      | matches | 1
0x10FC30 0x11A7B0 0x11A7E0 | not emitted | emitted, match | 1
0x113960 0x11ECF0 0x11FFA0 (their callers) | differ | match | 1
"matches" = finaldiff.py's identical or masked-equal.

TOTALS on ltcgfull_i30: equal bytes / equal but for addresses / differ / not emitted
  before p6a                1725 / 2505 / 17 / 10
  after  p6f                1786 / 2461 /  3 /  7    at the original address 666
  p6h, --fill-missing       3006 / 1241 /  3 /  7    at the original address 4149
  p6h is a measuring aid (int3 bytes where the 7 missing functions belong), not a better link.
  p6a used b3-alloc's older finaldata.py, so its equal-byte count is not exactly comparable.
  p2f (snapshot p2x) was 1727 / 2499 / 21 / 10.
Still differ: 0x5CA10 (o1x matched it after this snapshot), 0xF31E0 (tie), 0xA59A0 (0x56ED58 and 0x405660 one object in ours).
Not emitted: 0x43EC0 0xA66A0 0x16C370 0x16C390 (p5x), 0xFC3D0 0x1A9930 0x1A99F0 (constructors for start-up code).

ITEM 3, libraries
  XMV size exact (was +0x88): /OPT:ICF written out also folds equal read-only data.
  D3D: 89 of 89 located functions at one shift (mphal.obj after shadersnapshot.obj, 4 SetTextureState_* names kept stdcall); -0x28 left, data.
  XPP size exact (was -0x554): localtalker.obj of XVOICE QFE 4 calls hawk2.obj code; our XDK has QFE 1 of XVOICE / XONLINES, the XBE QFE 4 / 7.
    Those parts cannot come from our .lib files. XPP's order is still wrong (29 runs, xapilib members).
  XONLINE / XNET section order fixed. WMADEC and XGRPH sizes exact.
  Not looked into: DSOUND (75 runs), XONLINE +0xFC, XNET -0x118, library part of .text (194 runs).

FILES CHANGED
  tools/finallink.py   no /ENTRY; stand-ins' data exports; LIBRARY_REFS; LIBRARY_SECTIONS; mphal order; /OPT:ICF; init-cut automatic;
                       traps in .text$yb; new option --fill-missing
  tools/mvplink.py     the /ENTRY option moved into the list ENTRY (same command line for the MVP link)
  docs/research/final-link.md (section p6x, p2x's two "cause open" rows), docs/RULES.md (one line)
  config/symbols.csv: no rows proposed.

MERGE ITEMS
  1. tools/nativerefs.py -> config/ltcgfull_native_refs.txt: the 4 names _D3DDevice_SetTextureState_{TexCoordIndex@8,BumpEnv@12,BorderColor@8,
     ColorKeyColor@8} (0x3553F0 0x355500 0x355570 0x3555C0), so that ltcgfull keeps their stdcall too. New baseline.
  2. config/ltcgfull_lib_members.txt: mphal.obj after shadersnapshot.obj. Member order decides conventions (f41d): relink first.
  3. 0x75DB70 must become one object (g_2dBoundTexture, g_rwBoundTexture in shadow.cpp:21, g_rwXbStageTexture[0]). Tried in twod.h + render_006.cpp:
     +0xF31E0, -0x303D0 (2) -0x33740 (126) -0x5C380 (6) -0x5F4A0 (2) -0xF2570 (24). Reverted.
  4. Four functions we emit and the game does not, unexplained: CUVRect::CUVRect (C_vt_003AB368), GetQuatOf (carstats), RunHitStep (physics_002),
     CallFixupLoadedModel (vehiclemodel).
  5. ltcgfull / relink must stay DLL links without /SUBSYSTEM:XBOX (605 functions lost otherwise).

CHECKS
  Done: py_compile of both tools; gate.py p6x 0 errors, 0 warnings (before the last text edits); finallink + finaldiff p6f and p6h.
  p6f ran before the --fill-missing, .text$yb and help-text edits; p6h ran with them except the help text. The current tool without --fill-missing was not run.
  Not done: an MVP link (mvplink.py changed), finallink.py without --snapshot, a link of the newest sources. No harness run: no source changed.
  Inferred, not observed: that /ENTRY makes the linker drop unreachable functions before code generation.
  Nothing here is a SHA-1 proof.

LEFT ON DISK: D:/Projects/b3-alloc/build/finallink_p6f and finallink_p6h (after); all other p6x links deleted, including p6a (its log is build/agent_p6x/p6a.log).
