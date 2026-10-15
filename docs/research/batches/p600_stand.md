p600_stand report (race_001, playercarrumble)

TU counts (progress.py): race_001 19/41 -> 19/41; playercarrumble 25/58 -> 25/58. No MATCH gained or lost.
Audit DIFF stand-ins with NONMATCHING callers in playercarrumble: 14 -> 9. race_001: 3 (unchanged).

Stand-ins fixed (before -> after, audit SAME):
- CVehicle::Func_126D40 0x126D40 (playercarrumble.standins.cpp): regs[ecx] stack[+4,+c] -> this=ESI, stack[+4]; removed ASM_OPAQUE (it made `this` ECX) -> SAME
- CVtCar::CollectSurfaces 0x109D20 (standins.cpp): this in ESI -> EDI (a local `v` read before the first opaque call takes ESI) -> SAME
- ScoreShuntAward 0x197AD0 (p517.cpp): ESI -> EDI, same trick -> SAME
- CCarControls::Receive 0x18FFB0 (p301.cpp): ESI -> EAX (this used only before the opaque call; call last) -> SAME
- CRaceProgress::TimeSinceMarkC 0x198210 (p301.cpp): stack this/ret 8 -> EAX + stack[+4] ret 4 (this stored before the call) -> SAME

Not fixed:
- Func_106720 0x106720 (3 NONMATCHING callers): want eax=car, ecx=n; ours eax,esi. The shift-count trick (g_s <<= n, n only in the shift) gave ret 0x14 and cost a MATCH (25 -> 24): reverted.
- CGearbox::Step 0x121560: the real src (traffic_001.cpp) has the same wrong convention (boost on the stack, game EDI); the stand-in (p517.cpp) cannot be SAME with boost in EDI whatever the uses (3 extra opaque-call uses tried). Left (extra uses kept, score-neutral).
- FlowShotSetup 0x159E80 (race_001.standins.cpp): audit DIFF is a false positive (ECX/EDX are passed straight through to a fastcall sink, so no read in the build; the declaration is already ECX=one, EDX=pos, XMM0, 13 stack dwords, ret 0x34). Its callers' remaining diff is scheduling: the original loads the 16-byte pos copy into XMM0 before the pushes and stores it after them, and keeps ctl in ESI; ours stores pos earlier. Tried passing pos as `const CVec4 &` bound to a temporary `CVec4(node.m_sphere)`: dword-by-dword copy, worse; reverted.
- BuildFrustumPlanes 0x1AF280: CONV_STACK on out/off/near/far instead of CONV_STACK_ASM(off): worse scores on 0x1659A0 (39->42 regalloc), 0x166DA0 (27->41), 0x1666A0 stack-slot; reverted.
- RacerAhead 0x1942F0, SetCarMatrix 0x10A440, Func_10ED30 0x10ED30, IntersectSegmentTriangle, BreakerAddCar: audit DIFF reads like pass-through/address-taken false positives (EDX unread by stand-in, CONV_STACK = address-taken not read); untouched.
- Not retried: the same-count race_001 near-misses 0x1643B0/0x164C80/0x1655A0/0x1645A0 (no budget; none depends on a stand-in fixed here).

Callers retried: 0x1654F0, 0x165750, 0x165840 (NONMATCHING, diffs unchanged: 12 / 20 / 4 rows; scheduling of pos copy, ESI for ctl). 0x1664E0, 0x166790 not changed.

New rules:
- A stand-in method whose `this` must be ESI: do not put ASM_OPAQUE in it (ECX appears); read `this` after an opaque call.
- A stand-in with `this`/arg in EAX: use it only BEFORE the opaque call (a use after it makes the compiler save it in ESI/stack).
- To put a pointer in EDI, declare a local read (`int v = g_s;`) before the first opaque call and use it afterwards; the local takes ESI.
- The audit reports false DIFF for stand-ins whose ECX/EDX only pass through to a fastcall sink and for CONV_STACK params (address-taken, not read).

Split corrections: none.
Merge items: none (no shared headers touched).
Proposed symbols.csv rows: none.
Context-pack/tool notes: tryfn.py prints headers and diffs out of order (a diff can appear before or after its function header; the first block belongs to no header) and ignores the requested VA for --show (prints every function's diff); standinaudit false-DIFFs on pass-through regs.

Files changed:
harness/vehicle/playercarrumble.standins.cpp
harness/vehicle/playercarrumble.p517.cpp
harness/vehicle/playercarrumble.p301.cpp
