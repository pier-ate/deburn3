# vw6: the last private views, `src/debug` moved, notes of `config/symbols.csv`, after vw4 and vw5

## Merged

- Effects: the pools and trails of `corona.cpp` are typed members of `CB3EffectsManager`. `CEventCars` is `CEventRequest`; `include/frontend/eventcars.h` is gone.
- `CMemCardMasterView`, `CMemCardSlaveView` are the two `CB3MemCard..FSM` classes; `CPeerScreenView` is `CScreenItemI14`; both `CRacerVtView` are `CB3RaceCar`.
- `CTeamCrashSetupView` is `CB3TwoPlayerSplitScreenStage` (`m_wins`); `SStatsView` is `CB3MyBurnoutPage`; `CAILaneLinks` is `CRoadTrack::m_points`.
- Audio: five partial copies are `CVoicePool`, now typed in full. Net: the views in `networkplayer.cpp`, `netsession.cpp` and `cg1/peerjoin.h` are `CNetPlayer`, `CNetSession`, `SNetMsgSlot`.
- `CBoostView`, `CFeView` are `CViewCamera`, `CBoostEffectView` is `CBoostFx`; the flow views are `CFlowState`, `CMvpFlowContext`, `CState`.
- `CSeriesNextView` is deleted, with `port/gamegaps/series_alias.cpp`.

## Private on purpose

- Named by the symbols of matched functions: `CAILaneView` (only methods, on `CRoadSeg`), `CTrafficWorldView`, `CRoadSegView`, `CChoiceView`, `CSpriteView`,
  `CMaskScreenView`, `CCarDamageView`, `CCarView`, `CVehicleBaseView`.
- `CSeriesView`: the full class as a member would bring its constructor and vtable into `CB3Game`. `CWorldRaceView`, `SStampView`, `SBadgeView`: they keep code the way
  the game has it. `SD3DWaitView`: Direct3D's own device. `SrcView`, `SlotView` in `vehiclesoundset.cpp`: see the last section.
- Real types, not views: `SRenderView`, `SBlurView`, `SCubeView`, `CHudView`, `CPromptTextView`, `CInertiaView`, `SUiView`. `CCarouselView` is a part of `CB3CarouselComponent`.

## Files

- `src/debug` held no debug code: `b3world`, `entitymgr` and their headers are in `world/`, `vehicleflags` in `vehicle/`; `entitymgr_types.h` is `world/entitytypes.h`.
- `tools/symbolnotes.py` (tests beside it): 658 notes of `config/symbols.csv` lost a stale phrase, and a confidence like `nonmatching` became `matched`. Words like
  `guess` and `likely` stay: they say how sure the name is.
- 185 rows have commas without quotes, which shifts their columns; not touched. Notes like "src/... still calls it X" were not checked either.

## Names that mislead, open points

- Were wrong: `m_sparkLift` (is `m_invFrameTime`), `SFxSteamKind::m04` (the density), the "snapshot counter" of a player (the status of the talk control message).
- `CVehicleSoundSlot` (`vehicleaudiomgr.h`) and `SlotView` disagree about the members from +0x98 on; one of them is wrong.
- `SModeTimer` in `crashmode.cpp` and `resulttally.cpp` is a private copy of `SFxTimer`.

Checked in the harness only: no full link, no PC build.
