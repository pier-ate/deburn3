# Round 1 (Opus, small batch): cg1 / CLobbyClient (C_vt_003AC6F8)

All 12 functions matched (12 assigned, 21 attempts in total). C_vt_003AC6F8 is now 36/45. A
harness MATCH is per-function evidence only. The table is in the agent's hand-back, summarised
in PROGRESS.md.

## New matching rules
- A parameter pair (out, str) that the original has as out=EBX, str=EDI needs `out` declared
  first. The pointer that gets walked arrives in EAX and is copied to EDI.
- A callback passed to LobbyApiSend is address-taken, so it keeps cdecl. Don't also `PIN_FUNC`
  it: the extra symbol makes the harness's symbol lookup ambiguous.
- Multi-character constants must match the original byte order ('ugam' = 0x7567616d).
- Don't put a C++ qualified name in a `// FUNCTION:` annotation. The harness looks up mangled
  names; give the address alone (or a plain identifier) instead.
- Four separate ifs for m_490[0..3] cancels: a loop unrolls differently (0x1B9740).

## Merge items (include/cg1/lobbyclient.h)
- Replace the padding with real fields. These are now reached through LOBBY_AT macros:
  - +0x1C plug-poll counter;
  - +0x21 in-game flag;
  - +0x25, +0x28, +0x2C;
  - +0x34 host-poll counter;
  - +0x164 room;
  - +0x3D4/+0x3D8 players callback and argument;
  - +0x3DC/+0x3E0 leave callback and argument;
  - +0x4B0;
  - +0x4CF plug flag.
- Rename slot 5 `Vfn05` to Shutdown and slot 16 `Vfn16` to PollList.
- LobbyApiGetInfo is declared both here and in frontend/online/screens_C_vt_003ABF34.h. Keep
  the two consistent; the screens header owns LobbyInfoT.

## Proposed symbols
0x001B8EF0,LobbyParseInts,func,"out=ebx str=eax",likely,r1_cg1,"9 comma separated ints"
0x001B9740,CLobbyClient::Shutdown,func,"thiscall",likely,r1_cg1,"vtable 0x3AC6F8 slot 5"
0x001B9970,CLobbyClient::SendGameLeave,func,"this=esi",likely,r1_cg1,"'glea'; returns 2"
0x001B9A10,CLobbyClient::PollPlugState,func,"this=esi",likely,r1_cg1,"NetConnStatus('plug')"
0x001B9FE0,CLobbyClient::CheckHostPresent,func,"this=eax",likely,r1_cg1,"1000-poll host timeout"
0x001BA0E0,CLobbyClient::NotifyPlayersChanged,func,"this=esi",likely,r1_cg1,
0x001BA4B0,LobbyRoomCallback,func,cdecl,likely,r1_cg1,"'ROOM' reply"
0x001BA780,CLobbyClient::GetBuddyServer,func,"this=eax ret 0xC",likely,r1_cg1,
0x001BAD10,LobbyJoinCallback,func,cdecl,likely,r1_cg1,"'NAME' reply"
0x001BAF10,LobbyGameCallback,func,cdecl,likely,r1_cg1,
0x001BB690,CLobbyClient::PollList,func,thiscall,likely,r1_cg1,"vtable slot 16"
