# sc6: second reading of sb6, first reading of the sound streams and the online client

`build/coord/second_sc6.json` (36 files), `build/coord/reviews_sc6.json` (3 files). 32 files HOLD, 4 FIXED, none OPEN. Only comments and one parameter name in a declaration changed.

| FIXED | Correction and proof |
|---|---|
| include/cg1/font.h:2 | sb6 had taken out `(0x004D6180)`. It is right (symbols.csv; code at 0x141A8, 0x144DF) and no other line held it: put back |
| include/cg1/packedtexture.h:4 | CCarSlots::Set calls Fixup twice (0x62E8C to 0x62EB5), not only at 0x62EAE |
| include/profile/calculateddata.h:104 | g_profileCopyB is also taken after an event that doesn't count (loadscreen.cpp:1346) and at a reset. The same kind of slip in include/game/savegame.h:230 |
| src/cg1/render2d/state2d.cpp:14 | g_2dZTest is also switched by cartags.cpp:94 and fe3d.cpp:458 |

## The "texel bias" is the depth: proved
The microcode at 0x3F7B18 was decoded again: position = v0 + c95, z and w then go through the viewport; texture place and colour are only copied. 0x4A1AF8/FC are written by 0x1C5A18, 0x1C5DF3 (0.1, 0.1: the far end), 0x1C72D6 (0) and 0x1C866D, and read only by the upload to c95. The one caller of 0x1C8650 (0x18F39A, cartags.cpp:486) hands over z and w in clip space.
**Names:** AGREE with all of sb6's wishes: Set2DDepth, g_2dDepth, FeFreeNode, Begin2D/End2D, the four g_2dModeTab (source blend, target blend, operation, colour mask), SetupGrid/DrawGrid, krDefaultNearClip/krDefaultFarClip (SetNearClip(0.25), SetFarClip(2000)), and the files.

## The three possible mistakes
CONFIRMED, ready row for original-bugs.md:

| Address | Area | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0x1B2B90 | Online | UnicodeToUtf8 writes no end when the text fills the buffer (0x1B2BE3 jumps past 0x1B2C3D) | Odd characters behind a game's name of 31 letters with an œ at its end; a wrong e-mail address when an accented letter falls on its 63rd byte | 2 |

0x1C9200 (picture without room) and 0x1C1060 (letter wider than the box): the code is as sb6 says, but the game never gets there. No row.

## New ones (one reader, from the code; none known before)

| Address | Area | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0x13F3F0, 0x1CA9A0 | Sound | The "take" loop hands over its fade in m_volume together with an m_gain; PlaceVoice then ignores m_volume (0x1CAC8E) | The loop starts and stops at once instead of fading | 1 |
| 0x1CA9A0, 0x1CAD10 | Sound | A sound with m_gain begins at 0.375 of it, the next update sends it in full | Not known | 1 |
| 0x1CEA80 | Sound | Stop tests for a loading song inside the case of a playing one, so it is ignored | Not known; Close covers it | 1 |
| 0x1CE290 | Sound | Tests only the first byte that the decoder wants; a request across the ring's end is copied behind the ring, over the second stream's header | Not known | 1 |
| 0x1C120B | Text | A line broken inside a word gets the width of one letter too many | Such a line, centred or right-aligned, stands a little off | 1 |

## First reading
Recorded: audiostream.h, audiostream.cpp, netconn.h. NullFunction stands in app/nullfunction.cpp, not paddriving.cpp: corrected in netpeers.cpp, networkplayer.cpp, netsession.cpp, buddyclient.h, lobbyclient.h.

| Read, not recorded | What it needs |
|---|---|
| audioengine.cpp | one object under three to five types (CPlayerChannel, SChannelRaw, CPoolStream; CVoice, SVoiceUpd ..); CPoolStream and PoolStream* work on channels: Channel*; HexDigitValueInline reads base 36 |
| intersection.h, .cpp | TriangleSphereTest and WalkMeshSphere take a sphere as CAabb: CVec4; CAabb a, b: upper, lower. Corrected: nodes are 16 bytes, not 8 (127, 220) |
| netpeers.h, .cpp | some 25 members without a name, "written, never read" not proved for each; m_heard, m_acked, m_testState seem unread; the file is the session's manager, not only peers |
| peerjoin.h, .cpp | nothing about joining: networkheadset. Its push to talk is unused (nothing sends the queue or sets m_session); now said at the top |
| lobbyclient.h, .cpp | m_gameName + 0x20 and + 0x40 are m_gamePassword and m_loginName; LobbyRequestGetId on a list is its count; GetRequestStatus2, m_onlineRI, SLobbyGameRow; ids as raw `*(int *)`; read whole, but not every claim compared |
