Batch p601_stand

TU counts: C_vt_003ABF34 24/47 -> 24/47; corona 14/54 -> 14/54 (no change, no regression).

Stand-ins fixed:
- CLobbyClient::GetGameParams 0x1BC640, SetGameParams 0x1BC3A0: regs[-] -> regs[ecx] (added PIN_METHOD plus a read of this); audit SAME.
- CLobbyClient::StartGame 0x1BB920, CreateGame 0x1BC480: added PIN_METHOD only (stand-in still never reads this, audit still says regs[-]; pinned thiscall so callers do set ECX). Not fully SAME.
- CStreak::AddSegment 0x35C00: ret 0x28/10 slots -> ret 0x24/9 slots, this=EAX now. pos is in ECX (original EDX): regs still DIFF. Tried &pos (this goes to the stack, ret 0x28), pos.x (ECX), fastcall sink forwarding (this lost), pos read across the call (ECX).
- CTrackAudio::Func_150480 0x150480: audit DIFF is only the stand-in reading EDX (forwarded to a fastcall sink), a superset of the original's reads; left alone.
- Not touched (no time/budget): SendPlayerList 0x102610, AllPeersReady 0x102730, Func_FD6B0, Func_D4700, SetItemDisabled 0xF1F90, CTrail::AddPoint 0x365D0 (ret 0x10 vs 0xc).

Callers retried: 0xA1560 (NONMATCHING, block layout; 5 operand 3 extra 2 missing 1 stack-slot, unchanged), other near-misses 0x9FA60 0x9F7D0 0x9FC20 0xA0BF0 not retried (long tried lists, diffs are layout/epilogue, unrelated to the stand-ins).
0x181a80 SpawnSparksAlongLine not improved measurably.

Files changed:
harness/frontend/online/C_vt_003ABF34.a07f0.cpp
harness/frontend/online/C_vt_003ABF34.slot0.cpp
harness/physics/corona.streak.cpp

New rule: a stand-in whose body never reads this makes the audit show regs[-]; read this into a volatile sink and add PIN_METHOD.
