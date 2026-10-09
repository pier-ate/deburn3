# Progress

The file has five parts:
1. **Current status:** true as of the date shown.
2. **Active work.**
3. **Next.**
4. **Open backlog:** everything still to do.
5. **History:** a dated, past-tense record of what happened, newest first.

**Maintenance:** update it in the same commit as each integrated batch, escalation or tool change.
- When an item finishes, remove it from Active, Next or Backlog, and add a line to History saying what happened and the before→after numbers.
- Never leave a finished or abandoned item in the top sections.

The plan itself is in `docs/PLAN.md`; findings go in `docs/research/` (index: `docs/README.md`).

## Current status (full run 2026-10-06 evening)

| Phase | State |
|---|---|
| 0. Setup and investigation | ✅ done |
| 1. Prove the pipeline | ✅ done (verdict: per-function LTCG harness, then a byte-identical final link) |
| 2. Map the binary | ✅ exit gate met; refinement continues during Phase 4 |
| 3. Rebuild the original from extracted pieces | ✅ blob relink and delinked relink both byte-identical |
| 4. Decompile everything | 🔄 in progress (figures below) |
| 5. The final link | ⏳ not started |
| 6. Windows D3D12 port | ⏳ not started |

| Measure | Done / Total | % |
|---|---|---|
| Functions matching in the harness (full run, 2026-10-06 evening) | 2,416 / 4,358 | 55.4% |
| Bytes matching in the harness | 391,827 / 1,755,448 | 22.3% |
| Functions attempted | 3,774 / 4,358 | 86.6% |
| Attempted functions that match | 2,416 / 3,774 | 64.0% |
| Annotated as matching but failing the harness (DRIFT) | 0 (the last 3 cleared 2026-10-05) | |
| TUs failing to build (ERROR) | 0 | |
| NONMATCHING notes (`tools/nmclusters.py`) | 458 | |
| Unattempted functions | 2,175: 633 small (<0x100), 1,154 mid (0x100–0x3FF), 388 large (≥0x400) | |
| Whole-program LTCG link (`tools/ltcgfull.py`, 2026-10-05 late evening) | 1,739 / 3,053 annotated | 57.0% |
| Symbols in `config/symbols.csv` | about 2,488 rows | |

**Proof status:** the relink from extracted code is proven byte-identical, both from blobs and with every relocation recomputed by the linker (target SHA-1 `2b25b18c…`). Harness matches of decompiled source are evidence only: nothing in `src/` is proven until the final full-link SHA-1.

## Active work

- **MVP boot loop round 10 (2026-10-07):** the main menu is complete and matches the original (items, bar, scrolling help) and navigates; SINGLE EVENT -> SELECT MODE -> RACE / SELECT OPTIONS reached (rows missing: 0xEF600/0xEFF90), the car pick traps (OpenCarShow 0x717B0). 10 MVP drafts (0xF86A0, 0xF8B90, 0xF9CE0, 0xF0EA0, 0xF1410, 0xCA090, 0xC9B00, 0x76740, 0x66490, 0x8C920); s_helpScale is 1/608 after XCU. xemurun: lost A presses were the key-down screenshot stall (fixed); `@SPEC[:N]` chained key anchors. Harness 2420 matched, unchanged. Report: build/reports/mvp_loop.txt, round 10.
- **MVP boot loop round 7 (2026-10-07):** the title screen now looks like the original's, and START (new `xemurun --keys`) starts the transition to SELECT OPTION. That popup traps: 0xD0890, 0xF24A0/0xF2570, 0xD5180, 0xF7C20. Root causes were three harness-MATCH functions with the wrong callee or callback (Draw2DTextA, SetImage, DrawHelpBox): the harness masks addresses. New check: `tools/mvpcallcheck.py`. Report: build/reports/mvp_loop.txt, round 7.

- **4 concurrent agents**, mixed: batches (frontend is the only steady source, ~0.5–1 match each; physics/vehicle need the esc42 layouts and still mostly miss on register homes) and cluster escalations (esc29–esc42 below). Land with `python tools/cycle.py --cut N` (`--subs frontend,cg1,ai,audio,game,hud,camera,world,net`, `--maxsize 0x1000`); targeted cuts with `VAS=0x..,0x.. MAXSIZE=0x2000 python tools/mkbatch.py <name> src 4`.
- **Permuter batch 12** (`--all-nonmatching --max-size 0x600 --time-per 150`, log build/permuter/batch12.log, 1,287 functions). Batches 10+11 matched 105/1,127. Apply with `--apply-matches --skip <busy TUs>`.
- **Escalation file claims:** build/esc/claimed.txt. Clear an escalation's lines as soon as it lands (p406 lost a run to a stale claim).

## Next

1. **Integrate** each batch as it reports: `tools/integrate.py <name>`, then stage files explicitly, commit, and update this file. Run costreport on the mid-size batches before widening `MAXSIZE` further.
2. **Keep cutting batches.** Fresh TUs are nearly gone outside frontend (mid-size, fresh: camera 11, render 8, world 3). Most remaining work is unattempted functions in started TUs: vehicle 106, render 85, physics 56, profile 51.
   - About 84 small functions are left in unstarted TUs: `NEW=1 tools/mkbatch.py`.
   - After that, mid-size fresh TUs at `MAXSIZE=0x200`, 10 functions per batch.
3. **Prefer cluster escalations.** Measured cost per match: esc6 0.1M and esc8 0.3M, against 1–6M for mid-size batches. After esc9, the next clusters from `tools/nmclusters.py`: the C_vt_003ABF94 EnterBrowse `this` register, then the XMM register choice (25) and the alignment frame (24).
4. **When the permuter finishes:**
   - run `tools/permuter.py --apply-matches`;
   - check `python tools/relocs.py && python tools/delink.py`, which must stay byte-identical.
5. **Consolidation pass** once no batch agents are running:
   - rename invented classes to their PS2 names (the `ps2name=` notes in symbols.csv; e.g. `CTimerWidget`→`CB3HUDTimer`, `CWorldEnv`→`CB3GameData`, `COnlineScreen3ABF34`→`CB3OnlineLobbyPage`);
   - apply the PS2 TU names;
   - work through the header items in the backlog below.
6. **Community skills:** the permuter is done; ctxpack and falsestarts/alignscan remain.

## Open backlog
- Convert the ~30 physics/vehicle view structs to the esc42 canonical layouts (merge map in docs/research/physics-structs.md). Unresolved: model +0x250..+0x570.

These were carried over from the wave and consolidation notes. They haven't been re-verified since; check each one before doing the work, because a later batch may already have done it.

**Escalation queue** (`build/escalation_queue.txt`):
- Stand-in conventions in frontend online: Setup 0xD0150, SkipBlockHeader and SetupTextBox 0x1C2790 (p37_fe), plus esc10's remaining kinds (see build/reports/esc10.txt).
- C_vt_003ABF94: EnterBrowse `this` arrives in EAX in the game and EDI in ours. It blocks 0x94F90 and probably others in that TU.
- **C_vt_003AC6F8 driver symbol lookups:** 0x1B9050 and 0x1B9070 are ambiguous, and one symbol is not found. Fix the TARGET substrings in the driver.
- **esc7 triage:**
  - 0xD3AD0 and 0x69340 are plain R7b (ALIGN_NEED in the callee stand-ins);
  - 0xA7130 is the vtable-realign case, like 0x8CDB0;
  - 0xA3000, 0xA1560, 0x8EF10, 0xE8B70, 0xD0860 and 0x1633F0 still need classifying as R7c or R7b.
- 0x25850 (gamemodes_007) matches only with `volatile`; find the real aliasing cause.
- Utf8ToUnicode/FormatStrUnit lea order: 0x589E0, 0x58A40, 0xD2A90, 0xD2B90, 0x17A720.
- The vtable-realign cases 0x8CDB0, 0x85840 and 0xA7130 (not R7c: data-referenced only).
- Permuter speed: a smaller harness per variant.

**Header and class merges:**
- consolidation4 left these: the 45 tiny slot bodies now on CGameMode / CModeCOnline / CModeCStates / CModeSlots / C_vt_003A9xxx are non-virtual until the base slots carry their signatures (then they become the real overrides); the 0x3A9170 family (0x3A9170, 0x3A93E8, 0x3A9650, 0x3A9C40, 0x3AA130) shares slots 0/4/8/25/63/66 and should be one class hierarchy (C_vt_003A93E8 derives from CGameMode directly today); C_vt_003A99A8 writes 0x3A9B18's +0x4C/+0x4D (one derives from the other); CWaveBank (audio014.h) is the data view of CVehicleSoundSet's first 0xC8 bytes; C_vt_003B11EC (traffic car) can't derive from C_vt_003B1188 until CVtCar gets a real vptr (file-split.md §7 and build/reports/consolidation4.txt);
- `CChoiceView::Show`, `CExtrasList::Close` and `ScreenRefresh` should return bool, and `include/frontend/p23_fe.h` should be folded into the owning headers (p23_fe);
- `Func_1CB900` (void) is `Func_1CB900b` (bool) (p21_aud);
- CVoice is audio/sound3d.h's CSound3D (p21_aud);
- CLobbyClient virtual slots;
- CGameMode V20/V23/V25/V29/V31/V37 signatures and slots 7/13/43/46;
- CTrafficNode = CRoadNode;
- overlay views in audio and trackaudio `At<>`;
- CNetPlayer fields and message-slot methods (`m_inSlots` at +0x2C);
- CPadDevice (game/input.h) → cg1/xinputpad.h;
- online_007 still uses the old buddyclient signatures;
- CHudView/CSpriteView → one cg1 2D-library node class (the HUD and front-end sprite types are the same);
- g_2dCorners/g_2dUVs → include/cg1/twod.h;
- turn screenext.h's `g_fe_<va>` stand-ins into real screen members;
- merge `w3a_standins.h` and `w3b_standins.h`;
- 0x39D870 is declared under two names;
- unify the three CRacer layouts;
- g_playerFlows/g_saveDevice as CRaceObj members (skipped in consolidation 3: polymorphic members broke g_race harnesses);
- SetState/Set2f0 as header inlines;
- one CFrontEnd object at 0x557880;
- the shared CSoundParams constructor looks wrong (five functions use different defaults).

**Split corrections not yet applied:**
- widgets_006 0xE2880/0xE2A60 move into C_vt_003AB5D8.cpp; they're blocked on the 0x1C19A0 stand-in taking its pivot in EDI;
- build/map/functions.csv gives 0x155F70 size 0xFFE; it is really 0x5E;
- the 28 TUs whose `.bss` order doesn't fit the hash model, and about 11 hidden initialisers before H1 (docs/research/bss-order.md).

**Large functions deferred from wave 3:**
- render: 0x32020, 0x32580, 0x38200, 0x3C390, 0x44170, DrawScrapes 0x453F0, DrawGlowPool 0x42BC0;
- vehiclephysics: 0x132D10, 0x134AC0.

**Data definitions (esc14):**
- 18 TUs still need their stand-in headers untangled before datadefs can apply: app/feloadtask, audio_014/017/020, audioengine, entitymgr, loadscreen, C_vt_003ABF94, screens_023, C_vt_003AB4D0/518/558/5A0, widgets_010, net_001, netsession, radialblur, render_009.
- Resolve its 81 address aliases and 14 type conflicts.
- Turn the 80 g_raceObj-internal globals into members.
- Make `app/racetask.h` compile on its own.

**Hot callees, follow-ups:** make SetText 0xC9240 and Refresh 0xD3AF0 return bool, in widgetmgr.h plus 7 stand-ins each (list in docs/research/batches/p44_hot.md); enable EntityMgr_Prepare 0x1AE340 (it needs ESI/EDI-input callee stubs); permuter runs for the large near-miss bodies 0xCBE40, 0xCCC90, 0xD4700, 0xD3F30, 0xD4180, 0x1C1B20 and the V02 state machines.

**Tooling:**
- harness/progress should read `// FUNCTION:` annotations from included headers;
- the Phase 2 item "function ID databases from the XDK libs" is still open;
- the toolchain slows under concurrency on P/E cores (user decision: leave it).

## History

### 2026-10-08/09: MVP boot loops 14b–23 (overnight; stopped by request)

