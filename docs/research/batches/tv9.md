# tv9: do the names say the truth? src/net and src/cg1 (without math, movie, render2d), second wave

**Read:** every file of src/net and of src/cg1's audio, fs, input, online, string, timer and valuedb in full, old lines too, with the headers that belong to them. Not reached: none.

**Checked** (estimates, kept by hand): about 1,400 claims, about 290 false or misleading.

| | comments | locals, parameters | enum | members | functions | globals | `kr` constants |
|---|---|---|---|---|---|---|---|
| false | 140 | 63 | 3 | 48 | 30 | 4 | 0 |

New since 1e592264c: not counted claim by claim. By `git blame`, 82 of the 1,103 lines that this round replaced or removed were new, the rest older; many of them only got a better word. So roughly 20 of the false claims are new.

**The worst**
- Names of RenderWare Audio's functions that say something else: RwSoundStop is RwaSoundPlay (0 stops), RwSoundSetCallback sets the recording, RwStreamSetVolume the pitch.
- g_audioLangA to g_audioLangC have nothing to do with tongues: two places in a file name, and how many settings a voice needs before it is heard.
- CNetSession::m_isHost: an online event runs, on every console. CLobbyClient::m_errorText is our own address, m_error the login's state.
- CLobbyClient::CreateGame changes a game ('gset'); CreateIdentGame makes one ('gcre'). RequestRankTop asks for the rows around the player.
- CFrameTimer::m_pending is all steps so far. CHddDevice reads from the disc.

**Done in the source:** comments, locals, parameters, two enum constants; AcceptMessage and ThrowAwayMessage in netpeers.cpp rewritten to be readable (a checksum loop marked ONLY-MATCHING); pad values and save modes by their constants.

**Checks:** every file of the folders matches in the harness, and so do water, onlinemode, all of frontend/flow, onlinestage, trackaudio, musicplayer, listener, feloadtask and gameobj, which use the changed headers. No run of the whole tree, no full link: the renamed locals and AcceptMessage need the next one.

**`build/names2/tv9.csv`:** 83 rows, all from what the code does: 48 members, 20 functions, 10 methods, 4 globals, 1 enum constant. Rows that say "by hand" have a name that other classes use too. The two FirstLive rows are an exchange, and CreateGame / CreateIdentGame a chain: one pass each. The new names of g_audioLang* may move data. tv3.csv has CSound3DParams, SStreamGroupLevel::master and CSoundBank::pad3a8.

**Probably mistakes of the game:** CDvdFile::Read asks for m_error 3, which nothing sets, so it never reports that error. CInput::SetRumbleEnabled stops the motors when the rumble is switched on, not off. CAudioStream::Play's `offset` has no effect.

**Unclear:** LobbyRequestGetId is the library's LobbyListTotal (0x1B35F0, shared by equal getters): no row, the name exists. IsReliableMsgType (0xFED70) and SAVEERR_12: meaning unknown. RwVoiceSetMixFlag (0x1FACB0) sets flag 0x80 of a recording, purpose unknown. votecount.cpp counts the red team, not votes: a file name for renamefiles.py.
