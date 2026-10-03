# Progress

The current status comes first, followed by a dated log of session milestones (newest first). The plan itself is in `docs/PLAN.md`.

## Current status

| Phase | State |
|---|---|
| 0. Setup and investigation | ✅ done |
| 1. Prove the pipeline | ✅ go (multi-file harness cases carried into Phase 3) |
| 2. Map the binary | ✅ exit gate met (refinement continues during Phase 4) |
| 3. Rebuild the original from extracted pieces | 🔄 **baseline proven: blob relink is byte-identical** |
| 4. Decompile everything | ⏳ |
| 5. The final link | ⏳ |

**Matched in harness (research cases):** 22 real game functions (7 Phase 1 + 15 from the flags investigation).
**Matched in `src/` (`tools/progress.py`, harness evidence only):** 1,122 / 1,521 attempted (2026-10-03); 25.75% of 4,358 game functions; 145,943 / 1,755,448 bytes (8.31%). **Whole-program LTCG link (`tools/ltcgfull.py`):** 202 / 491. Nothing is proven byte-identical until the final full-link SHA-1. **In the build:** 0 (no build yet).

### Phase 1 checklist

- [x] 1.1 Recreate the XBE wrapper. Header layout, certificate, logo, title/save images and init flags are reproducible with imagebld options; the signature, certificate timestamp and tail are copied. See `docs/research/phase1-xbe-container.md`.
- [x] 1.2 Compiler flags settled: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL` (the remaining alternatives produce identical code; see `docs/research/flags-investigation.md`)
- [x] 1.3 Check XDK library code against the real `.lib` files. XMV, WMADEC, XPP and DSOUND match 99–100%; XONLINE and XNET match 91–95% (the hotfix differences); D3D is LTCG and only checkable at link time. Tool: `tools/libmatch.py`; table in `docs/research/xbox-platform.md`.
- [~] 1.4 Test the LTCG harness on 5–10 real game functions. 7 functions match, covering custom conventions (EAX/ECX/EDX/ESI `this`, a float in XMM0, callee-pop). **Verdict so far: option A is viable.** Still to do: multi-file cases to test cross-file inlining.
- [x] 1.5 Work out how LTCG orders functions. It keeps object link order and definition order, just like non-LTCG builds, so source files are contiguous runs (see `docs/research/ltcg-matching.md`).
- [x] 1.5b Work out how LTCG lays out **data** (`docs/research/ltcg-data-layout.md`, 51 experiments in `research/phase1/dataorder2/`). Non-LTCG data comes first and LTCG code first. Literals come per module in link order, each in reverse textual order. One global const block, then a float pool in code-generation order (it starts at `0x3B1684` in the original). `.bss` is ordered by a hash of the names. Initialisers go in `.text$yc`; LTCG promotes constant ones to static only up to the first opaque call. Implies RenderWare, the EA SDK and the voice wrapper are non-`/GL`.

### Phase 2 checklist

- [x] Ghidra 12.0.3 + ghidra-xbe + PyGhidra set up; project auto-analysed; export tool (8,318 functions, 31k calls, 70k data refs)
- [x] Coarse `.text` map: game / XAPI / RenderWare core / RenderWare plugins? / XVOICE + CRT / dynamic initialisers (see `docs/research/game-architecture.md`)
- [ ] Function ID databases from the XDK libs (or import libmatch hits as names)
- [x] RenderWare boundaries (about `0x1D7030`–`0x20F9A0`, by the alignment tell) and the game↔RenderWare boundary: 598 call sites, **0 custom conventions**, so RenderWare can stay a blob for matching
- [x] Recover functions reached through pointers: seeded 14.7k into Ghidra; vtables/classes recovered (298 vtables, `classes.md`)
- [x] Ghidra cleanup: function list reconciled with the vetted start set (`tools/ghidra_fixstarts.py`; 2 starts unresolved: `0x76A10`, `0x1BCDD0`)
- [x] Byte-complete `.text` region map (`docs/research/text-regions.md`); EA DirtySock online SDK identified (blob)
- [x] Segment `.CRT$XCU` into source files: **about 527 source files** in link order; 7 header blocks (`docs/research/xcu-segmentation.md`)
- [x] Subsystem map (57 ranges) and the ValueDB system decoded (`docs/research/subsystems.md`)
- [x] First split of game code: **561 source files** (526 with code, contiguous over `0x11000`–`0x1CF05E`); 143 anchored by data, the rest interpolated (`docs/research/file-split.md`)

## Next actions (autonomous work queue; keep this current)

Work top-down and tick items off. Follow `docs/DECOMP_WORKFLOW.md`. Fan out subagents for parallel work
(rules: agents never open Ghidra, never run git, and own disjoint files). Commit at milestones. Remember
the persistent rule: harness MATCH is evidence, not proof; only the final full-link SHA-1 proves
byte-identity.

0. [~] **Recover from the session-limit interruption (all of wave 1 and the HUD pilot finished and committed) (2026-10-01, reset about 1am Sydney).** Wave-1 agents stopped
   mid-task on HTTP 429. D (game/app/assets/track) and F (world/modes/fe) are confirmed; check A (cg1), B (render),
   C (net), E (audio/vehicle/camera) and the HUD pilot too. For each: inspect its partial files (`git status`; src/,
   harness/, include/ and its docs/research/wave1-*.md). Resume it by messaging the same agent (it keeps its context)
   or relaunch it with "continue from the existing partial files". Then integrate and commit as usual.
1. [ ] Integrate the HUD pilot (src/hud, include/hud, harness/hud, docs/research/pilot-hud.md) when it reports; commit.
2b. [x] **Post-wave-2 consolidation done** (`docs/research/header-consolidation-2.md`; harness 378→380, ltcg-full 200→202, no regressions; 31 split rows corrected). Deferred: SetState/Set2f0 as header inlines, g_playerFlows/g_saveDevice as CRaceObj members, CFrontEnd 0x557880. Was: (one agent, no regressions, after all wave-2 agents report; collect from every docs/research/wave2-*.md):
   - `CNetPlayer::m_inSlots` (net/netsession_min.h) starts at +0x2C, not +0x34; netsession_min.h should include
     cg1/lobbyclient.h, the fuller `CLobbyClient`, vtable 0x3AC6F8;
   - share `xmvmovie.h` with moviectl;
   - replace `QuatToMatrix` with the `CQuat` member (`race/quat.h` → core), which probably fixes app_001 0x13E50;
     move `physics/valuedb.h` to core;
   - fields for raceobj.h, racers.h and carentity.h, plus gamemode.h slot 43 (wave2-gameplay.md);
   - owners for `render/twod.h` and `g_frameTime`;
   - split corrections: render2d_002/003 fold into tu 543; online_003 starts at 0x1BD0A0; timer_001 and online_009 each
     hold two groups; ai_018 is boost-bar code; physics_004/005 belong with vehiclephysics; render_011 is a marker file;
   - [x] tools: variant tester promoted to `tools/variants.py`.
   - cg1-b: merge `include/cg1/valuedb.h` with `include/physics/valuedb.h` (to core); `cg1/hddfile.h` declares base classes
     owned by filedevice.cpp; additions for rw/rwcore.h and core/maths.h (wave2-cg1-b.md); split: savedevice starts at
     0x1B4310, fs_001 at 0x1B3EC0 (0x1B3E00/0x1B3E20 belong to filedevice.cpp), online_007 at 0x1BD9D0 (0x1BD970 is a
     lobby-client method); movieplayer.cpp is camera code.
   - frontend (wave2-frontend.md): raceobj.h fields at +0x2E1DC/+0x2E1E4 and +0x702C; CGameMode slots 7, 13 and 46;
     drop input.h `AnyPressed` (= `MenuAccept`); hudwidget.h text/minus globals duplicate the frontend's; a cg1/wstring.h
     WStrCpy loop shape (probably fixes 0x1B2DF0); FeFree is `CFeTexDict::Free` (retry 0xEEFD0/0xEE490); 0x557880 is one
     CFrontEnd object. Split: screens_018 isn't a TU (0x7E490 is the tail of 0x7E230); 0x833A0 is inside 0x83270;
     0xE2D30 starts `C_vt_003AB588`'s TU.
   - misc (wave2-misc.md): racers.h fields; `CPad::Button16` as an inline in input.h; save-device globals in raceobj.h;
     `CRandom::Int` in random.h; `CFe411560` is `CSfxPlayer`; the shared `CSoundParams` constructor looks wrong (five
     functions use different defaults; changing it worsened audio_022, so investigate).
   - game-assets (wave2-game-assets.md): input.h `AnyPressed`/`Func_179D0` are `MenuAccept`/`ButtonAPressed`;
     `CPad::IsComboHeld` returns `bool` (also fixes 0x17B70); `CStateMachine::SetState` and `CRaceObj::Set2f0` must be
     header inlines; `CStatusTable` needs two more virtuals. Split: 0x156EB0 is the tail of 0x156D50 (assets_005 starts at
     0x156F20); profile_003 and 0x21B40 are input code.
   - **carry into wave 3, not started in wave 2:** game-assets: profile_002, track_001, track_002, and profiles.cpp's save
     handlers; misc: world_002/004/008/009/010, C_vt_003AAE48,
     audio_003/006/007/018/021, net_001/004/005, vehicle_007/008, camera_007/008; frontend: frontend_001, widgets_001, render_004/005/006 (frontend), and the
     remaining functions of render_001/007/008/010; cg1 part 1: geometry, pad, C_vt_003AC7CC, online_008, filedevice;
     cg1 part 2: audiostream, online_001, C_vt_003AC6F8 (needs edit rights to cg1/lobbyclient.h), online_002, moviectl,
     online_010, render2d_001, audioengine; render: eatrax, render_023 and the five big skipped functions.
2a. [x] (done by wave-2 D) **Render merges:** remove the duplicate `MaxF` in `shapeparticles.h` (then drop core/maths.h's guard), switch `Cross` to core `Vec4Cross`, move the `vec4ext.h` helpers into core, merge `rwcore_min.h` into `rw/rwcore.h`, find owners for `twod.h`/`g_frameTime`, and add the hconst includes to the 14 render files. Also: add `CVec4::operator*=(const CVec4&)` (member, 0x328B0), `Cross`, `LengthSq` and `IsNearZero` (now in `include/render/vec4ext.h`) to core/vec4.h, in address order; move `include/rw/rwcore_min.h` (RW state cache, `RwV3dLength`) and `include/cg1/rwcore.h` into one `include/rw/` header; `render/graphicsmgr.h`, `shapeparticles.h`, `sparkpool.h` and `matrix2d.h` stay in render.
2. [x] **Consolidation done** (`docs/research/header-consolidation.md`; no regressions; harness 138→155, ltcg-full 87→91). Was: **Consolidation agent launched** (2026-10-02; report in docs/research/header-consolidation.md; render excluded while the render agent runs). Merge shared headers from the pilots (the state machine is being resolved by wave-1 agent A as `include/cg1/statemachine.h`):
   - [x] replace `include/render/vec2.h` and `vec4.h` with `include/core` (added `CVec2::operator+`);
   - change `CLink::owner` to `CTask*`;
   - move `CStateMachine`/`CgsID`, the 2D library and the sound engine to shared headers;
   - pick one name for the 0x4D4008 global (`g_thing` vs `g_feLoader`);
   - add an `include/core/hconst.h` with the H1–H7 header-constant blocks (`xcu-segmentation.md`). Per the HUD pilot these
     are non-const `static float`s (a `const float` with a literal gets folded); `include/hud/screenlayout.h` (H5) is the start;
   - move `Vec4Add`/`Vec4Sub`/`Vec4Cross` (`include/vehicle/carentity.h`) to `core/vec4.h`, keeping `Vec4Add` a by-value helper;
     move `Lerp`, `MinF`/`MaxF` and the `CVec2` component product (hud) to core; reconcile hud `MinInt`/`MaxInt` (`__forceinline`,
     operand order) with core `Min`/`Max`;
   - `hud/racestate.h`: `CRaceState::racers` is `racers[6]`, followed by the local/remote counts at 0x73A1C0/4; the header
     belongs to race code;
   - fold `g_soundBanks`/`g_soundPlayer` (`audio/soundparams.h`) into `CSoundMgr` (`audio/soundmgr.h`, 0x40B310) at
     +0x4E4/+0x534;
   - `raceobj.h`: `CLink` is really the polymorphic game mode, and `Is370` is probably a header inline;
   - move `include/cg1/rwcore.h` to a shared RenderWare header (`include/rw/`);
   - unify the three `CRacer` layouts (`gamemodes/gamemode.h`, `hud/racestate.h`, `gamemodes/racer.h`) and fold
     `gamemodes/moderules.h`'s re-declared `CGameMode` into one header;
   - move `NormaliseLength` (0x2C0D0) into `core/vec4.h` as a `CVec4` member;
   - frontend: `feheap.h`'s `g_feHeapLayers` is the same global as `fecommon.h`'s `g_feLayers`, and `CFeWidget` is
     `widgetmgr.h`'s `CWidget`. `widgetmgr.h` should include the per-widget headers;
   - input: merge `include/app/pad.h`, `include/game/input.h` and the `CPadSlot`/`CPadDevice`/`CInput` parts of
     `include/frontend/fecommon.h` into one input header; move `MaxF` to `core/maths.h`; app_001's 8 maths header-inline
     copies go into `core/vec4.h`/`matrix.h` (with the `CVec4` `+`/`+=` operators that `CSkinData::Skin` needs);
   - `raceobj.h`: `CLapCounter` at +0x2E0D0, `CInput` at +0x706C, and `g_thing` is `g_feLoader`;
     `game/racers.h` duplicates the racer block in `hud/racestate.h` and `vehicle/netsnapshot.h`;
     move `CTexDict` out of `hud/hudwidget.h`;
   - split refinements: move 0xEF060 (`C_vt_003AB4C8::Init`) into its class's file; world_011 and world_012 may be one TU;

   Re-run `tools/progress.py` and make sure nothing regresses.
3. [ ] Tooling:
   - (a) harness/progress read `// FUNCTION:` annotations from included headers;
   - [x] (b) `tools/xbedata.py` to dump data at a VA (dwords, floats, strings, `.CRT$XCU` entries);
   - [x] **(c) Resolved as a rule, not a tool:** cross-file inlining happens only for functions declared `inline` (even in a
     `.cpp`); see DECOMP_WORKFLOW recipe 6 and research/phase4/xtu_inline/. Original note: The game inlines plain functions from OTHER files (`CPad::Button16`,
     FindTrackIndex, GetTrackRegion; wave2-misc.md), which a per-file harness can't reproduce unless the callee's real
     source is in the build. This blocks hud_006 Update and camera_004.
   - [x] (e) convprobe `[check]` now warns that SAME only compares register sets (roles are verified by the target's diff
     and `--callers`). Original note: convprobe `[check]` compares register *sets*, so swapped parameter roles pass as SAME. Make it compare per-parameter roles.
   - [x] (d) `tools/ltcgfull.py`: whole-program LTCG link of all `src/` (first run: 70/156 annotated functions match in it).
