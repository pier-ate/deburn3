# Wave 1: net/online leaf TUs

Twelve small TUs from the "online game session / networking" range (`0x0FA4E0`–`0x1049A0`):
`net/netmsgpeers`–`net/resetmessages`, `net/sortplayerids`, `net/recentplayers`–`net/voicemode`.

**Result: 19 of 23 functions match** (`python tools/progress.py net`). Every TU builds and runs in
the harness with the fixed flags.

| TU | Functions | Match | What it is |
|---|---|---|---|
| `net/netmsgpeers` | `0xFBCE0` | 1/1 | message receive (two 8-word blocks) |
| `net/netmsggamemodestatus` | `0xFBD50` | 1/1 | post a car event message (type `0x14`) |
| `net/netmsgvoicestate` | `0xFBD90` | 1/1 | post a voice-state message (type `0x11`) |
| `net/ipaddress` | `0xFBDD0` `0xFBE20` `0xFBE60` `0xFBE80` | 2/4 | dotted-quad IP helpers and 16-bit sequence difference |
| `net/resetmessages` | `0xFBED0` `0xFBF50` | 1/2 | message reset for a player and for the session |
| `net/sortplayerids` | `0xFEDB0` `0xFEDF0` | 1/2 | sorted player-id list (`qsort` with a pivot) |
| `net/recentplayers` | `0xFEEE0` `0xFEF30` | 2/2 | "all players finished" and the recently-met names list |
| `net/acosdeg` | `0xFEFD0` | 1/1 | `ACosDeg`: a maths header inline, **not net code** |
| `net/normalisefast` | `0xFF030` | 1/1 | `CVec4` fast normalise: a maths header inline, **not net code** |
| `net/netmsgsnapshot` | `0x104410` `0x104440` | 2/2 | variable-length message receive; voice start-up |
| `net/voicepeers` | `0x1044C0` `0x1044E0` `0x104530` `0x1045F0` | 4/4 | voice: headset query, icon state, peer remove/connect |
| `net/voicemode` | `0x104670` `0x104720` | 2/2 | voice output mode (headset/speakers/off) |

## Files

- Source: `src/net/net_0{06,07,08,09,10,15,17,18,19,20,21,22}.cpp`.
- Drivers: `harness/net/*.drv.cpp`. `harness/net/voip_standins.h` holds the pinned SDK stand-ins.
  Run `net/voicemode` on its own: `HasHeadset` is a header inline now, so it no longer needs `voicepeers.cpp`.
- New headers:
  - `include/net/netmsg.h`: the 16-byte message header `CNetMsgHeader`, with an inline `Reset()`, and `g_netClock`.
  - `include/net/netvoice.h`: `CNetComms`, the voice fields, and the inline `HasHeadset`.
  - `include/net/netsession.h`: a minimal `CNetSession`, `CNetPlayer`, `CLobbyClient` (vtable `0x3AC6F8`) and `CNetTransport`.
  - `include/net/dirtysock_min.h`: EA SDK entry points (cdecl).

## Structure findings

- **Network session** `g_netSession` = `0x00572980`. The `0x572988` "car array" seen elsewhere is
  `m_players[8]` at `+0x08`; `0x5729A8` is `m_numPlayers` at `+0x28`. Other fields:
  - `+0x78`: local player id;
  - `+0x7C`: transport object pointer (vtable slot 13 = reset);
  - `+0x80`: host id;
  - `+0x3A0`: 20 header-only messages;
  - `+0x937C`: the EA lobby client (vtable `0x3AC6F8`; slot 30, `0x1BBB70`, returns a player id);
  - `+0x9970`: the recently-met names list;
  - `+0x9A60`: 8 × `0x4DB0` player records (vtable `0x3AC6E8`);
  - `+0x30DA0`: the sorted id list;
  - `+0x30DD9`: the is-host flag.
- **`0x0057392C` is `g_netSession + 0xFAC`**, a `0x8300`-byte comms member (the session constructor
  `0xFC420` passes `+0xFAC` to `0xFFF00`). Its voice fields are at `+0x820C`…`+0x82F8`:
  - the `VoipRefT*`;
  - the peer count;
  - 8 peers of `0x1C` bytes each: `connId`, `char addr[16]`, `playerId`, `active`;
  - the current mode and the wanted mode.
