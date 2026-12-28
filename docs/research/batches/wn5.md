# wn5: the list of wn4 applied, and the wrong names of cm4 and cm5

At the end 4254 of 4254 functions match, EA 433 of 433, no ERROR or DRIFT line. No final link and no build of the PC version were made.

## Merged
- `g_onlineCrashRulesMode` -> `g_roadRageLogic`; the private `FindVehicleSlot` of profile.cpp -> `CrashEventIndexOf`; the unused
  declarations `g_k3EC95C`, `g_k3EC960` in `core/rdataconst.h` are gone. All matched at the first form.

## Renamed
- From wn4: 93 functions, classes and globals, 64 members and methods, 5 files (35 with their harness files). From cm4 and cm5: 45 names,
  53 members. By hand: parameters and locals in about 20 files, and the message structs of networkplayer.cpp.
- Exchanged: `BUDDY_ICON_PENDING` and `BUDDY_ICON_BLOCKED`, `CHOICE_MENUS` and `CHOICE_RACE`, and the locals for "muted", "asked" and
  "asked us" in friendslist, lobbypage, lobbyroom and buddydisplay.
- `original-bugs.md`: 40 rows added. Dropped: 0x66490, 0x77430, 0x9D580, 0xAA4D0 (the code does not show a mistake).
## ORDER: 27 names of constant data, to be taken back first if the final link differs (`build/wn5/order.csv`)
- `g_vehicleRegion` -> `g_crashEventRegion` 0x39DB90; `g_courseVehicles` -> `g_courseCrashEvents` 0x39DD88
- headlines.cpp: `g_modeTextIdsOn0` -> `g_headlineTextIds` 0x39DDF0; `kPlayText5b` -> `g_headlineHelpTextIds` 0x39DE18; `g_milestoneTrack` ->
  `g_headlineTracks` 0x39DE40; `g_milestoneNeed` -> `g_headlineCrashDamage` 0x39DE4C
- `g_crashEventTracks` -> `g_signatureTracks` 0x39E960; `g_messageTextIds` -> `g_signatureTextIds` 0x39E978; `g_modeTextIdsOff2` ->
  `g_signatureHelpTextIds` 0x39E9C8; `g_goalTextIds` -> `g_signatureShortTextIds` 0x39EA18; `g_optionTextIds` -> `g_trackTextIds` 0x39ED70
- `g_scoreAirPoints`, `kScoreAirPoints` -> `g_fastBoostPoints`, `kFastBoostPoints` 0x3A4A00 (with its `/alternatename`)
- `g_engineSoundIds` -> `g_roadNoiseSoundIds` 0x39BBF8; `g_musicCueVolume(Surround)` -> `g_djStreamVolume(Surround)` 0x3EC95C, 0x3EC960
- `g_settingsCaptionIds` -> `g_rankingsCaptionIds` 0x3EB094; `g_feRowColours` -> `g_redTeamRowColours` 0x4054B0
- eatrax.cpp: `krBarTime`, `krTextTime`, `krHoldTime` -> `krPauseTime`, `krBarTime`, `krTextTime`; `krBarDone` -> `krBarBegin` 0x4D6134
- b3aidriver.cpp `krBoostSpeedShare` -> `krDriftSpeedShare`; crashprops.cpp `krBombTime50Hz` -> `krTeamBombTime`; onlinemode.cpp
  `krVoteTime`, `krShortVoteTime`, `krScoreTime`, `krFinishedScoreTime` -> `krRoadRage-`, `krEvent-`, `krRacer-`, `krPursuerStartDelay`
## Skipped
- Unproved: `g_audioLangC`, `m_onlineCrashRecordsMenu` / `m_onlineTrackRecordsMenu` (types and tables are crossed too), `CSoundMgr::IsIdle`.
- Shared or RenderWare's: `CIdList::IsEnabled`, `RwSoundStop*`, `LobbyRequestGetId` (steers name it). Placement constants (`krVoiceIcon` ..),
  `g_vibrationTextIds`: order by name for little gain. `Course`, `Pick*`, `CreateGame`, `m_error`, the file statkeys.cpp: not done.

## To watch in the full link
- .bss and .data order round the renamed globals; the FUNCTION symbol of 0xFE100 is now `?HandleSnapHeader@@` (the short one was ambiguous).
- datacheck: 1132 rows as before, 17 name another neighbour of ours or another offset (HUD, satnav.cpp beside the headline tables).
