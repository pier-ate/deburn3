p63_hot report
va | size | status | attempts | note
0x00086800 | 0x103 | MATCH | 1 | Func_86800(int player): Poll(player,true) result 5/4; phase 9
0x00086910 | 0x103 | MATCH | 1 | same shape, state 0xb
0x00086A20 | 0x123 | MATCH | 1 | same + g_session mode / series.stage test for state 8 vs 7
0x00140480 | 0x186 | MATCH | 4 | positional car cue; real body replaces the old stand-in
0x0018C510 | 0x1af | NONMATCHING | 8 | C_vt_003B11A0::Slot1; only diff: pointToPoint byte pushed via ecx (xor ecx,ecx/mov cl) vs game eax (+1 byte)

New matching rules
- A flag that the game keeps in the stack slot after a params block (bool human = false) must be declared BEFORE the early-return checks (0x140480); the priority store placed before pos.z fixed the final scheduling swap.
- Stand-in for callee reading this=EDI: a first use through memory sends `this` to the stack; store through it (((int*)this)[0]=t) with a local t used 3x giving ESI (0x11F890). Same recipe for fx=EDI (0x17AF50).
- 0x18C510: an out-of-line header-inline callee (GetPlayerCar 0x1A8F0) can be forced with __declspec(noinline) on a local view of the struct; #pragma inline_depth(0) over the function also stops CVec4 inlining (calls out of line).

Split corrections: none.

Merge items (include/ additions/changes)
- include/frontend/screenmgr.h: C_vt_003ABEEC::Func_86800/Func_86910/Func_86A20 now take (int player) (EAX arg of Poll); callers/stand-ins updated (Slot0, driver).
- include/audio/ambientaudio.h: added extern const CgsID kCarPosCue (0x39C358 = 0xB77A0416DB9FF9C0); harness defines it, the real definition is still missing in src (data TU).
- src/vehicle/vehiclemodel.cpp defines a local CCarMgr view because hud/racestate.h redefines CPlayerCar (clash with vehicle/playercar.h); CRetireListener got slots 32..56 (PlayerWaiting = slot 56).
- harness/audio/C_vt_003AD188.func140480.cpp emptied (obsolete stand-in; delete it).

Proposed symbols.csv rows
0x00086800,C_vt_003ABEEC::Func_86800,function,thiscall-stack-this,medium,p63_hot,exit/prompt result handler state 1 (phase 9)
0x00086910,C_vt_003ABEEC::Func_86910,function,thiscall-stack-this,medium,p63_hot,prompt result handler state 0 (phase 0xB)
0x00086A20,C_vt_003ABEEC::Func_86A20,function,thiscall-esi,medium,p63_hot,prompt result handler states 2/3
0x00140480,CSfxPlayer::Func_140480,function,thiscall-stack,medium,p63_hot,positional car cue
0x0018C510,C_vt_003B11A0::Slot1,function,thiscall,medium,p63_hot,per-frame model update (vslot 1)
0x0039C358,kCarPosCue,data,,medium,p63_hot,CgsID used by 0x140480

Ctxpack gaps: callees 0x17AF50/0x18D790/0x1711B0/0x18C940/0x11F890 had no decl or stand-in (created locally); 0x18C510 is vslot 1 of C_vt_003B11A0 (CModelView), not obvious from the pack; 0x140480 id kCarPosCue had no definition anywhere. I accidentally ran one read-only `git status` early (no effect).