- **Message header** (`CNetMsgHeader`, `0x10` bytes):
  - `flags` (bit 0 pending, bit 1 stale);
  - `dest` (`0xFF`);
  - `reliable`;
  - `char type` (`-1` = none);
  - `seq` and `ack` (both `-1`);
  - `unsigned short stamp`, which is the 16-bit network clock `g_netClock` (`0x4A1D84`, `0xFFFF` = stopped).

  Messages are embedded in game objects: car `+0x1640`, player `+0xC58`, and so on. Senders call `Post`, and
  receive handlers (for example `0xFE2C0`) tail-call `Receive`.
- **Voice modes:** 0 = headset (`'spkr'` 0), 1 = TV speakers (`'spkr'` 1), 2 = off (mic and speaker
  masks set to 0). `CycleVoiceMode` skips the headset mode when `VoipLocal() & 0x40` is clear.
- **`0x4AED45`/`0x4AED47`** are the active pad index and its valid flag (`game + 0x7BA5`). `VoiceInit`
  passes the pad to `VoipControl('port')` (`-1` if no pad is set).

## Proposed `config/symbols.csv` rows

```
0x000FBCE0,CNetMsgBlocks::Receive,func,"this=eax outA=edx outB=ecx ret=al",matched,net/netmsgpeers,
0x000FBD50,CNetMsgCarEvent::Post,func,"this=eax ev=dl",matched,net/netmsggamemodestatus,"car+0x1640; type 0x14"
0x000FBD90,CNetMsgVoiceState::Post,func,"this=eax st=dl",matched,net/netmsgvoicestate,"type 0x11"
0x000FBDD0,IpFromString,func,"text on stack (caller pops)",matched,net/ipaddress,"sscanf %d.%d.%d.%d"
0x000FBE20,IpToString,func,"cdecl",likely,net/ipaddress,"NONMATCHING (register schedule)"
0x000FBE60,SeqDiff,func,"a=ax b=cx window=dx ret=ax",matched,net/ipaddress,"16-bit wrapping clock difference"
0x000FBE80,CNetPlayer::SetAddress,func,"this=edx ip=stack ret 4",likely,net/ipaddress,"NONMATCHING"
0x000FBED0,CNetPlayer::ResetMessages,func,"this=stack ret 4",matched,net/resetmessages,
0x000FBF50,CNetSession::ResetMessages,func,"this=esi",likely,net/resetmessages,"NONMATCHING (store order)"
0x000FEDB0,ComparePlayerIds,func,cdecl,likely,net/sortplayerids,"qsort callback; NONMATCHING (block layout)"
0x000FEDF0,CNetSession::SortPlayerIds,func,"this=esi",matched,net/sortplayerids,
0x000FEEE0,NetAllPlayersFinished,func,"ret=al",matched,net/recentplayers,
0x000FEF30,CRecentPlayers::Add,func,"this=esi name=edi",matched,net/recentplayers,"session+0x9970"
0x000FEFD0,ACosDeg,func,"x on stack, ret=xmm0",matched,net/acosdeg,"maths header inline copy"
0x000FF030,CVec4::NormaliseFast,func,"this=eax ret=xmm0",matched,net/normalisefast,"rsqrtss; header inline copy"
0x00104410,CNetMsgData::Receive,func,"this=eax out=edx ret=al",matched,net/netmsgsnapshot,
0x00104440,CNetComms::VoiceInit,func,"this=esi ret=al",matched,net/netmsgsnapshot,
0x001044C0,CNetComms::HasHeadset,func,"this=eax ret=al",matched,net/voicepeers,"header inline copy"
0x001044E0,CNetComms::GetVoiceIcon,func,"this=esi",matched,net/voicepeers,
0x00104530,CNetComms::RemoveVoicePeer,func,"this=stack id=ecx ret 4",matched,net/voicepeers,
0x001045F0,CNetComms::ConnectVoicePeer,func,"this=ebx id=edx addr=edi ret=al",matched,net/voicepeers,
0x00104670,CNetComms::SetVoiceMode,func,"this=esi mode=edi automatic=dl",matched,net/voicemode,
0x00104720,CNetComms::CycleVoiceMode,func,"this=eax",matched,net/voicemode,
0x001BBB70,CLobbyClient::GetHostPlayerId,func,thiscall,guess,net/sortplayerids,"vtable 0x3AC6F8 slot 30"
0x00572980,g_netSession,data,,likely,net/sortplayerids,
0x0057392C,g_netComms,data,,likely,net/netmsgsnapshot,"= g_netSession+0xFAC"
0x004A1D84,g_netClock,data,,likely,net/netmsggamemodestatus,"16-bit, 0xFFFF = stopped"
0x003EBDB0,s_sortPivot,data,,matched,net/sortplayerids,"initialised -1"
0x004AED45,g_activePad,data,,guess,net/netmsgsnapshot,"pad index; +2 = valid flag"
0x00214C90,SocketInTextGetAddr,func,cdecl,likely,disasm,"DirtySock; parses a.b.c.d via 0x214A30"
0x00242400,VoipStartup,func,cdecl,likely,disasm,"(iMaxPeers=8)"
0x00242640,VoipConnect,func,cdecl,likely,disasm,"(ref,-1=alloc,0,addr,6000,6000) -> conn id"
0x002426E0,VoipDisconnect,func,cdecl,likely,disasm,
0x00242710,VoipRemote,func,cdecl,guess,disasm,"0x80000000 on bad id"
0x00242740,VoipLocal,func,cdecl,likely,disasm,"returns [ref+0x60]; 0x40 headset"
0x00242750,VoipMicrophone,func,cdecl,guess,disasm,"mask 0 / -1"
0x00242760,VoipSpeaker,func,cdecl,guess,disasm,"mask 0 / -1"
0x00242770,VoipControl,func,cdecl,likely,disasm,"'port','spkr','time'"
0x00243B8E,sscanf,func,cdecl,likely,net/ipaddress,
0x00243816,_snprintf,func,cdecl,likely,net/ipaddress,
0x002434C0,qsort,func,cdecl,likely,net/sortplayerids,
0x00244C51,_stricmp,func,cdecl,likely,net/recentplayers,
0x00243880,strncpy,func,cdecl,likely,net/recentplayers,
```

