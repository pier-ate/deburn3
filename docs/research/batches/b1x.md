b1x (Opus): behaviour of the open functions (worktree wave-i, nothing committed). STATUS: finished, with the gaps listed under NOT PROVEN.

FIXED FUNCTIONS (real behaviour differences): 1
0x118410 UpdatePlayerControls (src/vehicle/playercarrumble.cpp), 116 -> 114 in the harness it was edited in; 238 in c1x's repaired harness (c1x's
  114 -> 238 row already includes this fix, whole-program link 228). Aftertouch: steering the wrecked car in slow motion also turns its body.
  The game turns its matrix by this frame's step only (XMM0 = the clamped step at the call 0x118D76; the sum with m_3A78 goes to [esp+40h],
  is tested against 17 degrees at 0x118D5F and stored at 0x118DF5). Ours turned by the whole accumulated angle every frame.
  What a player notices: while steering the wreck its body turned much too fast (up to 17 degrees per frame instead of at most 1.2).
  Proof: trial 30, XMM0 at that call: game -0.177304968, ours -0.99930501. After the fix SAME, 100% covered, 3033 trials, and again (1688) on
  c1x's harness. Not seen in the running game: only the emulated comparison.

va | size | status | attempts | note
0x118410 | 0x9F6 | NONMATCHING, behaviour fixed | 1 build | 116 -> 114 (238 on the new harness)

PART 1: 0x16D420: no difference in the source; a mistake of difftest.
 First value that differs: the vectors b and c behind the two calls to CRoadSeg::Point 0x174740 (0x16E006, 0x16E013). In random memory
 Point often faults, difftest then stubs it, and the stub wrote nothing to the caller's out-vector: b and c kept what the stack held, which is
 another leftover in each frame layout. E0 / E1 are built from b and c, so the channel count moved by one or two.
 Now 0 differences: harness 907 trials, 99% covered (was 67%); seed 5 301 trials; whole-program link ltcgfull_i19 291 trials (90%).