4i. [x] **Post-wave-3 consolidation done** (`docs/research/consolidation-3.md`; harness 679→684 with 0 lost, ltcg-full 339/891). Merged: one CFileDevice (loadqueue on cg1/hddfile.h), RegisterFloat order (+rumbletuning, +aituning), audio_005/009 on soundcore stand-ins, 0x1C6850 = CFeTexDict::Alloc, widget_standins.h, widgetmgr.h includes the per-widget headers, screenext.h → members, CurrentStateId/ChangeState in cg1/statemachine.h (+locks 0x18B30), CNetTransport in xnetlink.h, buddy API signatures, CSub → CSeriesView, g_vehicleIds, ClampF in maths.h, audio/musicplayer.h, SetSfxVolume, render items (twod.h, 64.0f literal, CUVRect 0x20). Skipped (see doc): CPadDevice → CXInputPad and CSeries as CRaceObj members (polymorphic members break g_race harnesses), HUD/front-end sprite-node and CHudView/CSpriteView unification, Lerp 0x340E0 (−3 HUD for +1).
4d. [ ] **Wave-3 render leftovers** (agent E stopped at its session limit after 3 of its TUs; integrated in 27098a5, render 48/67): render_023, render_010, graphicsmgr, render_009, render_007, C_vt_003AB368, plus the large functions 0x32020, 0x32580, 0x38200, 0x3C390, 0x44170 and DrawScrapes 0x453F0 / DrawGlowPool 0x42BC0. Header follow-ups for consolidation: merge CHudView/CSpriteView into one cg1 class; move g_2dCorners/g_2dUVs to include/cg1/twod.h; CHudSprite+0x20 isn't always a float; 0x35BF1C is a pooled 64.0f literal, not g_d3dMaxPointSize.
4e. [ ] **Wave-3 frontend-2 follow-ups** (agent B done; symbols and splits in 6fd28b7; source is committed with frontend-1): fix harness.py's tail-jump extent bug (0xBD9A0: identical code reported as a mismatch); merge the 12 per-widget headers into widgetmgr.h; turn screenext.h's `g_fe_<va>` stand-ins into real screen members; feheap.h `Alloc` fix and `CFeWidget::Slot0(float)`; add `Func_141480` to sfxplayer.h. 12 TUs not attempted (large CVec2/sprite set-up code, the online screen). Stack-alignment rule: a callee drops its `and esp` only when it has two aligned callers and its CVec2 locals are named.
4f. [ ] **Wave-3 frontend-1 + hud/misc follow-ups** (both integrated in 515b906):
   - frontend-1 left 15 TUs unstarted (blockers are in wave3-frontend-1.md). 0x68C50 doesn't match: the game's jump table keeps an empty case that our build folds away.
   - Merge `w3a_standins.h` and `w3b_standins.h`. `CFeTexDict::Alloc`, `FeAllocSprite` and `Find` are all 0x1C6850, so unify them. The HUD and front-end sprite types are one 2D-library node. `CSub` in raceobj.h is `CSeries`. 0x39D870 is declared under two names.
   - widgets_006 0xE2880/0xE2A60 should move into C_vt_003AB5D8.cpp (tu_split already updated). They're blocked on the 0x1C19A0 stand-in, which takes pivot in ESI instead of EDI.
   - hud/misc left 5 TUs unstarted: hud_005, C_vt_003AB374, hud_001, C_vt_003AB32C, hud_008. discerror is blocked on input.h. New rule: read `m_root` into a local before each AllocSprite call. Merge items for raceobj, input, racers, soundmgr, sfxplayer, wstring, vec4 and feicons are in wave3-hud-misc.md.