- **The MVP build drives a race.** Both menu routes reach the main menu (LOAD PROFILE loop fixed: 0x68980 byte-table misread). The intro skip is anchored on CFeLoader::LoadMovie. Single Event → race. The race 3D frame is presented (EntityMgr_Prepare 0x1AE340, composite 0x3DA90), with sky, water and track (light chains drawn under B3_MVP_CULL_WORKAROUND). The car drives on the RIGHT TRIGGER (physics chain drafts plus stand-ins; wheel-radius bug in 0x11F890 fixed). The camera follows (EntityMgr_ResetPlayerFlow 0x1674B0). The countdown is the real ScoreUpdate 0x1935F0 draft. Race audio: bank step 0x14B600 and BuildLangDir 0x1CC130. HUD text: SetText forwarder. Run r4 of round 23 drove 175 s at 0.97× real time with no fault.
- **Tooling:**
  - mvplink: zero-data report, original bytes for initialiser-less src globals, datadefs reads any hex form, `--out DIR`.
  - xemurun: `--silence-traps` (default 20; ~real-time guest), `--no-key-shots`, `--sample-float`, `--skip-null-calls`, rt/lt/stick keys, `@0xN` dumps, a pid-scoped kill, per-image pid/toml/HDD copy, the `--arm-at` race fixed, unknown `--break` is an error.
  - xemurecord.py: input macros, parked WIP.
  - Pinned HDD base: C:\Tools\xemu\hdd_macro_base.qcow2, with one profile.
- **HUD batch:** CHud::PrepareNormalComponents 0x52D50 MATCH (2421 matched / 3862 attempted). No harness drift in any round.
- **Open:**
  - ~~Light-chain winding~~: stale premise, the workaround is removed (round 24, 2026-10-09).
  - ~~The view sits low~~: not a bug; the chase camera and the render eye equal the original's (round 24).
  - ~~Cars are not drawn~~: DrawModelAtLod 0x303D0 is drafted (round 25). The player car draws near-black; that is round 26.
  - Traffic: the update, lane advance and spawn run (round 25). CTrafficDriver::Setup 0x1A7210 and the driver/render chain are round 26.
  - ~~Car falls through the world~~: the body-contact draft 0x11AEF0 is done (round 27).
  - ~~Sky-dome wedge~~: BuildEffectDome copied half the indices (round 28).
  - ~~Player car black, then chrome~~: env cube 0x3FA20/0x1ADA40 drafted (round 26); DrawPart c14.a fixed (round 30).
  - Distant lake: it was black; DrawEffectsAndFlare 0x189040 fixed that (round 29). It still draws over nearer scenery (depth state; the next test is in ROUND 29).
  - Traffic: CTrafficDriver::Setup 0x1A7210 and the driver/render chain are still to do.
  - Tooling (2026-10-09):
    - xemurun writes one directory per run.
    - tools/shots.py and gallery/.
    - `--dump` takes mangled names.
    - `--keep-hdd`.
  - Audio-set-up traps 0x1434E0/0x137F50.
  - Our build's audio is slow and jittery (our build, not system load).
  - `mvplink --relink` reuses stale objects.
  - xemurun `--dump` can't take symbols containing '@'.
  - Detail: build/reports/mvp_loop.txt (ROUND 14b–23).

### 2026-10-06: tool1, incremental progress.py

- **tools/progress.py is incremental and the ledger is always current.** Per-TU input hash (src + harness files + transitive repo #includes + flags + $HARNESS_LINKFLAGS + harness/xdk/xbe tools + function/vtable lists + xbe size/mtime) cached in build/progress_cache.json; unchanged TUs reuse cached results. Every run merges into build/progress.json under a lock, also with `--json other` (integrate.py's parallel re-checks now keep it current). New flags `--force`, `--why`, `--dry`. Full run: 3640s cold (contended) -> 28s warm; editing include/core/colour.h rebuilt exactly its 17 TUs (102s). Report build/reports/tool1.txt.

### 2026-10-06: p260–p411, escalations esc29–esc42, permuter batches 11–12

- **Batches p260–p411 (150 landed): 64 harness matches.** Frontend ~1/batch; physics/vehicle/render ~0. Shared-stand-in clashes (p269, p306) and "new body costs an old MATCH" cases were parked in research/parked/ or put under `#if 0` (never-trade rule; one exception kept in p374: +2 for −1, 0xD8400).
- **Escalations (harness matches):** esc29 +9 (aligned HarnessEntry re-homes EBX `this`), esc30 +2, esc31 +1 (Rotation convention = inliner thresholds; R3e/R6b), esc32 +4 (opaque asm stand-ins, never-written escapes; R6c), esc33 +3 (late tail merge is not steerable), esc34 +4 (CONV_ALIGN_OBJ, tools/alignaudit.py), esc35 +1 (tools/standinaudit.py, ASM_OPAQUE; R6d), esc36 +2 (vtable-only callers), esc37 +3, esc38 +2 (folded expressions, LerpF; R8d; tools/oddconst.py), esc39 +2 (CgsSoundParams: two ctor definitions; R6e), esc40 (tools/dualhelpers.py, 4 dual helpers), esc41 (merge-item cleanup; R6f), esc42 (physics/vehicle struct groundwork: include/physics/cardamage.h, carphyscallees.h, docs/research/physics-structs.md, tools/fieldscan.py; unblocked p404 +3).
- **Permuter batch 11** finished (+10, 105/1,127 over batches 10–11); batch 12 started at max-size 0x600.
- **Tools:** tools/t56sweep.py (game inliner thresholds on all drivers: 0 gains, 15 losses; per-driver only); mkbatch tells agents to run standinaudit before register-home retries.
- **Incident:** a `git worktree remove --force` followed directory junctions and emptied orig/ and build/map/; restored from the ISO (SHA-1 verified) and regenerated (memory: feedback-worktree-junctions).
- Merged per-TU harness count ≈2,374 / 4,358 (54.5%); no full run since 10-05 (agents running).

### Progress timeline (harness matches; evidence, not proof)

| When | Commit | Matched / attempted | % of 4,358 | Bytes % | Event |
|---|---|---|---|---|---|
| 10-01 | | 22 research cases | | | Phase 1 harness cases |
| 10-02 | | 138 → 155 | | | consolidation 1 |
| 10-02 | | 378 → 380 | | | wave 2 + consolidation 2 |
| 10-02 | 4fafa6e | 684 / 891 | 15.7% | 5.8% | wave 3 + consolidation 3 |
| 10-02 | 9a48627 | 776 / 1,021 | 17.8% | | wave 4 stopped early |
| 10-03 | 10ed56a | 988 / 1,356 | 22.7% | | wave 4 Sonnet pass done |
| 10-03 | 19b67d2 | 1,105 / 1,504 | 25.4% | 8.25% | small-batch rounds |
| 10-03 | | 1,412 / 1,874 | 32.4% | 9.75% | lean Sonnet loop + esc1–3 |
| 10-03 | | 1,587 / 2,088 | 36.4% | 10.9% | + esc4–5, PS2 maps |
| 10-03 | 99d5713 | 1,594 / 2,095 | 36.6% | 10.9% | + esc6 |
| 10-04 | | 1,712 / 2,261 | 39.3% | 12.2% | esc7–14, hot callees, permuter batches 1–7 |
| 10-04 night | | 1,759 / 2,315 | 40.4% | 12.7% | after the reboot: esc15–16, p46–p58, permuter |
| 10-05 early | | 1,841 / 2,451 | 42.2% | 13.5% | esc17, p59–p84 fresh mid-size rotation, permuter |
| 10-05 morning | | 2,006 / 2,728 | 46.0% | 15.1% | overnight p85–p128 (subsystem rotation, then small frontend batches) |
| 10-05 afternoon | | 2,107 / 2,885 | 48.4% | 15.7% | p129–p152, tiny stubs 57/57, esc18–19, consolidation 4 |

### 2026-10-06: esc42, canonical car physics records
- **esc42 (Opus) laid out the car physics records once, in `include/physics/cardamage.h`, without decompiling anything.** The new structs are SCarBody, SCarDefinition, SCarPartModel, SCarDamage, SCarPartFx (0x190 bytes, embedded at damage+0x300) and SCarWheel (car+0x820). partfx.h and corona.h include the header. Callee conventions are in `include/physics/carphyscallees.h`. surfaces.h's `CCollisionPair` (actually a slot contact record) is renamed `CSlotContact`, so it no longer clashes with collisionhull.h, and the playercarrumble `#define` workaround is removed. No match was lost in the 9 TUs that include the edited headers (per-TU JSON compared before and after). Doc: docs/research/physics-structs.md. Report: build/reports/esc42.txt.

### 2026-10-04 (evening, after the reboot)

- Permuter batch 7 ran until the reboot. `--apply-matches` applied 11 exact matches with no regressions (26ddcaf):
  - C_vt_003AC6F8: 0x1BB970, 0x1BC7D0, 0x1BBD20;
  - C_vt_003B1108: 0x10A960, 0x10A8E0, 0x1066A0;
  - C_vt_003A939C 0x20930, ai_005 0x16AA50, world_009 0x19DBF0, hud_008 0x52620 (FormatRaceTime), race_003 0x166F80.

  The summary now holds 55 matches.
- **Drift re-examination done: all 40 confirmed.** build/redrift.py ran the fixed driftbisect over the 40 functions that 1b75136 marked NONMATCHING (log build/redrift.log), and all 40 fail at their TU's last edit before the mark. So there were no regressions: the annotations had never held. Six of the 40 match now, after the permuter's work. Before trusting the verdict, the tool was validated: a scratch tree at main HEAD reproduces progress.py's ai_005 3/6.
- **driftbisect, second bug:** `_bisect` checked out `"HEAD"` inside the scratch worktree, which resolves to the worktree's own stale detached commit, not main's. It now passes main's SHA.
- **Batch p46_hot (Sonnet, hot neighbours ≤0x400): 2 of 6.** 0xFC9F0 matched (netsession 9/11) and 0x29970 (gamemodes_013 60/71). 0x87900 is NONMATCHING: its body is under `#if 0` because compiling it regressed 5 callers in screens_026. Three functions weren't attempted when the 68-call budget ran out.
- **Batch p47_hot (Sonnet): 3 of 6.** 0x153310 (audio_020 16/17), 0x1C19A0 (render2d_005 13/14) and 0xB4650 (new TU online_002, 1/1) matched. Three near-misses are NONMATCHING: 0x12B280 (this in ECX vs ESI), 0xED140 and 0x6AAC0. `COnlineScreen6E20::Open` now returns bool, and the C_vt_003AC108 stand-in was updated (still 10/10). Cost: 71 calls. integrate's header re-check over 21 TUs found nothing wrong.
- **Escalation esc15 (Opus, 130 calls): +5.**
  - Linking the real `d3d8ltcg.lib` (plus xgraphicsltcg, xmv, xboxkrnl, with `/FORCE:UNRESOLVED`) through a `// HARNESS-LINK:` line reproduces the D3D callee conventions (resource in ECX, parent in EDI). That matched 0x1C8DA0, 0x1C9200 and 0x1C8E20, and settles the open question in ltcg-conventions.md.
  - New stand-in recipes (research/phase4/conventions/e42_forcereg.cpp): a lone this=EBX; a direct ESI or EDI input; this=EDX with index=ECX; EAX for a non-first parameter. Also, reordering register parameters in the declaration fixes swapped homes. These matched 0x1A3970 and 0x10DCA0.
  - Still open (e43_ebxaligned.cpp): a caller holding a CVec4 or `__m128` pushes its callee's EBX parameter to the stack, yet the game's 0x18BF70 doesn't.
  - 0x6B5B0 and 0x2D510 turned out to be a LoadStage body problem. 0xE6C40, 0xE5B10, 0xB8690, 0x4D8B0, 0x4D940, 0x19D360 and EntityMgr_Prepare remain.
  - RULES items 5 and 16–18.
- **Batch p48_hot (Sonnet, 61 calls): 4 of 5.** 0x1B23F0 FrustumTest, 0x197750 SetRaceResult, 0x17ACE0 and 0xAB9C0. 0x1C9C80 is left for the permuter (same instructions, different block layout).
- **Batch p66_veh (Sonnet, 43 calls): 4 of 6.** 0x11ABB0, 0x117730, 0x135B40 and 0x11BBE0 matched (playercarrumble 12/13, crashprops 5/6).
- **Batch p67_rend (Sonnet, 49 calls): 4 of 6.** 0x1C18A0 SetupRect, 0x1C0F50, 0x1C07F0 and 0x1C1480 matched (render2d_005 19/24).
  - It made InitPoolView2D return int, but render2d_006 still had a void prototype and stand-in and stopped linking (LNK1120). Fixed; 006 is back at 7/13.
  - In response, integrate now warns when return types disagree across a function's declarations, and re-checks every TU that mentions it. That case had slipped past the header check because the prototype lives in a .cpp.
- **Batches p250–p259, permuter apply, cycle.py:** p250_net 0/4, p251_fe 1/4, p252_hud 0/4, p253_fe 1/4, p254_fe 2/4, p255_veh 0/4, p256_aud 1/4, p257_rend 3/4, p258_fe 1/4, p259_cam 0/4.
  - esc28 (Opus): 0 bodies enabled; rule R3d (stack-alignment classification sees uncalled /GL functions, so a disabled callee can cost a sibling it never calls).
  - Permuter batch 10 finished (95/749 matched overall); `--apply-matches` added 19 more exact matches, regression-checked, busy TUs skipped. Batch 11 started on all 989 NONMATCHING functions ≤0x300.
  - Token use: the user flagged the burn; the main cost was the coordinator's own long-context round trips (4-5 calls per batch), not the agents. tools/cycle.py now lands every finished batch and cuts replacements in one call. Agent count back to 4.
- **esc27 (Opus, 111 calls): inliner thresholds scale with whole-program size.** c2 loosens -inlT/-inlfcsw for small programs (+15/+10); the game's link runs at T71/fcsw30, so a harness reproduces it with `/d2:"-inlT56 -inlfcsw20"` and the final link needs no flag (ltcgfull already makes the game's out-of-line calls for 6 of 7 targets). 0 new matches; 0x106D00 diff 81→22. p242_inl moved 11 drivers to the new line with no match lost (audio_015 keeps T70). The 2.2 MB of generated filler sources in research/esc27 are untracked.
- **Batches p234–p249:** p234_fe 3/4 (+0xB1080; flow_018 7/7), p235_fe 1/4, p236_veh 0/4, p237_aud 1/4, p238_cg1 2/4, p239_game 0/4, p240_world 0/4, p241_rend 0/4 (+0x40500 ReflectView via XGMatrixTranspose), p243_fe 1/4, p244_fe 1/4, p245_game 0/3, p246_world 0/4, p247_aud 0/4, p248_fe 1/4, p249_cg1 1/4.
  - p239's real PickEventCar regressed SetupMultiRace 0x5F4A0; the agent had re-annotated the caller NONMATCHING, which I reversed (body `#if 0`, stub restored, MATCH again). Rule kept: never trade an existing match for a new NONMATCHING body. esc28 now works the disabled bodies (Hermite, 0x12C3F0, CHud::Setup, PickEventCar).
