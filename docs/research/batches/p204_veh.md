p204_veh report
===============
va | size | status | attempts | note
0x00106D00 | 0x1ee | NONMATCHING | 7 | CVtCar::Func_106D00(float dt) (virtual slot 0 of C_vt_003B1108, this=ECX, ret 4). Whole body matches except that the game calls CVec4::operator*=(float) 0x115C0 and operator*(float) 0x11610 out of line (program-wide inline budget) while we expand them (sub esp 0x44 vs 0x34 follows). /d2:-inlT 12..65 and #pragma inline_depth(0) (worse: Abs/Dot/+= out-lined too) tried.
0x0011FC60 | 0x223 | NONMATCHING | 7 | CVehicle::Func_11FC60. this=EBX, all calls, racer slot, small-motor block match. Only the inlined large-motor jolt block differs: game loads 0.6 (time) into xmm1 before the amount store and 0.2 after it; ours loads each right before its store.
0x0010F8D0 | 0x24e | NONMATCHING | 6 | Func_10F8D0 (two-body collision impulse; __stdcall a=ECX b=EAX + 6 stack, returns j in XMM0, out = n * -|j|). Convention and formula right (needs CONV_STACK(n)); schedule differs (n kept in xmm1, pointers via EDX, shared shuffled-n between both crosses, frame 0x20 vs 0x2c).
0x00111850 | 0x26d | NONMATCHING | 6 | RetireFinishedSlots(CRetireView*) (table=ESI). Every instruction identical except the two spill slots: game i=[esp+0x10], strided slot pointer=[esp+0x14], ours the reverse.
Counts: 0 matched / 4 attempted / 4 assigned. No TU regressed: C_vt_003B1108 11/22 (was 11/21), playercarrumble 20/31 (was 20/30), surfaces 15/22 (was 15/20).

New matching rules
- A float/CVec4 helper that LTCG expands in our harness but the game calls out of line (115C0, 11610) cannot be reproduced by /d2:-inlT or inline_depth(0) in src when other header inlines in the same body must stay expanded; leave NONMATCHING (budget issue, program-wide).
- Stand-in with `car` in EBX direct (BreakerAddCar 0x17D980): first use of state (scratch), then car stored once, a loop with two int locals that never touches car, then car stored twice (RULES recipe 5) -> EBX. A plain "use twice after a call" gave ESI.
- Alias reload: a store through a named pointer into a global array (`unsigned *dst = &g_crashCues[c]; *dst = ...`) plus viewing count+array as ONE object (`struct { int count; char pad[12]; unsigned cues[16]; }` cast over g_crashCueCount) reproduces the game's reload of the count after the store (0x111850). Separate globals give no reload.
- `for (n = 0; n < t->objectCount; n++) { if (..) break; }` reproduces a loop bound re-read from memory each iteration while the post-loop `objectCount - 1` reuses the guard load (do-while + guard did not).
- `int slot = racer->field; JoltX(char player)` keeps the dword load plus movsx; narrowing `(char)` at the load gives a byte load.
- A pointer local taken INSIDE the `if` that already compared against the same element (`if (a > in->arr[p]) { float *lv = &in->arr[p]; ...}`) reproduces the game's `lea ecx,[eax*4+..]` after the comiss; declaring it before the test folds it away.
- Two-body impulse (0x10F8D0): a third pointer param goes to EDX unless pinned; CONV_STACK(n) puts n on the stack as in the game. Declaring the params (a, b) gave a=ECX, b=EAX; (b, a) gave the opposite.

Split corrections
- none. All four addresses fall in their tu_split ranges (0x106D00 in 0x106630-0x10A9D0, 0x11FC60 in 0x117240-0x120800, 0x10F8D0/0x111850 in 0x10F8D0-0x115FC0).