4g. [ ] **Wave-3 gameplay + game/world/net follow-ups** (c6060c1, 773bdbf):
   - Declare `RegisterFloat(name, group, var, cfg, min, max, count, flags)` in core/valuedb.h. In scratch this kept valuedb 12/12 and made rumbletuning and aituning match.
   - Fix `harness/cg1/valuedb/valuedb.drv.cpp` and `harness/input/rumbletuning.valuedb.cpp`: `OpenFile` now returns `CFile*`.
   - 0x182E0 `CurrentStateId` and SetState are header inlines. Inlining them should fix locks.cpp 0x18B30.
   - Split corrections:
     - net_002/004/005 and game_010 are front-end sprite set-up code.
     - 0x23BB0 is MinF's out-of-line copy, at the head of gamemodes_002.
     - 0x22EF0 is g_saveFlow's Init, so the status-table TU starts at 0x22F60.
     - traffic_003/004/005 are one class (`CTrafficDriver`).
     - ai_001 and C_vt_003A964C are player-flow states.
   - Switch rule: write cases in the order their code appears, and duplicate identical case bodies instead of sharing labels.
   - Not started (gameplay): track_001/002, physics_003, score_005/007, gamemodes_003, ai_018, vehiclephysics 0x132D10/0x134AC0.
   - Not started (game/world/net): game_010, world_001/002/004/008/009/010, trackbloom, net_001, netsession, online/C_vt_003ABE64, statkeys, camera_007/008, C_vt_003A9384, vehicle_007/008/009, plus the large functions in started TUs.
