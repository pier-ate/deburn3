# cm4: comments of the menu widgets, their drawing, and the cg1 library

Comments only. Read whole: src/frontend/widgets, src/frontend/render, src/cg1 and include/cg1 (functions over about 95 lines were dr5's). About 190 wrong or misleading comments corrected or explanations added. `commentcheck.py`: 0 files with other code, no address gone. No build or link was run. No file of these folders is left.

## Wrong names (what the thing is)

1. Map (satnav): `*Course*` a location; `isVehicle`, `unlocked` (id >= limit) a crash junction; `alpha` of BuildEventListEntry how far right the row still is; `dt` of UpdateTrackOutline alpha; `reverse` of CPickSlot opens to the left; `Pick*` the map; `EntryCaption` "NEW". include/frontend/satnav.h has the same stale comments ("vehicle", "picker", "slot's course").
2. Results (postevent): `scale` of SetupX and SetNewRecordPrompts place along the bar and angle; `outFade` angle, `outOffset` alpha; `m_numRaces` of g_turnBasedChallenge number of players; `m_shadow` holds the globe; `krMedalIconX` driver icon.
3. Prompts: `krHintScales` place along the bar; `*FlagBox*` picture of the direction pad; BuildPromptLabelAlt/Left/Right/Flag Chat / Switch teams / Next soundtrack / Play tracks randomly.
4. Friends: `BUDDY_ICON_PENDING` and `BUDDY_ICON_BLOCKED` swapped (textures 124 "Blocked", 128 "Sentfriendrequest"), so are locals in buddydisplay, friendslist.cpp 1627, lobbypage.cpp 865, lobbyroom.cpp 733. In buddyclient/buddycompare the locals `online` muted, `inGame` only in the roster, `invited` asked us, `blocked` asked by us; `m_inviteDone`, BuddyInviteCallback end of RemoveFriend and unmute; BuddyAddCallback end of FindUser; `m_blockDone`, BuddyBlockCallback end of AskFriend.
5. Other widgets: carstatbars `m_want`, `m_shown` hide, `m_hidden` always show; carstats `SetSlotFlag` sets the car's colour; `FeCursorPlayer` car colour texture; include/frontend/carousel.h "row of cars that turns" is a vertical list; meter = pile of medals (SFeMeterCtx, DrawFeMeter).
6. Audio: `RwSoundStopHandle` = RwaVoicePlay (1 play, 0 stop), `RwSoundDetachHandle` = RwaVoiceSetWave, `RwSoundHandleBusy` = RwaVoiceIsPlaying; `CSoundMgr::IsIdle` 0x1CA5A0 closes the engine; `HexDigitValue` base 36; `FormatTime` number of samples; `CountQueuedPackets` free packets; `m_dataEnd` start position; `g_audioLangC` counter of updates.
7. Lobby: `LobbyRequestGetId` number of entries of a list; `m_joinedGameList` result of the search, `m_searchList` the list our own game is looked up in (probably swapped); `LobbyEntryIsBuddy` rooms with flag 8; `CreateGame` changes settings, `CreateIdentGame` creates; `m_error` login state; `m_resultCount` error code; `m_aborted` done.
8. 2D and geometry: `FeDrawCellText`, `FeDrawCellTextA`, `FeDrawIconTextAt` measure, draw nothing; `HudDrawFontText` outlined text; `count` of SUiPanel::Init and `m_count` the texture; `box` of TriangleBoxTest and WalkMeshBox a sphere; netpeers `m_inSlots` what we send, `m_outSlots` what we receive, `reliable` kind bits (1 reliable, 2 ack, 4 nack).

## Likely mistakes of the original (or our reading)

- Widgets: 0xCFA90 and 0xCDAD0 memset clears half of the 64-character buffer; 0xD7730 negative outline phase; `krFollowerHalfGap` reads itself = 0; OpenEntryView uses an unset point; 0xC5A20 cuts a word; 0xC9870 leaves out the text size factor; 0xBF5F0 a falling bar can overshoot; 0xF0EA0 frees the "NEW" sprite in the wrong layer; the last of the eight glow offsets at 0x408FE0 repeats another.
- 2D and geometry: 0x1C2D90 tests `first == -1`, not `last`; FeTextCharPos and CharSize accept index == lines; 0x1AFF70 the cleared mask bits are not those set; 0x1B1370 ignores `out->t`; 0x1BF6E0 below a node that is fully inside, the callback gets an unset SSphereHit.
- Audio and movie: 0x1CE6A0 the start offset is never used; 0x1C9660 a read error also ends as "loaded"; 0x1C92C0 `m_frameTime` = FPS / 60, not 1 / FPS (probably).
- Online: 0x1B9230 without flag 0x40000000 the chat callback gets the old record; 0x1BA7E0 fills a record that is never sent; 0x1BD420 strncat's limit is the whole buffer; 0x1BE020 hands the callback itself over as the user value; 0x1B7AB0 (noted in the code).
- Files and pads: 0x1B45E0 CloseHandle on a FindFirstFile handle; 0x1B4A30 the overlapped offset is always 0; 0x1B57A0 stops the motors when rumble is switched on, not off.

## Unclear

- Event kind 2 giving map status 3; the user of chat box style 0; what fills cell 1 of buddydisplay (0x211460); kinds 4 and 5 of the game lists; message type 2 in ReceiveMessage (probably an echo).
