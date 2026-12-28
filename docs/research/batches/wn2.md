# wn2: names that say something else than the thing is (list only)

List: `build/names2/wn2.csv`, 123 rows: 25 classes, 55 members, 11 functions, 4 methods, 4 globals, 6 constants, 4 parameters, 14 files (kinds `local`
and `file` are not known to `applynames.py`: parameters by hand, files with `renamefiles.py`). Nothing was changed or built.

**In the symbol of a `// FUNCTION:` line**: `CRacerTags` (0x17E2F0), `UpdateRaceResults` (0x18E890), `CLightVolume` (0x393C0, 0x3A3C0). No other row is.

## Settled by reading
- **`CVehicleSoundSlot` against `SlotView`: both layouts are right, of two classes.** From +0x98 a slot has its second voices (LoadSet 0x149FE0). `SlotView`'s
  curve at +0x9C is `CVehicleSoundBank::m_curve`: 0x149DB0 has one caller in the game, 0x149906 in `CVehicleSoundBank::Update`, which casts itself to a slot.
  Wrong is the type of `EngineListenerResponse`'s last parameter: it should be `CVehicleSoundBank *`, and `SlotView` can go.
- **`SModeTimer` is `SFxTimer`**: same object (head of `g_effectsManager`), same three fields. `CScreenFade` (world/environment.h) is a third copy, and the
  only one with a function (Update 0x188750): keep that one. State 1 is the white pulse, 2 the blue-white flash.
- `CRaceResults` is the original's `CB3RacePosition`, `CTrackBloom` its `CB3StaticTrack` (PS2 function lists in the same order; our `ps2map` pairs are "low").

## Stays
- `CB3HUDLap` and `CB3CameraEditor`: PS2 symbols, the original's own names. `CB3Game` is right, only its file `raceobj.h` is not.
- `CMgrObj::m_score` is gone since vw4; `m_score` in `flowrecord.h` is a real score. `zeroA` / `zeroB` are `contactPair` / `crashInfo` now (a note at 0x10DD20 in
  `symbols.csv` has the old word). `sumFloor` / `sumSteep` are no longer crossed: faces with normal y > 0.7 go to `sumFloor`.

## Merges, not renames (two names for one thing)
- `g_trafficFrozenFlag` 0x752D80 is `g_crashSceneActive`; `g_trafficFrozen2` 0x5A3759 is `g_onlineStage`. Traffic is not frozen by either.
- `CShaderLighting` = `CFrustumPlanes`; `CReloc*` = the classes of `assets/vehicledb.h`; `CRacerTags` = `CB3CrashScore`; `CMeshRenderer`, `CTexAnimOwner` = the static
  track; `CListState` = `CFeGrid`; `SRoadPtPair`, `CRoadEdgePoints`, `SSweepPtPair` = `CAILaneLink`.

## Wrong types
- `CRoadNode::NextTable`, `m_tables` and `CLoadSection::tables` hold `CLaneLimits` (with a count at +0x10), not `CDistanceTable`.
- `CSaveFlowObject`: four rows of `name_renames.csv` (batch 4, by hand, scope `CB3MemCardMasterFSM`) already asked for these names and were never done.

## Left
- `CDistanceEntry::width`, `g_onlineRowTexts` (car classes and captions in one table), `m_1c8` (only cleared), `SweepKey`, `CAudioGame1150` / `1A90`: no better name proved.
- `speedSamples` / `speedSpread` measure the position's length, probably the original's mistake: the names say what was meant.
