# rvw: second reader of rvs (audio); first reader of the network code

**Part 1: 12 files: 7 HOLD, 4 FIXED, 1 OPEN** (`build/coord/second_rvw.json`, 11 entries). **Part 2: 24 files recorded, 7 read and left open** (`build/coord/reviews_rvw.json`).

## Part 1

| Verdict | File | Proof |
|---|---|---|
| HOLDS | src/audio: pointsounds, ambientslots, tyresounds, tyresoundstop, headerconstants, vehiclesoundslots; include/audio/sfxplayer.h | see the evidence |
| FIXED | src/audio/soundmgrservice.cpp | 0x71217 and 0x71285 are the car unlock screen waiting for its two sound streams, not the game's loop; 0x169D5 is the loading loop |
| FIXED | src/audio/sfxplayer.cpp | PlaySlam is about a player at this console, not any human one |
| FIXED | include/audio/soundids.h | the example `kDumpSound` does not exist; now kShuntSound 0x39C358 (sfxplayer.cpp:71) |
| FIXED | include/audio/sound3d.h | CEngineVoice is a view of a racer for one function (0x159330), not a voice |
| OPEN | src/audio/ambientloop.cpp | its functions 0x142550 to 0x142E70 are CB3SoundCrashedTraffic, the sounds of sliding wrecks: file to wreckloops.cpp, AmbientLoopStart to WreckLoopStart |

**CSfxPlayer::m_voice:** the new statement is right. 0xC07B6 pushes 0x411560 (g_sfx), 0xC07CF is the only call of 0x142020, which tests [ebp+4] (0x142029) and stores the result of Play there (0x142146); 0x142160 (only call 0xC13CA) stops it and clears it.

**Possible mistakes, from the disassembly:**

- **0x135F40: CONFIRMED.** 0x135F61 to 0x135FAB: with surround sound (0x40B314) and [esi+0x198] = 0 the volume at +0x28 is multiplied by 1.2 (at most 1.0) and the flag set, otherwise the flag is cleared: every other call. Whether the recordings are loaded is tested only afterwards (0x135FB1).
- **0x136610: CONFIRMED.** The two factors are set to 1.0 only before the loop (0x136644, 0x13664A). A slipping wheel writes them (0x1368EE, 0x1368F4), the other branch (0x1368FC) does not; every voice is multiplied by them (0x136AA7, 0x136AAD); the loop goes back to 0x1367D4.
- **0x1407B0: CONFIRMED.** Kind 9 goes to 0x1407D1 (table 0x140C38), plays the sound of bad news and returns; SPEED UP (0x83) is of kind 9, and the only call of its own sound (0x141870) is 0x140A8C behind that.

## Part 2

All 23 files of src/net and 8 of include/net were read, with netpeers, netclock, xnetlink and lobbyclient (cg1/online) and the game modes that use them. Edits are comments, and one local in netsession.cpp (`slot` to `recent`, the one CODE row; progress.py: matches). No full link. netsession.cpp's heading now explains how the consoles play together.

**Read, not recorded:** netsession_min.h (SNetSlot, m_peers, m_newestStamp, m_freePlayers, file name); networkplayer.cpp (SMatPair, SRec16, SObjD0, GetRec, PhysicsMonitor); sessionslots.cpp (file name, IsReliableMsgType, "slots"); joinhandlers.cpp, netmsgblocks.cpp, netmsgdata.cpp (file names); dirtysock_min.h (I did not check the 60 or so library names one by one).

**False claims corrected:** a slot is not a place in the lobby but the result of a player elsewhere (filled by 0xFDBA0, 0x6B130); m_newestStamp is the last confirmed snapshot block, not the newest seen; g_playerMsgBuffer holds the 32 waiting messages of m_out; g_netClock's 0xFFFF is "no stamp"; HandlePlayerResult gets every player's result after every event (0x2A720), not only a crash event's; ClearPlayerLive does have a use (the address hook, connecting.cpp:230); the host's sign of life comes after *more than* ten frames; the voice icon is not what is sent (0x9FBA5).

| Address | Old | New, reason |
|---|---|---|
| - | SNetSlot; m_slots, m_numSlots, ResetSlots, FindSlot | SNetPlayerResult; m_results, m_numResults, ResetResults, FindResult: they are results |
| +0xBE0; +0x4F6 (CNetPlayer) | m_peers; m_newestStamp | m_startData (payload of m_startMsg; m_peerIds is something else); m_snapAckedStamp |
| +0x307E0; +0x30DC0 (session) | m_freePlayers; m_lobbyHostId, g_hostPlayerId | m_allPlayers (all eight); m_launchHostId, g_launchHostId (host at the launch, confused with m_hostPlayerId) |
| 0xFE410; 0xFD400 | ResetNetworkTime; ResetNumFramesDropped | ResetForNewGame (clears far more than a time); StartCountingDroppedFrames |
| 0xFED70; 0x102B50 | IsReliableMsgType; ClearPlayerLive | IsGameDataMsgType (cars, results, mode; not "reliable"); OnPlayerAddressChanged |
| 0xFD720; 0x468928 | NotifyLobbyEvent; g_playerMsgBuffer | LeftGameCallback; g_outMsgBuffer |
| 0x1010F0 inlined | PhysicsMonitor | NetClockSinceBaseInline: nothing about physics |
| - | SMatPair; CNetRecQueue; CNetRaceState::finished | STrafficPose; SCarMsgPoses; finishReason (as in CRacer) |
| - | VOICESTATE_ (netvoice.h) | NETVOICE_: the audio engine has an EVoiceState too |
| - | netsession_min.h, sessionslots.cpp, joinhandlers.cpp | netsession.h, sessionresults.cpp, eventhandlers.cpp: nobody joins there |
| - | netmsgblocks.cpp, netmsgdata.cpp | netmsgpeers.cpp, netmsgsnapshot.cpp: what they carry |

**Possible mistakes of the original** (from the code, not tried):

- 0xFD830, a row in original-bugs.md whose effect is wrong: the 15.0 is overwritten with the present time when the answer comes (0xFD9B4), before the comparison (0xFDA12), and while the look-up runs the function returns (0xFD8E6). It has **no effect**.
- 0xFCE80 (has a row): read again, holds.
- New: 0x100E80, the sixteenth waiting car message sets the count to 0: all are forgotten.
- New: 0x1024C0, a snapshot whose size is a multiple of 1000 is followed by a block of 0 bytes; harmless.
- New: 0xFD7D0, 0xFE1E0, 0xFE230, a refused connect or snapshot message counts as delivered (`delivered` is not looked at).
- New: 0xFE320, the game mode's value is used although unset if the message was already taken, as in 0xFDE90; not reached, it is called for new messages.
- New: pausemenu.cpp:258 asks "leaving ends this session" by the host at the launch (0x5A3740), not the present one; after a change of host the new host probably gets the plain question.
