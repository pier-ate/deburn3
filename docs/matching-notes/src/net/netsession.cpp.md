# Matching notes: src/net/netsession.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000FC3D0 CNetSession::CNetSession

FUNCTION: 0x000fc3d0 ??0CNetSession@@QAE@XZ (ddc's form: an explicit ??_H call per record; esc245: the driver must define the element ctor 0x1A9C40, else it and ??_H both resolve to the same /FORCE:UNRESOLVED address)
The session constructor body, from the static initialiser 0x2B7CD0 (this=EBX): the vtables of the Xbox
Live link (+0x92A8) and the lobby client (+0x937C), then each of the 8 player records (+0x9A60, 0x4DB0
bytes): its vtable and the constructor loop over its 24 message entries (+0x3B70).
(q28x: the three classes' constructors run in place, so this file holds the tables 0x3AC7CC, 0x3AC6F8 and 0x3AC6E8.)
dp1: the class's real constructor, which returns `this` as the game's does; m_link and m_lobby are constructed in front of the body. The player
records are not members in our header yet, so their loop is still written out.

Its start-up entry is 0x2B7CD0: `mov ebx, &g_netSession; call 0xFC3D0`. (dp1: until now a helper object made that call, and LTCG filled in m_lobby's
vtable itself, which put these 200 KB among the filled vectors instead of the .bss.)

## 0x000FC710 CNetSession::Func_FC710

f38y (15, unchanged): the link's +0x10 is CXNetLink::m_10 now. The dead status load is the same idiom as
COnlineScreen3ABE44::PollAuth's phase 1 (0x966BF): where the poll's result is used (0x96552, 0xFC6B4) the game
loads m_14 AFTER the stamp, where it is dropped (here, 0x966BF) the load stands BEFORE the stamp in the register
after the clock's (clock ECX / status EDX here, EAX / ECX there). i4s: that is the volatile read written after it.
`char status = (char)VoipLocal(v); hs = (status & 0x40) >> 6` gives `sar eax,6; and eax,1` (19).
FUNCTION: 0x000fc710 ?Func_FC710@CNetSession@@ (i4s 15 -> MATCH: the dead status read stands after the stamp in the source (VC schedules it in front), and the presence is an int written in both arms of an if. History: esc314 37 -> 23: NetLinkPoll's dead m_14 read kept with MATCH_VOLATILE (also fixes the loop pad and the later register choices); left: status/clock in ECX/EDX swapped, and the game's `movsx eax,al` before `and eax,0x40` for the presence bit (a char-returning cast of VoipLocal gives the movsx but after add esp: 26; a signed char local: 23; w54c: `((unsigned)(signed char)x & 0x40) >> 6` gives the same code (VC drops the movsx); the ECX/EDX swap looks like a free-register order (untested hypothesis): the game's status load takes EDX, ours ECX; score 15 now); p561: written from the disassembly; this=ESI)
Per-frame session service; everything happens only while a game is running (phase 0x17): the voice route
follows the headset (no headset: the TV speakers, headset back: the headset unless the player chose otherwise),
the clock offset to the shared 32-bit clock (+0x30DD4), the receive pump, the player ticks, the lobby client's
update, the buddy API's flush and the headset presence, and the lobby peer sync.

`static const float kNetDefaultRange = 50.0f;`
0x003B16B8, the pool's (q37x: a name of the function leaves no constant in the file)

`int hs;`
written in both arms: the game keeps `movsx eax,al` (i4s)

## 0x000FCC90 CNetSession::Func_FCC90

FUNCTION: 0x000fcc90
The dead `test dl,dl` before the limit load is b choosing between two limits that are equal in this build
(both arms 60 / 72 frames; the compiler merges them after the test). The result is one bool assigned in
both arms (`sbb al,al; inc al`); a `return` per arm computes it in EAX (esc90).

## 0x000FCE80 CNetSession::Func_FCE80

FUNCTION: 0x000fce80 (i6s 718 -> MATCH: rewritten from inlined helpers; the last list is a memset, which VC turns into eight registers copied from one -1)
Collects the rank votes and order messages the players sent: works out which of the two newest
ranks wins, forwards the id list to every player that is not in it, and falls back to the next
player in rank order when nobody reported.

## 0x000FD400 CNetSession::Func_FD400

b4x: the online screens name the two lobby callbacks NetSessionLobbyCallbackA / B (frontend/online/onlinefe.h says why).

p5x: two EA library functions with empty bodies, folded onto 0x20CD0 (app/paddriving.cpp).

## 0x000FD830 IN_OBJECT

FUNCTION: 0x000fd830 NetPollLobbyPeer
i7s 6 -> MATCH: the message header is filled by an inline helper that takes the header pointer (the same stores in
the body, in any order, 6 or worse).
i3n 110 -> 20: the driver's FindListEntry and ConnectVoicePeer are the real bodies now (the opaque stand-ins
took `this` in other registers, 110 -> 59), the 15 s test is `dt < 15.0f` with an early return (the game's
`comiss 15.0,dt; ja`), no char * copy of the session. Left: stack slots only; the game keeps `now` in the dead
parameter slot and shares one local between the lookup result and the player loop's index, ours the reverse
(tried: one or two shared indices, declaration orders, const).
Lobby peer sync, once a frame (ret 4; session on the stack): while no voice peer is being resolved it
looks for a player still at state 0 (+0x4F0), asks the lobby's list entry for it through the
+0x30E1C block and waits (state 1); when the block reports an address the player gets it (state 2) and
the voice peer is connected, otherwise (or after 15 s) the player is failed (state 4).

## 0x000FDAC0 CNetSession::Func_FDAC0

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_netClock = 0;`
0x004A1D84 (q33x: from game/gameobj.cpp, which counts it)

`unsigned g_dnasError = 0;`
0x004A1D88 (q33x: from frontend/screens/awarddebug.cpp, which shows it)