Name evidence for the voice module:
- The `VoipControl` selectors (`'port'`, `'spkr'`, `'time'`) and the cdecl `(ref, …)` shape follow
  DirtySock's VoIP API.
- `0x242640`'s `-1` "allocate a connection" id points to `VoipConnect`.
- `VoipMicrophone` and `VoipSpeaker` are interchangeable guesses. Both forward to `0x242C70`/`0x242C90`.

## Matching rules learned (add to `ltcg-matching.md`)

1. **The `cmp r16, 0xFFFF` encoding gives away the type.**
   - `66 81 FA FF FF` (imm16) is an `unsigned short` compared with `0xFFFF`.
   - `short == -1` gives `66 83 FA FF` (imm8).

   Seen in `0xFBD50`/`0xFBD90`.
2. **SSE `_ss` intrinsics round-trip through the stack.**
   - `len = _mm_rsqrt_ss(len)` compiles to `movaps [t],x; rsqrtss x,x; movss [t],x; movaps x,[t]`.
   - An explicit `_mm_store_ss` into a local adds a second copy, so don't write one (`0xFF030`).
3. **An inline accessor stops a load from being hoisted above stores.** In `0x104440` the
   `g_activePad.valid` load came before three member stores until the read went through an
   inline `Port()` method.
4. **`this` on the stack (`ret 4`) comes from register pressure, and the harness reproduces it.**
   `0x104530` and `0xFBED0` need EBX/ESI/EDI/EBP for their bodies, and LTCG then pushes `this`.
   The body shape decides the outcome: `m_voicePeers[j] = m_voicePeers[j + 1]` matches, while
   pointer-walking loops change the allocation. This is a counterpoint to the `0x4E300` failure.
