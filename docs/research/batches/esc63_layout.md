esc63_layout: final-link layout steps 2 (RW/EA/XHV as libraries) and 5 (LNK4037 order entries)
Docs: docs/research/final-link.md section "esc63 library order and /ORDER coverage".

All runs: one object snapshot build/agent_esc63/objroot (the 8 step-5 TUs recompiled for run E),
--data-at-orig --data-redirect.

run                          change                                         ident  m-eq  differs  not-emit  LNK4037  out-of-order
A build/finallink_esc63a     baseline                                       804    944   2454     44        39       26
B build/finallink_esc63b     blob end-label fix (FinalBlobs.region_of)      806    944   2457     39        35       26
C build/finallink_esc63c     B + --blob-libs, references via aliases        806    944   2457     39        35       25
D build/finallink_esc63d     C + direct library names (Blobs.rename)        (tail check only: xvoice now between EA and XHV)
E build/finallink_esc63e     D + b3rw2 before b3rw + 20 statics external    809    941   2457     39        15       5
F build/finallink_esc63f     default layout (no flags), E's objects         links; LNK4037 15

First differing .text byte: 0x11031 (??0CLoadQueue@@QAE@XZ, harness differs) in every run.
Masked-equal functions with every code operand at the original address (new finaldiff line): A 2, E 2
(E: 94 without code operands, 845 with some moved; 3 with every code AND data operand at the original).
Code operands cannot be right while the game code drifts from 0x11031. Masked-equal with every data operand at the
original: A 425/427 -> E 425.
Harness MATCH x identical: A 800 -> E 805.

Sections (E vs original, dvsize): .text +0x810, XMV +0x88, DSOUND -0x2C (A -0x38), WMADEC 0, XONLINE +0xFC,
XNET -0x120, D3D -0x288 (A -0x2A8), XGRPH -0x80, XPP -0x554 (A -0x558), XON_RD +0x50, .XTLID -0x28.
XDK section sizes follow which members are pulled, not library order.

.text tail, E: xgraphicsltcg, trap stubs (269), xapilib, dsound, xboxkrnl, b3rw (0x1C3120 = 0x1D7040 - 0x13F20),
xonlines, b3ea (same delta -0x13F20), xvoice, b3xhv (delta -0xABF0), libcmt, xvoice, libcmt, xapilib, b3rw2, libcmt,
d3d8ltcg, xcu_init. Original: xgraphicsltcg, xapilib, dsound, xboxkrnl, RW, xonlines, EA, xvoice part 1, XHV,
libcmt, libc, libcmt, xapilib, xboxkrnl stubs, RW2, xvoice part 2, libcmt.

WHAT CHANGED
1. FinalBlobs.region_of (finallink): a game function start is never treated as the end label of the blob before it.
   The DIR32 end_ok rule bound vtable slots 0x159A80/0x18CA70 (and refs to 0x1653A0, 0x165EF0) to the end of blobs
   g_159750/g_18c940/...; the src definitions lost their references and /OPT:REF dropped them. +5 emitted (0x159A80,
   0x1653A0, 0x165EF0, 0x17E150, 0x18CA70), LNK4037 39 -> 35.
2. finallink --blob-libs: BLOB_LIBS packs code_<va>.obj blobs into b3rw.lib, b3ea.lib, b3xhv.lib, b3rw2.lib
   (tools/xdk.py lib) and inserts them into the library list: xapilib, xmv, dsound, xboxkrnl, b3rw2, b3rw, xonlines,
   b3ea, xvoice, b3xhv, libcmt, libcpmt, libc, d3d8ltcg, xgraphicsltcg.
   Linker facts:
   - a library member reached only through /ALTERNATENAME is pulled one sweep late (run C: xvoice after libcmt). With
     --blob-libs the blobs reference library functions/data by the library name (mvplink.Blobs.build reads an
     optional self.rename; finallink sets it from the libhits/lib-data aliases; the MVP never sets it).
   - RW 0x24D5A0-0x24DAD2 is referenced only by RW 0x1ED1EA..0x20E356; the original pulled it in the second sweep
     (after xapilib cancelio/muldiv/process), so it sat in an RW library listed before the referencing one. b3rw2
     before b3rw reproduces that position.
3. finaldiff: "masked-equal by code operands" line + masked_equal_code in finaldiff.json (absolute targets: REL32
   sites compared as targets, so a moved function with right callees counts as right).
