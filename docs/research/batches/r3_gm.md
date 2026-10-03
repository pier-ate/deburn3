r3_gm report: src/gamemodes/gamemodes_013.cpp (driver harness/gamemodes/gamemodes_013.drv.cpp)
TU result after the batch: 51/55 harness matches (was 42/43 attempted); progress.py gamemodes shows no other file affected.

va | size | status | attempts | note
0x0002B190 | 0x85 | MATCH | 1 | MarkPlayersPending2: shared static __forceinline MarkPlayers(state) with 0x2B100 (state byte 2)
0x0002B220 | 0x85 | MATCH | 1 | MarkPlayersPending4 (state byte 4)
0x00028FF0 | 0x87 | MATCH | 1 | C_vt_003AA240::V19(CCarEntity*) (slot 19); slot 29 (racer arg) and DrainBoost called virtually
0x0002BEE0 | 0x89 | NONMATCHING | 8 | C_vt_003A98A0::V52: logic right, block layout differs (game puts `return true` right after the V62()>=laps compare and shares it with the state test; final `mov al,[g]/test/setne` also differs). tried: ||-chain, nested ifs, separate returns, char cast of g_752D33, 3-return form
0x0002B030 | 0x8D | MATCH | 1 | ReturnToFrontEndIfNeeded: slot 37 of mode (int) then inlined SetState = ChangeState(&g_frontEndFlow, 0x943D84EEB02101E9, 0)
0x00029830 | 0x98 | MATCH | 2 | C_vt_003AA240::Slot60(int); the kind!=2 test must be written first (else-first layout)
0x0002AB80 | 0xA5 | MATCH | 3 | Func_2AB80 (no this): needs `int id = p->id;` before FindSlot and a non-volatile read of g_timeNow (const_cast) so LICM hoists it
0x0002B5E0 | 0xA6 | MATCH | 2 | C_vt_003A98A0::V01; needs three separate TryAcquire(owner) calls per owner branch (constant-propagates owner==0 to xor edx,edx)
0x00029D30 | 0xB1 | NONMATCHING | 8 | CModeCOnline::OnV20(CCarEntity*): only the first m_full store differs (game: add eax,0x119C / mov [eax+0x50]; ours folds to [racer+0x11EC]). tried: bar ptr first, inline CBoostBar-style helper, level-read-first, re-derived pointers
0x00028E50 | 0xB4 | MATCH | 2 | C_vt_003AA240::OnV25(kind,a,b,d) (slot 25, ret 0x10); first try had a wrong stand-in (this pinned on stack)
0x00029080 | 0xB9 | NONMATCHING | 6 | C_vt_003AA240::OnV20: same sequence plus finished test; ours has an extra `mov ecx,eax` before the m_full store
0x00028D70 | 0xBC | MATCH | 2 | CModeCStated::V03 (slot 3 of 0x3A9280/9528/9EA0/AA240); CPad::Button18 is INLINED here with its clamp (see rule 1)
Counts: matched 9 / attempted 12 / assigned 12.

New matching rules
1. A callee inlined by LTCG keeps its clamp as a separate block: writing `float v=pad.Value(18); if(v>1)v=1; if(v!=0)` in one function lets the compiler fold the clamp away (v>1 implies v!=0). Wrapping the clamp in `static __forceinline float PadClamped18(CPad&)` reproduces the game's code (0x28D70). CPad::Button18 (0x210E0) is inlined in 0x28D70 but called in 0x2BB30.
2. A per-branch constant: `if (owner==0) return lock->TryAcquire(owner); if (owner==2) ...` (separate calls per branch, shared tail) gives `xor edx,edx` in the owner==0 branch; computing the lock pointer first and calling once does not (0x2B5E0).
3. A volatile global read in the header (g_timeNow) blocks LICM; the game hoists it, so the original TU read it as a plain float. `const_cast<float&>(g_timeNow)` reproduces the hoist (0x2AB80). Passing p->id through a local first fixed register assignment of the inlined FindSlot loop.
4. Stand-ins for member callees whose `this` is ECX with stack args (0x29F30 ret 0x10): pin only the stack args, NOT this (CONV_STACK_THIS puts this on the stack).
5. Calling a virtual slot whose base declaration has the wrong signature: use a vtable-view class (CModeIface in modec.h, same trick as CLobbyIface) rather than __thiscall function pointers (C4234 error in this compiler).

Split corrections: none (all 12 sit in 0x28940-0x2C070 as assigned).

