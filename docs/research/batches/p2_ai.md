Batch p2_ai report

va | size | status | attempts | note
0x00168360 | 0x1e | MATCH | 1 | Flow_PickSubState(CPlayerFlow*) free fn, flow in EAX; reads int at +0xC3C (padding in CPlayerFlow)
0x0016A310 | 0x4a | NONMATCHING | 9 | AIBehaviour_End; only instruction order: game stores m_state right after xor ecx,ecx before the movss pair; build sinks it after xorps. Tried 9 store permutations
0x0016A360 | 0x7c | NONMATCHING | 10 (over budget, variants) | AIBehaviour_CanOvertake; behaviour in EDX = `bool __fastcall f(int unused, CAIBehaviour*)` pinned (PIN_FUNC in driver) gives right regs; only block order differs (game puts shared `return false` block right after first test)
0x0016A3E0 | 0xfb | NONMATCHING | 5 | AIBehaviour_SimilarProgress; game keeps behaviour in ESI, owner in EDI, reloads both after Abs asm, inlined seg test takes owner in ESI; build keeps ECX/ESI, no reload
0x0016A7D0 | 0x5d | MATCH | 1 | CAIBehaviour::UpdateGaps; annotation needs the mangled form ?UpdateGaps@CAIBehaviour@@ (plain "CAIBehaviour::UpdateGaps" gives "symbol not found"); driver calls it so it is not inlined

New matching rules
- A param arriving in EDX with EAX/ECX untouched by the caller (0x16A360) = pinned __fastcall with a dummy first int (PIN_FUNC); body then uses ECX for owner.
- Harness TARGET lookup for a member function uses the mangled substring (?Name@Class@@), not Class::Name.
- Inline asm helpers (Abs) act as a CSE barrier: the game reloads b->m_owner/m_target after it.

Split corrections: none.

Merge items (new header include/ai/aigaps.h, added by this batch; contains placeholder views CAIRacerView/CAIRacerBack/CAISegHolder and free fns AIBehaviour_End/CanOvertake/SimilarProgress/Check169D70/Check16A620, CarGapOther 0x1716D0)
- CPlayerFlow: int at +0xC3C (mode) lives in m_padC38; name it.
- CAIOwner (aibehaviour.h) lacks +0x1198, +0x18C4, +0x18C8, +0x19BC, +0x1BF1, +0x1C12, +0x23E0, +0x2431, +0x2448 (CAIRacerView in aigaps.h is a view of them).
- Stand-ins not yet decompiled: 0x169D70 and 0x16A620 (this=ESI, result AL) are stubs in harness/ai/ai_003.drv.cpp. 0x1716D0 CarGapOther stub too.
- New files: src/ai/C_vt_003A9398.cpp, src/ai/ai_003.cpp, harness/ai/C_vt_003A9398.drv.cpp, harness/ai/ai_003.drv.cpp, harness/ai/ai_003.carsrc.cpp (includes src/ai/ai_015.cpp for the real CarGapAhead).

Proposed symbols.csv rows
0x00168360,Flow_PickSubState,func,custom(eax=flow),medium,p2_ai,picks sub-state 2 or 5 from +0xC3C then CPlayerFlow::Func_167CE0
0x0016A310,AIBehaviour_End,func,custom(eax=b),medium,p2_ai,clears target/state; one caller 0x169BA5
0x0016A360,AIBehaviour_CanOvertake,func,custom(edx=b),medium,p2_ai,callers 0x169AE2 0x16A089 0x16A2B6 0x16A60D
0x0016A3E0,AIBehaviour_SimilarProgress,func,custom(eax=b),medium,p2_ai,speed and lap-distance proximity to target; sets m_41

Context pack issues
- 0x16A7D0 target symbol lookup needs mangled name; pack shows plain Class::Name.
- Pack lists callee 0x1716D0 as CarGapAhead (same as 0x1717B0); it is a different function (distinct stand-in needed).
- Pack lacks the LapDistance stand-in hint for ai_003 (harness/score/lapdistance.standins.h).
