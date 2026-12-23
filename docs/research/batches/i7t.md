i7t (Opus): CFeTexDict::Alloc's parameter order, then stand-ins with the wrong convention.
Worktree D:/Projects/b3-alloc (branch wave-i-alloc). Baseline 3,904 matched; now 3,905 (1 gained, 0 lost, 2 improved).

va | size | status before -> after | attempts | note
0x0B15A0 | 44 insns | 19 -> MATCH | 4 | CSfxPlayer::Play's stand-in in this driver marked ALIGN_NEED; it already matched in the link
0x0EBE20 | - | 45 -> 31 | 1 | g_fe_571BA4 no longer escaped in the driver (stale: older loop form); 31 is the link's score too
0x0EF600 | - | 14 -> 11 | 3 | SetImage stand-in without the pin on uv0 (FE_SETIMAGE_UV0_FREE); the link has 7
0x01CBC0 | - | MATCH -> MATCH | 1 | part 3: g_regionSplit rows instead of three ints; load order equals the game's (0x44D1F8, 0x44D220, 0x44D1D0; read)
0x15F5E0 | 626 insns | 148 unchanged | 1 | CONV_STACK(road) in RoadWalk: 103 without it, but worse in the link (merge item 2)
0x048C00 | 509 insns | 566 unchanged, 437 with merge item 1 (not applied: src/) | 1 | CONV_STACK(origin) in Draw2DTriangles; the link agrees
0x0AEE30 | 174 insns | 57 unchanged | 1 | real GetCarId + WStrNCpy bodies: neutral (as i1o); what is left is this / index in each other's register
0x0A3D80 0x0DB4E0 0x056DB0 0x0ED530 0x151B70 0x151D30 0x13DE10 | - | unchanged | 1 each | stand-ins given the game's convention: neutral, reverted
0x0A4CB0 | 384 insns | 198 unchanged | 1 | W stand-in for Play: 296 (the same as the self macro of its note), not kept
0x057FA0 | 239 insns | 150 unchanged | 38 | today's Alloc order with an AllocSprite-like forwarder: 66, but `ret 0x14` (game 0x10): a false score, not applied
0x1C6850 | - | 2 unchanged | 17 | null folds, repeated expressions, helper shapes: 2 or worse

PART 1: NOT APPLIED, no tested form has a net gain. Tested in a scratch copy (build/agent_i7t/tree); src/ and include/ untouched.
AllocNode(int layer, int parent) out of line + __forceinline Alloc(int parent, int layer), 33 definitions swapped, 131 TUs rebuilt.
- every call site through the forwarder: gained 0x1C6850, 0x57FA0 (its one site direct), 0xDDCF0 (2 -> 0); lost 32, worse 12.
- the 17 losing TUs with every site direct: the same gains; lost 12, worse 8.
- no form matches in either state for 0xE3F20 0xE6320 0xBC4F0 0xEE710 0xBAB00 0xDAC70 0xE9DA0 0xECE60 (worse of the two / better of the two:
  14/11, 48/27, 32/21, 25/11, 42/30, 26/17, 80/52, 176/37). All forwarder / direct mixes: 0xBAB00 best 30, 0xE3F20 best 4, 0xDAC70 best 17;
  0xEE710 had all 64 in esc621 (best 11). These four alone outweigh the three gains. 0xE6320, 0xBC4F0, 0xE9DA0, 0xECE60 were not mixed.