Merge items for header owners
- include/vehicle/vtcar.h (edited by me, additive plus field splits): named m_BC, m_C0, m_E0, m_F0, m_212, m_260 (split from pad B0/211/219; offsets unchanged), added CVtCar::Func_106D00(float) and Flag4D0() (+0x4D0 lives in the derived object), CheckSize_CVtCar == 0x4D0.
- include/game/input.h / src/game/game_004.cpp: CInput::JoltSmall (0x17F00) and JoltLarge (0x17F60) have no callers except Jolt and are expanded in 0x11FC60: they are header inlines in the original. I expanded local static __forceinline copies in src/vehicle/playercarrumble.cpp (JoltSmallInline/JoltLargeInline); JoltLarge in the game stores amount, time, fade then re-reads amount for the 0.999999 clamp (game_004.cpp's order is time, fade, amount).
- include/vehicle/vehiclesim.h: CVehicle::Func_109560 takes a float (the caller pushes [ebp+8] of a float) but is declared int; left as is (stand-ins), the new code passes *(int *)&dt.
- Declarations living only in src: struct CRetireView/SRetSlot/SCuePoolEntry/SCueTable/CImpactBody (src/vehicle/surfaces.cpp), IRacerSlot3/IFlowSlot3 (playercarrumble.cpp). CImpactBody duplicates CImpulseBody (C_vt_003B1108.cpp): fold into one header if desired.
- harness: removed the Func_11FC60 stand-in body from harness/vehicle/playercarrumble.standins.cpp (src defines it now; PIN_METHOD kept); new file harness/vehicle/playercarrumble.fc60.cpp (BreakerAddCar, Arm, CNetSession::Func_FE5C0, CVehicle::Func_109BB0 stand-ins; g_breakerState, g_752D33, g_557A70, g_rumbleCrashCrashJoltType0Samll1Large, g_playerFlows raw storage); added Func_109560 stand-in to harness/vehicle/C_vt_003B1108.standins.cpp; HarnessEntry12/13 and Func_10F8D0/RetireFinishedSlots call sites in harness/vehicle/surfaces.drv.cpp; PIN_METHOD for Func_106D00 and g_vecZero4A3830 in harness/vehicle/C_vt_003B1108.drv.cpp.

Proposed config/symbols.csv rows
0x00106D00,CVtCar::Func_106D00,func,thiscall,medium,p204_veh,virtual slot 0 of C_vt_003B1108; drag/damping then 0x109560 then matrix integration (ret 4)
0x0011FC60,CVehicle::Func_11FC60,func,thiscall,medium,p204_veh,virtual slot 2 of C_vt_003B1138/1240; arm + crash-rumble jolt (ret 8)
0x0010F8D0,Func_10F8D0,func,stdcall,medium,p204_veh,two-body collision impulse: ECX=a EAX=b + 6 stack (ret 0x18) returns j in XMM0
0x00111850,RetireFinishedSlots,func,custom,medium,p204_veh,this=ESI entity table; retires dirty slots (type 4/6/7 cleanup + UnlinkSlot + move last slot down)
0x004A3830,g_vecZero4A3830,data,,medium,p204_veh,zero CVec4 assigned to car m_E0 by 0x106D00 (not the same as g_zeroVec4 0x4A4240)

Context-pack gaps (for tools/ctxpack.py)
- 0x106D00: pack showed no TARGET/pin; I had to add PIN_METHOD for a virtual slot-0 target and the Func_109560 stand-in myself (callee stand-in lived only in another TU's standins file).
- 0x11FC60: callee list omitted that CInput::JoltSmall/JoltLarge were inlined (the pack only listed calls); the tail was found from the disassembly. Pack said nothing about vtable-call interfaces (slot 3 of the racer and of g_playerFlows[i]).
- 0x10F8D0: no stack-arg count/typing hints beyond ret 0x18 (needed convprobe + caller pushes); a sibling function (0x106720, 1-body version) was found by hand: ctxpack could point at functions with identical shuffle sequences.
- 0x111850: pack's struct matcher found no layout for the table (+0x70 slots stride 0x30, +0xC4380 pool, +0xE6B80 objects): had to reuse CLinkTableView/CAxisTableView offsets from the TU; surfaces.h comment "16 objects at +0xC4380" is 0x20 here.
- tools/inlsweep.py with no argument runs a default sweep and "build failed" for every explicit T when the driver already has a /d2:-inlT line (it appears to append a second one).