- **Batches p220–p233:** p220_fe 3/4, p221_fe 1/4, p222_fe 2/4, p223_net 1/4, p224_hud 1/4, p227_veh 0/4, p228_fe 0/4, p229_fe 2/4, p230_rend 2/4 (+0x31920 flipped), p231_net 1/4, p232_fe 1/4, p233_hud 0/4.
  - p230 found the game's matrix transposes are the inlined XGRAPHICS `XGMatrixTranspose` (ltcg-matching.md); p241 retries water.cpp with it.
  - p224's real CHud::Setup body regressed 3 hud_009 functions; it is `#if 0` (now 6 disabled callee bodies, for a later escalation). p228 and I fixed SetHelp stand-ins left bool against a void header (47 includers rebuilt clean); p229's new Func_BCF50 body broke C_vt_003AC03C (it compiles C_vt_003AB4E0.cpp in), fixed in its driver.
- **Batches p203–p226 and full run (2026-10-05 night): 2,220 / 4,358 (50.9%), bytes 17.6%.** p203 1/4, p204 0/4, p205 1/4, p206 1/4, p207 0/2, p208 1/4, p209 2/4, p210 2/4, p211 1/4, p212 2/4, p213 2/4, p214 1/4, p215 2/4, p216 1/4, p217 0/4, p218 0/4, p219 1/4, p220 3/4, p225 2/4, p226 0/4. The full run overlapped in-flight agents: its 2 ERRORs and 4 DRIFTs were in TUs being edited (C_vt_003AB4C0 and C_vt_003ABECC recheck clean; render_007 is esc27's, hud_009 p224's, flagged to it).
  - esc27 (Opus) launched on the inlining budget: which small helpers the game calls out of line, so the final link can drop the per-harness /d2:-inlT budgets.
- **Batches p194–p210 (9 agents in parallel, functions up to 0x400):** p194_fe 1/5, p195_fe 4/5 (+0x7DEE0; screens_017 4/4), p196_veh 1/5, p197_net 2/4, p198_cg1 0/4, p199_game 1/4, p200_hud 2/4, p201_aud 1/4, p202_fe 0/4, p209_fe 2/4, p210_net 2/4.
  - esc27 (Opus, ~105 calls): the inlining "budget" is c2 scaling -inlT/-inlfcsw with whole-program IL size (found in c2.dll; no consumable budget). Game = T 71 / fcsw 30; a harness gets +15/+10, so drivers use `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`; the final link needs no flag (ltcgfull already reproduces the out-of-line calls). 0/7 matched; 0x106D00 81->22, 0x1A9600 251->213. Report build/reports/esc27.txt.
  - esc26 (Opus, 97 calls): XMM register choice, 0/8 matched. Rule R8c: a float parameter's register follows the callee's first use; `CVec2(x*s, y*s)` loads both before storing. Three body-numbering swaps resisted every source form and go to the permuter.
  - Tools for 8+ agents: tools/stagebatch.py stages one batch's own files (TUs, their harness files, report-named headers) and warns on overlaps. integrate re-checks only the batch's own changes, not every in-flight agent's. mkbatch treats any TU with uncommitted edits as busy (p209 was cut onto esc26's uncommitted C_vt_003AB4D0.cpp).
  - Slip: making stagebatch importable turned its `` into a literal backspace, so p197/p199/p200/p201's commits missed their report-named headers (follow-up c49115b) and their includer re-checks never ran. The next full run covers them.
- **Batches p190–p193:** p190_fe 1/4 (0x6E220; the full run's 3 DRIFTs in C_vt_003AC0F8 were p190's new functions, not regressions), p191_fe 0/5, p192_fe 3/5 (0xBD730, 0x610D0, 0xB0D20), p193_veh 1/4 (0x116CB0). p192's new globals g_fe_56FFD8/CC broke C_vt_003AC03C's link (it compiles C_vt_003AB4E0.cpp in); defined in its driver, 3/4.
- **esc25 (Opus, 116 calls): disabled callees, 0 new matches.** 0xEDAF0 is enabled with caller 0xEDA80 still matching (a copy local swapped the register params; with tied pointer params the last-declared gets the register: R3c). Hermite's convention is solved (a member of the previous key) but its body stays disabled, as do 0x12C3F0, 0x14FC80 and 0x14FE60.
- **integrate.py:** the includer re-check runs 6 TUs in parallel, each with a private progress JSON (88 TUs in 5 minutes, was over 10 for 30). Process note: an escalation's whole-tree progress.py run raced integrate for build folders (3 false ERRORs); escalation prompts now say TU filters only.
- **Full run, 2026-10-05 late evening: 2,198 / 4,358 (50.4%, past half), ltcgfull 1,739 / 3,053.** 0 ERRORs; 3 DRIFTs in C_vt_003AC0F8, which in-flight batch p190_fe was editing at the time.
- **Batches p185–p189:** p185_world 0/5 (near-misses), p186_fe 3/5 (0x7EB60, 0x7EA20, 0x7F040; screens_019 13/13), p187_veh 1/3 (0x10DAC0), p188_aud 0/5, p189_phys 0/3. Fresh yields outside frontend are down to 0–1 per batch. Five callee bodies (0x14FC80, 0x14FE60, 0x163630, 0xEDAF0, 0x12C3F0) now sit in `#if 0` because the real body regresses a caller that matches only against a stand-in; that is a final-link problem, so esc25 takes them.
- **Batches p181–p184:** p181_fe 1/3 (0x6A970), p182_cam 0/5, p183_prof 4/5 (0x1C1D0, 0x21EB0, 0x1D2C0, 0x1B820; profile_001 33/41), p184_r3b 1/8 (0xA3420; R3b fits the ai_016 shape, but most listed candidates elsewhere had other causes).
  - Caught at integration: p182's real Hermite body (0x163630) changed the convention of its matching caller 0x163C90 (DRIFT), so the body is `#if 0` with its stand-in restored (cameratuning 13/24). p183's profiles.cpp edit broke game_006 and profile_003 (2 unresolved externals); the agent added the stand-ins to profiles_deps.inc before finishing.
- **esc24 (Opus, 90 calls): copy locals move register homes, +7** (0x1727C0, 0x174FE0, 0x174EE0, 0x174F70, 0x1750C0, 0x178D20, plus 0x175020); ai_016 25→32/47.
  - Rule R3b: an identical body with ESI/EDI swapped, or arguments in the wrong scratch register, came every time from a named local copying something the original read directly. Delete the copy, declare locals after the early returns, then fix homes by parameter order (R3).
  - Partial answer to lazy saves: entry pushes plus one `return 0` exit means a result variable and a single exit, not early returns.
  - Write-up: ltcg-matching.md "Copy locals move register homes (esc24)"; experiments research/esc24/.