- 13 more forwarder shapes (i4w's folded null test on parent, layer, dict and result, `if (!s) return 0`, reference / short parameters) on
  0xEE710 and 0xBAB00: none below 11 / 30. i4w's rule does not reach this rotation.
- No relink was made for part 1, because nothing was left to confirm.
- The game's 382 call sites (build/agent_i7t/sites.py): both evaluation orders occur, also inside one function (0xCB5F0, 0xC4690), and both
  occur in functions that match with today's declaration, so the call sites do not prove either order.

PART 2: the convention audit.
- convscan over the whole tree (fx .. world as well) and standinaudit --conv agree: 23 caller / stand-in pairs, listed by
  build/agent_i7t/sarows.py. No second case like 0x12E4D0. No unresolved callee is left in a NONMATCHING function.
- Rows that are no real mismatch: FormatWithText (0x2C080 against the overload 0x62B00), KeyAcquire (0x1633F0 against 0x174960), SetupFontText in
  0x9CB60 (standinaudit pairs it with 0xAA2F0), PlaceIcon in 0xCC080 (mispaired call), SetAddress / StartGame / CreateGame (`this` forwarded to a
  pinned call), GetTrackInfo / FindTrackIndex / FindVehicleIndex / GetTrackValue / IsBonusEvent (only the high half of a 64-bit id unread).
- Not repaired: 0x9C360 / 0x9CB60 (ListGamesRange; esc357 measured it neutral, and the wave-i worktree is editing that harness), 0x95510 (the harness
  already links SetupBar's real body), 0x8F580 (esc352-esc504 tried each callee), 0x1AE340 (esc358), 0x18C510 (esc357: neutral).
- What did find harness faults: tools/fullscore.py on ltcgfull_i5. It lists 4 functions that match only in the link (0x15BD10, 0xB15A0, 0x97520, 0xECB60)
  and 17 that score better there. For these, build/agent_i7t/grow.py finds a small set of the snapshot's objects that still gives the link's score:
    0xB15A0: C_vt_003AD188 (Play), C_vt_003AB5A0 (Poll), C_vt_003AB558, game_001 + the data of fecommon.h and screenmgr.h. The repair is one line.
    0xECB60 (8): render2d_005, render2d_006, track_006 (CTexDict::Find), render_026 + the data of widgets_007.cpp, fecommon.h, feheap.h, fesprite.h,
    backgroundopen.h. Escapes tested one by one both ways: no gain. Next step: link those four real bodies in the driver.
    0x15BD10 (20): reduced to 153 objects at 2, not finished.
- escprune on 19 TUs: only 0xEBE20 moved. pinprune (h3s) on every pinned stand-in, stopped before the end: 0xEF600, 0x15F5E0, 0x10DD20 (140 -> 139, crashprops
  Func_10D9E0's pin on pt), 0xDB4E0 527 -> 501 against 0xDAED0 1 -> 90 (FeCameraSetupScaled's pin on out: not usable).

NEW RULES
1. (one case, 0xB15A0) `pop edi` at every exit in the game, hoisted above the first jne in ours: try ALIGN_NEED in a later callee's stand-in. Only
   for a function that already matches in the link, and per driver: the same mark on all Play stand-ins costs 32 matches.
2. An escape entry goes stale when the source is rewritten: run escprune on a TU after a rewrite (2 s per entry; 0xEBE20).
3. A stand-in that differs from the game only in an unread parameter half or an unread `this` is neutral for its callers (7 repairs, 0 changes).
4. To find what a harness lacks, reduce the link's own object set: sublinks of up to about 100 objects take 1-5 s. Include the generated data stand-ins
   (extra__standin_*), without them no set reached the link's score.

MERGE ITEMS
1. RECOMMENDED, src/cg1/render2d/render2d_006.cpp, Draw2DTriangles 0x1C81C0: delete `CONV_STACK(origin);` (keep the pins on pts and uvs).
   0x48C00 BoostFlameEdge 566 -> 437 in the harness and 566 -> 436 in the link; 0 lost in render2d_006, C_vt_003AB368 and the relink.
   NOT TESTED: the other TUs whose harness links render2d_006.cpp's real body. Rebuild those before landing.
2. DO NOT APPLY, src/camera/cameratuning.cpp, RoadWalk 0x1634A0 without `CONV_STACK(road);`: 0x15F5E0 148 -> 103 in the harness, but the link says the
   opposite: 0x15F5E0 154 -> 183 and 0x160080, 0x162A90 lost.
3. src/vehicle/crashprops.cpp:327: the pin on pt costs 0x10DD20 one point (harness only, no relink).
4. pinprune also gives 0xF9CE0 410 -> 356 when Draw2DFlatRects is exported instead of pinned (harness only, not followed up).

CHECKS
- progress.py --force --no-map and scores on the four changed TUs: 0 lost, 1 gained, 2 better. Scores are against this worktree's base, not the
  wave-i worktree's current sources: src/frontend/widgets/C_vt_003AB4C8.cpp and widgets_007.cpp have changed there since, so re-score both after merging.
- Relink 1 (cameratuning without the pin + profile_001): 0xB4B10 gained, 0x160080 and 0x162A90 lost, both in cameratuning.
- Relink 2 (render2d_006 without the pin + profile_001): 0xB4B10 gained, 0 lost. So profile_001's change loses nothing in the link. 0xB4B10
  (statkeys) flips with load order (esc593) and is not claimed as a result. No null relink was run.
- 0x1CBC0: switchcheck, argroles and constset show no difference. annbind: 0 rows.

CAVEAT on 0xB15A0: the ALIGN_NEED mark is a harness model, not a fact about Play. The game's Play 0x141010 has no `and esp` frame, and the real Poll body
alone changed nothing. The source is supported by its match in the whole-program link, where no such mark exists; the harness match alone would not be.

5. A pin removal that helps in the harness can hurt in the link (RoadWalk): relink before landing one in src/.

CHANGED FILES (all in D:/Projects/b3-alloc)
- src/profile/profile_001.cpp (part 3), harness/profile/profile_001.drv.cpp (its three ints removed)
- harness/frontend/online/C_vt_003ABF9C.drv.cpp (ALIGN_NEED in Play)
- harness/frontend/widgets/widgets_007.drv.cpp (stale escape of g_fe_571BA4 removed)
- harness/frontend/widgets/C_vt_003AB4C8.drv.cpp (FE_SETIMAGE_UV0_FREE)

SPLIT CORRECTIONS: none. SYMBOLS ROWS: none. BEHAVIOUR BUGS: none found. UNSAFE FORMS: none added.
