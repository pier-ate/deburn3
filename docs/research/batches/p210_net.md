Batch p210_net report

va         | size  | status         | attempts | note
0x000FE7D0 | 0x192 | MATCH          | 3        | CNetSession::ErrorTextId; CONV_STACK_THIS() keeps ret 4 with the unused this; needs an explicit `case 0: return 0x7d;` so the table range is 0..0x37; `if (code <= -1000) return LobbyErrorTextIdLow(code);` first (call + ret 4, not a tail jmp)
0x000FEA50 | 0x189 | MATCH          | 1        | LobbyErrorTextIdLow(int code) (code -1061..-1000), plain function, EAX; switch generated from the jump table
0x000FDE90 | 0x270 | NONMATCHING    | 8        | HandlePeerList(msg, unused, session). Frame (0x28) and stack slots match; differs: entry compare orientation (orig loads m_30DE4 into XMM0 then m_30D98 into XMM1, comiss xmm1,xmm0; mine comiss xmm0,[mem]); ids[] stores to the player scheduled differently (orig strict load/store pairs); orig hoists -1 into ECX for the fill loop. Tried: SPeerList struct local, scalar locals, struct{id,time}+int ids[8] (best, kept), >= / <= forms, float local
0x000FDBA0 | 0x2e2 | not-attempted  | 0        | needs ~8 new stand-ins (FindPlayer vcall slot 2 name, UnpackPeer/PackPeer, Retire, Func_198250, BreakerKind/Scale, ApplyPendingProfile ebx/edi/ret 8, game-mode vslots 0x94/0xEC); out of the batch's call budget. Analysis: join handler: if g_fe_5A3759; lookup msg->seq in m_slots (inlined, ECX index); ++m_numSlots; slot=&m_slots[n]; if (flags&1) copy 14 dwords msg+0x10 -> slot+0x14, clear flag; player=FindPlayer(id) (this=EDI,id=EBX); strncpy(slot+4, player->vcall[2](), 0x10); slot->id=id; slot+0x4C=1; then if player->m_race (+0x6F0): UnpackPeer, Retire(slot+0x18), Func_198250(0, race) -> adjust slot+0x44 / mode vslot 0xEC(-race+0x1768, g_73B938), PackPeer; then mode vslot 0x94 state==5 handling with BreakerKind/Scale (g_73B8A8 != 0) and ApplyPendingProfile(g_frontEndRequest, session id/ g_session+8,+0xC)

New matching rules
- A member with an unused stack `this` and ret N: CONV_STACK_THIS() is needed or the compiler drops the arg (ret shrinks to plain) and may tail-jmp to the callee.
- Jump-table range: a table covering codes up to a value that returns the default (here code 0) needs an explicit `case 0: return <default>;` in the source, otherwise the cmp bound shrinks (0x37 vs 0x35).
- Uninitialised locals read in an else path: scalar locals get a bogus slot (esp+0x3c); a struct {int id; float time;} + separate int ids[8] reproduces the original's slot layout (0xC, 0x10, 0x14) and no dead store of id; one struct SPeerList{id,time,ids[8]} stores id too and lets ids[n] stores alias id/time (reloads after the fill loop).
- Struct assignment of a 40-byte SPeerList to a player gives rep movsd; the original wrote members (store order id, time, ids ascending).

Split corrections: none. Note sizes in the batch were too big: 0xFE7D0 ends at 0xFE962 (0x192), 0xFEA50 ends at 0xFEBD9 (0x189), 0xFDE90 ends at 0xFE100 (0x270), 0xFDBA0 ends at 0xFDE82 (0x2E2 ok). The jump tables sit directly after (0xFE964, 0xFEBDC).

Merge items (include/net/netsession_min.h, replaced padding, offsets unchanged)
- Added struct SPeerList {int id; float time; int ids[8];} before CNetPlayer.
- CNetPlayer: pad6f4[0xcd0-0x6f4] replaced by pad to 0xbd0, m_bd0 (flags 1/2), m_bd2, m_bd3, m_bdc (ushort), m_peers (SPeerList @ +0xBE0), padc08 up to 0xcd0.
- CNetSession: pad30d86 split to add float m_30D98 (+0x30D98); appended pad30de0[4], float m_30DE4, int m_30DE8, bool m_30DEC after m_numHello.
- include/net/netsession_min.h is a shared header; please re-run integrate (other TUs including it).
- harness: new harness/net/net_013.peers.cpp (stand-ins: real SetState, CFeFade::Reset, front-end globals, g_race); net_013.drv.cpp calls HandlePeerList via a pinned pointer; net_014.drv.cpp calls ErrorTextId and LobbyErrorTextIdLow.

symbols.csv rows (proposed)
0x000FE7D0,CNetSession::ErrorTextId,function,thiscall-stack-this-eax-code,high,p210_net,lobby error code -> text id; ret 4
0x000FEA50,LobbyErrorTextIdLow,function,custom-eax,high,p210_net,error codes -1061..-1000 -> text id (helper of ErrorTextId)
0x000FDE90,HandlePeerList,function,cdecl,medium,p210_net,net message handler: peer id list (NONMATCHING)
0x000FDBA0,HandleJoinInfo,function,cdecl,low,p210_net,net message handler: new lobby slot + peer record (not decompiled)

Context pack issues
- Sizes in the pack header for 0xFE7D0/0xFEA50/0xFDE90 were the batch's rounded sizes; the note lines already corrected them.
- 0xFDE90 pack lacked CNetPlayer +0xBD0..+0xC08 and CNetSession +0x30D98/+0x30DE4..EC field names (declared as padding).
- Pack listed callee 0x1B7E70's name only; the player's vtable slot 2 (name getter) has no declaration.
