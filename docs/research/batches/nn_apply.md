# nn_apply: the second round of names put into the tree

Lists nn0 (6 rows), nn1 (273), nn2 (439), nn3 (286), plus 9 rows added while merging: 1013, five of them twice (the same new name each time). 1008 rows
are left; 978 applied, 30 held, none dropped. No row had two names for one thing.

**Applied**
- `tools/renamemembers.py`: 787 of 788 member / method rows, 3996 places in 539 files. `tools/applynames.py --safe`: 184 classes, functions, globals and
  constants, 790 places in 145 files.
- By hand: `m_onGround` of `SPropCar`'s wheels (the member of an unnamed struct, the one rejected row), and the six states of `CB3OnlinePlayersMenuPage`
  (`STATE_0`.. are also names in lobbypage.cpp).
- Added rows: `CGameOptions` and `SGameOptions` are one record, so both have `screenX / screenY`, `djOn`, `customSoundtrack`, `takedownCamera`,
  `chaseView1 / chaseView2` and `autosave`; `CTrafficBody::boxMin / boxMax` exchanged.

**The box of CTrafficBody was swapped**: +0xE80 is `SCarPartModel::anchorA`, which `traffic/carbody.cpp` copies to the car's `m_boxMax`; its y is the
height at which a name tag hangs (`cartags.cpp`); the debug draw makes the box larger by adding to +0xE80 and subtracting from +0xE90.

**By hand, besides**
- `UpdateSongText`: `artistText / albumText` exchanged. `SetItemEnabled(index, enabled)`. `CListenerRef::SetAt(at)` / `SetUpVector(up)`.
- `ApplyOptions` / `ApplySound`: the words mono, stereo and mixer are gone. The option is the DJ; off also makes the song repeat (bit 2 of the player's
  flags, bit 8 of the stream's).
- lobbypage.cpp: the locals called `ping` hold a rank. `tools/gentables.py`: the new shader names, since it writes `render/shaderdata.inc`.
- config/symbols.csv: the tool had also renamed inside a `ps2name=`; `SetPlayerHeadsetStatus` for 0xA2760 (it shows ranks) is marked doubtful.

**The 'likely' rows** (174) were looked over with the first lines that use each name, about 15 of them more closely; none was refuted, which is not a proof. The stage slots 7, 43 and 46 have the same names in `CB3StageLogic`. nn3
called slots 7 and 43 not provable; `gamemode.h` already names both. "Probably" was added to the comments of a few of them only: the list has the evidence.

**Held: real `.bss` objects whose place is the hash of the name** (blocks D and G of tools/datalayout.py). The final link moves its objects to the game's
addresses afterwards (tools/placerun.py), so these may be harmless, but only a full link shows it (applied on 2026-12-28 to be tried in link i58; PROGRESS.md has the result):

| now | name to try | address |
|---|---|---|
| g_420C5C | g_debugVertexMax | 0x420C5C |
| g_420C60 | g_debugVertexCount | 0x420C60 |
| g_profileBuf44CB20 | g_profileStorage | 0x44CB20 |
| g_44D670 | g_recordsKind | 0x44D670 |
| g_44D678 | g_recordsCrashEventId | 0x44D678 |
| g_45B9B0 | g_recordsTrackId | 0x45B9B0 |
| g_45B9B8 | g_progressiveScan | 0x45B9B8 |
| g_45BC18 | g_skyDomeUpperIndices | 0x45BC18 |
| g_45C698 | g_skyDomeLowerIndices | 0x45C698 |
| g_45D120 | g_skyDomeIndexCount | 0x45D120 |
| g_feViewMem464730 | g_feSpriteViewMemory | 0x464730 |
| g_fe_467738 | g_feBoardBars | 0x467738 |
| g_fe_467760 | g_feBoardCells | 0x467760 |
| g_fe_467980 | g_feBoardTracks | 0x467980 |
| g_fe_467A28 | g_feBoardTexts | 0x467A28 |
| g_fe_468678 | g_feBoardWorkText | 0x468678 |
| g_vehicleTuned479EC0 | g_boostLoopVolume | 0x479EC0 |
| g_audio47A020 | g_aiBoostOutVolume | 0x47A020 |
| g_rand47A078 | g_dspJitterRandom | 0x47A078 |
| g_rand4A1BE0 | g_soundRandom | 0x4A1BE0 |
| g_debugVerts4A4390 | g_debugVertices | 0x4A4390 |
| g_fe_56C850 | g_feBoardRecords | 0x56C850 |
| g_fe_56D660 | g_feBoardStyleTemplate | 0x56D660 |
| g_fe_56D6B0 | g_feBoardStyles | 0x56D6B0 |
| g_fe_56D850 | g_feBoardRecordTemplate | 0x56D850 |
| g_fe_56DB60 | g_feBoardIconRows | 0x56DB60 |
| g_fe_56FD58 | g_feBackgroundWidth | 0x56FD58 |
| g_fe_56FF58 | g_readMailTextParams | 0x56FF58 |
| g_fe57173C_4 | g_junctionMarkerPos | 0x571740 |
| g_fe57173C_14 | g_junctionMovieAnchor | 0x571750 |

`datalayout.py` says of the hashes: `g_profileStorage` and `g_soundRandom` would stand in the game's order where today's names do not, but a neighbour
(`g_saveGame`, `g_streamGroupLevels`) then falls out of it; `g_boostLoopVolume` and `g_aiBoostOutVolume` would leave it.

**Checked**: all files compile (verify_maths.cpp fails as before); `progress.py` 4254 / 4254 and 433 / 433, data-operand check 83; `gentables.py --check`
without a DIFF. Not done: the final link, and a build of port/ (clang has parsed it for the member rows).
