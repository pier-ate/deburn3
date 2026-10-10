p434_mix report

va | size | status | attempts | note
0x00165140 | 0x25e | MATCH | 5 | FlowProjectCars (src/race/race_001.cpp, driver case 26). __fastcall(unused, path, rec, lo, hi) + CONV_STACK on rec/lo/hi gives path=EDX, ret 0xC.
0x0017CE70 | 0x27e | MATCH | 5 | CEnvChannel::Setup (src/fx/C_vt_003B122C.cpp). Now returns bool (mov al,1).
0x000FD830 | 0x281 | NONMATCHING | 5 | NetPollLobbyPeer (src/net/netsession.cpp), structure/calls/branches agree; register homes differ (see below).
0x0017CBB0 | 0x2b5 | not-attempted | 0 | budget; needs stand-ins for 0x43920/0x43BF0/0x43B80/0x34F8F0/0x1D7D50 in the fx driver and a this=EBX under an aligned frame (see vehicle_009 note).

Progress after: race_001 19/40 (was 18), fx/C_vt_003B122C 13/18 (was 12/17), net/netsession 14/24 (was 14/23), world/pickups 4/5 (only Prepare, already NONMATCHING).

New matching rules
- A uninitialised-local fall-through (switch/if chain on a mode with no default) loads the undefined floats in a fixed order that follows the order the locals are FIRST REFERENCED in the first arm's text, not declaration order: mode 0 written `h = 4; up5 = 1.2; up4 = 1.2; w = 3` (not `up4 = up5 = 1.2`) matched 0x17CE70 (chained assignment references the right-hand variable first).
- 4 mode values with `if (m == 0) .. else if (m == 1) ..` give the game's cmp chain; `switch` with 4 labels gives a jump table (0x17CE70).
- A CVec4 position the game keeps in a register across an inner loop (`movaps xmm5,[ecx+0x30]` once) = `CVec4 p; p.v = src.v;` copy before the loop; a const reference re-reads it per iteration and moves the loop's pointer registers (0x165140).
- Two stores in the order "best distance first, best parameter second" (`bestDist = dist; bestAlong = t + run;`) decide a movss/movaps order inside a loop (0x165140).
- Unused leading ECX parameter + register/stack split: `void __fastcall F(int unused, T *path, ...stack params with CONV_STACK)` yields path=EDX with ret N and the stack params reloaded (0x165140).

Split corrections: none.

Merge items (header owners)
- include/world/worldenv.h: CEnvChannel::Setup now returns bool (was void). Updated stand-in harness/world/pickups.prepare.cpp (returns true). No other prototypes found by grep of src/, include/, harness/.
- No other include/ changes. src/race/race_001.cpp: CFlowCarV gained m_xf (+0x204) split out of pad; offsets unchanged.

Notes on 0xFD830 (NetPollLobbyPeer, NONMATCHING)
- Game spills the 0x214910 result to [esp+0x10] (slot shared with the later loop index), keeps FindListEntry's id in EBX, the player in ESI, and hoists constant 1 into EBX after FindPlayer (cmp eax,ebx / or al,bl / mov [..],bl). Ours keeps the result in ESI, the player in EBX, immediate 1s, frame 8 instead of 0xc.
- tried: FindListEntry as its own statement (matched the call order), r shared with the loop index, a `state` local for the == 1 test, stand-in use counts for FindListEntry (id still lands in ESI). Not tried: byte-flag helper for 5C0/5C2/5C3 as a CNetPlayer view struct, `bool` fields instead of byte pokes, permuter (please run tools/permuter.py net/netsession 0xFD830).
- New harness files: harness/net/netsession.p434.cpp (stand-ins FindListEntry, ConnectVoicePeer, SetAddress, g_audioTime, g_fe_57BD1C) and harness/net/netsession.p434.nogl.cpp (Crt_2147A0, Crt_214910, Crt_214840, Crt_NullSub20CD0). NetPlayerAddr view struct is declared a second time in src/net/netsession.cpp (the same layout as src/net/net_009.cpp; ODR duplicate with online_001.cpp's smaller CNetPlayerAddr).
- Driver call added in harness/net/netsession.drv.cpp (NetPollLobbyPeer(sess)); fx driver got `g_envChannel.Setup(g_envRec)`; race driver case 26.

Proposed config/symbols.csv rows
0x00165140,FlowProjectCars,function,fastcall(unused ECX; path=EDX; rec/lo/hi on stack; ret 0xC),high,p434_mix,projects each live flow entry's car onto the camera path: entry m_58 = distance along, m_5C = distance to it; outputs min/max along
0x0017CE70,CEnvChannel::Setup,function,thiscall this=EAX rec=ECX (caller-pop; returns bool),high,p434_mix,lays out the channel's six corner points around the target frame by mode (+0x40)
0x000FD830,NetPollLobbyPeer,function,stdcall(sess) ret 4,medium,p434_mix,lobby peer sync once a frame: resolves a state-0 player's address through the +0x30E1C block (state 0->1->2/4), connects the voice peer
0x000FBE80,CNetPlayerAddr::SetAddress,function,thiscall this=EDX arg on stack ret 4,medium,p434_mix,already defined in net_009.cpp (NONMATCHING); convention read from the 0xFD830 call site
0x00020CD0,NullSub_20CD0,function,cdecl(1 arg) empty,medium,p434_mix,ICF-folded empty function (NullFunction vcall slots); called with the +0x30E1C block by 0xFD830
0x00214910,Crt_214910,function,cdecl(blk; outA; outB) non-LTCG,low,p434_mix,polls the lobby address block: returns >0 when resolved (outA = ip, outB = port?)
0x002147A0,Crt_2147A0,function,cdecl(entry;0;0;0) non-LTCG,low,p434_mix,creates the lobby address block from a list entry
0x00214840,Crt_214840,function,cdecl(blk; ms; entry) non-LTCG,low,p434_mix,starts the lookup of an entry with a timeout in ms
(0x4AE200 g_audioTime, 0x57BD1C g_fe_57BD1C, 0x5729A8/0x572988 are already known.)

Context pack gaps
- 0x165140: pack said "member whose 1st arg is EDX"; the working form is a __fastcall with an unused first param. It did not mention that the pack's `entry+0x40` base means esi = &entry->m_car (CFlowEntryV at +0x2E0, stride 0x70).
- 0x17CBB0 callees' stand-ins in the fx driver were not listed as missing (only "stand-in harness/..." for other TUs).
- The pack lists `SetAddress` with "no decl" and a src def in net_009.cpp whose class is private to that file; a shared declaration would help.
