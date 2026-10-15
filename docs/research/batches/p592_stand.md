p592_stand report (stopped at turn limit; every touched TU builds)

va | size | status | attempts | note
0x1B2EF0 | 148 | MATCH | ~10 variants | IntToWStr: dst=EAX now. The zero pad written as `while (minDigits > count) { *dst++ = '0'; count++; }` on the parameter itself (no `out` local, no `for (i<pad) out[i]` form) gives dst=EAX/value=ECX and the game's rep stosd pad. `count < minDigits` flips the cmp operands (2 diff lines); pointer-compare pad loops and index loops left dst on the stack. string_001 6/8 (was 5/8).
0x1AE340 | 0x3AE | NONMATCHING (harness case now exists) | ~6 | Real body now compiles in the harness only with /DB3_PREPARE_CASE (src guard + stand-in switch), callee stand-ins in harness/debug/entitymgr.prep.cpp (Prepare-only) and entitymgr.lobby.cpp (shared). Result: entry convention is wrong: ours takes both args on the stack (cdecl-style, caller-pop), game has flag=EBX, mgr stack, ret 4. Tried: __stdcall, plain decl, CONV_STACK(mgr). With the real body always compiled, BeginReplayFrame 0x1AE2F0 lost its MATCH (24 -> 23), so the real body is kept behind the flag. Source difference found and fixed: missing g_fe_5A3759 net-player scan loop (0x1AE4E5) added. Body diff past the entry is unreadable until the convention is right (suspect register pressure: ours homes flag in EBP; game keeps flag in EBX and spills racer/view/stream).
0x1AE6F0 | 0x3B0 | NONMATCHING | 2 | Callee stand-ins added (entitymgr.lobby.cpp, always built). Found: unpinned, LTCG gave mgr=ECX, cursor on the stack (ret 4); game is all-stack ret 8. Added PIN_FUNC(EntityMgrSetLobbyCursor) in entitymgr.drv.cpp, entry now ret 8 stack. Remaining ~200 diff lines not yet analysed (last diff still started at the first PrepareView/m_130 store; likely register allocation in the prologue: game uses EBX as the zero constant, ours EDI).

TU counts (python tools/progress.py): cg1/string/string_001 5/8 -> 6/8; debug/entitymgr 24/39 -> 24/39. Other TUs including string_001.cpp rebuilt with --force: no drops from my change (hud_001/007/008/014, C_vt_003AB490 and C_vt_003AC03C show drops that come from the other agent's uncommitted SetText/hud header edits, not from string_001).

New matching rules:
- Register arg for a pointer that is advanced and written (dst): write the pad as a count-up while loop on the parameter itself; a local copy plus indexed/pointer-compare loop leaves it on the stack.
- An unpinned free function called from the driver may get mgr into ECX; PIN_FUNC in the driver restores all-stack (0x1AE6F0).

Merge items: none (no shared header changed).
Proposed symbols.csv rows: none.
Ctxpack gaps: none beyond: it does not list which callee stand-ins already live in the TU's other harness files (IsShowingReplay duplicate LNK2005 found by trial).

Files changed:
src/cg1/string/string_001.cpp
src/debug/entitymgr.cpp
harness/debug/entitymgr.standins.cpp
harness/debug/entitymgr.drv.cpp
harness/debug/entitymgr.prep.cpp
harness/debug/entitymgr.lobby.cpp
