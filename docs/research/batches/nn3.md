# nn3: names for render, fx, camera, hud, audio, cg1, net, online, app, input, core, debug (second round)

List: `build/names2/nn3.csv`, 286 rows (213 members, 20 methods, 6 functions, 47 globals); 34 are "likely". Checked by script (`nn3_build.py`, nn2's checks). The script cannot parse a struct whose head has a trailing comment or an `align`; those (CMusicEntry, SSoundConfig, CAudioStream, SUiPanel, CGlowSprite, CMountRacer) were checked by hand. Rows that nn1 or nn2 already had were taken out. Nothing was built.

**How to apply**
- `CMusicEntry`: `artistId` held the album and `albumId` the artist (texts 456-461 of the disc's Globalus.bin: title, album, artist). `g_eaTraxDisplay.m_artist / m_album` are right; swap the locals `artistText` / `albumText` in UpdateSongText (0x1530D0).
- The `g_vs.. / g_ps.. / g_vsDecl..` rows take the address out of the name; it stays in the row and the comment.
- `CGameOptions` and `SGameOptions` are one record: give `flag3D / flag3E` the same names (`chaseView1 / chaseView2`). nn1 calls +0x39 `djOn`, ApplySound uses it as stereo/mono: one of the two is wrong.

**Wrong types (not in the list)**
- Pointers declared int: CB3HUD::m_64 (root CGt2dFrame), CKeyObj::m_18C4 (CRoadSeg *), CTimeRacer::m_7c (const float *), CStrikePip::m_20 and CBlankWidget::m_54 (textures), CB3NetworkPlayer +0x04 (transport), CSfxPlayer::m_channelA/B (banks). CFeSpriteDef::m_38 is the parent node in a char array.
- SNetSlot +0x04 is `char name[16]`, +0x14 a whole SPeerMsg. SPeerRec / SPeerMsg time and bestLapTime are floats. SAwardRow +2 is one unsigned short. CCueCar::m_2BA is a char, not a bool.
- CBoostFlames::m_518[3] is three things: segments shown, a random byte, the cue.
- One object under two names: g_raceCamData47A134 = g_replayCameraBase; g_carViewerStage (was g_mode4D4290) = g_tracker.

**Left as it is**
- `g_k<address>` constants (g_k3A69C4 = 0.1, g_k3A7F34 = 10, ..): harness.py, ltcgfull.py, constdiff.py and namedconsts.py read the address from the name. `g_uiItems<address>`: names come from gentables.py.
- Only set or cleared: CTrackAudio m_594, m_718, m_7c4, m_86c, m_8c5, m_8d7, m_93e; CB3HUDBoostBar m_564..m_569; CGraphicsManager m_48, m_49, m_4c, m_7c, m_3b8; CNetSession m_9A54, m_9A55, m_30DCA..DCC, m_30E02; CAppState m_25f2, m_25f3, m_2609, m_260c; CInput m_b80, m_b88; CVehicleAudio m_7c, m_bc, m_c5.
- Not provable: CGraphicsManager m_55, m_56, m_434, m_440; CKfsLoad m_30, m_34, m_35 (no writer or reader known); CSoundParams m_2c; CLobbyClient m_168, m_3C8, m_478; g_735520; CStageLogic slots V07 and V43.

**Noticed in the code**
- BuddyApiUnmute's callback passes the callback itself as the user value (a slip of the game). CB3HUDManager::Construct sets rectMin twice.
- `CStageBase::VehicleId()` returns the id of the crash event. `LobbyPromptCb0 / Cb1` are the "muted" and "unmuted" callbacks. The front end's `SetPlayerHeadsetStatus` shows ranks. `CB3Game::Is370` tells that the event belongs to a series.