Merge items for header owners (I only added declarations; nothing existing was changed)
- include/gamemodes/gamemode.h: added to CModeCOnline: Func_29F30(int,CCarEntity*,CCarEntity*,int) [0x29F30, this=ECX, ret 0x10, not decompiled], OnV20(CCarEntity*) [0x29D30]; CModeCStated: virtual V03() [0x28D70]; C_vt_003AA240: virtual V19(CCarEntity*), virtual Slot60(int), OnV25(...) [0x28E50], OnV20(...) [0x29080]; C_vt_003A98A0: virtual V01() [0x2B5E0].
  MERGE: CGameMode::V20 should be V20(CCarEntity*), V25 should be V25(int kind, CCarEntity*, CCarEntity*, int d) (ret 0x10), V29(CRacer*) (ret 4, slot 29), V37 returning int; then OnV20/OnV25 become overrides and CModeIface goes away. OnV20 (0x29D30) is slot 20 of 0x3A9280, 0x3A9528, 0x3A98A0, 0x3A9EA0; 0x29080 is slot 20 of 0x3AA240; 0x28E50 is slot 25 of 0x3AA240; 0x28D70 is slot 3 of 0x3A9280/0x3A9528/0x3A9EA0/0x3AA240; 0x28FF0 is slot 19 of 0x3AA240; 0x29830 is slot 60 of 0x3AA240; 0x2B5E0 slot 1 and 0x2BEE0 slot 52 of 0x3A98A0.
- include/gamemodes/modec.h: added MarkPlayersPending2/4, Func_197840(CRaceProgress*) [0x197840, progress=ESI], DetachNextPart(CRacer*) [0x23CF0, EAX; defined in gamemodes_003, no header had it], Func_2AB80(), ReturnToFrontEndIfNeeded(), SBlock200 + g_block73B8A0 / g_block565064, CPlayerKey + g_localPlayerKey (0x57C398), RacerHasTarget/RacerTarget (racer+0x15D6/+0x15DC), CModeIface. g_block73B8A0 is inside racerPool[0] (use the real racer fields once known).
- include/game/racers.h: CRaceProgress needs fields at 0x506 (bool) / 0x50C (ptr) (racer+0x15D6/+0x15DC), and 0x197840 as a CRaceProgress member (this=ESI). include/net/netsession_min.h: CNetPlayer +0x4D7C is a float last-heard time; FindSlot (0xFE590) is inlined in 0x2AB80 so it must be declared inline in the real source.
- harness/gamemodes/moderules.standins.h: added HAVE_M98_V01 guarded stand-in for C_vt_003A98A0::V01 (other drivers unaffected: gamemodes_012/014 still match).
- 0x2B030 uses id 0x943D84EEB02101E9 on g_frontEndFlow (ChangeState inline from cg1/statemachine.h).

Proposed config/symbols.csv rows (none of these addresses was in the file when I checked the grep for these VAs)
0x00028D70,CModeCStated::V03,func,"this=ecx",likely,src/gamemodes/gamemodes_013.cpp,"slot 3 of 0x3A9280/9528/9EA0/AA240 (ICF); first pad leaves state 6; inlines CPad::Button18"
0x00028E50,C_vt_003AA240::OnV25,func,"this=ecx ret 0x10",matched,src/gamemodes/gamemodes_013.cpp,"slot 25: Func_29F30 then DrainBoost by kind"
0x00028FF0,C_vt_003AA240::V19,func,"this=ecx ret 4",matched,src/gamemodes/gamemodes_013.cpp,"slot 19 (car)"
0x00029080,C_vt_003AA240::OnV20,func,"this=ecx ret 4",likely,src/gamemodes/gamemodes_013.cpp,"slot 20 (car); NONMATCHING"
0x00029830,C_vt_003AA240::Slot60,func,"this=ecx ret 4",matched,src/gamemodes/gamemodes_013.cpp,"slot 60"
0x00029D30,CModeCOnline::OnV20,func,"this=ecx ret 4",likely,src/gamemodes/gamemodes_013.cpp,"slot 20 of 0x3A9280/9528/98A0/9EA0; NONMATCHING"
0x0002AB80,Func_2AB80,func,"",matched,src/gamemodes/gamemodes_013.cpp,"no args; players seen in last 60s all have a slot; copies 200 bytes 0x73B8A0 -> 0x565064"
0x0002B030,ReturnToFrontEndIfNeeded,func,"",matched,src/gamemodes/gamemodes_013.cpp,"mode slot 37 then SetState inline"
0x0002B190,MarkPlayersPending2,func,"",matched,src/gamemodes/gamemodes_013.cpp,"state byte 2"
0x0002B220,MarkPlayersPending4,func,"",matched,src/gamemodes/gamemodes_013.cpp,"state byte 4"
0x0002B5E0,C_vt_003A98A0::V01,func,"this=ecx",matched,src/gamemodes/gamemodes_013.cpp,"slot 1"
0x0002BEE0,C_vt_003A98A0::V52,func,"this=ecx",likely,src/gamemodes/gamemodes_013.cpp,"slot 52; NONMATCHING block layout"
0x00029F30,CModeCOnline::Func_29F30,func,"this=ecx ret 0x10",likely,disasm,"called by 0x28E50; not decompiled"
0x00197840,Func_197840,func,"progress(racer+0x10D0)=esi",likely,disasm,"called by 0x29080/0x29D30/0x24960"
0x0057C398,g_localPlayerKey,data,,likely,disasm,"record whose byte +0x32 is tested by 0x29830"
