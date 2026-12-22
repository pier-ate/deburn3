h3s (Opus): ptrescape.py sees CONV_* pins; sweep of stand-ins that pin a pointer parameter. DONE.
4 new harness MATCHes, 0 lost, 8 other functions better, none worse.

OFF LIMITS (added by the coordinator during the run): src/profile/profile_001.cpp, harness/profile/profile_001.*
(batch h4l); then src/physics/*, src/score/*, src/vehicle/C_vt_003B1108.cpp and their harness files (batch h4e). None of
them changed by this batch; the leads for h4e are in build/agent_h3s/leads_physics_score.txt. No profile_001 leads.

TOOLS
- tools/ptrescape.py: new status PINNED-OURS (our callee, or one it forwards the pointer to, has CONV_STACK / STACK_ASM /
  EXPOSE on a pointer or reference parameter, or CONV_STACK_THIS). New columns our_body (file:line), pins, real_body
  (MATCH + TU, `(linked)`, NM); caller scores are computed from the last builds, not read from the old scores.tsv. A
  filtered run writes ptrescape_part.tsv, so it no longer replaces the tree-wide list (another agent's --tu run had done
  that during this batch). ~65 s, no compile. Tree now: ESCAPES-OURS 54, PINNED-OURS 111, KEPT-BY-GAME 6, SAME 556.
- tools/pinprune.py (new): tests each listed body in a scratch overlay of the TU: `drop` all its pointer pins, `single`
  pin by pin, `export` (pins dropped + /EXPORT, so the declared convention stays), `real` (the src/ body's text). Scores
  the whole TU per variant; ~2-3 s each; appends to build/reports/pinprune.tsv.
- tools/test_ptrescape.py (new): 8 tests for both, pass.

va       | size | status | attempts | note
0xDE220  | -    | MATCH (33 -> 0) | 3  | C_vt_003AB4D0: harness only, SetImage's stand-in pinned uv0 (src has no such pin)
0x156D50 | -    | MATCH (8 -> 0)  | 16 | assets_004: CText3D::Draw 0x141D0 (src/app/app_002.cpp) pinned `view`
0x156F20 | 623  | MATCH (29 -> 0) | 20 | assets_005: the same pin (29 -> 12), then the zero vector written inside the loop
0xD5180  | 2356 | MATCH (42 -> 0) | 27 | C_vt_003AB5D0: colour pin (33), locals colour/size/pivot/pos (2), two undefined
                                        harness globals given storage (0). NEEDS MERGE ITEM 1 to hold outside the harness
0x1772A0 | -    | NONMATCHING (105 -> 13) | ~95 | AILaneStep: details in the annotation
0x170B30 | 1483 | NONMATCHING (231 -> 177) | 5 | pins of Right0 / Right1 / KeyLookupSeg; source not worked on

STAND-INS / PINS CHANGED (tuscore before -> after, whole TU compared, 0 lost everywhere)
callee | where | what | effect
0x1C19A0 SetImage | harness/frontend/widgets/fe_setimage.h | uv0 / colour pins can be switched off per TU | C_vt_003AB4D0:
         0xDE220 33 -> 0, 0xDF960 306 -> 301; C_vt_003AB5D0: 0xD5180 42 -> 33
0x141D0 CText3D::Draw | src/app/app_002.cpp + its driver | only the pin on the unused `font` left | 0x156D50, 0x156F20
0x174610 / 0x174680 Right0 / Right1 | src/ai/ai_016.cpp, harness/ai/C_vt_003B1204.road.cpp | pins gone (both together) and
0x1756E0 KeyLookupSeg | road.cpp | pins gone (PIN_FUNC already fixes its convention) | 0x170B30 231 -> 177
0x174740 CRoadSeg::Point | src/ai/ai_016.cpp | pin on out gone | 0x1772A0 105 -> 84
0xF68E0 SetText | harness C_vt_003AB5C0.drv.cpp | colour | 0xCB5F0 68 -> 62
0x40AE0 NormaliseLook | harness/fx/C_vt_003B122C.envslot.cpp | m (still opaque; the real body gave no gain) | 0x17C170 208 -> 190
0x5AA60 SetPromptText | harness/hud/hud_012.show.cpp | pos, pivot, colour | 0x57FA0 168 -> 161
0x105FC0 | src/vehicle/vehicle_001.cpp | out | 0x105BD0 287 -> 284
0x1C18A0 SetupRect | harness/vehicle/vehicle_012.tag.cpp | real body | 0x18F060 811 -> 803
Tried and not kept: about 390 rows in build/agent_h3s/prune1.log, single.log, single2.log. Most drops are SAME or worse.

NEW RULES
1. Test pins one at a time. Dropping all four of CText3D::Draw's made 0x156D50 worse (8 -> 12); dropping only `view`
   gave the match. CONV_STACK_ASM and CONV_EXPOSE left the callers' scores unchanged there: no cure.
2. A pin can be needed only because the DRIVER calls the function with addresses of globals. With app_002's old driver
   `view` went to ECX without the pin (0x141D0 0 -> 13); with the caller's locals, as at the game's sites, it stays on the
   stack and 0x141D0 stays 0. Fix the driver's call before pinning a pointer parameter.
3. Pins of twin functions go together: Right0 alone lost 0x173E40 (0 -> 64), Right0 and Right1 together lost nothing.
4. Whether a stand-in needs a pin can depend on the TU: without the uv0 pin SetImage keeps the game's convention in
   C_vt_003AB4D0 but takes uv0 in a register in C_vt_003AB5B0 (0xCB470 0 -> 13). Hence a per-TU switch.
5. `/EXPORT` instead of a pin is mostly worse (`this` moves to ECX).
6. After an escape is gone, re-try the declaration order of the call's aggregate locals: 0xD5180 33 -> 2 in one sweep of
   24 orders (x 2 store positions).
7. A helper that returns the unchanged value early (`if (!d) return n; return Wrap(..);`) differs from one reassigned
   variable (0x1772A0 84 -> 54), and `seg->m_track->x` at each use differs from a track parameter (54 -> 21).

MERGE ITEMS (off-limits files; each measured in a scratch copy)
1. src/cg1/render2d/render2d_005.cpp, SetImage 0x1C19A0 (line 173): delete CONV_STACK(colour). Alone: TU unchanged (41
   matched). UNTIL THIS LANDS 0xD5180's MATCH holds only in the harness, because src still pins colour. (All of the
   this / pos / colour / texture pins dropped: also unchanged in that TU, but worse for several callers.)
2. src/race/race_001.cpp:1945, FlowSegDist 0x164480: delete CONV_STACK(c) and CONV_STACK(d): 0x1645A0 14 -> MATCH, 0 lost.
   Dropping (c) alone does nothing.
3. src/cg1/render2d/render2d_005.cpp, SetupAnchoredRect 0x1C32C0: delete the pins on data, anchor, colour. That TU
   unchanged; C_vt_003AB538 0xD2020 493 -> 403 (anchor alone gives the same 403).
4. src/cg1/render2d/render2d_006.cpp:53, FeCameraSetupScaled 0x1C58A0: delete CONV_STACK(anchor). That TU unchanged;
   C_vt_003AB4D0 0xDAED0 59 -> 51.
5. Pins that src does not need for its own TU's matches (dropping them: SAME): 0x1C7C90 Draw2DStrip origin and 0x1C5F40
   SetupGradientRect (render2d_006), 0x1B09C0 ClipPolyAxis (math_001), 0x151490 (audio_015), 0x152E0 StopMovie
   (app/feloadtask, not off limits, no caller moved). Callers of the first can get worse (0x18F060 811 -> 835).
LEADS, off-limits files (caller, score, callee, evidence)
- camera/cameratuning 0x15F5E0 (515): RoadWalk 0x1634A0 (src :1659) pin on idx 483, on road 511.
- camera/cameratuning 0x15F270 (35): SnapToGroundShort 0x1631E0's callee stand-in, driver :271, pin on pos: 25, but it
  loses 0x162A90, 0x1630D0, 0x1631E0. Rule 2 (the driver's arguments) is the first thing to try; not tested.
- vehicle/surfaces 0x113960 (285): Func_114F30 pins vecA + vecB: 252, 0 lost. VelocityAt 0x1066A0 pin: 273, but
  0x1121F0 got worse in the same build (324 -> 399; another agent has since moved 0x1121F0 to 158, so re-measure).
- vehicle/crashprops 0x10DD20 (214): Func_10D9E0's pin on pt: 213, loses 0x10D9E0. Not worth it.
- frontend/flow/flow_019.drv.cpp (user file) 0x6DE50 (217): GetGameInfo 0x1BC710 pin on out, driver :81: 199, 0 lost.
- frontend/screens/C_vt_003ABED4 0x837F0 (515): 514 only.
- frontend/widgets/C_vt_003AB478 0xB8BC0 (382): SetPromptText pins one at a time 372-376 (not off limits, not applied).
- app/worldtime 0x1A1E0 and the other SetPromptText stand-ins: dropping the pins breaks matches; keep.

CHECKS
- progress.py --force --no-map + tuscore.py --cmp for the 14 TUs touched or fed: no DRIFT, no ERROR, 4 gained, 0 lost.
- race_001 and vehiclemodel (they include ai_016.cpp) rebuilt in scratch: scores as before.
- datacheck: 47 matches checked, 0 data-operand errors. argroles on the 4 new matches: no CROSS / ADJ rows. annbind run.
- NOT run: ltcgfull.py or any whole-program link. The matches are per-function harness evidence. The pins removed from
  src/ (app_002, ai_016, vehicle_001) can change conventions in a whole-program link: look at 0x141D0, 0x174610,
  0x174680, 0x174740 and 0x105FC0 in the next one.
- Not re-measured after the change: the TUs that include fe_setimage.h with its default pins (their code is unchanged).
- No XDK function newly used. No split corrections. No symbols.csv rows. No include/ header changed.

BEHAVIOUR BUGS: none found.

FILES CHANGED
tools/ptrescape.py, tools/pinprune.py (new), tools/test_ptrescape.py (new)
src/app/app_002.cpp, src/assets/assets_004.cpp (annotation), src/assets/assets_005.cpp, src/ai/ai_016.cpp,
src/vehicle/vehicle_001.cpp, src/frontend/widgets/C_vt_003AB4D0.cpp (annotation), src/frontend/widgets/C_vt_003AB5D0.cpp
harness/app/app_002.drv.cpp, harness/ai/ai_016.drv.cpp, harness/ai/C_vt_003B1204.road.cpp,
harness/frontend/widgets/fe_setimage.h, harness/frontend/widgets/C_vt_003AB4D0.e0740.cpp,
harness/frontend/widgets/C_vt_003AB5D0.fold.cpp, harness/frontend/widgets/C_vt_003AB5C0.drv.cpp,
harness/fx/C_vt_003B122C.envslot.cpp, harness/hud/hud_012.show.cpp, harness/vehicle/vehicle_012.tag.cpp
