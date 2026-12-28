# nn4: types, names and raw offsets of the online code, 2D library, HUD and game

Lines counted by tools/qualitymap.py, whole tree. The work-note row falls mostly because the tool now skips the marker lines of defdata.py /
datadefs.py and the form `0 -> 1`; it also skips `m_fade0..3` and `m_fe` as members. Nothing else left the counts.

| | before | after |
|---|---|---|
| file name | 13 | 13 |
| names | 275 | 270 |
| members | 969 | 920 |
| raw offsets | 204 | 152 |
| work notes | 99 | 9 |
| clean files (of 1269) | 883 | 936 |

**Done**
- src/eaonline: room, rank, connection and invitation records instead of byte offsets.
- CNetTransport / CXNetLink: the 14 slots have the PS2 link's names (`Connect()` of the link is `UpInterface`, slot 8 is `Connect`).
- SPeerLink is CNATDataManager; CPeerJoin (push to talk) is CNetworkHeadset with its states and statuses; CNetMsgBlocks is CNetMsgNATData.
- CNetPlayer / CNetSession: keep-alive, new-host, voice and talk-control messages, the NAT state, the address look-up. "Votes" and "ticks"
  were the host's keep-alive and the message that names a new host. `Crt_21xxxx` are the SocketLookup* functions of src/eaonline.
- Views merged: CFeStreamBuffer::Release, SFrontEndSlot, CFeSpriteDef +0x30/+0x34 (`source`, `sourceArg`), CTextBank `count`,
  SLobbyUser `m_machineAddress`, SLobbyRoom (new), CTimeWidget `m_text`, SRingEntry `m_poses`, CSpriteView `blockPool`.
- `g_menuFlow + 0x6B1` is `m_onlineLoginToLobby.m_uploadResults`.

**Left, and why**
- Fields that are only cleared: SPeerSlot, CNATDataManager, CNetworkHeadset, m_9A54, m_9A58, m_30DCA.., m_30E02.., boost effects, options.
- Globals named by address, the SUiItem tables and `g_unread..`: not to be renamed.
- Files keep their names (peerjoin, netpeers), and so do SPeerSlot and SPeerTable.
- CEventRequest +0x164..+0x16C (three floats set to 1.0): meaning not found. lobbyclient.cpp 408 and pool.cpp: forms the match needs.
- Still raw: spriteview.cpp 191 and 273, networkplayer.cpp 461, netsession.cpp (top byte of the flags), sprites of uploadresultsstart.cpp.
- CB3StageLogic slots 18 and 21 still declare `CRacer *` though the callers pass the car: a comment says so. A new type changes the
  decorated names of all overrides and needs a pass of its own.

**Wrong or doubtful, not changed**
- `XlUserGetLanguage` / `XlUserGetName` (0x210D80) returns neither: it copies the state text of the friend whose game invitation was
  accepted. The two names must differ because the port has one call the other; a rename has to touch port/online/offline.cpp by hand.
- SLobbyUser::m_rank is the room in EA's code (`iRoom`), but the game shows it under "RANK".
- `m_newHostToldIds` and `CNATDataManager` / `PreparePortMap` are likely, not proven.
- SPeerTable / SPeerSlot belong to the "finalise NAT data" step of the PS2 version.

**Bugs of the game**
- SocketLookupPoll returns 1 also when nothing was found (address 0), but ProcessNATData expects a negative value for that: a failed look-up
  is treated as found.
- XlUserGetName copies without looking at the size of the buffer. CXNetLink::UpInterface prints one byte behind the address (index 4 for 2).
