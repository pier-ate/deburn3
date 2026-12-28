# wn6: names in EA's online library and in RenderWare (the wrong names of cm6, cm7 and cm8)

At the end 4254 of 4254 functions match, EA 433 of 433, `rwmatch.py` 1376 of 1376 (222,962 bytes), no ERROR or DRIFT line, and
`datawrong.tsv` is the same as before. No final link and no build of the PC version were made. The list is `build/names2/wn6.csv`.

## Applied
- 148 functions, types and globals, 131 members, 4 source files with header and harness files (`hostlookup` -> `protoping`, `rwamixer` -> `rwastreamfanout`,
  `rwaeffectparam` -> `rwadevicevoices`, `rwanamed` -> `rwatypelist`); parameters and locals by hand. The evidence is mostly the PS2 symbols.
- Merged: `RwaSoundList` into `RwaDeviceVoices`; `LobbySessionMsgT` and `LobbyTrackerMsgT` into `LobbyApiEventT`; the private struct of
  hashtable.cpp into `ProtoPingResponseT`.
- On the game's side: what `CBuddyClient` called user, password and locale are the two status texts and their language (`SetStatusTexts` 0x1BDA40).
- `renamefiles.py` now takes `.c` files, `renamemembers.py` typedef structs in `extern "C"`.
- `original-bugs.md`: three new sections, 96 rows, with what the PC version still runs. **0x216810** (LobbyApiGameDecode) matters there:
  the server's player count is not limited to the array of 8. A limit in a `port/` override would close it.

## Skipped
- Shared getters, where one name cannot fit all users: `RwaListener.right`, `RwaSoundHeard.right`, `_rwaPhysListenerGetRolloffFactor`,
  `..DopplerFactor`, `_rwaSoundGetAt`, `_rwaListenerGetUp`. Not proven: `BuddyApiUpdate` / `Flush`, `BuddyClientT.aText454`.
- `include/eaonline/lobbyroom.h`: the tool confuses it with the game's own lobbyroom. RenderWare graphics names taken from Shadow stay.
- Bugs dropped: 0x1FB680 and 0x1E3140 (may be meant so); 0x203910 "goes back too little" (it goes back to the right place).

## Constant data renamed: take these back first if the final link differs
- .rdata, rwaif3dvoice.c, 0x36DB6C on: `rwaUUIDVoiceSetUp/GetUp/SetAt/GetAt` -> `rwaUUIDVoiceSet/GetListenerRelativePos`, `..Vel`
- .rdata: `rwaUUIDVoiceGetState` -> `rwaUUIDVoiceGet2D` (rwaifvoice.c); `rwaUUIDDeviceSetSoundList` -> `rwaUUIDDeviceSetVoices` 0x36DF5C and
  `..GetSoundList` -> `..GetFreeVoice` (rwaifdevice.c); `rwaUUIDMixerClass` -> `rwaUUIDStreamFanOutClass` 0x36E8A8;
  `rwaUUIDStreamSetVolume` -> `rwaUUIDStreamSetPitch` (rwaifstream.c)
- .data: `g_iBuddyMode0/M/2` -> `g_iBuddyActionAsk/Mute/Join` 0x3C5EB0-B8; `mixerSetTable/GetTable` -> `fanOutSetTable/GetTable` 0x3C3090, 0x3C30D8
- .bss: `g_pEaCache` -> `g_pPingManager` 0x41CFF8; `g_iEaCacheRefs` -> `g_iPingManagerRefs` 0x41CFFC; `g_Arc4Test` -> `g_Arc4Random` 0x41D000;
  `g_auXnLast` -> `g_auXnSessionId` 0x41CD38; `soundListSounds/Count` -> `deviceVoices/numDeviceVoices` 0x4205E0/E4;
  `mixerClass/PinList/Attributes` -> `fanOut..` 0x41C870/8CC/8D4

## To watch
The four renamed source files may change the order of the objects in the link. `docs/images/renderware.json` still has old file names
until `tools/rwstatus.py` runs again.