4h. [ ] **Wave-3 cg1 + audio follow-ups** (9175ca2, 34a27c6):
   - **cg1:** 8 TUs not started: online_001, C_vt_003AC6F8, render2d_001, audioengine, render2d_004/005/006, math_001 (leads are in wave3-cg1.md). online_010 is a memory pool, a packed table and a sphere tree, not online code.
   - **cg1 header merges:**
     - CPadDevice (game/input.h) → cg1/xinputpad.h.
     - CNetTransport (net/netsession_min.h) → cg1/xnetlink.h.
     - CNetPlayer gets the message-slot methods.
     - online_007 still uses the old buddyclient signatures.
   - **audio:** not attempted: vehicleaudio (26 functions), audio_015 (50), audio_020 (CMusicPlayer, 45), soundmgr, and three vehicleaudioai functions.
   - **audio: switch audio_005 and audio_009 to harness/audio/soundcore.standins.h.** The escaping stand-ins take them from 40→11 and 76→9 diff lines.
   - **audio header merges:**
     - musicplayer.h moves to audio.
     - New fields in racers.h and carentity.h.
     - options.h overlaps CSoundMgr.
     - Add ClampF to maths.h.
     - **The two clashing CFileDevice classes** (core/loadqueue.h vs cg1/filedevice.h) must become one.
   - build/map/functions.csv gives 0x155F70 a size of 0xFFE; the real size is 0x5E.