PART 2: difftest over the open functions. SAME = no difference in N trials, % = the game's instructions reached.
 With a pinned start state and / or the repaired tool, all SAME:
  0x118410 100% 3033 (after the fix) | 0x175B10 100% 5952 | 0x19D400 100% 4435 | 0x1B2F90 100% 5905 | 0xB0AC0 100% 191 | 0x2EF90 100% 4443
  0x1C8510 100% 1414 | 0x1AFC90 99% 5928 | 0x1AF980 99% 5939 | 0x178E10 99% 5906 | 0x12C860 99% 5918 | 0x1AB820 99% 1010 | 0xEFF90 99% 310
  0x2A720 99% 1690 (link i19) | 0x16EC70 98% 2682 | 0x5F0A0 97% 1715 | 0x1A20F0 97% 1617 | 0x90FC0 97% 355 | 0xDDCF0 96% 466
  0x18F060 95% 4987 | 0x1C1060 95% 53 | 0x73CE0 94% 354 | 0x1F450 94% 286 | 0xBBB90 93% 896 | 0x9BF20 92% 565 | 0x176AF0 92% 886
  0x123FD0 91% 1632 | 0xCA8F0 91% | 0x15F10 86% 560 | 0xDB4E0 86% 1004
 The open functions not named in this report were SAME at 80% or more in the first run (build/agent_b1x/dt1.log).

 DIFF rows, all explained as not real:
  0xEFF90   tool: g_feFade is declared too small in the harness, its second element was read as an unknown symbol. Fixed in the tool.
  0x26C20   tool: a made-up callback pointed into the middle of code. Fixed in the tool; SAME (88% covered before, 50% in the short re-run).
  0x15F10   tool: a wild write destroyed a call trap. Fixed in the tool (also the reason for many "Invalid memory fetch" skips).
  0x2A720   harness: one trial of 1412 follows a null object inside a callee (0x1935F0 and 0x1B3A0 swap places); the link run is SAME.
  0x115130  94%, 1 trial of 248: only the unused w component of a contact vector at +0x12C; at the calls to 0x106500 x, y, z are equal.
  0x16D420, 0xF31E0  SOFT: only the unset part of out-vectors.
  0xCF2E0   bool arguments: junk above AL, and bool members that hold values other than 0 / 1 in made-up memory (92%, 5962 trials).
  0xE84E0   harness: the stand-ins of 0x141FF0 and 0x1421A0 are folded into one (both at 0x1000C470 in the map). The source calls the right one
            (0x141FF0 at 0xE86F2 and 0xE878D). Otherwise SAME, 95-97%.
  0xB53F0   harness: Draw2DStrip 0x1C7C90 is UNRESOLVED there (call 0x10000000), also with c1x's widgets_001.r2d6.cpp. Our arguments are right:
            colour, origin, corners, 4, as 0xB5664..0xB5681 passes them. Merge item below.
  0xB1EA0   harness: a stand-in carries another name than the game's callee 0x21AC60; SAME 95% on the link.
  0x8BFF0   harness: an unknown function pointer; SAME 96% on the link.
  0xD8530   on the link only: probably the row table 0x39F978 / 0x39F990, whose address in the link the tool does not know (not checked
            further); SAME 80% in the harness (4 trials).
  0x11C7C0, 0xF31E0  last-bit float differences: 0x11C7C0 known (m25p; the form with the game's bits scores 757); 0xF31E0 the angles at
            0xF3422 and 0xF3472 differ in the last bits in 10 of 88 trials; far below anything visible. Left alone.
  Link i19 only, seen with the OLD tool and not run again there: 0xBCBA0, 0xEDDC0, 0x11D460 (last bits), 0x4B4D0. All four SAME in the harness
            at 96% or more, so a wrong address in that link's map is likely, not shown.

 NOT PROVEN (no difference seen, but little reached; for a later batch):
  0x5CA10   nothing compared: a trial makes more than 40000 calls and had not ended after 10 minutes; needs a way to run one grid row.
  0x1C340   12% covered, 15 trials: its loops do not end in made-up tables; needs a real vehicle database image.
  0xD6D20   49%, 3 trials (text and front-end lists of real shape needed)
  0x4A740   32%, 7 trials | 0x34130 48%, 11 trials; 29%, 116 (the ribbon's drawing half from 0x3478C on needs a real view)
  0x58F80   9%, 13 trials | 0xD8530 80%, 4 trials | 0x4B4D0 96%, 6 trials
  0x1A3470  60%, 653 | 0x25CC0 71%, 5753 | 0x1BB6B0 71%, 1677 (rest 0x1BB840-0x1BB8F5) | 0xF31E0 82%, 4 trials (50% with 73)

PART 3: the static checks over the open functions
  fieldcheck --args, --codeargs, constset --tunables: 0 rows. argroles: 0 rows over 19,701 call sites.
  fieldcheck, 5 functions: 0x32020 and 0xCE2B0 (both SAME 99%) and 0xF31E0: the diff paired two constant loads that stand in another
   order; 0xF9CE0: stores of g_feBoxPts / g_feBoxRect in another order (SAME 100%); 0x48C00: g_breakerRandScale 0x54F46C lies behind g_bf4A0
   in our harness link and is printed as g_bf4A0+8 (the source names the right one; SAME 99%). The --absset row of 0x48C00 is the same thing,
   that of 0x118410 (g_k3A55F8 +0x54) the same kind of naming.
  datacheck: rows of open functions are 0x32020, 0xCE2B0, 0xF31E0 (as above), 0x2A720 +0xF7 (paired with another load) and orders only
   (0x33130, 0x4B4D0, 0xF9CE0, 0x2A720, 0xCA8F0, 0xEFF90, 0xCF2E0, 0x5B670). Seen in passing in MATCHes: 0x48760 and 0x4C390 as 0x48C00; 0x1121F0:
   the function's own statics 0x754B88 / 0x754B8C, printed as g_40ADF0+0x10 / +0x14.
  constset: 0x33130 / 0x34130 0.53125: the constant is in both sources (render_006.cpp:504, render_007.cpp:237).
  switchcheck: 0x1BDE00 CASES 1 / 2: known (same behaviour, note in the source). 0xC8F10 ARMS?: default arms only, same case groups.
  No fix needed from Part 3.

tools/difftest.py (hunks marked b1x)
  - a stubbed callee fills the caller's locals that the game's callee would write (outs, stub_outs)
  - element behind a stand-in that is declared too small: address = earlier symbol + distance
  - made-up callbacks inside the code that are no function start count as unknown; call traps are put back after a wild write
  - a register the game only hands on to a callee no longer makes a function UNSUPPORTED
  - a zero global that is used as a base is learnt as a pointer
  - new pins: ret:0xADDR=.. (callee stubbed, returns this), ret:indirect=.., out:0xADDR:+4:0x60=.. (what the stub stores behind an argument)
  Stack pins count in DECIMAL: stk4, stk8, stk12, stk16. All start states are in build/agent_b1x/pins.txt (prun.py runs them by name).

NEW RULE
  SAME below about 90% covered proves nothing about the rest: 0x118410 was SAME at 54% while the wrong angle sat behind a member test (m_1540).
  Read the "not run" ranges first and pin that member.

MERGE ITEMS (neither measured)
  - widgets_001 harness (c1x / m31w): link the real Draw2DStrip 0x1C7C90 (the source names it through `#define DrawFeSolidQuad Draw2DStrip`); it is
    unresolved in the build with harness/frontend/widgets/widgets_001.r2d6.cpp. 0xB53F0's score may change.
  - harness/frontend/widgets/C_vt_003AB500.stubs.cpp lines 63 and 199: two bodies that fold into one; give each its own constant or sink.

CHECKS: progress.py vehicle/playercarrumble.cpp builds; tuscore against the first baseline: 0 lost (0x118410 and 0x123FD0 are higher only because of
 c1x's harness repair, committed meanwhile); gate.py b1x 0 errors, 0 warnings; argroles, switchcheck, fieldcheck clean for the TU; annbind no row;
 tools/test_difftest.py OK (SAME on 5 MATCH functions, 4 injected errors caught). No new MATCH, so no relink and no xcuvals run.
 widgets_001 was rebuilt once with progress.py --force (its harness build was older than c1x's change).

FILES CHANGED: src/vehicle/playercarrumble.cpp, tools/difftest.py
SPLIT CORRECTIONS: none. SYMBOLS ROWS: none.
