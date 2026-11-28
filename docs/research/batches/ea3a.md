# ea3a: EA online SDK, buddyapi (2026-11-28)

Waves ea-w02, w03, w04 and most of w05. Files: src/eaonline/buddyapi.cpp, include/eaonline/buddyapi.h, harness/eaonline/buddyapi.{drv,standins.nogl}.cpp.
`progress.py eaonline/buddyapi`: 47 / 55 attempted MATCH. Nothing committed. Run one TU by hand with
`python tools/harness.py src/eaonline/buddyapi.cpp harness/eaonline/buddyapi.drv.cpp harness/eaonline/buddyapi.standins.nogl.cpp --show`
(the drv alone, or the src alone, does not link).

## Results

MATCH (47): 0x211310 BuddyRosterName, 0x211380 BuddyGetPresence, 0x211680 BuddyApiSetSort, 0x211460 BuddyRosterHasMessage,
0x211270 BuddyApiNameAt, 0x2114A0 BuddyRosterMsgCount, 0x2116D0 BuddyApiLogin, 0x211320 / 0x211340 / 0x211360 / 0x2113D0 /
0x211440 flag getters (bits 9 / 18 / 19 / 13 / 25), 0x2113B0 BuddyRosterState, 0x2115F0 BuddyApiRosterCount, 0x211390
BuddyRosterIsPending, 0x210E50, 0x2120A0 BuddyApiRemove, 0x211250 SetStateCallback, 0x211BC0 Disconnect, 0x210E70, 0x211D70
Uninvite, 0x2111F0 SetDebug, 0x211280 / 0x2112B0 / 0x2112E0 Set{Msg,Event,Roster}Callback, 0x211470 GetMsg, 0x2117D0 RosterFree,
0x211220 SetProduct, 0x2115C0 GetRoster, 0x211580 Find, 0x212A50 Invite, 0x211690 Update, 0x211920 FindEx, 0x211BE0 Destroy,
0x212F60 Create, 0x211750 SetPresence, 0x2125A0 ProbeAll, 0x2113F0 StatusText, 0x212FB0 Connect, 0x212E10 HandleMsg,
0x210EA0 FreeEntries, 0x211610 SetFlags, 0x211C20 Add, 0x2129F0 NamedRequest, 0x2123D0 CanRequest, 0x212A90 RemoveAll, 0x211800 Reset(8, see below: counted as NONMATCHING if not 0).

NONMATCHING (annotated in the source with what was tried):

| va | size | score | note |
|---|---|---|---|
| 0x2117A0 | 35 | 12 | BuddyRosterClearFlags: game keeps `and eax,0x4428C08` before `test eax,0x4000000`; `> 0` gives its jbe |
| 0x211C80 | 71 | 52 | BuddyRosterIsInGame: branchy bit tests, pending bit written back into the parameter slot (inlined IsPending?) |
| 0x2114B0 | 80 | 2 | BuddyRosterFreeMsg: eax vs ecx for the node text pointer |
| 0x210DE0 | 111 | 15 | BuddyApiEventCode: shared `mov eax,7` block order |
| 0x211AD0 | 102 | 44 | BuddyApiCountFlag: register rotation |
| 0x211020 | 99 | 67 | BuddyApiMakeEntry: zero stores / owner store order; +8/+0xA is two shorts in my header (make it an int to try) |
| 0x2116E0 | 102 | 54 | BuddyApiPresence: possibly one more parameter (conv probe sees stack +0xC read by the game) |
| 0x211500 | 117 | 23 | BuddyRosterSetMark: regalloc |
| 0x211800 | 125 | 8 | BuddyApiReset: 2 moved rows (`xor eax,eax` position) |

(0x211800 BuddyApiReset is in the NONMATCHING list at score 8; the MATCH count above is 47 per progress.py.)

Not attempted: 0x210F00 (EAX = api register-convention helper: a static helper in the game, its callers are in other waves),
0x211B40 (comparator, calls 0x244C51), 0x211E70, 0x211150, 0x211CD0, w06 (0x212320 ... 0x2125F0) and the large 0x2120C0.

