# tv3: do the names say the truth? audio, render, cg1, net, core

**Read:** in full lensflare, streaks, trackmesh, shadow, skydome, meshinstances, radialblur, water, zoomblur, carmodel, blursetup, glowsprites, netpeers, reset2dstate and most of hudboostbar; of audio, cg1, net and core what is new since 1e592264c, with the writer or reader where a claim looked doubtful.

**Checked** (numbers are estimates, kept by hand): about 570 claims, about 75 false. A script compared the words of all TEXT_ names with the texts; its list held no wrong name.

| | comments | locals, parameters | enum | members | globals | functions | constants |
|---|---|---|---|---|---|---|---|
| false | 19 | 9 | 2 | 34 | 5 | 3 | 2 |

New since 1e592264c: about 460 checked, 8 false or weak: the tongues (2), "lit surfaces", "what those drew once is gone", SKYPASS_6, music at 0.6 / 0.455 (Init makes it 0.7 / 0.4), SONGF_PAUSED (it means "in a race"), message type HEADSET ("who listens to whom": whose turn it is to talk).

**The worst**
- CNetMsgHeader `seq` and `ack` are the ids of the sender and the receiver, no sequence numbers.
- CSound3DParams: `flags` is the sound, `range` the frequency, `priority` the start sample.
- BlurSetup "after the player last boosted": it is after his car exploded.
- CStreakSegment: six of its eight members have another meaning; `drag` of the sparks is their bounce.
- Trails and streaks: the "direction to the sun" is the direction from it (4 places).
- CB3HUDBoostBar's "glow" is the pop-up messages; CMusicPlayer::m_paused is "the mode is RACE".

**Done in the source:** the comments, locals, parameters and the two enum constants; render states and draw kinds by name in lensflare, shadow, skydome, water, radialblur, streaks, reset2dstate; words for num5's functions (BlurSetup, DrawPart, FlushFlareC, DrawGlowPool, DrawBoostGlow, DrawBoostBarShatter, DrawBoostFlameBody). DrawLightTrails has comments only, its locals share stack places; CVehicleAudioSet::Init keeps its short names.

**Checks:** all files of the five folders and the users of the changed headers in online, corona, hudmanager and feloadtask match in the harness. A run of the whole tree did not finish within its limit. No full link. **Learnt:** the name of a local can change the code. In DrawBoostGlow `cHi` and `cLo` renamed to leftColour and rightColour exchanged their two places on the stack (score 4). So the renamed locals want the final link as well.

**`build/names2/tv3.csv`:** 44 rows, all sure: 34 members, 5 globals, 3 functions, 2 constants (the last need the final link). CSound3DParams::priority before b44.

**Unclear, or for others**
- src/score/scoreshadow.cpp DrawShadow: the parameter `fade` gets krShadowPlaneOffset and is the shadow's height; its comment says that the shadow fades by it.
- PART_GONE3 (gamemodes/carparts.h) is a part that came off and is still drawn; PART_GONE4 is gone. CLobbyClient::m_error is the login step, CVoiceNode::m_kind the stream's state: no rows, the first two are used in many places.
- krSkidMaxRpm is a speed in CSoundCurve::EvalPitch. TEXT_LOBBY_WRONG_GAME_PASSWORD says "too many times".
- What the player's flow flags 0x400 and 0x2000 mean in BlurSetup. The boost roar's volume falls from 0.75 to 0.375 at half a bar: probably a mistake of the game.

**Not reached:** the old comments and names in the files that did not change since 1e592264c (about 130, most of them small), and the long audio files, cg1/audio, lobbyclient, sprites and networkplayer beyond their new lines.