4. [x] **Opus small-batch rounds: SUPERSEDED by 4z (Sonnet small batches), kept for history.** Paused 2026-10-03 at the user's request. Harness is at 1105/1504 (25.4% of functions, 8.25% of bytes) at 19b67d2.
   - **Loop:**
     - `tools/mkbatch.py <name> <prefix>` (add `NEW=1` for unstarted TUs; `MAXSIZE` defaults to 0x100);
     - spawn `decomp-worker` with build/task_<name>.txt;
     - `tools/integrate.py <name>`;
     - commit by path.
   - Keep about 4 running at once, in distinct subsystems.
   - **Cost per match:**
     - functions under 0x100 bytes: 11-34k tokens;
     - mid-size (0x100-0x1BC): 74-82k, so don't batch those yet;
     - new-TU batches: about 19k.
   - **Already cut, not started:** build/task_n1_fe.txt, build/task_n1_veh.txt.
   - **Small functions left:** about 160 in TUs with drivers, about 999 in unstarted TUs.
   - **Escalation targets** (Opus, research rather than retries):
     - **The inline CRandom step:** wrong load order in 0x1A5F90, 0x1A5DC0, 0x1A6590, 0x1553D0, 0x1A9040 and 0x8D630. One fix would recover all six.
     - **`CVec4::operator=` inline-vs-call mix.**
     - **`CQuat::ToMatrix`:** called out of line in the game.
     - **Block layout of compare chains.**
   - **Header merges pending:**
     - CLobbyClient virtual slots;
     - CGameMode V20/V23/V25/V29/V31/V37 signatures;
     - CTrafficNode = CRoadNode;
     - overlay views in audio and trackaudio `At<>`;
     - CNetPlayer fields.
4z. [~] **Sonnet small-batch loop (the current setup).** Status late on 2026-10-03: harness 1,594 matched / 2,095 attempted / 4,358 functions (36.6%); bytes 190,657 / 1,755,448 (10.9%) at the last full run.
   - **Batch size:** fresh small functions (under 0x100) are nearly used up, about 84 left in unstarted TUs. Batches now take mid-size functions from fresh TUs (`MAXSIZE=0x200`, 10 functions each) on the same lean Sonnet setup. Measure their cost per match with costreport before widening further.
   - **More escalations:** esc4 (argument order), esc5 (R7b alignment, +8), esc6 (shared return tail, +7 in 23 calls), esc7 (push-ecx pad slot, about 25 functions, running).
   - **Picking targets:** `tools/nmclusters.py` groups the 458 NONMATCHING notes by cause.
   - **PS2 names:** `tools/ps2apply.py` put 116 high-confidence names into symbols.csv (metadata only; class renames in src/ wait for a consolidation pass).
   - **Community skills:** in `skills/`.

   The pipeline (unchanged):
   - **Batch agents:** lean Sonnet `decomp-worker`. Cut each batch with `NEW=1 tools/mkbatch.py`, which prefers unstarted TUs, skips falsestarts suspects, and folds RULES.md into the pack. File it with `tools/integrate.py`, staging files **explicitly**.
   - **Permuter:** runs in the background (resumable); apply its matches with `--apply-matches`. 13 matches so far.
   - **Opus escalations on shared causes:**
     - esc1: stack-alignment parity, +5;
     - esc2: the CRandom step, +10;
     - esc3: XMM register selection for float parameters (ltcg-conventions.md R8, `harness/common/xmmparam.h` XmmBusyN recipe, convprobe/ctxpack XMM hints), +5.
   - **Queue in build/escalation_queue.txt:**
     - `Utf8ToUnicode` lea-order (5 functions);
     - the gamemodes `volatile` hack;
     - header name clashes: CListener, FeDrawIconText, aidriver `Slot5`.
   - **Fresh small functions remain mostly in the front end;** cg1, gamemodes, net, fx, app, debug and hud are nearly exhausted at under 0x100. Next: raise MAXSIZE to 0x180 for fresh TUs, then a consolidation pass.
4a. [x] **Pilot done** (docs/research/pilot-models.md). Sonnet used about 75k tokens per match against about 46k for Opus, and matched 38% of what it attempted against 67%. The pilot was confounded: the "Opus" small batches actually ran on Sonnet, because agent definitions load at session start. **The user confirmed Sonnet in small fresh batches** (2026-10-03). Opus is only for escalations, headers and research. See docs/research/inference-cost.md. Batches are cut from `tools/workqueue.py`. Keep only a few agents running at once, in distinct subsystems.
4b2. [x] **Wave 4 Sonnet pass DONE** (all 8 agents and the frontend-online helpers integrated; harness 988/1356 at 10ed56a). Most of each group's list is still unattempted and goes to the Opus small-batch rounds (decomp-worker instructions; 9 agents; prompts in build/w4s_<KEY>.txt; TU lists in build/wave4_remaining.json; pilot TUs excluded; functions of 0x600 bytes and over deferred). Agent IDs:
   - A: a868ad1815f2866db
   - B: a122a0526f69367b0
   - C: a3f243fb34de0e540
   - D: ae79029817f4a54af
   - E: a6b98fb07838f7f40
   - F: a6cfd69b90c3b552d
   - G: af719c5e0c3bb9b6b
   - H: a1d981248b1cec719
   - I: a3fb08441ef579370
   Reports go to docs/research/wave4-<group>.md. After it: send the escalation set (NONMATCHING plus the deferred large functions) to decomp-escalation (Opus).