- **Batches p178–p180:** p178_fe 2/3 (0x69E40, 0x69FF0), p179_veh 1/3 (0x18DE00; false start at 0x18E230), p180_rend 2/5 (0x2EE70, 0x30150; radialblur 11/17). Includer re-checks clean.
- **Batches p174–p177:** p174_fe 2/4 (0x6D360, 0x7CB90; SOnlineBar in screens_C_vt_003ABF34.h renamed SOnlineBarF34), p175_veh 2/5 (0x110280, 0x108080), p176_audio 0/3 (0x14FC80/0x14FE60 written but `#if 0`: defining them changes the matching caller 0x14FC30's convention), p177_fe 4/5 (0x62DE0, 0xDD630, 0xDD740, 0x60DC0; loadscreen 27/31). Includer re-checks clean.
- **Batches p170–p173 (rerun after the weekly limit cut them off; the partial edits were reverted and kept in a scratch patch):** p170_veh 0/5 (four near-misses; `depth[]` is 39 floats, not 43, which fixes the 0x10BCC0/0x10BE70 frame sizes), p171_layout 2/6 (esc23 layout retries: 0x7AB90, 0x14FC30), p172_fe 3/5 (0x61930, 0x61BF0, 0x9D490), p173_fe 1/5 plus 0x8D590 ShowMenu flipped. Includer re-checks clean.
- **esc20 (Opus, 129 calls): CGameMode's 32 placeholder slots have real signatures.** 41 tiny and 21 larger slot bodies are now real virtual overrides, plus 3 new matches (0x15610, 0x156F0, 0x15730); gameobj is 43/48.
  - Rule: a bool returning an `||`/`&&` expression compiles to `mov eax,1`/`xor eax,eax`, so slot 65 is bool.
  - No vtable is complete yet; the best are 64/65 and 64/67, and the gaps (ICF-folded bodies, about 10 undecompiled bodies) are in the report.
- **Batches p153–p156:** p153_sm 1/6, p154_aud 4/6, p155_aud 2/6, p156_cg1 3/6 (C_vt_003AC6F8 77/87).
  - p156 renamed CLobbyClient::Vfn15 to ListGamesRange, and the old name broke 45 net/online functions through harness/net/lobby_vstubs.h. esc20's full run caught it, I told p156, and it fixed the stand-ins; the includer re-check is clean.
- **esc23 (Opus): block layout, 6 of 11 attempted** (0x1785C0, 0x28310, 0x288A0, 0x2BEE0, 0x1CE920, 0xD6070).
  - Rules: blocks follow source order, except that an `if (A || B)` then-arm goes last. Identical exit blocks merge at the last copy, and goto targets go after the last test that reaches them. An else-arm that jumps back past the join means an inlined bool helper with several returns (IsSessionHost).
  - The B group (lazy saves) is unexplained: every small test placed pushes tightly.
  - Write-up: ltcg-matching.md "Block layout" and "Lazy saves"; experiments l01–l06.
- **Batches p166–p168:** p166_cg1 0/5 (lobby slot 11 is CreateIdentGame, stand-ins consistent), p167_world 1/5, p168_veh 4/5 plus 0x107FD0 flipped (C_vt_003B1108 10/18).
- **esc22 (Opus, 84 calls): switch lowering, 4 of 6** (0x6EE00, 0x68C50, 0x1B4A0, 0xE6160).
  - Rule: 1–3 labels give a dec/sub chain and 4+ a jump table; a cmp chain means the source was an if-chain. Break-only arms are dropped, but any statement keeps its label. A byte-index table is used iff 3R > 4t+12.
  - Write-up: ltcg-matching.md "Switch lowering"; experiments s01–s08.
- **Batches p162, p164, p165:** p162_veh 2/5 (crashprops 9/10), p164_aud 2/5 (stopped at its budget), p165_phys 1/5.
- **esc21 (Opus, 110 calls): dead stores, 5 of 9 matched** (0x116310, 0x159330, 0x147EA0, 0x147F90, 0xD3AD0).
  - Rule: overwritten default stores in a local struct survive only if a callee escapes the struct's address and a load through a memory-loaded pointer sits between the two stores. Stand-ins must therefore read and escape structs the way the real callees do.
  - Write-up: ltcg-matching.md "Dead stores"; experiments d01–d13.
- **Batches p160–p163:** p160_prof 2/6, p161_ai 2/6 (ai_016 24/47), p163_gm 1/3 (gamemodes_007 58/67). The score pool ≤0x200 is used up.
- **Batches p157–p159:** p157_aud 1/6 (CAmbientSlot::Reset now returns bool), p158_cg1 1/6 (CreateGame is virtual slot 43; includers clean), p159_fe 2/6. Fresh yields are down to 1–2 per batch.
- **integrate.py** now skips re-checking TUs that in-flight batches hold. Building them raced the agent for the same build/harness folder and caused false "Cannot open compiler generated file" alarms.
- **Full run, 2026-10-05 evening: 2,120 / 4,358 (48.6%), ltcgfull 1,685 / 2,912.** 0 DRIFTs, 0 ERRORs.
- **Consolidation pass 4 (Opus, ~95 calls): the final-link blockers in the backlog are cleared.**
  - The three stub-struct headers are deleted (vtstubs_p138.h, c_vt_003aae18.h, c_vt_003b11ec.h). Their 45 functions now sit on their owner classes, found with the new tools/vtref.py: CGameMode, CModeCOnline, CModeCStates, CModeSlots, the C_vt_003A9xxx modes, CPlayerFlow::Init, CNetRaceTask::GetLapCount, C_vt_003AAE18 (a CState) and C_vt_003B11EC.
  - CVehicleSoundSlot is now one class (vehicleaudiomgr.h).
  - Split audit: pad/timer and worldtime/profile_001 boundaries were moved. 0xEF060, 0xE2880/0xE2A60 and CRandom::Float (into C_vt_003AB368.cpp) went to their files. HEADER_INLINE markers are exempt from integrate's range check (file-split.md §7).
  - render2d_007's `g_2dState8F` is no longer static.
  - Also fixed: crashprops' g_flowCars type clash (an ERROR since p152). The TU is now 8/9.
  - Result: 2099 → 2107 harness matches with 0 lost; ltcgfull 1678/2885 (report docs/research/batches/consolidation4.md).
- **Batches p148–p152 (≤0x300):** p148_veh 3/5, p149_cg1 0/5, p150_cam 3/5 (cameratuning 13/20), p151_cam 1/5, p152_veh 1/5. Fresh yields are down to about 25%.
  - p149 shifted CNetSession by 4 bytes (an extra pad3a0[4] after replacing padding with fields). Two online_001 neighbours drifted, and the agent called it pre-existing. driftbisect showed HEAD clean, and the fix put online_001 back at 29/39. The task text now requires that replacing padding keeps the later offsets, with a size check.
- **R11 harness pass (r11a/r11b, Sonnet, 19 and about 70 calls): no gain.** Moving the aligned locals out of HarnessEntry in 20 drivers left every count unchanged, and lost matches in C_vt_003B1188 (10 → 8) and math_001 (8 → 7), where those locals stand in for the game caller's alignment. All drivers were restored. R11 explains individual cases, not a harness-wide artifact; r11scan.py's docstring says so.
- **esc19 (Opus, 108 calls): rule R11 found.** An aligned local or temporary (CVec2/CVec4/__m128/any `__declspec(align)`) written in a function's own body limits every callee, at any depth, to two scratch-register parameters; the third goes to the stack. The game mostly obeys it too; doubles, and aligned locals inside call-free inline helpers, don't trigger it. Experiments e44*.
  - Matched: C_vt_003AB368 went 4/11 → 8/11 (MoveSprite 0x487A0, InitGlow 0x4B1C0, AttachToPartner, AttachToSelf), by moving vector locals into helpers and out of HarnessEntry.
  - Open: callers that pass their own vectors' addresses still get three registers in the game (0xB6ED0/0xB8690, 0x3C0D0). 12 of the targets weren't reached.
  - Follow-up: `tools/r11scan.py` lists the drivers whose HarnessEntry writes aligned locals, which is a harness artifact where the game's caller has none.
- **Batches p144–p147:** p144_fe 3/7, p145_sm 2/5, p146_aud 0/4 (blocked by callees' conventions), p147_app 2/4 (CXmvMovie::Open's parameter order fixed).
- **Full run, 2026-10-05 midday: 2,088 / 4,358 (47.9%),** with 0 DRIFTs and 0 ERRORs. It was run after esc18 touched core/vec4.h and core/maths.h, which nearly every TU includes.
- **esc18 (Opus, 67 calls): inline asm audited.** All 15 live blocks are Criterion's own hand-written asm: MMX, cmov and fabs idioms that VC7.1 never emits, and the intrinsic forms compile differently (boottask fell from 16/16 to 2/16 with them). Each now has a `// HAND-ASM:` note and a portable `#else` body for the x64 port (FrustumTest included). The dead `if (0) __asm` pins became CONV_STACK_THIS(), and MinInt/MaxInt forward to core Min/Max. No forced asm was found. Write-up: ltcg-matching.md "Inline asm: when and how".
- **Tiny vtable stubs, final tally: 57 of 57 across p138, p139, p141, p142 and p143.** gameobj 40/45, gamemodes_007 57/65.
  - p143 forced two of its matches with naked asm, because the declarations said void. Replaced with C: C_vt_003B1204::Slot6 returns int and CSoundMgr::Slot2 returns bool, with the declarations and 7 stand-ins updated. Both still match, and all 46 includers are clean.
  - New rule (RULES and task text): no `__asm`/naked to force a match. It's allowed only for originals that are clearly hand-written assembly, like FrustumTest.
- **Batch p140_veh: 3 of 6.** 0x10D9E0, 0x111140 and 0x104D30 matched (vehicle_001 6/9). UnlinkSlot's body is under `#if 0`: it changes RestartDriver's convention.
- **Tiny vtable stubs (<0x18 bytes, `TINY=1` in mkbatch): 22 of 22.** The default cut had been skipping 86 of them. p138 matched 15/15 in 12 tool calls (gameobj 25/30, gamemodes_007 45/53) and p139 matched 7/7. Their placeholder stub structs live in include/game/vtstubs_p138.h etc. Consolidation item: fold them into the real classes' vtables.
- **Fix:** p134's `DrawFontString(..., const wchar_t *, ...)` in fenode.h broke C_vt_003AB4C0, because wchar_t is a typedef in VC7.1. fenode.h now includes <stddef.h>, and C_vt_003AB4C0 is 5/6 again.
- **Batches p135–p137:** p135_race 1/6 (0x164480 FlowSegDist), p136_world 2/6 (AdvanceLink, PickSpawnEntry; trafficmodels 26/38), p137_aud 1/6 (0x1CD9F0 PlayLooped). Mostly near-misses now; the fresh ≤0x200 pool in these subsystems is down to the harder functions.
- **Permuter batch 10** is producing again: applied 0x1782B0 (ai_016 22/42), 0xD61E0 (C_vt_003AB570 3/3) and 0x1CA5A0 (audioengine 51/66).
- **Morning batches p129–p134:**

  | Batch | Matched | Notes |
  |---|---|---|
  | p129_hot | 0/6 | hot neighbours paused |
  | p130_cg1 | 0/6 | render2d is getting hard |
  | p131_score | 2/6 | |
  | p132_app | **6/6 in 21 calls** | boottask 11/11 |
  | p133_app | 5/6 | boottask 16/16 |
  | p134_app | 1/5 | |

  - **0x197BE0 Func_197BE0, matched by hand:** the parameters are reordered to (a, flag, b, d), so the register homes follow R3's declaration order. Its 4 gamemodes call sites and 3 stand-ins are updated; score is 38/51 and gamemodes_007/013 are unchanged. Integrate's re-check of my own edit was clean.
- **Full run, 2026-10-05 morning: 2,006 / 4,358 harness (46.0%, +165 overnight), ltcgfull 1,577 / 2,728 (+163).** 0 DRIFTs, 0 ERRORs.
- **The permuter was dead all night.** Batch 9 crashed on its first function at 22:55 on 2026-10-04: a PermissionError on a best.cpp that a process from the killed batch 8 still held. Since then write() retries and falls back to a sibling name, and batch mode records any per-function exception instead of exiting. Restarted as batch 10 (150 s per function). Process note: check the log age at every integration (saved to memory).
- **Small frontend batches p122–p128:** p122 4/8, p123 3/6 (0x8E800 is not a function, just the shared epilogue of 0x8E0C0), p124 7/8 (C_vt_003AB4E0 18/18), p125 3/8, p126 2/8, p127 3/8, p128 3/6. Yields are falling now that the easiest small frontend functions are done.
- **Small frontend batches (8 functions ≤0x100 each), p118–p121: 25 of 32.**
  - p118: 7/8.
  - p119: 5/8.
  - p120: 7/8 (loadscreen 13/14, C_vt_003AB4E0 15/15).
  - p121: 6/8 (loadscreen 18/19).
  - Recurring near-miss, an open question: the game recomputes `(type+1)%5` with idiv where we constant-fold it (0xCE200, 0xCE250). The value probably isn't compile-time known in the original (a field or volatile).
- **Overnight batches p108–p117:**

  | Batch | Matched | Notes |
  |---|---|---|
  | p108_prof | 4/6 | |
  | p109_aud | 4/6 | audioengine 49/61 |
  | p110_cg1 | 2/6 | |
  | p111_prof | 4/6 | |
  | p112_aud | 1/6 | CAmbientLoop::Init now returns bool |
  | p113_score | 2/6 | score 35/45 |
  | p114_prof | 5/6 | plus 3 earlier near-misses flipped to MATCH once their real callees landed; profile_001 19 → 26/30 |
  | p115_cg1 | 5/6 | C_vt_003AC6F8 75/84; ListGames now returns int |
  | p116_prof | 1/6 | |
  | p117_fe | **7/8 in 40 calls** | small (≤0x100) frontend functions are the cheapest vein now |

  - p117's real BeginStepForward duplicated the C_vt_003AC03C driver's stand-in: that driver compiles C_vt_003AB4E0.cpp in. Fixed by dropping the stand-in and standing in the 5 new externals; back to 3/4.

- **Overnight batches p99–p107:**

  | Batch | Matched | Notes |
  |---|---|---|
  | p99_cg1 | 5/6 | online_001 27/33, math_001 6/9 |
  | p100_aud | 2/6 | |
  | p101_ai | 2/6 | 0x175250 also matched as a side effect; ai_016 20/36 |
  | p102_cg1 | 2/6 | BuildLangDir reverted: it regressed 0x1CC260 |
  | p103_phys | 1/6 | physics paused (p72 3, p74 1, p103 1) |
  | p104_aud | 5/6 | |
  | p105_aud | 3/6 | |
  | p106_ai | 1/6 | 4 permuter candidates |
  | p107_score | 5/6 | score 33/39 |

  p107's merge item, fixed: vehiclemodel called 0x1986A0 through a private `CProgressRetire` view. It now calls the real `CRaceProgress::Func_1986A0`, so the function has one name in the final link (vehiclemodel stays 13/20).
- **Batch p94_game (Sonnet, 75 calls): 1 of 5.** 0x27AD0 matched; four constant-register near-misses. Game batches are paused (p79 1, p94 1).
- **Batch p96_aud (Sonnet, 70 calls): 4 of 6.** 0x152720, 0x1CBBC0, 0x154270 and 0x1CBA60 matched (audioengine 46/55). FindListener is now `__fastcall`.
- **Batch p97_cg1 (Sonnet, 47 calls): 4 of 6.** 0x1B7CC0, 0x1B84E0, 0x1B7040 and 0x1B8750 matched (online_001 24/30).
- **Batch p98_race (Sonnet, 58 calls): 2 of 6.** 0x168170 OnMessage and 0x163F70 CFlowRecord::Begin matched (race_001 15/25, race_003 11/14).
- **My regression, now fixed:** the CLobbyClient slot-17 signature change (the DRIFT cleanup) missed harness/net/lobby_vstubs.h, which reaches lobbyclient.h through another header. 9 net/online TUs failed to build until p97's integrate re-check surfaced it. Fixed: online_002 2/4, net_013 3/5, net_014 9/12, netsession 9/11 and net_015–017, all at their annotated counts. Lesson: run integrate after my own header edits too (saved to memory).
- **integrate's signature check** now skips keywords (`__declspec`, `void` and so on) that the declaration regex had taken for function names. Those false positives caused re-checks of every TU, and a 10-minute integrate run.
- **Batch p92_aud (Sonnet, 38 calls): 6 of 6,** the first clean sweep (audioengine 43/50, audio_020 24/28). CMusicPlayerImpl::Func_1543B0 now returns bool.
- **Batch p93_cg1 (Sonnet, 50 calls): 2 of 6.** 0x1B85A0 and 0x1B86A0 matched. 0x1B8270 and 0x1B8300 keep a `mov [eax],3` store that ours drops as dead; the target is probably escaped or volatile memory.
- **Batch p95_aud (Sonnet, 62 calls): 5 of 6.** 0x1C9900, 0x1537C0, 0x14A200, 0x152E00 and 0x153B00 matched (audioengine 44/52, audio_020 27/31). CFeVoicePool::Acquire now takes bool.
- **Audio is the richest vein right now:** p77 5, p85 4, p89 5, p92 6, p95 5 of 6.
- **Permuter, re-tuned:** 61 of its 66 matches came within 150 s (median 6 s, 90th percentile 144 s), so batch 8 (300 s per function) was stopped and batch 9 started at 150 s. That doubles throughput for about 8% fewer matches. The 565 NONMATCHING functions ≤0x200 now include about 170 annotated since batch 8 began; the summary had 364 done and 66 matched, all applied.
- **Batch p90_veh (Sonnet, 61 calls): 0 of 6,** all near-misses (two are one store's position). The vehicle pool is getting harder; three of the last five vehicle batches matched 2 or fewer.
- **Batch p91_ai (Sonnet, 51 calls): 1 of 6.** 0x171D90 matched. C_vt_003B1204::Slot7 now returns bool, with its 3 stand-ins updated. 0x1727C0 is only an ESI/EDI swap (permuter).
- **Batch p88_ai (Sonnet, 48 calls): 4 of 6.** 0x171650, 0x1748D0, 0x1781C0 and 0x178100 matched (ai_016 16/26, C_vt_003B1204 4/4). C_vt_003B1204::Slot8 now takes bool.
- **Batch p89_aud (Sonnet, 69 calls): 5 of 6.** 0x155590, 0x1535C0 (returns bool), 0x1462B0, 0x14A3E0 and 0x1CD0D0 matched (audio_014 10/12, audio_020 23/27, audioengine 38/45).
- **Batch p85_aud (Sonnet, 66 calls): 4 of 6.** 0x142890 CAmbientLoop::Release, 0x1CA680 PauseVoices, 0x155630 PickTrackBank and 0x1CA4A0 OpenEngine matched (audioengine 37/44).
- **Batch p86_veh (Sonnet, 78 calls): 4 of 6.** 0x111680, 0x114E60, 0x119C90 and 0x1203A0 matched (surfaces 11/12, playercarrumble 16/20).
- **Batch p87_ai (Sonnet, 35 calls): 4 of 6.** 0x174E70, 0x174610, 0x174680 and 0x178830 matched (ai_016 9 → 13/21). The CRoadSeg additions are method declarations only, so no layout change.
- **The last 3 DRIFTs are cleared, so there are 0 DRIFTs and 0 ERRORs.**
  - harness.py (and its `--score` path) now prefers an exact symbol name over longer names that contain it. That fixed _DirtyMemFree and _DirtyMemAlloc.
  - CLobbyClient slot 17, 0x1BB4B0, got the signature its merge note asked for (`int Vfn17(int, PlayerListCb, void*)`, PlayerListCb = LobbyPlayerListCb), with its driver and lobbystubs.h stand-ins updated.
  - C_vt_003AC6F8 went from 68/80 to 71/80. All 7 other includers of lobbyclient.h are unchanged.
- **Full run, 2026-10-05: 1,841 / 4,358 harness (42.2%, +82), ltcgfull 1,414 / 2,451 (+81).** The only DRIFTs are the same 3 C_vt_003AC6F8 symbol lookups, with 0 ERRORs.
- **Batch p82_prof (Sonnet, 31 calls): 3 of 6.** 0x1B6F0, 0x1D010 and 0x1CED0 matched.
- **ResetProfile 0x1B5C0, fixed by hand:** it returns bool (savegame.h plus 2 stand-ins), and the reset counter increments after the second copy. MATCH; profile_001 15/20. screens_016 and savegame are unchanged.
- **Batch p83_cg1 (Sonnet, 51 calls): 4 of 6.** 0x1B7A40, 0x1B88F0, 0x1B79C0 and 0x1B6B40 matched (online_001 18/19). SPeerLink::Attach now returns bool.
- **Batch p84_world (Sonnet, 38 calls): 4 of 6.** 0x1A4490, 0x1A0F50, 0x1A33B0 and 0x19FEC0 matched (trafficmodels 24/32). Merge item: g_fxGlowOwner 0x5A9A00 needs a real definition for the final link.
- **Batch p79_game (Sonnet, 67 calls): 1 of 6.** 0x27500 matched (gamemodes_007 39/45). 0x16D00, 0x16EF0 and 0x170B0 are near-misses for the permuter. The vtable-store constructors 0x15790 and 0x15900 differ in store clustering.
- **Batch p81_score (Sonnet, 34 calls): 3 of 6.** 0x199BE0, 0x199CA0 and 0x194490 matched (score 28/33).
- **Batch p80_score (Sonnet, 25 calls): 5 of 6.** 0x199020, 0x194430, 0x1992F0, 0x199460 and 0x194380 matched (score 25/27). The cheapest batch yet.
- **Batch p78_prof (Sonnet, 43 calls): 5 of 6.** 0x1AF40, 0x1BD50, 0x1E180, 0x21BE0 and 0x21CE0 matched. It added code with 8 new externals to profiles.cpp, which broke the two harnesses that compile it in (game_006, profile_003, LNK1120); integrate's re-check caught it. Fixed with a shared harness/profile/profiles_deps.inc (game_006 6/6, profile_003 1/3). Since then the task text tells agents to stand in new externals for every harness that compiles in the edited file.
- **Batch p75_cam (Sonnet, 55 calls): 4 of 6.** 0x15B270 (C_vt_003A93D0::Fill), 0x160790, 0x160AD0 and 0x163C90 matched. Place and PlaceAt now return bool.
- **Batch p76_ai (Sonnet, 38 calls): 1 of 6.** 0x174880 AILaneRight matched.
- **Batch p77_aud (Sonnet, 36 calls): 5 of 6.** 0x1526A0, 0x142910, 0x1CB250, 0x1CCE50 and 0x1CD180 matched (audioengine 35/40). integrate's re-check caught camera_008 failing to link: its harness compiles in audio_019.cpp, and p77 added a function there with two new externals. Stand-ins added; camera_008 is back at 0/1 (NONMATCHING before).
- **Batch p74_phys (Sonnet, 69 calls): 1 of 6.** 0x17E7F0 matched. Near-misses for the permuter: 0x1280C0 (XMM roles), 0x12E3A0 (an xor that only the harness emits) and 0x12F820 (this in EAX vs EDI).
- **Remaining pool (≤0x200, unattempted):** about 950 functions, all in TUs already started: frontend 291, cg1 108, vehicle 75, ai 74, audio 73, profile 50, physics 37, game 35, score 33. Per-batch yields vary from 1 to 5, and the next batches rotate across subsystems.
- **Batch p72_phys (Sonnet, 51 calls): 3 of 6.** 0x187BE0, 0x1805B0 and 0x17E550 matched. The other three are scheduling or encoding near-misses.
- **Batch p73_rend (Sonnet, 56 calls): 2 of 6.** 0x1C82E0 Set2DMode and 0x1C0680 UiListExtent matched. 0x1C81C0 Draw2DTriangles is a near-match (register rotation).
- **Permuter batch 8 so far:** 5 more applied: 0x18FEF0, 0xF0D30, 0x1B98A0, 0xC3550 and 0x1042A0. The summary holds 65 matches from 349 functions tried.
- **Batch p70_veh (Sonnet, 59 calls): 2 of 6.** 0x108F90 Mat3Transpose and 0x10ED30 matched. The vehicle mid-size pool is thinning (p66 4, p68 5, p70 2).
- **Batch p71_rend (Sonnet, 63 calls): 4 of 6.** 0x1C6A20, 0x1C5F40, 0x1C66F0 and 0x31010 matched (render2d_006 10/17, radialblur 9/12). CFeCamera::Setup's signature changed, with its caller and stand-in updated.
- **integrate's signature check** now looks only at column-0 (free-function) declarations. Same-named methods in unrelated classes (Setup, Reset) had triggered long, needless re-checks.
- **Batch p69_rend (Sonnet, 55 calls): 4 of 6.** 0x2FFE0, 0x3FE10 CopyViewBlock, 0x2F260 and 0x1C1670 matched.
  - The agent put 0x3FE10 in a new file so that its caller 0x405F0 kept matching. Folded back into water.cpp (its tu_split range), so 0x405F0 is now NONMATCHING. The game's caller ignores the leaf's clobber set (it keeps the pointer in EBP); this is recorded as an open question in ltcg-conventions.md, alongside the container constructors.
  - integrate now warns when an annotated function lies outside its file's tu_split range, or when a file isn't a TU at all. The first audit found 6 such functions and 2 such files (see Backlog).
- **Batch p68_veh (Sonnet, 49 calls): 5 of 6.** 0x112170, 0x10FC50, 0x10E580, 0x11A720 LookAt and 0x11C720 matched (surfaces 9/9). 0x119C00 differs in one lea base/index swap (permuter).
- **The new signature check caught a real bug on its first run.** LookAt 0x11A720 was defined as `CMatrix LookAt(fwd, up)` but declared and stubbed in traffic as `void LookAt(CMatrix *out, fwd, up)`, a different decorated name that would have been unresolved in the final link. It's unified on the CMatrix form, with no loss in C_vt_003B1188 10/14, traffic_001 4/7 or surfaces 9/9. A whole-tree scan (build/sigscan.py) found no other real cases; the rest are harness-local helpers and legitimate overloads.
- **Fresh mid-size functions beat retries:** p66 and p67 matched 8 of 12 at about 46 calls each, against 1 of 12 for the constant-register retries.
- **Constant-register retries: 1 of 12.** p64_const (40 calls) matched 0 of 6, and p65_const (44 calls) matched 1 of 6: 0x32CA0 InitFlareQuad, with the zero stores first in the source. Most of the rest have a cause found but not reproduced:
  - 0x776D0 needs an entry-block use of 1 that wasn't found;
  - 0x848A0's five SetMode copies push the zero count over the threshold;
  - 0x19A10's game calls CPadRepeat::Update out of line for 5 sites and inline for 4. The header now models that split (noinline forwarder plus forceinline body), but pad still lands on the stack.

  Verdict: the rule explains these misses but rarely gives a cheap fix. What's left goes to the permuter.
- **esc17 (Opus, 96 calls): constant registers, 2 of 19.**
  - 0x1B5A80 CRaceClock::Init matched; it returns bool, and a kept-but-ignored return value pulls the constant into EAX.
  - 0x19CD10 CWorldStream::Update matched with `switch (Poll())`; an entry `cmp reg,1` had pinned 1 in EBX.
  - **Rule** (ltcg-matching.md "Constant registers", plus a RULES line): the compiler counts every use of the same constant value in a function, across all C types, before inline copies are merged. About 5 uses across calls, or 3 dword / 2 byte uses in a stretch without calls, give the constant a register. `switch` case labels don't count as uses.
  - 0x153F80's cause is known (five inlined StopTrack copies). 0x1B33A0 and 0x1B6310 hold a leftover variable rather than a constant, so they're a different problem. 12 targets weren't reached. Experiments: research/phase4/constreg.
- **Batch p63_hot (Sonnet, 51 calls): 4 of 5.** 0x86800, 0x86910 and 0x86A20 (these take a player argument) and 0x140480 matched. The real body replaced its stand-in file.
- **Batch p62_new (Sonnet, 70 calls): 1 of 4,** in 4 new TUs: 0x7CD40 FeProfileScreenStart. The online_003 driver didn't link, so I fixed it by hand (the eatrax.h include, g_menuFlow as alternatename storage, two stand-ins). 0xB4770 now compares and differs in its EBP frame.
- **Batch p59_hot (Sonnet, 48 calls): 3 of 5.** 0x7E960, 0x8AA40 and 0x86C60 matched. `C_vt_003ABE5C::Activate` now returns bool.
- **Batch p61_new (Sonnet, 54 calls): 2 of 4,** in 4 new TUs: 0xB4A90 (statkeys) and 0x19B110 (trackbloom). Split correction: 0xB4930 runs to 0xB4A82, not 0xB4A20.
- **Batch p60_hot (Sonnet, 73 calls): 0 of 5,** all near-misses. `CMusicPlayer::Func_153F80` now returns bool.
- **Yield check:** p56–p60 matched 1, 2, 3, 0, so the hot-neighbour batches are thinning out. The recurring near-miss cause, a constant 0/1 register (`tools/nmclusters.py`-style grep: about 45 notes mention it, about 20 as the main difference), went to esc17.
- **Full run, 2026-10-04 night: 1,759 / 4,358 harness (40.4%), ltcgfull 1,333 / 2,315.** The only DRIFTs are the 3 known C_vt_003AC6F8 symbol lookups, and there are 0 ERRORs. The whole-program figure rose only +10 for 33 new annotations in this round, against +40 for 27 in the round before. The D3D and frontend batches touched fewer of the lost functions.
- **Batch p56_hot (Sonnet, 67 calls): 1 of 5.** 0x8A940 PollPrompts matched. Near-misses: 0xB03B0 (alignment pad), 0x1A0600 (this in ECX vs EAX) and 0x88380 (permuter). `CTrafficRoute::Clear` now returns bool, with its 2 stand-ins updated.
- **Batch p57_hot (Sonnet, 64 calls): 2 of 5.** 0x86B50 and 0x78160 matched. 0x81140 and 0x81320 are a stack-frame seesaw (making either match breaks the other). 0xB31D0 waits on its callee 0xB3A80 (this EBX vs EDI).
- **Batch p58_d3d (Sonnet, 68 calls): 0 of 6.** Five near-misses annotated; 0x189040 is under `#if 0` because it regressed DrawEffect 0x188E10. D3D-caller yield so far: p55 4/6, p58 0/6.
- **Permuter:** applied 0xA2A20 (C_vt_003ABF34 21/31) and 0x16AF10 (ai_005 4/6).
- **Batch p55_d3d (Sonnet, 56 calls): 4 of 6** unattempted functions that call D3D: 0x1C51A0, 0x1C2080 and 0x1C1A60 (render2d_005 16/17), and 0x13FB0 CAppState::DrawDebug (app_002 3/3). Near-misses: 0x3D9E0 water (lea/push order) and 0x315C0 radialblur (ESI/EDI homes). Fresh D3D callers pay off better than retries; 48 more of them are ≤0x300 (`build/d3dcallers.py`).
- **Batch p52_hot (Sonnet, 100 calls): 4 of 6, plus a bonus.** 0x13F1D0 CAudioGame::Release, 0x154110, 0x809D0 (new TU C_vt_003ABFB4) and the bonus 0x153A20 IsIdle. Signature changes: OnlineFriendsActivate now returns bool, and C_vt_003AB568::Next returns CgsID (its stand-in updated).
- **Batch p53_hot (Sonnet, 96 calls): 1 of 6.** 0xCA700 matched. 0xF1DB0, 0x9F7D0 and 0x14ECB0 are near-misses; 0x1AA720 and 0xCF0D0 weren't attempted.
- **Budget note:** p52 and p53 both overran the 70-call cap, by 30% and 40%. Batches with large frontend TUs keep hitting it.
- **D3D retries, 2 of 9.**
  - **p50_d3d (58 calls): 2 of 6.** shadow.cpp is 7/7 (0x43DF0, 0x43EF0). It needed the real `D3DDevice_SetVertexShaderConstant4`, the real `XGMatrixTranspose` (the game calls xgmath; it isn't a hand-written SSE transpose) and an `__stdcall` RwMatrixMul. 0x3BFB0 is now only register homes, so it's left for the permuter.
  - **p54_d3d (35 calls): 0 of 3.** render_018 and render_020 now link the real library; the shader calls have the right shape, but the rep movsd scheduling still differs. For skids the real library doesn't help (SetFence stays inlined), so it went back to stand-ins.
  - Verdict: real libraries are necessary for D3D callers, but not enough on their own. 0x4FCA0 and 0x2DF00 are still to retry.
- **esc16 (Opus research, 71 calls): the D3D and XGRPH sections are named.**
  - The new `tools/cilmatch.py` links the CIL libraries into a DLL with /LTCG and every symbol forced in, then fuzzy-matches the result against the XBE: masked instructions, constants, callees. Key finding: each library object's functions sit together in the XBE in the same order as in that DLL, so confident matches pin down the ones between them.
  - D3D: 245 of 246 starts named (235 high confidence). XGRPH: 32 of 32. Results are in config/cil/d3dnames.csv, with hand-checked rows in config/cil/d3d_overrides.csv.
  - 259 new symbols.csv rows and 8 corrections. For example, 0x350EC0 is D3D::SwapFirstFlip, not a VBlank handler; 0x351490 is SetFence, not KickOff; 0x358FB0 is LazySetState.
  - RULES item 19 says which public API reaches each internal function. Method write-up: xbox-platform.md.
- **Batch p51_hot (Sonnet, 68 calls): 4 of 6.** 0x155420, 0x155330, 0x1CD760 and 0x6EF70 matched. 0x153230 (kept under `#if 0`) and 0xCB470 are left for the permuter.
- **ltcgfull: 1,283 → 1,323 / 2,282 (+40)** after p46–p49, esc15 and the permuter matches, from 27 newly annotated functions. Neighbours give back more whole-program matches than they add, so the hot-neighbour batches continue.
- **Batch p49_hot (Sonnet, 76 calls): 1 of 7.** 0x6AF90 OnButton matched. 0x6A7C0, 0x6AC10 and 0xB3020 differ only in the zero register and EBX placement. Three weren't attempted (0x14EB00, 0x6E4C0, 0x826F0). `COnlineScreen3ABE34::Activate` now returns bool.
- **mkbatch:** TUs held by an in-flight batch are skipped. That means a batch cut in the last 12 hours that has no report file yet, plus any `BUSY=` list for escalations. It came from p48 and p49 both drawing C_vt_003AC150.
- **mkbatch fix:** a `VAS=` cut didn't skip functions that another batch already held, so p46 and p47 both took 0xFC9F0. Fixed.

### 2026-10-03 (late evening): PS2 names applied, esc6, NONMATCHING clustering, first skills

- `tools/ps2apply.py` wrote the 116 high-confidence PS2 names into `config/symbols.csv` as metadata only: 82 new rows, 3 matching names noted, 31 differing names noted. It also repaired 13 malformed rows (unquoted commas, and one row that had swallowed the next). No source was renamed.
- **Escalation esc6 (Opus, 23 tool calls): +7.** The loadscreen NextList0..6 functions match when the source has one shared `return -1;` tail instead of a return per path ("Shared return tail" in ltcg-matching.md; one line in RULES.md). loadscreen went from 3/11 to 10/11.
- `tools/nmclusters.py` groups NONMATCHING notes by cause:
  - scheduling: 91;
  - calling convention: 74;
  - register allocation: 67;
  - inlining: 61;
  - push-ecx pad slot: 43;
  - block layout: 33;
  - XMM register choice: 25;
  - alignment frame: 24.

  esc7 was launched on the pad-slot cluster.
- Mid-size batches started: fresh small functions are nearly exhausted, so `MAXSIZE=0x200` with 10 functions per batch.
- `skills/` gained `subagent-cost-audit` (with costreport.py) and `decomp-batch-pipeline`, for community export.
- **Batch p22_veh (Sonnet, first mid-size batch, `MAXSIZE=0x200`): 7/10.** vehicle_001 is 5/6 and vehiclemodel 12/15. Cost: 78 calls and 8.0M re-read tokens, about 1.1M per match, against 0.1–0.75M for small batches. Mid-size is still worthwhile. `C_vt_003B11A0::Slot0` now returns bool (its header is used only by vehiclemodel).
- **Batch p20_fe (Sonnet, small): 5/5**, in two new TUs: C_vt_003AB5A0 4/4 and C_vt_003AC12C 1/1. widgetmgr.h gained declarations only.
- **mkbatch:** a cut that holds under 60% of the requested size now widens to up to 4 TUs, since small batches don't pay for an agent's fixed cost.
- **Batch p21_aud (Sonnet, mid-size): 8/10.** audioengine is 30/32 and soundmgr 2/3 (new TU). Cost: 114 calls and 20.6M re-read tokens, about 2.6M per match. That's high: the agent brute-forced 24 store orders on 0x135350, past its 8-attempt budget.
- **Escalation esc7 (Opus, 112 calls, 11.9M re-read): +2 (0xABB20, 0xAC720), plus rule R7c.**
  - **Rule R7c:** a callback whose address is taken in code is treated like an aligned call. It keeps its stack-argument pad, and the pad depends on its argument bytes. The prompt callbacks take `(ok, user)`, two dwords, not one.
  - In the original, functions whose address appears in code never realign; vtable-only ones realign 81 times.
  - **Data definitions (esc14):**
- 18 TUs still need their stand-in headers untangled before datadefs can apply: app/feloadtask, audio_014/017/020, audioengine, entitymgr, loadscreen, C_vt_003ABF94, screens_023, C_vt_003AB4D0/518/558/5A0, widgets_010, net_001, netsession, radialblur, render_009.
- Resolve its 81 address aliases and 14 type conflicts.
- Turn the 80 g_raceObj-internal globals into members.
- Make `app/racetask.h` compile on its own.

**Hot callees, follow-ups:** make SetText 0xC9240 and Refresh 0xD3AF0 return bool, in widgetmgr.h plus 7 stand-ins each (list in docs/research/batches/p44_hot.md); enable EntityMgr_Prepare 0x1AE340 (it needs ESI/EDI-input callee stubs); permuter runs for the large near-miss bodies 0xCBE40, 0xCCC90, 0xD4700, 0xD3F30, 0xD4180, 0x1C1B20 and the V02 state machines.

**Tooling:**
- The permuter should read `// HARNESS-LINK:` lines from drivers. It calls link_dll directly (esc9 follow-up). `ALIGN_TAKE` in harness/common/align.h.
  - **Status:** the pad is fixed in 13 callbacks, which still differ in the shared FeSetPrompt inline (backlog).
- **Batch p23_fe (Sonnet, mid-size, 4 fresh TUs): 7/10.**
  - TUs: C_vt_003ABF4C 2/2, screens_027 2/3, C_vt_003ABE9C 2/3, C_vt_003AC0B8 1/2.
  - Cost: 98 calls.
  - Merge items: `CChoiceView::Show`, `CExtrasList::Close` and `ScreenRefresh` should return bool (worked around with new names); fold `include/frontend/p23_fe.h` into the owning headers.
- **Batch p28_net (Sonnet, mid-size): 2/10.** C_vt_003AC6E8 is 25/35. Cost: 116 calls and 20.2M re-read tokens, about 10.1M per match. Most misses are one cause: a parameter in a callee-saved register (esc10). The false start 0x1037B0 was dropped.
- **Batch p31_rend (Sonnet, 6 functions): 2/6.** Cost: 4.3M re-read, about 2.2M per match.
- **Batch p35_phys (Sonnet, capped): 3/6.** physics_002 is 9/12 and corona 5/6.
- **A regression found and fixed:** gamemodes_007 0x277E0. p43_hot added Slot50b/51b/Slot59(int) to CModeIface. CModeIface66's Slot50/51/59() then became new slots instead of overrides, which moved Slot66 three entries. Fixed in modes007.h; gamemodes_007 is 38/44.
  - It surfaced as a DRIFT line in a full run: 1,712 / 4,358, 0 ERRORs.
  - **driftbisect bug:** mixed path separators listed the driver twice, so every check failed and every verdict read "already failing". Fixed. The re-examination after the reboot confirmed the morning's verdicts anyway (see the 2026-10-04 evening entry).
- **Batch p45_hot (Sonnet, hot neighbours): 2/3.** 0x6F900 C_vt_003AC108::OnMessage matches (that TU is now 10/10) and 0x289D0 V02 matches (gamemodes_013 59/70). 0x1C99D0 FindBankSound is a full body, NONMATCHING.
- **Batch p44_hot (Sonnet, hot neighbours): 0/3, all near-misses.** 0xD3AF0 Refresh and 0xC9240 SetText return bool where the shared declaration says void: change it together with 7 stand-ins each (backlog). 0xCDDD0 differs only in one path's register allocation.
  - **Mishap:** the agent's own shell redirect emptied C_vt_003AB490.cpp. It was caught (the TU showed "no harness result") and the agent rewrote the file from its context; it's back at 1/2.
  - **Guard:** integrate.py now warns about any tracked src/harness/include file that is empty, or has lost more than half its lines, against HEAD.
- **datadefs applied:** 33 TUs (7 whole subsystems, then 25 TUs one at a time). Each was checked with its own harness and every TU that compiles it in. 18 TUs were reverted because shared stand-in headers define the same globals (LNK2005). **ltcgfull is unchanged at 1,283 / 2,255,** as esc14 predicted: definitions alone don't move it, but the final link needs them in their owning TUs.
- **`tools/hotlist.py`:** ranks the undecompiled functions by how many whole-program losses they border (443 lost, 673 neighbours). The big hot callees are done; the top neighbour now borders 10. A rollout script's reverts had left 18 stale ERROR entries in build/progress.json; they were re-measured and are fine.
- **Batch p42_hot (Sonnet, hot callees): 1/3.**
  - **0x1CD8D0 Play:** matches; audioengine is 31/33.
  - **0x1C1B20 SetupFontText:** a real body, NONMATCHING (scheduling and temp slots); render2d_005 is 12/13.
  - **0x1AE340 EntityMgr_Prepare:** the full body is written but compiled out (`#ifdef B3_ENTITYMGR_PREPARE_BODY`). Compiling it in regresses BeginFrame and BeginReplayFrame until its callees get ESI/EDI-input stubs (drafts in build/agent_p42_hot/). entitymgr is 16/19.
  - No regressions.
- **Batch p43_hot (Sonnet): 3 complete V02 state-machine bodies (0x284E0, 0x27DE0, 0x2B690), all NONMATCHING.** In 0x284E0 the game keeps 13 in ESI and 1 in EBX where ours uses immediates; the other two weren't diffed. No TU lost a match: gamemodes_009 10/12, 011 5/8, 013 58/69. esc14's "69 gamemodes losses" were this batch's edits in progress.
- **Escalation esc14 (Opus, 123 calls): `tools/datadefs.py` plus escape modelling. ltcgfull went from 1,255 to 1,283 / 2,249, with 0 lost.** docs/research/data-definitions.md.
  - **Escape, not definition, matters.** 483 definitions alone changed nothing. ltcgfull now exports escaping data and generates stand-in definitions under build/ltcgfull/.
  - **Deny list:** `config/data_noescape.csv` lists 21 globals measured not to escape (mostly 0x4A1B98–0x4A1F70, which look like statics).
  - **datadefs:** it places 200 of the 803 unresolved globals in 51 TUs and refuses 603 with reasons (211 owner ambiguous, 112 unbounded arrays, 81 address aliases, 80 should be g_raceObj members). It was applied to camera and hud (12 definitions).
  - **`.bss` order:** placeholder names give chance-level order (783 of 1,543 pairs inverted), so names must be chosen with bss-order.md before the final link.
- **Batch p41_hot (Sonnet, the next hot callees): 1/5, plus 4 full bodies.** 0xD45E0 matches. 0xD3F30 is only an xmm5/xmm6 swap and 0xD4180 only one stack slot. The stand-ins for AddHint, Func_D4180, Func_D45E0 and Func_D4C80 are replaced by the real functions, and all 66 includer TUs are clean. C_vt_003AB5D0 is 5/10 and C_vt_003AB5A0 4/7.
- **Escalation esc13 (Opus, 145 calls): 31 of the 47 name mismatches fixed. ltcgfull went from 1,234/2,240 to 1,252/2,244; harness 1,708 before and after, no file lost a match; dupsyms 0.**
  - **Pattern:** inline forwarders on the caller's view class (or a typedef), with the harness stand-ins moved to the real name.
  - **Not real mismatches:** 5 were false positives. 0x1356A0 and 0x194400 are header-inline COMDATs picked from another object, not names. 0x17DF50 needs convention work.
  - **Left:** 11 follow-ups (mostly frontend; 0x1C67D0 has a CFont clash).
- **Batch p40_hot (Sonnet, the hot callees): 1/4, and 3 full bodies.** 0x63670 CFeFade::Reset matches. 0xCBE40, 0xCCC90 (really Release) and 0xD4700 are complete: frame, convention and control flow match, with only ESI/EDI allocation and a hoisted -1.0f left. They're queued for dedicated permuter runs. Func_D5DA0 now matches against the real 0xD4700. 5 new stand-in-only declarations (0xCC080, 0xD3F30, 0xD4180, 0xD45E0, 0xD4C80) are the next hot callees.
- **Research escalation esc12 (Opus): ltcgfull went from 773 to 1,234 / 2,240 (it keeps 71% of harness matches, up from 46%).** docs/research/ltcgfull-gap.md.
  - **Tooling fixes:**
    - every `/FORCE:UNRESOLVED` reference landed on the image base and failed the address-mapping check (239 false losses);
    - overloads came out "ambiguous";
    - functions reached only through a vtable or callback are now recovered (216).
  - **The remaining 488 losses:**
    - 415 are callers or callees not decompiled yet (316 a callee);
    - 34 call a decompiled function under another name (47 merge items);
    - 19 have a wrong harness stand-in;
    - 4 differ because data globals are undefined;
    - 15 fail symbol lookup.
  - **Rule:** whether a global's address escapes changes store scheduling, so the final link needs real, typed data definitions (809 unresolved today).
  - **Plan, in order:**
    1. the hot callees;
    2. the name mismatches;
    3. typed data definitions.
- **ltcgfull ran clean (0 compile failures): 773 / 2,240 annotated functions match in the whole-program link,** against 378 / 922 before wave 4. `tools/ltcggap.py` shows only 46% of harness matches survive. The biggest losses are C_vt_003AC6F8 64→13, gamemodes_013 58→13 and gamemodes_007 38→9, and 168 files lose all their matches.
- **ltcgfull link blockers fixed.** It hadn't run since wave 4 and now hit:
  - **Two duplicate COMDATs:** two different functions named CompareByFloat4 (0x1AAEE0 is VehicleDistanceQSortCallback, its PS2 name), and two different classes named CAmbientAudio (audio014's is now CAmbientSlots).
  - **8 src files including the harness-only `common/conv.h`** (now `core/conv.h`).
  - **New guard:** `tools/dupsyms.py` finds same-signature definitions across TUs (0 now), and RULES.md forbids harness includes in src/.
  - **Side effect of the fix:** physics_003's stand-ins moved to `physics_003.shadowdeps.cpp`, because entitymgr's stand-ins include physics_003.render.cpp too.
- **Permuter:** 247 of about 480 targets done, 44 matches. All 24 real ones are applied; the other 20 were already fixed by agents. `skills/source-permuter` was written, and `skills/decomp-batch-pipeline` gained today's guards.
- **Escalation esc11 (Opus, 105 calls, 10.8M re-read): +1 (0xE1130), plus rule R8b.**
  - **Rule R8b:** a float or CVec4 copied before a branch and reassigned inside it takes the lower XMM register; copying at the top of each arm gives XMM0.
  - **The 0x56200 XMM part** is fixed through an XmmBusy4 stand-in.
  - **Triage:** only 7 of the 32 "XMM" notes really differ in XMM numbering alone; the other 25 just mention a register. **So nmclusters' keyword clusters overstate cluster sizes:** triage before escalating.
- **Batch p38_fe (Sonnet, capped): 1/5.** moviegains is 1/2. Activate and Func_84E20 now return bool in screenmgr.h, with stand-ins updated.
- **Batch p39_cam (Sonnet, capped): 1/6.** cameratuning is 8/12.
- **Batch p37_fe (Sonnet, capped, frontend online): 1/6.** C_vt_003AC0C0 is 6/10. 2 near-misses go to the permuter; 3 wait on stand-in conventions (Setup 0xD0150, SkipBlockHeader, SetupTextBox).
- **Batch p36_fe (Sonnet, capped): 4/5, plus 0x6F500 (+5 in total).** C_vt_003AC108 is 9/9 and C_vt_003AC174 1/1. Cost: 61 calls. Rule: with two calls that differ in one argument, load the locals first, then an if/else whose fall-through arm is the `!= 0` one.
- **Full run with build-failure detection: 1,692 / 4,358 (38.8%), bytes 207,857 / 1,755,448 (11.8%).**
  - One TU failed to build: physics_003, a real regression found by bisecting. Wave 4 (3dbdaab) gave src/render/shadow.cpp new callees, but physics_003's harness compiles shadow.cpp in without them, so it was silently 0/0 from then on. It's fixed (stand-ins added) and back to 3/3.
  - Three DRIFT lines were a timing artifact of applying permuter matches during the run; all three TUs are clean.
- **11 permuter matches applied** (batch 6, regression-checked, 0 restored): race_001 +2, fx_001 +2 (now 10/10), awarddebug, valuedb_001, sparks, filedevice, gamedata, hud_001, ai_004. 13 more were already applied, by agents or earlier. `--apply-matches --skip <tu>` leaves TUs that batches are editing alone.
- **Batch p34_veh (Sonnet, capped, leftovers in started TUs): 1/6.** surfaces is 7/7. Leftovers keep yielding poorly, so they go to the permuter.
- **Silent build failures found and fixed (2026-10-04).** The frontend rerun showed 7 TUs at 0/0 with no ERROR, because harness.py exits 1 both for "differs" and for a failed build.
  - **p31_rend** overwrote the existing `include/frontend/fetext.h`, which broke C_vt_003AB500 (8/11) and flow_001 (5/5). It's restored, and p31's declarations moved to `textsprite.h`.
  - **p33_fe's** `SetText(bool,bool)` change broke 3 stand-ins that defined the old signature. They're updated, and C_vt_003AC084, C_vt_003AC08C, xblserver, C_vt_003AC03C and screens_027 are back.
  - **progress.py** now reports a TU with annotations but no results as ERROR, with the compiler message.
  - **integrate.py** re-runs every TU that includes a header with deleted or changed lines.
  - **The task text** forbids overwriting existing headers.
- **Batch p33_fe (Sonnet, capped): 4/6.** C_vt_003AB4C0 is 4/5 and C_vt_003AC1B0 1/1.
- **Escalation esc10 (Opus, 111 calls, 12.2M re-read): +4 (0x18E2A0, 0x101080, 0x100B00, 0x1633F0), plus rule R7d.**
  - **Rule R7d:** a parameter arrives directly in EBX, or goes to the stack and is reloaded (`push ebx; mov ebx,[esp+N]`), depending on whether the harness caller is stack-aligned. The function body doesn't decide it, and the original's form is read from the target's first instructions.
  - **Direct form:** call it from a driver function with no CVec2/CVec4 locals or temporaries and no ALIGN_PROVIDER.
  - **Stack form:** call it from a noinline helper with an escaping CVec4 local plus ALIGN_PROVIDER.
  - 5 more net functions now pass parameters like the game but differ in the body.
  - Open: 0x121C00 stays on the stack even from an unaligned caller.
  - The vehiclemodel 0x18E050 drift was esc10's in-flight edit and is matching again: vehiclemodel 13/15, cameratuning 7/9, C_vt_003AC6E8 27/35, no DRIFT.
- **Escalation esc9 (Opus, 114 calls, 12.3M re-read): +2 (0x158920, 0xF3000), plus the global inlining budget.**
  - **Finding:** VC7.1's LTCG inliner has one budget for the whole program. Loop call sites are inlined first; the full game runs out, so mid-size inline helpers are called out of line at the other sites. A small harness never runs out. It was shown with `/d2:-inlT<n>` and with 1,500 extra loop call sites.
  - **Recipe:** a driver line `// HARNESS-LINK: /d2:-inlT<n>`, with n chosen by `tools/inlsweep.py`. harness.py and the permuter both read it; the permuter's start score agrees with the harness (0x135DC0: 20).
  - Five drivers carry it. The 0xA2640 group needs a joint fix, because a low enough T loses 3 matches elsewhere in that TU.
  - The final full link should reproduce this by itself.
- **Batch p32_fe (Sonnet, 5 functions, capped): 3/5.** C_vt_003ABE6C is 2/3 and C_vt_003AC0C8 1/2. Cost: 64 calls.
- **Batch p29_gm (Sonnet, mid-size, cut before the call cap existed): 3/10.** gamemodes_007 went from 37 to 38/44 and gamemodes_013 from 56 to 58/68. Cost: 184 calls and 40.4M re-read tokens, about 13.5M per match. Compare the capped batches: p30_cam 58 calls and 5.3M, p31_rend 53 calls and 4.3M. **The 70-call cap works.**
- **Strategy change:** mid-size batch yield is falling (2/10, 2/6) while cluster escalations cost 0.1–0.3M per match. Escalations now get priority; batches continue at a lower rate.
- **Batch p30_cam (Sonnet, the first 6-function batch with the 70-call cap): 4/6.** C_vt_003AA0C4 is 3/3 and players 1/3. Cost: 58 calls and 5.3M re-read tokens, about 1.3M per match, against 2.3–6.4M for the 9–10-function mid-size batches. The two misses wait on the out-of-line CMatrix::GetQuat convention and the aligned frame.
- **Escalation esc8 (Opus, 56 calls, 3.5M re-read): +12 of 13 prompt callbacks, about 0.3M per match, the cheapest run yet.**
  - **Cause:** the callers' source shape. The game calls the inlined FeSetPrompt once in each if/else branch, and the compiler merges the copies; one call after the if/else gives different registers. onlinefe.h is unchanged.
  - **Stand-in fix:** the SetPromptTexts (0xCBE40) stand-in holds a CVec4 (an `and esp,-16` function).
  - **Left:** 0x94F90 waits on the C_vt_003ABF94-wide EnterBrowse `this` register (game EAX, ours EDI).
  - **Frontend rerun:** no DRIFT, 1,652 matched in total.
- **Batch p25_hud (Sonnet, mid-size): 4/9.** hud_012 is 4/5, strikeout 10/14, hud_008 0/2 (new TU). Cost: 143 calls and 25.7M re-read tokens, about 6.4M per match. Response: mkbatch defaults to 6 functions above 0x100, and tasks cap a batch at about 70 tool calls.
- **costreport:** shell edits (python heredocs, `sed -i`, `cat >`) were being counted as "search". Re-classified, mid-size cost is mostly real edit-and-test iteration (docs/research/inference-cost.md section 8).
- **Batch p27_race (Sonnet, mid-size): 5/10.** race_001 is 12/20 and race_003 9/13. Cost: 94 calls. The false start 0x164270 (inside 0x164200) was dropped.
- **Drift. The verdict was put in doubt later on 2026-10-04 and then CONFIRMED.** A path bug in driftbisect meant it could never report a match. build/redrift.py re-ran all 40 functions with the fixed tool, and every one still fails at its TU's last edit before the mark. The original text:
  - `tools/driftbisect.py` (binary search in scratch worktrees, validated by reproducing C_vt_003AC6F8's 64/80 at 2e92ce9) showed all 43 differing functions already failing at their last edit. They were annotations that never held: 19 TUs, mostly from the wave-4 commit saved at the session limit.
  - `tools/markdrift.py` marked 40 of them NONMATCHING. hud_012 and race_001 were skipped because batches are editing them.
  - The match count was never inflated: it comes from harness results.
- **Full progress run with DRIFT: 1,636 / 4,358 (37.5%), bytes 197,927 / 1,755,448 (11.3%).**
  - 46 functions are annotated as matching but fail the harness (43 differ, 3 have symbol-lookup problems).
  - Clusters: C_vt_003AC6F8 10, C_vt_003AB568 5, C_vt_003ABF94 5, ai_005 4, world_009 3, C_vt_003A939C 3, plus singles.
  - The first bisect showed C_vt_003AB568 already failing at its last edit (9a48627, the wave-4 commit made when the session limit stopped agents mid-task): annotations that never held.
- **Batch p26_score (Sonnet, mid-size, first batch with tryfn and the stricter budget): 8/10.** score.cpp is 19/20. Cost: 54 calls and 5.5M re-read tokens, about 0.69M per match, against 2.3–3.7M for the previous three mid-size batches.
- **integrate.py:** now filters progress by the exact TU path. A bare stem like "score" ran every score TU and printed the wrong one.
- **Batch p24_ai (Sonnet, mid-size): 5/10.** ai_014 is 4/9 (CB3AIAvoidance/Map) and C_vt_003A94F4 1/1. Cost: 104 calls and 18.5M re-read tokens, about 3.7M per match, the most expensive so far. The agent ran past its budget by counting a variants.py batch as one attempt. The task text now counts every variant and points brute-forcing at the permuter.
- **Measured cost of the mid-size batches:** 1.1M, 2.6M and 2.3M re-read tokens per match.
  - Costreport's "search" bucket (41–60%) was mostly mislabelled. It included about 25 turns per batch of agents running their own wrapper scripts (`blk.py`, `show.py`, `sm.py`) to cut harness `--show` output down to one function.
  - **Fix:** `tools/tryfn.py 0x<va>` and `harness.py --only`. RULES.md and the ctxpack run line now point at tryfn.
- **progress.py:**
  - prints `DRIFT` lines for functions annotated as matching whose harness result differs;
  - filtered runs now merge into build/progress.json instead of overwriting it.

  It found 5 drifted functions in C_vt_003ABF94.
- This file was restructured into current state plus history. The superseded "Opus small-batch rounds" item became history.

### 2026-10-03: PS2 prototype maps -> real names (proposals)

- The user supplied four CodeWarrior link maps of a June 2004 PS2 build (`build/*.MAP`, untracked, third-party: never commit). `tools/ps2map.py` parses the text map (call tree, sections, unreferenced list; GCC 2.9x demangler) and the version-1 binary maps (264-byte records, `.text` only) into `build/ps2/`. Facts: CodeWarrior emits a file's functions in reverse source order when optimising; vtable slots = (size-8)/4; `__vt__X` children in the call tree are virtuals in reverse slot order.
- `tools/ps2correlate.py` proposes names: 352 Xbox functions (116 high, 103 medium, 133 low) and 77 TUs (14 high, 11 medium). Spot-check of 20 high proposals against existing names: 17 agree, 3 class-only, 0 conflicts; decoy control gives 0 high/medium. Found that the Xbox link order follows the PS2 link order in some regions (AI, score, world/traffic, game-mode logic) and is alphabetical by file in others (HUD, online front end, sound, `Gt*`), and that several provisional TUs hold more than one source file (`ai_016` = B3AIDriver + B3AILane + B3AITarget). Proposals only: nothing in `src/`, `include/` or `config/` changed. Details and how to apply the names: `docs/research/ps2-map.md`.

### 2026-10-03: Source permuter

- Added `tools/permuter.py`, an unattended source permuter that makes no model calls. Its generic core is in `tools/permuter_core/`: a C/C++ statement tree, 25 weighted mutators, and hill-climbing with restarts and a cleanup phase. A Burnout 3 adapter compiles each variant with the TU's driver and stand-ins, as `progress.py` does. `harness.py` gains `--score <va>`, a weighted instruction edit distance where 0 means MATCH, and its build was split into `compile_obj`, `build_support` and `link_dll` (behaviour unchanged). Docs: `docs/research/permuter.md`.
- Throughput: about 0.28 s per cycle on one worker; it saturates at about 14–18 variants/s from 12 workers up.
- Validation: 0x1A5880 and 0x1A4420 (`trafficmodels`) reached harness MATCH, and 0x1A5880 was applied (`trafficmodels` 14 → 15 of 25, no regressions). 0x14FC30 went from 22 to 11 and 0x1BC310 from 26 to 22. 0x1BC250 and 0x2AEA0 didn't move. The 0x1A4420 match needs an odd pointer copy, so it was left in `build/permuter/` for review.


### 2026-10-03: Sonnet small-batch loop and Opus escalations (1,105 → 1,587)

- **The loop:**
  - lean Sonnet `decomp-worker` batches (10–15 functions, at most 2–3 TUs, fresh TUs first);
  - cut with `tools/mkbatch.py`; context pack from `tools/ctxpack.py`, with RULES.md folded in and read in one call;
  - filed with `tools/integrate.py`;
  - escalations go to Opus `decomp-escalation`, and only for shared causes.
- **Escalations:**
  - **esc1:** stack-alignment parity, +5. `CQuatPos::ToMatrix` 0x13E50 is a plain function, linked via `<tu>.app001.cpp`.
  - **esc2:** the canonical CRandom step `a=(a<<16)+(a>>16); a+=b; b+=a;`, +10.
  - **esc3:** XMM register choice for float parameters follows the callee's own allocation (R8, `harness/common/xmmparam.h`), +5.
  - **esc4:** argument evaluation order is right to left in declaration order, `this` last. Header fixes for Utf8ToUnicode, FormatStrUnit and WStrCpy, and the aggregate-aliasing rule.
  - **esc5:** stack-alignment rule R7b (`harness/common/align.h`, `tools/alignscan.py --hint`, `CONV_ALIGN_NEED()`), +8. It ran to 270 tool calls, so escalations now have a cap of about 120 calls.
- **False starts:** `tools/falsestarts.py` found and removed about 60 false function starts (mid-instruction). mkbatch skips the "inside prev" suspects.
- **Shared headers:** the twod.h vs D3D8.h clash was fixed at the root: `D3DDevice_SetPalette` returns void.
- **Measured:** fresh TUs match far better than leftovers (11/12 vs 1/5). Lean small batches cost about 0.1–0.75M re-read tokens per match, against 75–147M re-read tokens per long-running agent.

### 2026-10-03: Inference-cost measurement and model pilot

- `tools/costreport.py` showed that cost ≈ API calls × context size, with output negligible. Orientation took about 40% of a batch's cost and the starting context about 30% (docs/research/inference-cost.md).
- Built the context pack (ctxpack v1 → v2) and RULES.md. The lean agent definition (`tools:` restricted) cut the starting context from 37k to 12k tokens.
- **Model pilot** (docs/research/pilot-models.md). It was confounded: agent definitions load at session start, so the "Opus" small batches actually ran on Sonnet. The user chose **Sonnet in small fresh batches**, with Opus only for escalations, headers and research.
- The Opus small-batch rounds were paused at the user's request at 1,105/1,504 (19b67d2) and replaced by the Sonnet loop above.
- `tools/queue.py` was renamed `workqueue.py` because it shadowed the stdlib `queue` module.

### 2026-10-02/03: Wave 4 (251 unstarted TUs, 9 agents)

- Launched as 9 long-running agents (`config/waves/wave4.json`).
- Stopped early on 10-02 to save usage: partial work was committed in 9a48627 (776/1,021, 0 lost).
- A Sonnet pass on the remainder, with frontend-online helpers, finished on 10-03 at 988/1,356 (10ed56a). Most of each group's list was left for small batches.
- The cost of these long agents (75–147M re-read tokens each) is what led to the cost measurement and the small-batch loop.

### 2026-10-02: Wave 3 and consolidation 3

- 8 agents covered 166 TUs (`config/waves/wave3.json`; reports in docs/research/wave3-*.md).
- Render agent E stopped at its session limit after 3 TUs; its leftovers are in the backlog.
- Consolidation 3 (docs/research/consolidation-3.md) took the harness from 679 to 684 with 0 lost; ltcg-full was 339/891. Merged:
  - one CFileDevice;
  - RegisterFloat order;
  - audio_005/009 on soundcore stand-ins;
  - 0x1C6850 = CFeTexDict::Alloc;
  - widget_standins.h;
  - CurrentStateId/ChangeState in cg1/statemachine.h;
  - CNetTransport in xnetlink.h;
  - the buddy API signatures;
  - CSub → CSeriesView;
  - ClampF in maths.h;
  - audio/musicplayer.h;
  - assorted render items.
- Switch rule found: write cases in the order their code appears, and duplicate identical case bodies instead of sharing labels.

### 2026-10-02: `.bss` order solved; convention rules

- **`.bss` order** (docs/research/bss-order.md): it's a Jenkins-style hash of the plain identifier (C1xx.Dll, seed 0xB170A1BF, 1,024 buckets).
  - Zero-initialised globals go by bucket ascending, then most recently declared first.
  - `$S<n>` globals use min(bucket(name), bucket($S<n>)) descending.
  - Re-verified on 200 fresh names. The original fits 498 of 526 TUs.
- **Convention rules** (docs/research/ltcg-conventions.md, `tools/convprobe.py`, `harness/common/conv.h`): how LTCG picks custom register conventions, with recipes for stand-ins. This was the biggest blocker every agent reported.

### 2026-10-02: Wave 2 and consolidations 1–2

- **Consolidation 1** (docs/research/header-consolidation.md): shared core headers (vec2/vec4, maths, hconst H1–H7), the state machine moved to `include/cg1/statemachine.h`, and the render merges. Harness 138 → 155, ltcg-full 87 → 91.
- **Wave 2:** 7 agents (`config/waves/wave2.json`). All 7 were interrupted by the session limit and resumed via SendMessage.
- **Consolidation 2** (docs/research/header-consolidation-2.md): harness 378 → 380, ltcg-full 200 → 202, 31 split rows corrected.
- `tools/variants.py` (variant tester) and `tools/ltcgfull.py` (whole-program LTCG link) were added.

### 2026-10-01/02: Wave 1 and the HUD pilot

- 6 agents covered 94 leaf TUs (`config/waves/wave1.json`, bottom-up levels in `config/waves/tu_levels.json`), plus a HUD pilot.
- All were interrupted by HTTP 429 at the session limit, then resumed and integrated.
- The harness gained tail-call-aware function extents, a 1:1 address-mapping check and a CRT stub lib.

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

### Phase 1 and 2 checklists (final state)

#### Phase 1 checklist

- [x] 1.1 Recreate the XBE wrapper. Header layout, certificate, logo, title/save images and init flags are reproducible with imagebld options; the signature, certificate timestamp and tail are copied. See `docs/research/phase1-xbe-container.md`.
- [x] 1.2 Compiler flags settled: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL` (the remaining alternatives produce identical code; see `docs/research/flags-investigation.md`)
- [x] 1.3 Check XDK library code against the real `.lib` files. XMV, WMADEC, XPP and DSOUND match 99–100%; XONLINE and XNET match 91–95% (the hotfix differences); D3D is LTCG and only checkable at link time. Tool: `tools/libmatch.py`; table in `docs/research/xbox-platform.md`.
- [~] 1.4 Test the LTCG harness on 5–10 real game functions. 7 functions match, covering custom conventions (EAX/ECX/EDX/ESI `this`, a float in XMM0, callee-pop). **Verdict so far: option A is viable.** Still to do: multi-file cases to test cross-file inlining.
- [x] 1.5 Work out how LTCG orders functions. It keeps object link order and definition order, just like non-LTCG builds, so source files are contiguous runs (see `docs/research/ltcg-matching.md`).
- [x] 1.5b Work out how LTCG lays out **data** (`docs/research/ltcg-data-layout.md`, 51 experiments in `research/phase1/dataorder2/`). Non-LTCG data comes first and LTCG code first. Literals come per module in link order, each in reverse textual order. One global const block, then a float pool in code-generation order (it starts at `0x3B1684` in the original). `.bss` is ordered by a hash of the names. Initialisers go in `.text$yc`; LTCG promotes constant ones to static only up to the first opaque call. Implies RenderWare, the EA SDK and the voice wrapper are non-`/GL`.

#### Phase 2 checklist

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
