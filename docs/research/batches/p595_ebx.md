p595_ebx report

va | size | status | attempts | note
0x15F10 | 0x68E | NONMATCHING | 2 | entry now the game's: this on stack, ret 4 (before: this=ESI/ECX-style register, plain ret). Fix = CONV_STACK_THIS() as first statement. Body still a first draft; harness has no callee stand-ins (/FORCE:UNRESOLVED), ~976 diff lines remain (prologue push ecx vs sub esp,8, callee conventions).
0x165F0 | 0x6D8 | NONMATCHING | 2 | same fix, entry now this on stack, ret 4. Body diff unchanged otherwise.
0x1C9E50 | 55 | NONMATCHING | 4 variants (+9 earlier) | still 6 diff lines: game flag in CL and `lea eax,[esi+8]` after the test; ours flag in AL, lea in ECX. Tried: bank-first/char loaded, uchar + (char*)node+8, `&&` with assigned sound, continue form.
0x104840 | 80 | NONMATCHING | 8 variants (+9 earlier) | best 5 differing lines (was 6): memset-first then m_212 then zero stores, or pointer local first. Game order: or al,4 / lea esi / mov [1353],al ... mov [212],0 after xorps. Not matched.
0xCB040 | 420 | NONMATCHING | 6 variants | still 9 lines (XMM rotation: game 1.0=xmm2 .5=xmm3 X=xmm1 Y=xmm4; ours 3,4,1,2). Tried hoisted x/y locals (83 lines, worse), y only, pos-before-pivot (10), shared pivot (57), nx/lx locals (9).

Convprobe note: "regs[ebx(fwd ..)] stack[+4] ret 4" for 0x15F10/0x165F0 is a false EBX param: ebx is just push/pop saved (0x15F10 sets ebx = this itself for WaitDiscReady). Real convention is stack-only this + ret 4.

TU counts (progress.py): game/gameobj 44/53 before and after. audioengine, vehicle_001, C_vt_003AB568 untouched (no src change), counts unchanged.
ltcgfull: with fix 2313/4247 (gameobj 42/53); without fix 2298/4210 with surfaces.cpp (other agent) failing to compile; gameobj 42/53 in both. No visible final-link gain for the 10+4 neighbours from the entry fix alone, no regression attributable (entitymgr+1, trafficmodels+1, vehicle_004 -1 between runs; noise from concurrent surfaces.cpp edit).

New matching rule: CONV_STACK_THIS() alone gives game-style stack this + ret 4 for a CRaceObj member whose convprobe shows a spurious ebx; no and-esp / CVec2 trick needed since the game frame is plain sub esp,8.

Split corrections: none.
Merge items: none (include/game/raceobj.h left unchanged; a __stdcall edit was tried and reverted).
Proposed symbols.csv rows: none.
ctxpack gaps: convprobe's "ebx(fwd ...)" label misleads when ebx is only callee-saved push; tryfn prints each function's diff BEFORE its label line, easy to misattribute.

Files changed:
src/game/gameobj.cpp