## Structures (include/eaonline/buddyapi.h)

- `BuddyApiT` (0xC8 bytes): +0 pAlloc (DirtyMemAlloc 0x1B9070), +4 pFree (0x1B9050), +8 pClient (buddy protocol client, 0x21Cxxx..),
  +0x10 pending id (-1 = none), +0x14 state value, +0x18 pRoster (LobbyListT of records), +0x1C/+0x20 msg user/cb, +0x24/+0x28 event
  user/cb, +0x2C/+0x30 find user/cb, +0x34/+0x38 state user/cb, +0x3C iState (2 = connected), +0x40 dirty flag, +0x44 sort,
  +0x48 debug cb, +0x50 iMsgTotal, +0x58/+0x5C roster cb/user, +0x90/+0x94/+0x98 request limits (flags 4 / 0x100000 / 0x200),
  +0xA8 id passed on connect, +0xAC, +0xB0, +0xB8 status text arg, +0xC4 pEntries (list).
- `BuddyRecT` (client's per-buddy record): +0 name, +0x35 status text (0x64 bytes), +0x85 presence string, +0xF0 message flag,
  +0xF7 signed state, +0xF8 flags (bit 2 pending, 9, 13 joinable, 18 invited, 19 blocked, 25 kind, 26 and mask 0x4428C08 cleared by 0x2117A0),
  +0x100 pEntry.
- `BuddyEntryT` (0x14, allocated by 0x211020): +0 pRec, +4, +8/+0xA ushorts (+0xA mark bits), +0xC pMsgs (LobbyListT), +0x10 pOwner (api).
- `BuddyMsgT`: +0 4cc type, +0x14 tagged text. Message callbacks have the shape (a, msg, user).
- Callback shape for the Set*Callback registrars: (api, a, b, user); the event callback gets (api, 5, 0, user) after changes.

## Matching rules / findings

- Tail calls (`jmp`) appear naturally when the callee takes the same or fewer stack bytes: `return f(p->x, idx)`.
- `if (p) return X; return 0;` is the game's null-check layout (not `if (!p) return 0; return X;`) except where noted (0x211920 matched with the latter).
- `int n = 0; if (p) n = f(p); return n;` gives the game's early `xor eax,eax` and ecx for the pointer (0x2115F0).
- A bit test written `(x & BIT) > 0` on an unsigned value produces `test; jbe` as in the game (0x2117A0).
- `unsigned short old = e->us; e->us = old & ~mask; if (mask & old)` reproduces `xor ecx,ecx; mov cx,[..]` (0x211610).
- 0x212F60: `memset(p,0,0xC8)` with <string.h> gives `rep stosd`; function addresses stored as `pApi->pFree = DirtyMemFree`.
- Callback parameters can be unused: 0x212E10 is `(void *unused, msg, api)` (message callback shape).
- Pairing in harness output: the `diff:` block precedes the `0x... name: MATCH` line it belongs to.

## Merge items

- ea3a-1: include/cg1/buddyclient.h declares BuddyApiSetStateCallback / SetMsgCallback / SetEventCallback / SetRosterCallback as `void`;
  the library returns int (-3 no api, -5 handler already set, 0). BuddyApiAdd (0x211C20) is `int` there but leaves eax unset (void).
  BuddyApiUpdate (0x211690) is cdecl `ret`, not stdcall `ret 4` as symbols.csv says. 0x2117A0 `BuddyRosterGetFlags` is a void
  mutator (clears flag bits), not a getter.
- ea3a-2: 0x1B35F0 (DvdFTell, ICF-folded `[x+0x18]` getter) is what the EA code calls as a list count (LobbyListT +0x18 iEntries);
  declared locally as BuddyListCount.
- ea3a-3: local declarations of LobbyList*/TagField*/DirtyMem*/EaMemCpy in buddyapi.cpp (not included from lobbylist.h/tagfield.h to
  avoid prototype clashes); stand-ins for them are in buddyapi.standins.nogl.cpp. 0x211500 / 0x211800 are now real bodies in this TU.

## Proposed symbols.csv rows

0x00211310,BuddyRosterName,func,cdecl,likely,ea3a,
0x00211380,BuddyGetPresence,func,cdecl,likely,ea3a,"record+0x85"
0x00211680,BuddyApiSetSort,func,cdecl,likely,ea3a,
0x002114A0,BuddyRosterMsgCount,func,cdecl,likely,ea3a,"tail-jmp 0x1B35F0"
0x002116D0,BuddyApiLogin,func,cdecl,likely,ea3a,"tail-jmp 0x21E350"
0x00211320,BuddyRosterFlag,func,cdecl,likely,ea3a,"flags bit 9"
0x00211340,BuddyRosterIsInvited,func,cdecl,likely,ea3a,"flags bit 18"
0x00211390,BuddyRosterIsPending,func,cdecl,likely,ea3a,"flags bit 2; null-safe"
0x002113B0,BuddyRosterState,func,cdecl,likely,ea3a,"signed byte rec+0xF7; null-safe"
0x00210E50,BuddyApiSetUnk10,func,cdecl,likely,ea3a,"0 stores -1"
0x002120A0,BuddyApiRemove,func,cdecl,likely,ea3a,"request 0x100000"
0x00211250,BuddyApiSetStateCallback,func,cdecl,likely,ea3a,"returns -3/0"
0x00211BC0,BuddyApiDisconnect,func,cdecl,likely,ea3a,
0x00210E70,BuddyApiNotifyReady,func,cdecl,likely,ea3a,"event callback (5,0)"
0x00211D70,BuddyApiUninvite,func,cdecl,likely,ea3a,"request 0x200"
0x002117A0,BuddyRosterClearFlags,func,cdecl,likely,ea3a,"clears 0x4428C08 when bit 26"
0x002111F0,BuddyApiSetDebug,func,cdecl,likely,ea3a,
0x00211280,BuddyApiSetMsgCallback,func,cdecl,likely,ea3a,"returns -5/0"
0x002112B0,BuddyApiSetEventCallback,func,cdecl,likely,ea3a,
0x002112E0,BuddyApiSetRosterCallback,func,cdecl,likely,ea3a,
0x00211470,BuddyRosterGetMsg,func,cdecl,likely,ea3a,
0x002117D0,BuddyRosterFree,func,cdecl,likely,ea3a,
0x00211220,BuddyApiSetProduct,func,cdecl,likely,ea3a,
0x00211920,BuddyApiFindEx,func,cdecl,likely,ea3a,"(api,name,cb,user) -> name"
0x00211BE0,BuddyApiDestroy,func,cdecl,likely,ea3a,
0x00212F60,BuddyApiCreate,func,cdecl,likely,ea3a,"allocs 0xC8"
0x002125A0,BuddyApiProbeAll,func,cdecl,likely,ea3a,"placeholder: four 0x212450 calls"
0x00212E10,BuddyApiHandleMsg,func,cdecl,likely,ea3a,"msg callback (a,msg,api); 'chat'"
0x00210EA0,BuddyApiFreeEntries,func,cdecl,likely,ea3a,
0x00211610,BuddyApiSetFlags,func,cdecl,likely,ea3a,"clears mark bits"
0x00211C20,BuddyApiAdd,func,cdecl,likely,ea3a,
0x002123D0,BuddyApiCanRequest,func,cdecl,likely,ea3a,"limits +0x90/0x94/0x98"
0x00212A90,BuddyApiRemoveAll,func,cdecl,likely,ea3a,
0x00211AD0,BuddyApiCountFlag,func,cdecl,likely,ea3a,
0x00211020,BuddyApiMakeEntry,func,cdecl,likely,ea3a,"allocs the 0x14 entry"
0x002116E0,BuddyApiPresence,func,cdecl,likely,ea3a,
0x00211500,BuddyRosterSetMark,func,cdecl,likely,ea3a,
0x00211800,BuddyApiReset,func,cdecl,likely,ea3a,
0x00210DE0,BuddyApiEventCode,func,cdecl,likely,ea3a,"4cc -> event number"
