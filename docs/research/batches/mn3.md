# mn3: names for hud, render, fx, camera, score, gamemodes, game, app, audio, input, profile, assets, core, cg1, net, online, debug

List: `build/names/mn3.csv` (2062 rows from `build/names/mn3_r1..r8.txt`, merged and checked by `mn3_build.py`: old name in its scope, new one free; nothing built or applied, `renamemembers.py` not run).
- Methods and virtual slots 1213 (one row per view class that is not an heir), members 504, globals 199, functions 118, constants 27, class 1; 1732 `sure`, 330 `likely`. Left: about 950 members (many are padding or only cleared) and 125 globals / functions, besides about 95 generated `g_uiItems*` curves.
- About 130 of mn3's first rows were read against the code: none wrong; 6 whose new name was taken were removed. cq1g's names for audio, app, cg1 and the EA library are in.
- PS2 prototypes gave most of the session, player, profile and world names (link order and arguments agree).

## Before applying
- `g_vs*` / `g_ps*` / `g_fe_419B90` / `g_fe_41A360` are written by `tools/gentables.py`: change the names there too. `g_scoreAirPoints3A4A00`, `g_sfxScaleB`, `Func_FD710`, `g_audioGame40E120` and `g_mode4D4BD8` also stand in alternatename pragmas.
- Real `.bss` globals (`g_noMercyPoints`, `g_recordsKind`, the CgsID halves and others not made with IN_OBJECT) may change their order with the name: check the link.
- `build/names/mn3_same.csv`: 28 functions declared by address (`Rw1F63B0`, `Crt_214820`, ..) that `src/renderware` or `src/eaonline` define under their real names. Not in the list (the name exists): use the real declaration. The table pairs by address only.
- The `Prep_*` wrappers are inside `#ifdef B3_ENTITYMGR_PREPARE_BODY` (debug/entitymgr.cpp), which nothing defines: deleting the block is better than renaming.

## Wrong types and overlaps
- SNetSlot +0x04 is `char name[16]`, +0x14 a whole SPeerMsg. SPeerRec / SPeerMsg `time`, `bestLapTime` are floats declared int. SPeerRec is CB3FinishedScore.
- CMusicPlayer +0x00 is a float declared `char[4]`; CAudioGame +0x3D28..+0x3D34 pointers and a float as int; CWaveBank `m_34`, `m_98` pointers as int; CB3BehaviourCluster +0xAC..+0xC8 is one camera pose.
- `g_eaTraxDisplay.m_artist` gets the album's text and `m_album` the artist's (0x1530D0): either these two or CMusicEntry `artistId` / `albumId` are exchanged; the picture will tell.
- One object, two names: the `g_hudWidget3F....` macros (now `<widget>Hdr`), `g_worldAudioMgr` = `g_vehicleAudioMgr`, `g_modeOnlineStage` = mn1's `g_onlineStage`, `g_scoreNumSplits` = `g_raceState.numSplits` (was called a racer count).

## Raw offsets that should be members (class: offset, type)
- CRaceProgress (`RawAt`): int +0x08 finish reason, +0x4C points, +0x68 takedowns, +0x70 / 74 / 78 medal times, +0x7C / 80 targets, combo +0x124, float +0x2C8 / +0x2CC best and last time, table of hit traffic +0x3E8 (8).
- CNetPlayer: address +0x14, +0x24, +0x28; +0x4B0 live; +0x5D8 ping in ms, +0x5DC last stamp applied, +0x5E0 mean delay, float ring +0x5E8[64]; u16 +0x6E8 / 6EA send interval; messages from +0x6F8; pose ring +0x3B70, count +0x4D70; u8 +0x4D79 sends of the burst, +0x4D9C / 9D exploded traffic car sent / received, int +0x4DA0 sends left.
- CNetSession: +0x30D10 CNetClockSync, +0x30D90 CNetMsgPairTable, +0x30E1C look-up handle, int +0x30E20 player looked up, float +0x30E24 its time-out.
- CGraphicsManager +0x3D0..+0x4A4: shader handles (`mn3_r7.txt` says which is which).
- SProfileRecord: int +0x40 burnout points, +0x44 crash damage, u32 +0x48[67] uses per car, +0x154[7] takedowns per class, +0x170[36] per track, +0x200 online, +0x204 / 208 slams off / online, float +0x20C[36] oncoming and +0x2A0[36] drift bests, s8 +0x386[73] race and +0x3CF[100] crash medals, u8 +0x447[10] headlines.

## Unknown
CB3Game `b2CE62`, `b2E188`, `b2E208`..`20A`; `g_64B30C` and `g_net468924` / `478928` (only cleared or only written); the id globals that go from -1 to 0 (`g_3F7B80`, `g_audio3EC24C`, ..); shaders +0x3E0..+0x3EC, +0x434, +0x440, +0x468 / 46C and the track variants +0x3F4..+0x430; CGameOptions `m_36`, `m_39`, `m_3d`; the empty `Func_1A98C0`, `1A98D0`, `1A9C40`; `Crt_2425D0`, `XVoiceFunc_2423E0`.