4b. [x] **Wave 4 STOPPED EARLY 2026-10-02** to save usage. Its partial work is committed in 9a48627: harness 776/1021, 0 lost; there are no reports. The remaining TUs go to the Sonnet-first tier. Original launch:: 9 agents covering all 251 unstarted TUs (`config/waves/wave4.json`). Prompts are build/wave4_<KEY>.txt, from build/wave4_prompt.txt; reports go to docs/research/wave4-*.md. Agent IDs:
   - W4A frontend-flow: a2bc75c17cae753c9
   - W4B frontend-screens: a1e5cd8a75a4b8fcb
   - W4C frontend-online: a2ef06d7a31396eae
   - W4D frontend-widgets: a7ff0c330705c7066
   - W4E audio-cg1: a1be04f737c1811c3
   - W4F game-world-net: a974e296c7b78197e
   - W4G gameplay: a1ad3bf78c5ff8187
   - W4H physics-vehicle: a92529b7d61d31d40
   - W4I hud-misc-render: a6a23411f762a1c7a
   If the session limit interrupts them, resume each by its ID. For each report: verify with progress.py, merge its symbols and splits, and commit by path. Baseline before wave 4: harness 684/891, ltcgfull 339/891 (consolidation 4fafa6e).
4c. [x] **Wave 3 DONE 2026-10-02** (all 8 agents integrated; render continuation E2 still running): 8 agents, 166 TUs, levels <=11 plus carry-over (`config/waves/wave3.json`; reports go to docs/research/wave3-*.md). If interrupted by the session limit, resume each by its agent ID or relaunch with "continue from partial files". When done: integrate (verify, symbols, commit), run a post-wave-3 consolidation, then wave 4 (levels 12+).
4. [x] Wave 1 **done** (all 6 agents integrated). [~] **Wave 2 LAUNCHED 2026-10-02** (**all 7 done and committed**) (all 7 were interrupted by the session limit and resumed via SendMessage; if interrupted again, resume each by its agent ID or relaunch with "continue from partial files") (7 agents, `config/waves/wave2.json`; reports go to docs/research/wave2-*.md; they also apply the validated recipe patches and the render merges). When they report: verify each with progress.py, merge symbols/split notes, commit, check for regressions, then plan wave 3 (levels 5+). Was: launch once the consolidation agent finishes (shared headers settle) and, ideally, once the convention recipes land. Candidates are levels 0–4 not yet started, grouped by subsystem in `config/waves/wave2_candidates.json`. Give each agent one subsystem, smallest/lowest level first, with the workflow and recipes. Earlier plan: (6 agents, 94 leaf TUs; `config/waves/wave1.json`; bottom-up levels in `config/waves/tu_levels.json`, 100 level-0 TUs). When they report: integrate, apply the state-machine migration from wave1-cg1.md, commit, then plan wave 2 (the remaining level-0 TUs plus level 1+). Original wave-1 plan: compute a bottom-up TU order (callees first) from `build/map/calls.csv` and
   `config/tu_split.csv`. Launch about 6 agents per wave with about 8 TUs each, in disjoint subsystems.
   Integrate, commit, update progress. Repeat waves.
5b. [x] **Convention rules done** (`docs/research/ltcg-conventions.md`, `tools/convprobe.py`, `harness/common/conv.h`; validation re-checked: stand-in checks go from DIFF to SAME, +4 targets). [ ] After consolidation finishes: apply the validated recipe patches (`research/phase4/conventions/validate.py` cases string_001, hud_014, gamemodes_002, hud_006, loadqueue, flow_013) to the real src/ and harness/ files, and declare `ShowDiscError` `__declspec(noreturn)` in `include/core/loadqueue.h`. Was: **Convention-selection research launched** (2026-10-02): how LTCG picks custom register conventions, plus recipes and a `convprobe` tool for stand-ins. This is the biggest blocker every agent reported (`docs/research/ltcg-conventions.md` when done). Fold the recipes into DECOMP_WORKFLOW.md and pin.h.
5c. [x] (done by consolidation) **State-machine migration** once agent F finishes: switch include/frontend and include/gamemodes users to `include/cg1/statemachine.h`, following the per-file list in `docs/research/wave1-cg1.md`. That includes the menuflow driver stub writing +1.0f instead of -1.0f. Re-run progress; nothing may regress.
5. [x] **`.bss` order solved** (2026-10-02, `docs/research/bss-order.md`). It's a Jenkins-style hash of the plain identifier from C1xx.Dll (seed 0xB170A1BF, 1,024 buckets): zero-initialised globals go by bucket ascending, then most recently declared first. Dynamically initialised (`$S<n>`) globals use min(bucket(name), bucket($S<n>)) descending. Independently re-verified on 200 fresh names (exact). The original fits 498/526 TUs; open items: 28 TUs that don't fit, and about 11 hidden initialisers before H1. `predict.py` can pick names that land in a required bucket. Was: identify the `.bss` per-module name hash (`ltcg-data-layout.md` open question).
6. [ ] Regularly: `python tools/relocs.py && python tools/delink.py` (must stay byte-identical);
   `python tools/progress.py`; update the status line above and the session log below.

## Log

### 2026-10-03: PS2 prototype maps -> real names (proposals)

