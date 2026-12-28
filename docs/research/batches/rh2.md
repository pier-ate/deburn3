# rh2: names in the files with few flagged lines (front end, audio, net, app, cg1, race, hud, ..)

Lines flagged by `tools/qualitymap.py` in my 16 folders of `src/` and `include/`:

| | files | lines | files with 1-3 | names | members | raw offsets | work notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| before | 392 | 2077 | 244 | 661 | 1180 | 130 | 95 |
| after | 320 | 1542 | 213 | 592 | 763 | 90 | 92 |

**Done**
- 267 fillers that no code uses are `m_padXX`; about 95 members and methods, 60 functions and 16 `IN_OBJECT` macros have names.
- RenderWare Audio's functions have the names of `src/renderware/audio` (`Rw1F63B0` = `RwaMixDescAddEntry`, 18 of them; also in port/).
- The pad's inputs are an enum (`kPadUp` .. `kPadRightStickY`, game/input.h). The numbered questions of the boot task's viewer have the buttons' names.
- Wrong names of the older reports: `CIconCell::pivot` / `m_18` (size and pivot), `SLobbyPlayerInfo::style` / `flag2` (voice state, red team),
  `m_messageText` of the friends page (the password of the friend's game, a char array), `LobbyPromptCb0..7`, `Is370`, `Is390`, `Set2f0`, `Check2d0`,
  `SMenuHeader::count / columns` (row, numRows).
- Raw offsets that are members now: `CReplaySlot` (described by the names InitSlot registers), the boost bar's messages, the score combo, `letterbox`, ..

**Left, and why**
- About 450 of the name lines read held `.bss` globals (nn_apply.md; `g_feBoardCells` and the other board tables alone 296). One full link decides them.
- `m_0B` and `m_68` of the widgets (about 130 lines), `CNetSession`, `CTrackAudio`, `SPeerSlot`, `CPeerJoin`: only cleared or written.
- About 77 work notes are the marker lines of `tools/defdata.py` / `tools/datadefs.py`; tools search for them. qualitymap should skip those, `m_fade0..3`, `m_fe` and
  notes like `0 -> 1`.
- `kRwGuid36EA4C` = `rwaUUIDXboxVoiceClass` (a constant, not renamed). `RwEngineFunc_*` (4): port/rw/badevice.cpp defines both names. `Crt_2147A0`, `Crt_214820`,
  `Crt_214910`, `Crt_214840` are the EA SDK's SocketLookupNew, Free, Poll and Start under C++ names.
- The menu bodies (SMenuBody, COption, SEaEntry, COptionsItem) are not merged: 40 files, and signed against unsigned bytes. worldmap.cpp: ONLY-MATCHING.

**Files of rh1 touched by the tools:** the uses of `m_spawnStopped`, the traffic macros and fillers; `FxPoints180650` = `ReadFxPoints`, `FxBurst182CB0` = `SpawnSparkBurst`.

**Likely mistakes seen, not changed**
- debug/b3world.cpp: SLoadCounter (+0x3C8E8) is the end of CSnapshotBuffer; its g_raceCamData47A134 is g_replayCameraBase.
- `SVehicleFlags::Func_1A98D0` is the player car's IsOutsideStream; `m_1540` in localplayercar.cpp is `m_usedRamp`; trafficmodels.cpp:487 reads 0x363BE raw.
- CSfxPlayer's banks and the textures of CStrikePip and CBlankWidget are pointers kept as int. `CVehicle` (vehicledb.h) is an event, as `CSeriesInfo`.

**Checks:** full `progress.py` 4254/4254 and 433/433, no ERROR line; `clall.py`: only verify_maths.cpp. `datacheck.py --report`: 175 ORDER / WRONG rows in 80
functions; the 83 of the brief is a count I could not reproduce, and there is no report of the branch's base to compare with. None of the 175 is an access changed
here. No port build and no full link was made.
`likely`, not sure: `m_carToWin`, `pollWhileLoading` (only cleared), `m_viewerMode`, `m_turnYaw`.