4. Step 5: 20 static functions made external (code unchanged; harness counts per TU unchanged, progress.py --force):
   filedevice.cpp DvdFOpen/Close/Read/Write/Gets/Puts/Eof/Seek/Flush/Exist/Tell + FindDevice; online_007.cpp
   BuddyMsgCallback/BuddyAdminMessage/BuddyStateCallback/BuddyKickCallback; cameratuning.cpp SmoothTangents;
   camera_006.cpp EvaluateCurve; string_001.cpp CopyToNextArg; C_vt_003ABE24.cpp ShowPromptBar; net_015.cpp
   ComparePlayerIds; net_016.cpp CountPlayer.
   Per-TU harness MATCH counts before -> after: camera_006 3/3, cameratuning 20/42, filedevice 34/38,
   online_007 12/12, string_001 5/8, C_vt_003ABE24 2/3, net_015 2/2, net_016 2/2 (all unchanged).
   (A first try lost 4 MATCHes: a trailing comment "// ... (LNK4037)" on the definition line made the FUNCTION
   symbol hint "?LNK4037@@"/"?/ORDER@@"; the hint reads to the line's last '('. Comment reworded; rule in RULES.md.)

LNK4037: 39 (A) -> 15 (E). The 15 left are not emitted at all: every caller is src and inlines them; the original
calls them out of line. 0x2D4B0 Restart@CSeries (caller 0x6B920; also a trap ?Restart@CSeriesNextView), 0x32DC0
SetupFlareA (0x188EE0..0x189150), 0x458C0 DivideInPlace (0x459C0), 0xA9590 COnlineScreen3ABE74::Activate (0x6F0E0),
0xA9A90 OnlineAddGame (0xA99F0), 0xAAD00 OnlineInitTable (0xA9590), 0xF96A0 DrawFeQuadIcon92 (0xBA1C0), 0x10AAD0
SetupPairFromBody (0x109EA0), 0x120880/0x120990/0x120AA0 DampRowVelocity1/2, FixSideVelocity (0x120F30), 0x16C370
FreeSpaceAt / 0x16C390 CoverValueAt (0x16C4B0), 0x1A9C40 SVehicleFlags::Func_1A9C40 (24 callers), 0x1C15A0
CFeNode::AddChildAt (0x4BFC0, 0x4E100). Batch work: make the callers call them (they are source/inlining issues).
Out of order (5): NullFunction 0x20CD0 and V14@CGameMode 0x24B90 are ICF-folded with unordered identical functions
(the original folds as well); GetVehicleIcon 0xF9170, FindVehicleIndex 0x157720, GetLapProgress 0x194400 not examined.

WHAT BLOCKS THE NEXT STEP
- The game code: first difference 0x11031, game code 0x13F20 shorter than the original (causes 1/3). Until it is
  placed, no code operand can be at its original address and the library tail cannot land at the original VAs.
- Trap stubs (269) sit between xgraphicsltcg and xapilib; the real build has none (name unification, cause 9).
- xvoice part 2 (0x24DAD2-0x257470) is pulled in the first sweep because the .rdata blob holds xvoice's own vtables
  and references their methods from the start. Fix: leave xvoice-owned data out of the data blob (let xvoice.lib
  supply it), i.e. split the data blob around library data, which needs the libmatch data hits for xvoice.
- RW, EA, XHV stay single big members; the original RW was several libraries (see 2.). Only the RW2 split is
  modelled.

CHECKS
- default finallink layout links (F); mvplink.py --out build/mvp_esc63: 0 unresolved, 217 traps (about 220 before);
  relocs.py && delink.py: build/phase3/delink/default.final.xbe sha1 2b25b18c759f72386917b711291cf2fb79da5d5c
  (equal to the target).

RULES (added to docs/RULES.md)
- No '(' in a trailing comment on an annotated definition line (FUNCTION symbol hint).
- Annotated functions are not static (the final link's /ORDER can't name statics).

FILES CHANGED
tools/finallink.py
tools/finaldiff.py
tools/mvplink.py
src/cg1/fs/filedevice.cpp
src/cg1/online/online_007.cpp
src/camera/cameratuning.cpp
src/camera/camera_006.cpp
src/cg1/string/string_001.cpp
src/frontend/screens/C_vt_003ABE24.cpp
src/net/net_015.cpp
src/net/net_016.cpp
docs/research/final-link.md
docs/RULES.md

symbols.csv rows: none.