- The user supplied four CodeWarrior link maps of a June 2004 PS2 build (`build/*.MAP`, untracked, third-party: never commit). `tools/ps2map.py` parses the text map (call tree, sections, unreferenced list; GCC 2.9x demangler) and the version-1 binary maps (264-byte records, `.text` only) into `build/ps2/`. Facts: CodeWarrior emits a file's functions in reverse source order when optimising; vtable slots = (size-8)/4; `__vt__X` children in the call tree are virtuals in reverse slot order.
- `tools/ps2correlate.py` proposes names: 352 Xbox functions (116 high, 103 medium, 133 low) and 77 TUs (14 high, 11 medium). Spot-check of 20 high proposals against existing names: 17 agree, 3 class-only, 0 conflicts; decoy control gives 0 high/medium. Found that the Xbox link order follows the PS2 link order in some regions (AI, score, world/traffic, game-mode logic) and is alphabetical by file in others (HUD, online front end, sound, `Gt*`), and that several provisional TUs hold more than one source file (`ai_016` = B3AIDriver + B3AILane + B3AITarget). Proposals only: nothing in `src/`, `include/` or `config/` changed. Details and how to apply the names: `docs/research/ps2-map.md`.

### 2026-10-03: Source permuter

- Added `tools/permuter.py`, an unattended source permuter that makes no model calls. Its generic core is in `tools/permuter_core/`: a C/C++ statement tree, 25 weighted mutators, and hill-climbing with restarts and a cleanup phase. A Burnout 3 adapter compiles each variant with the TU's driver and stand-ins, as `progress.py` does. `harness.py` gains `--score <va>`, a weighted instruction edit distance where 0 means MATCH, and its build was split into `compile_obj`, `build_support` and `link_dll` (behaviour unchanged). Docs: `docs/research/permuter.md`.
- Throughput: about 0.28 s per cycle on one worker; it saturates at about 14–18 variants/s from 12 workers up.
- Validation: 0x1A5880 and 0x1A4420 (`trafficmodels`) reached harness MATCH, and 0x1A5880 was applied (`trafficmodels` 14 → 15 of 25, no regressions). 0x14FC30 went from 22 to 11 and 0x1BC310 from 26 to 22. 0x1BC250 and 0x2AEA0 didn't move. The 0x1A4420 match needs an odd pointer copy, so it was left in `build/permuter/` for review.


### 2026-10-01: Session 1, Phase 2 exit gate

- **First file split:** 4,349 game functions go into 561 source files (526 with code), contiguous and in link order. The main anchor is that the `.CRT$XCU` destination ranges tile `.bss` `0x4A71A0`–`0x754798` with no gaps, in link order. Confidence: 88 high, 86 medium, 352 low. The front end looks like one class per file (137 single-class files).
- Phase 2 exit criteria are met: every `.text` byte is labelled (`text-regions.md`), the game function list is reconciled, and there is a first split. Next: Phase 3 tooling for per-file work (source tree scaffold, match-status database, ltcg-full build), then Phase 4.

### 2026-10-01: Session 1, correction: RenderWare is not LTCG

- The data-layout research (51 experiments) shows all LTCG code is placed before every non-LTCG input. A direct test showed VC 7.1 gives `static` functions register arguments even without `/GL`. So RenderWare, the EA SDK and the voice wrapper are ordinary `/O2` objects, not LTCG; **earlier log entries saying RenderWare was compiled with `/GL` are wrong.** The blob plan is unchanged, and simpler: their bytes are fixed regardless of what the game compiles to.
- Phase 1.2 is settled, with 22 real functions matched (see the flags entry).

### 2026-10-01: Session 1, Phase 2 research integrated

Subagent research merged (each has a doc in `docs/research/` and data in `config/`):
- `.CRT$XCU` → **about 527 source files** in link order, with 7 shared header blocks (`xcu-segmentation.md`).
- **Subsystem map** of 57 ranges, plus the ValueDB tuning system decoded (`subsystems.md`).
- **Byte-complete `.text` region map.** The "island" was Ghidra fragments. EA's DirtySock online SDK sits at `0x210710`–`0x2276E9`. A libmatch dedupe bug was fixed, adding 15 KB of coverage (`text-regions.md`).
- **298 vtables and class families.** Objects live only in 7 global containers; there are no virtual destructors (`classes.md`).
- The Ghidra function list was reconciled with the vetted start set. Relocations were regenerated, and the delinked relink is still byte-identical.
- Still running: the compiler-flags matrix, LTCG data-placement rules, and the first file split (game code → source files).

### 2026-10-01: Session 1, byte-identical relink

- **`tools/blobrelink.py` + `tools/xbe_finalize.py` rebuild `default.xbe` byte-identically** (SHA-1 `2b25b18c…`) through XDK `Link.Exe` and `imagebld`, from blobs carved out of every section. All 17 section digests match the original header.
- **Also byte-identical when fully delinked** (`tools/delink.py`): 170,765 recovered relocations are zeroed and recomputed by the linker from symbols. Regions are now swappable for real objects.
- Key mechanics: the kernel IAT order is first-reference order; `/SUBSYSTEM:XBOX` ignores `/BASE` and `/FIXED`, but bytes that aren't relocated pass through unchanged; the linker groups sections code-then-data; `.XTLID` is generated by imagebld from the map file. Details in `docs/research/phase3-relink.md`.
- Phase 2 kept running in parallel: 5 subagents are working on initialiser-table segmentation, vtables/classes, the subsystem/string map, compiler flags, and `.text` region accounting.
- Ghidra seeding: 23,070 functions now (pointer-reached functions plus initialisers), with 2,178 library names applied.

### 2026-10-01: Session 1, Phase 2 start

