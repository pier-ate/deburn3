p294_hud report

va | size | status | attempts | note
0x00052D50 | 0x56d (batch said 0x5ac; disassembly ends 0x532bd) | MATCH (harness, per-function evidence) | 8 compile/compare runs on the target | CHud::PrepareNormalComponents, src/hud/hud_009.cpp; switch on m_174 (cases 3->1 fallthrough, 6, 7, 9, 4/5, 11/13/15->10/12 fallthrough, 14, 2, 8)

TU state: progress.py hud_009 = 11/16 (52d50 gained). DRIFT: 0x00053300 HudInitLayoutWidgetsA now "differs" (annotated matching). Bisect: it still differs with my function, src includes, driver additions and new stand-ins all removed (original dead PrepareNormalComponents stand-in restored), so the cause is not this batch's source/harness edits; only my 3 shared-header declaration edits remain (declarations only). Diff is `mov ecx,1/edx,3` vs `edx,1/ecx,3` (player of the 0x4F020 stand-in in ECX instead of EDX), i.e. the esc28 alignment-classification issue. Re-check progress hud_009 on a clean tree. progress.py strikeout 11/22, awards 2/4, hud_008 1/4, C_vt_003AB368 9/14: no DRIFT.

New matching rules
- Equal-constant args in EAX/ECX (`mov eax,1 ... mov ecx,eax` in the game, ours `mov ecx,1 ... mov eax,ecx`): the stand-in's register for the LATER-declared of the two reg params must be EAX. Make the earlier-declared one ECX with a memory shift as its first-use of ECX: `g_ps[8] <<= anchor;` (no temp register, so a third param keeps EDX). Used on CPositionWidget::Init stand-in (player on the stack). `1 << anchor` (temp in EDX) pushes a third scratch param (player) to the stack: use the memory form.
- For Awards/Time-style stand-ins (player=EDX), the plain Timer-like body (stores flags, anchor, player in that order, ALIGNED_FRAME, g_clobber) already gives the right order: only the shift trick on Position was needed.
- A declaration's parameter order sets caller arg-setup order even for equal registers: CBoostBarWidget::Init and CBarWidget::Prepare were reordered to (anchor, flags, ...) so the caller emits `mov eax,flags` before `mov ecx,anchor`; stand-in first-use puts flags in EAX.
- this=EBX callees (Speed/Position/Boost Init stand-ins): recipe 5 EBX_LOOP (opaque call, loop of g_clobber() with two int locals, then member stores) worked first try.
- Calling the 0x52D50 target from a plain noinline helper (no ALIGN_PROVIDER) still gives the entry `push ecx`.

Split corrections: none. Note 0x52D50 size 0x56d (ends 0x532BD; table 0x532C0..0x532FB).

Merge items (headers, additions only unless noted)
- include/render/boostwidget.h: added CBoostBarWidget::Init(int anchor, int flags, int player, bool glow, bool b2, CHudWidget *partner) // 0x4BFC0 this=EBX, flags=EAX, anchor=ECX, 4 stack args ret 0x10 (declaration only; 0x4BFC0 itself not decompiled).
- include/hud/timewidget.h: added CTimeWidget::Init(int player, int anchor, int flags, bool a, bool b) // 0x51C70 this=ESI, flags=EAX, anchor=ECX, player=EDX, a,b stack ret 8 (declaration only; not decompiled).
- include/hud/barwidget.h (CHANGED, not just added): CBarWidget::Prepare(int flags, int anchor, int player, int mask) -> Prepare(int anchor, int flags, int player, int mask); same rename in src/hud/strikeout.cpp:869 definition (body unchanged; the function was already NONMATCHING; no other callers). Reason: caller set-up order (see rules).
- Externs added in src/hud/hud_009.cpp needing definitions in ltcgfull / data TUs (names are placeholders by address): g_blankWidget 0x3FE460, g_speedWidget0/1 0x3FDD48/0x3FEE98, g_positionWidget0/1 0x3FD4A0/0x3FE5F0, g_lapWidget0/1 0x3FD4F8/0x3FE648, g_awardsWidget0/1 0x3FDE70/0x3FEEE8, g_boostBarWidget0/1 0x3FD550/0x3FE6A0, g_timeWidget 0x3FDD98, char g_hud3FE250, int g_hud3FE254/g_hud3FE258. Aliases to reconcile: g_timeWidget = g_hudWidget3FDD98 (hud_008.cpp), g_boostBarWidget0/1 = g_hudWidget3FD550 / config symbol g_boostBarWidgets (not an array: stride 0x1150), Prepare's `this` objects 0x3FDC00/0x3FED50 are CBarWidget (src uses casts of g_strikeArgs).
- Harness: harness/hud/hud_009.drv.cpp now defines those globals and HarnessEntry case 11 (CallPrepare); harness/hud/hud_009.standins.cpp replaced the dead PrepareNormalComponents stand-in with stand-ins for 0x5A390, 0x56DB0, 0x59850, 0x53ED0, 0x4BFC0, 0x51650, 0x51C70, 0x59D20, 0x17370 (real body) and Update/SetFade slots of the widgets. Any other harness that includes src/hud/hud_009.cpp as a callee needs the same externs/stand-ins (grep found none).

Proposed symbols.csv rows
0x00052D50,CHud::PrepareNormalComponents,func,this=edi,matched,src/hud/hud_009.cpp,switch on m_174 (HUD layout 1..15); creates the per-layout widgets
0x0004BFC0,CBoostBarWidget::Init,func,this=ebx flags=eax anchor=ecx 4 stack ret 0x10,guess,src/hud/hud_009.cpp,declared in render/boostwidget.h; not decompiled
0x00051C70,CTimeWidget::Init,func,this=esi eax ecx edx 2 stack ret 8,guess,src/hud/hud_009.cpp,declared in hud/timewidget.h; not decompiled
0x003FE250,g_hud3FE250,data,char,guess,src/hud/hud_009.cpp,set 0 in layout 9 (with dwords 0x3FE254/0x3FE258 = 1)
0x003FDD98,g_timeWidget,data,CTimeWidget,guess,src/hud/hud_009.cpp,vtable 0x3AB398

Context pack gaps
- Pack gave callee argument names only by position; needed the callers' drivers (awards/hud_010/hud_007/hud_014/hud_016 drv) to map regs to (player, anchor, flags). A "semantic args from existing drivers" line per callee would save a search.
- CBoostBarWidget::Init (0x4BFC0) and 0x51C70 have no decl/stand-in; I had to read their prologues for the stack-arg meaning.
- Pack lists globals at those addresses as `?` though harness drivers name them (g_speedWidget0 ...): grep harness/*.drv.cpp by address would give names.
- "tryfn" prints each function's diff BEFORE its status line; easy to misread which diff belongs to which function.
