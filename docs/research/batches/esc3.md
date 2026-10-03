esc3 (Opus escalation): XMM register of float parameters under VC 7.1 /GL + /LTCG
==================================================================================

RESULT TABLE
va         | size  | status                    | attempts | note
0x000F1F90 | 0x29  | MATCH                     | 1        | RefreshItem stand-in now takes width=XMM5 (XmmBusy5)
0x000F1FC0 | 0x4f  | NONMATCHING               | 6        | XMM5 fixed; remaining: game pushes EDI at entry (before first branch), ours inside `if (!a)`
0x0007A1C0 | 0x2e1 | NONMATCHING               | 1        | XMM5 fixed via shared SS_F1160 stand-in; remaining: Accept/0x3E exit blocks layout (unchanged)
0x001B0C00 | 0x78  | MATCH                     | 3        | ClipPolyAxis stand-in lo/hi=XMM6/XMM7 (XmmBusy6) + three `if (n < 3) return 0;` (block order)
0x001899D0 | 0xb2  | MATCH                     | 3        | BlendEnvSun stand-in t=XMM3 (XmmBusy3); param order from/to; `from = 2; to = 1;` in the else branch
0x00189940 | 0x8c  | MATCH                     | 3        | same stand-in; entry computed first; CgsID read directly in the GetRegion call
0x0015A710 | 0x78  | MATCH                     | 4        | 0x159C90 Solve really takes basis=EAX (this->m_look), dir=ECX, f=XMM1 (XmmBusy1); declared Solve(basis, out, dir, f, g)
0x000EDA80 | 0x6e  | NONMATCHING               | 4        | xmm6 load of `unused` now matches (0xEDAF0's float declared before a9/a10 -> XMM6); remaining: dead push ecx/pop ecx alignment pad
counts: 5 new MATCH / 8 attempted / 8 assigned-or-picked (the XMM-only cases from `grep NONMATCHING | grep -i xmm`)

THE RULE (written as R8 in docs/research/ltcg-conventions.md, one line in docs/RULES.md)
- No XMM register is callee-saved, but LTCG callers know each direct callee's exact XMM clobber set
  (R6 holds for XMM). A float param arrives in the register the callee's own allocator gives it:
  * live across a direct call -> lowest XMM the callee (transitively) leaves alone
    (L2 writes XMM0 -> XMM1; L5 writes XMM0-5 -> XMM6; asm clobbers count) [e36, e37];
  * several floats live across it -> XMMn, XMMn+1 in FIRST-USE order (not declaration) [e36 S5b, e37 T6/T6r];
  * in a leaf: after the other live floats (0x189C40 t=XMM3, 0x159C90 f=XMM1, 0x1632E0 XMM3);
  * forwarded untouched to a callee reading XMMn -> arrives in XMMn (0xEDAF0 -> 0x1C2790 XMM6) [e40];
  * stays on the stack if used once after a call (R2) or if 8+ stack dwords precede it in the
    declaration (F7 XMM6 / F8 stack; ints: L9 reg / L10 stack; a float declared first is fine) [e38];
  * an `inline __declspec(noinline)` (COMDAT) callee called out of line is treated as clobbering
    EAX/ECX/EDX/all XMM by its callers, even though ICF folds it with static copies [e39];
  * live inline asm in a function sends its params to the stack; dead `if (0)` asm doesn't [e41].
- The "two unused leading floats" trick (p5_cg1) is not the mechanism: unused leading floats vanish (x01 F4 -> XMM0);
  that wrapper got XMM2 because it forwarded the float to a callee reading XMM2.

STAND-IN RECIPE (harness/common/xmmparam.h, new)
  void Stand(float w) { g_a = w; XmmBusy<n>(); g_b = w; ...; g_fp(); }   // w = XMMn
  XmmBusy1..7 are `static __declspec(noinline)` helpers clobbering exactly XMM0..XMMn-1 via inline asm
  (int registers untouched, so EAX/ECX params survive). Not `inline` (COMDAT hides clobbers), no asm
  in the stand-in itself.

NEW MATCHING RULES (also in ltcg-matching.md "XMM parameter registers and side findings (esc3)")
- Three `if (n < 3) return 0;` (last one folds to setl/dec/and) lays the first return-0 block right after the first test (0x1B0C00).
- A CgsID (__int64) read directly as a call argument loads the high word first; via a named local the low word first (0x189940).
- Argument set-up order reveals declaration order when registers already match (0x15A710 Solve(basis,out,dir,f,g); 0x189C40 from=ECX declared before to=EAX).

TOOLS
- tools/convprobe.py: a direct in-image call now adds only the callee's real XMM clobbers (GPRs unchanged),
  so floats forwarded across calls are reported (`xmm6(fwd 0x1c2790)`). Game-wide diff vs the old analysis:
  14 functions gain an XMM input (0x1BA00, 0x1BAF0 xmm0; 0xE41A0, 0xE4340, 0xE46D0, 0xEDC70, 0x1C1B20,
  0x1C1BF0, 0x1C1C50, 0x1C4EE0, 0x1C4F40 xmm2; 0xEDAF0 xmm6; 0xF1160 xmm5; 0x105FC0 xmm1); no GPR/ret change.
- tools/ctxpack.py: new `xmm_hint`: callee lines print "float params in XMMn; stand-in recipe XmmBusy<n>..."
  (with "forwarded untouched to 0x..." where applicable); the target's own section gets "- **xmm**: ..." .

FILES CHANGED
- harness/common/xmmparam.h (new); research/phase4/conventions/e36-e41 (experiments, run with run.py)
- harness/frontend/widgets/C_vt_003AB558.drv.cpp (RefreshItem), harness/frontend/screens/screen_standins.h (SS_F1160 + include)
- harness/cg1/math/math_001.drv.cpp (ClipPolyAxis), src/cg1/math/math_001.cpp (0x1B0C00)
- include/world/envlight.h (BlendEnvSun(from, to, t, entry)), harness/world/environment.drv.cpp, src/world/environment.cpp (0x1899D0, 0x189940)
- include/camera/C_vt_003A93D0.h (Solve(basis, out, dir, f, g)), harness/camera/C_vt_003A93D0.drv.cpp, src/camera/C_vt_003A93D0.cpp
- include/frontend/widgetmgr.h (Func_EDAF0: a8 moved before a9/a10), harness/frontend/widgets/widgets_010.textpos.cpp, src/frontend/widgets/widgets_010.cpp
- src/frontend/widgets/C_vt_003AB558.cpp, src/frontend/screens/C_vt_003ABE2C.cpp (annotations)
- docs/research/ltcg-conventions.md (R8, experiments index), docs/research/ltcg-matching.md, docs/RULES.md

MERGE ITEMS FOR HEADER OWNERS
- include/frontend/widgetmgr.h: Func_EDAF0 parameter order changed to (mode, text, textPos, textPivot, height, a8, a9, a10).
  NOTE: widgetmgr.h was being edited by another agent during this task (the file was briefly write-locked);
  my edit is a targeted replacement of the Func_EDAF0 declaration only.
- include/world/envlight.h: BlendEnvSun(const float *from /*ECX*/, const float *to /*EAX*/, float t /*XMM3*/, CEnvEntry *entry /*ESI*/).
- include/camera/C_vt_003A93D0.h: Solve(const CMatrix *basis /*EAX*/, CVec4 *out, const CVec4 *dir /*ECX*/, float f /*XMM1*/, float g).
- symbols.csv existing rows to update: 0x00189C40 convention -> "from=ECX to=EAX entry=ESI t=XMM3";
  0x000EDAF0 -> add "a8=xmm6 (forwarded to 0x1C2790)"; 0x00189940/0x001899D0/0x0015A710/0x001B0C00/0x000F1F90 now harness MATCH.

SPLIT CORRECTIONS
- none.

OPEN
- 0xF1FC0: push edi at entry vs shrink-wrapped; tried i at top / initialised outside the if, while loop, unsigned short i, re-derived m_data in the loop, ternary clamp, 0 > x, zero local, early return.
- 0xEDA80: dead push ecx/pop ecx pad (alignment mode); two CVec4-aligned driver callers and a CVec2 local in the 0xEDAF0 stand-in didn't produce it.

PROPOSED config/symbols.csv ROWS
0x00159C90,Solve,func,"basis=eax dir=ecx f=xmm1 out,g=stack caller-pop",likely,esc3,"camera/C_vt_003A93D0; (sin f, g, cos f)*dir.w through basis rows 0-2 with dir as origin, into *out; placeholder name"

NO-LOSS CHECK
- full `progress.py --json` before (build/esc3_before.json: 1439 matched) and after (build/esc3_after.json: 1500 matched;
  the difference includes other batches running concurrently). Per-function comparison: 0 MATCH lost; my 5 gains
  0x0015a710, 0x001b0c00, 0x000f1f90, 0x001899d0, 0x00189940 present. No TU error changes.

PROCESS NOTES
- My Python edits briefly rewrote the touched files with CRLF line endings (Windows text mode); all were converted
  back to LF (byte check: 0 CR in each) and the six affected TUs re-run with the same counts.
- I ran one read-only `git diff --stat` by mistake (no other git use).