5. **A header-inline `bool` returning a masked value leaves `push ecx` and `mov [esp+x],al`** when it is
   inlined (`HasHeadset` in `0x104720`). Its out-of-line copy (`0x1044C0`) sits at the start of the
   next TU range. Force that copy in a driver with `#pragma inline_depth(0)`.
6. **Constant-register sharing gives away field signedness.**
   - `type = -1` on a `char` reuses the low byte of the `-1` used for the int fields.
   - `dest = 0xFF` on an `unsigned char` gets its own `mov dl,0xFF` (`0xFBED0`).
7. **Assigning a global from `if`/`else` or `?:` stores in both arms.** Computing a local first and then storing it gives the
   single store after the call (`0xFEDF0`).
8. **A cdecl stand-in must clobber EAX/ECX/EDX.** Pinning keeps the convention, but LTCG still knows the
   stand-in's register usage, and kept `this` in EDX across a pinned `VoipStartup` stand-in. A body
   that calls through a `volatile` function pointer fixes this (`harness/net/voip_standins.h`).
   This is worth adding to `pin.h`'s comment.

## Non-matching (left as best attempts)

- **`0xFBE20` `IpToString` and `0xFBE80` `SetAddress`.** The original computes all four bytes before the
  first push, using ESI, and keeps a redundant `and ecx,0xFF` after `shr ecx,24`.
  - About 15 shapes reproduce neither: locals, `unsigned char`, unions, byte pointers, Windows
    `HIBYTE`/`LOWORD` macros, `/` and `%`, and an inline helper.
  - An unrolled 4-iteration loop into an `int b[4]` came closest (17 diffs, leaving only the `and` and a
    stack frame).
  - `SetAddress` also gets `this` in ECX instead of EDX.
- **`0xFEDB0` `ComparePlayerIds`.** Only the block layout differs: the original makes each early
  return the fall-through and shares it backwards. About 13 shapes were tried.
- **`0xFBF50` `CNetSession::ResetMessages`.** The instructions match; only the scheduling of the
  first two and last six inlined `Reset()` stores differs.

## TU-split friction (for `config/tu_split.csv`)

- **`net/acosdeg` (`0xFEFD0`) and `net/normalisefast` (`0xFF030`) aren't TUs.** They are out-of-line copies of maths header
  inlines, like the `0x114E0` block. The `C_vt_003AC6E8` range that follows starts with more of them
  (`0xFF090` vector abs, `0xFF0E0`, `0xFF160` double rsqrt), so all of them belong at the head of that
  module. Their XCU segments (343/344) are probably mis-assigned.
- **`net/netmsgsnapshot` mixes two TUs.**
  - `0x104410` is a message receive.
  - `0x104440` is a `CNetComms` voice method, while `0x1044C0` (start of `net/voicepeers`) is the inline copy
    that should open the module.

  So `VoiceInit` and `net/voicepeers`/`net/voicemode` are probably one voice TU (`netvoice.cpp`?), and the boundary
  at `0x1044C0` is likely wrong: the module would start at `0x104440`, or `HasHeadset` belongs to
  another header order.
- **`net/netmsggamemodestatus`/`net/netmsgvoicestate`/`net/netmsgpeers` are one-function "message" files.** That's plausible for per-message
  sources, but the `hdr H1 H2` evidence is weak.

## Merge items

1. Move `ACosDeg` into `include/core/maths.h` (after `AtanDeg`). Move `NormaliseFast` into
   `include/core/vec4.h` as `CVec4::NormaliseFast()`, with `this` in EAX. Then turn
   `src/net/acosdeg.cpp`/`normalisefast.cpp` into `HEADER_INLINE` markers, or move them to the owning
   module.
2. `SActivePad` (in `netmsgsnapshot.cpp`) is really part of the game object at `0x4A71A0` (`+0x7BA5`). Fold
   it into the game header once one exists.
3. `include/net/netsession.h` should merge into the real `CNetSession`/`CNetPlayer` headers when
   `netsession.cpp` (owner of the vtables) is decompiled.
4. Add the rule 8 note to `harness/common/pin.h` and `DECOMP_WORKFLOW.md`, and add rules 1–7 to
   `ltcg-matching.md`.
5. Add the symbol rows above to `config/symbols.csv`.