- Installed the Temurin JDK 21, Ghidra 12.0.3 (`C:\Tools\ghidra`), ghidra-xbe (XboxDev build for 12.0.3) and PyGhidra; hashes checked against GitHub digests. Auto-analysis takes about 100 s; XbSymbolDatabase names about 245 XAPI functions.
- **RenderWare can stay a blob:** none of the 598 game→RenderWare call sites uses a custom convention; the RenderWare→game calls are ICF-folded duplicates. Also found the alignment tell: LTCG functions are 16-byte aligned, library functions are packed.
- Coarse map of `.text`: game code is `0x11000`–`~0x1CC000` (about 1.7 MB); RenderWare is about `0x1D8000`–`0x220000`; XVOICE and the CRT follow; `0x257580`–`0x2CC1F0` is 13,959 compiler-generated dynamic initialisers (mostly per-file copies of header `const float`s). Details in `docs/research/game-architecture.md`.

### 2026-10-01: Session 1, Phase 1 exit gate

**Verdict: GO with option A** (per-function matching in an LTCG harness, then a byte-identical final link).
- XBE wrapper: reproducible (1.1).
- Flags: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`; `/O2`↔`/Ox` and `/G5`/`/G6`/`/GB` still interchangeable on everything tested (1.2).
- Stock XDK libraries: byte-identical. The hotfixed Live and voice objects get extracted as blobs (1.3).
- Harness: 7 real functions matched; every mismatch was source shape (1.4).
- Layout: source files are contiguous runs in link order (1.5).
- Scope risk carried into Phase 2: RenderWare is LTCG-compiled with the game, so the game↔RenderWare call boundary must be measured.

### 2026-10-01: Session 1, Phase 1 progress

- 1.1 done. **The Xbox Live libraries are hotfix builds:** XONLINES is QFE 7 and XVOICE is QFE 4, but our libs are QFE 1, so the XONLINE, XNET and XON_RD sections will be extracted as blobs.
- **RenderWare was compiled with `/GL` inside the same LTCG build as the game.** Its internal calls use custom conventions (`0x1DC700` takes EBX, `0x1DD3D0` takes EAX). Keeping it as a blob needs the game↔RenderWare boundary to use standard conventions only; to be measured in Phase 2. It is also needed as source for the PC port.
- Flags so far: `/arch:SSE` (heavy SSE use); no `/GS` (the cookie is never referenced); no C++ exceptions; `/Oy` (EBP frames are mostly stack realignment); `/Ob1`. `/O2` vs `/Ox` and `/G6` vs `/G5` vs `/GB` aren't distinguished yet. `/G7`, `/O1`, `/Os` and `/Ob2` are ruled out.
- **The LTCG harness works.** `tools/harness.py` compiles a case with `/GL`, links with `/LTCG`, and diffs instructions against the original. Case 1 (4 methods of the global object at `0x4A71A0`) matches 4/4, including LTCG's choice of EAX vs ECX for `this` and callee-pops-args.
  - Under LTCG, how callers use a result changes the callee's code. Harness callers must mimic real call sites (for example, `if (f())` vs `r += f()` changes how a bool is returned).
  - The shape of the source matters as usual: `if (a && b) return true; return false;` matches, while `return a && b;` doesn't.
- More harness cases (02–08): every mismatch so far came from the shape of the source, never the toolchain. Examples: the register choice for `0x185C0` changes with how the slot pointer is written; a float parameter whose address is taken stays on the stack unless it's copied to a local. Details in `docs/research/ltcg-matching.md`.
- Added `docs/README.md`, `docs/research/{ltcg-matching,xbox-platform,game-architecture}.md` and `config/symbols.csv` (29 entries), at the user's request to keep rich documentation for future decompilers.
- The user stated the eventual goal: a Windows build with D3D12 (maybe Vulkan) from the matched source. Added as Phase 6 in the plan.

### 2026-10-01: Session 1, setup and investigation

- Inspected the ISO: Redump layout, XDVDFS partition at `0x18300000`, 771 files. Only `default.xbe` is game code; `update.xbe` and `dashupdate.xbe` are Microsoft dashboard updaters.
- Read `default.xbe`: built 2004-07-29; the build path points to Criterion's tree (`CG1Code\GameProjects\VisualStudio.NET\Burnout3`); all XDK libraries are 5849; RenderWare 3.6 (`RW36Active`) is statically linked; there are no symbols and no RTTI.
- Unpacked the XDK 5849 to `sdk/xdk5849/` from its installer CAB, without installing it. All 3,392 files pass the integrity check. Tool versions: CL 13.10.3077, Link 7.10.3077, imagebld 1.00.5849.1.
- `RW36_031126.zip` contains only the exporters, tools and viewers, with no rwsdk and no Xbox libraries, so it can't be used for matching.
- **Confirmed that the game code was built with `/GL` + `/LTCG`.** The call at `0x15C47` passes `this` in EAX, and about 2,500 call sites load EAX, ESI, EDI or EBX just before a call. A test build with the XDK compiler reproduces both `this` in EAX and cross-file inlining under `/GL`. (The lead came from Reburn 3's `ConstructLTCG` stub.)
- Reviewed sp00nznet/burnout3 (static recomp) and reburndev/reburn3 (reimplementation) as references.
- Set up the repo: git, `.gitignore`, `tools/{xdvdfs,xbeinfo,xbedis}.py`, `docs/PLAN.md`, `CLAUDE.md`, `PROGRESS.md`.
