Report n1_hud (12 functions assigned; 8 MATCH in harness, 4 NONMATCHING)

va | size | status | attempts | note
0x00054610 | 0x1a | MATCH | 2 | CStrikeIcon::IsDone, returns int (mov eax,1), this=EAX
0x00056550 | 0x1b | MATCH | 1 | StrikeIconRunning(CStrikeIcon*) cdecl stage callback (address-taken in driver)
0x00058380 | 0x22 | NONMATCHING | 6 | CBarWidget::Update (slot 0 of V078): game has ebp frame + and esp,-8 and pushes edi,esi; ours no frame. Aligned CVec2/CVec4 locals in the 0x57040/0x585B0 stand-ins and in HarnessEntry did not reproduce it
0x00054B20 | 0x26 | MATCH | 3 | CStrikeWidget::Update (vtable slot 0 of V079); needs Refresh (0x54700) stand-in with this in EDI
0x00054C30 | 0x27 | MATCH | 1 | CStrikeWidget::SetFade (slot 1)
0x00054BF0 | 0x3c | NONMATCHING | 8 | FindAward: game decrements the row counter before compare and loops on jne, ours compares then dec, jg (4 differing lines)
0x00054C60 | 0x42 | MATCH | 1 | CStrikeWidget::Slot2 (slot 2)
0x000561A0 | 0x56 | MATCH | 1 | CStrikeIcon::Free (this=ESI)
0x000589E0 | 0x5a | NONMATCHING | 5 | FormatInt: only the order of two lea arg set-ups for Utf8ToUnicode (game sets EAX first) differs
0x00056120 | 0x7a | MATCH | 1 | CStrikeIcon::Advance (switch with fall-through)
0x00058A40 | 0x84 | NONMATCHING | 6 | FormatIntUnit: same lea-order diff as FormatInt (everything else matches)
0x00054B50 | 0x96 | MATCH | 2 | CStrikeWidget::Tick

Files: src/hud/strikeout.cpp, src/hud/hud_012.cpp, include/hud/strikeout.h (new), include/hud/barwidget.h (new),
harness/hud/strikeout.drv.cpp, harness/hud/hud_012.drv.cpp. progress.py: strikeout 8/9 (progress counts only functions with annotations that the harness could build), hud_012 0/3.

New matching rules
- Two SShortText-like buffers (char[30] wbuf + pointer) adjacent on the stack: declare them as ONE array `SShortText t[2]` (+ num[32] declared after); separate locals were allocated in the wrong order regardless of declaration order (FormatIntUnit).
- Calling a header inline out of line from one function: wrap that function in `#pragma inline_depth(0)`; the COMDAT copy then keeps its real convention (CScoreCombo::Post this=ESI msg=EDI). Note inline_depth(0) also stops in-class accessors (e.g. a Combo() helper): use an open-coded cast inside the region.
- Derived HUD widget: CHudWidget is 0x20 bytes (m_player char at 0x1C pads to 0x20), so derived fields start at +0x20 with no manual pad.
- Non-decompiled callee with this in EDI (Refresh 0x54700): stand-in with a local that has more uses than `this` (p = m_progress, 5 uses after two opaque calls) and `this` used only twice: local takes ESI, this EDI.
- A 1-based table accessed `base-4 + k*4` is declared with its base at the address of row 0 (0x38915C), not 0x389160: the scaled-index loop only appears then.
- WStrFormat (arg4=EBX): include the real src/cg1/string/string_001.cpp in the driver; a hand stand-in did not take EBX.
- Utf8ToUnicode stand-in: all shapes tried set the two lea args in EDX-then-EAX order; the game does EAX first (also the open issue in score_003 0x17A720). Using the real unicode.cpp changes the convention (it is NONMATCHING), so it is not usable.

Split corrections: none. 0x54700 (this=EDI, Refresh) and 0x57040 (ret 8, args widget+dt on the stack) and 0x585B0 (this=ESI, dt on stack, ret 4, and esp,-16 frame) are not in this batch; their conventions are as stand-in'd in the drivers.

Merge items (header owners)
- include/hud/strikeout.h, include/hud/barwidget.h are new (CStrikeWidget V079 vtable 0x3AB38C, CStrikeIcon, CStrikeProgress view, SAwardRow g_awardRows at 0x38915C, CBarWidget V078 vtable 0x3AB380). No existing header changed.
- CScoreCombo+0x10 (m_showAward, 0x134 of progress) and +0x130 (m_award) confirmed by 0x54BF0.
- hudwidget.h: g_hudStateMasks (0x388F78) is declared as the table that actually contains the award rows (0x389160 +); the pack labelled 0x38915C/0x389160 as g_hudStateMasks+0x1e4/0x1e8: those are the separate g_awardRows table (0xCE rows of 4 bytes {award,kind,?,?}).
- CRaceProgress: +0xC8 pointer to a car (car+0x18FA no-awards flag, same as RacerNoAwards), +0x506 and +0x5BF bool flags.

Proposed config/symbols.csv rows
0x00054610,CStrikeIcon::IsDone,func,"this=eax ret int",medium,src/hud/strikeout.cpp,MATCH
0x00056550,StrikeIconRunning,func,"cdecl stack icon",medium,src/hud/strikeout.cpp,MATCH
0x00054B20,CStrikeWidget::Update,func,"slot 0 ret 4",medium,src/hud/strikeout.cpp,MATCH
0x00054C30,CStrikeWidget::SetFade,func,"slot 1 ret 0x10",medium,src/hud/strikeout.cpp,MATCH
0x00054C60,CStrikeWidget::Slot2,func,"slot 2 ret 0xc",medium,src/hud/strikeout.cpp,MATCH
0x00054B50,CStrikeWidget::Tick,func,"this=eax dt stack ret 4",medium,src/hud/strikeout.cpp,MATCH
0x00054BF0,CStrikeWidget::FindAward,func,"this=eax",medium,src/hud/strikeout.cpp,NONMATCHING
0x00054700,CStrikeWidget::Refresh,func,"this=edi",low,src/hud/strikeout.cpp,not decompiled
0x00056120,CStrikeIcon::Advance,func,"this=eax dt=xmm0",medium,src/hud/strikeout.cpp,MATCH
0x000561A0,CStrikeIcon::Free,func,"this=esi",medium,src/hud/strikeout.cpp,MATCH
0x00058380,CBarWidget::Update,func,"slot 0 ret 4",medium,src/hud/hud_012.cpp,NONMATCHING
0x00057040,StepBarWidget,func,"stdcall widget dt ret 8",low,src/hud/hud_012.cpp,not decompiled
0x000585B0,CBarWidget::Refresh,func,"this=esi dt stack ret 4",low,src/hud/hud_012.cpp,not decompiled
0x00389160,g_awardRows,data,,medium,src/hud/strikeout.cpp,0xCE rows of 4 bytes (table accessed from base 0x38915C)

Context pack gaps / errors
- 0x54610 / 0x58380 / 0x54B20 callee lists: 0x57040 and 0x585b0 "decl include/score/scoremessage.h:39" and "include/render/hudbar.h:2" are wrong (unrelated); 0x57040 shown as "tail-jmp regs ebx esi edi ebp" but it is a stack-args ret 8 function (convprobe misreads a big function with many returns).
- Field-offset struct guesses (aibehaviour.h, SOnlineGameEntry, SNetSlot, CBoostBar) were all unrelated to these functions; the real owners (CHudWidget derived, CRaceProgress/CScoreCombo) were not listed.
- Pack labelled 0x54B20/54C30/54C60 only as "virtual slot of C_vt_003AB38C"; it did not say the vtable's slots 0-2 are CHudWidget::Update/SetFade/Slot2 (derive from CHudWidget).
- Callee 0x54700 had no stand-in hint: it is this=EDI, preserves EBX/ESI.
- The pack's CScoreCombo::Post "defined src/score/score_004.cpp:42" is a header inline (HEADER_INLINE): calling it out of line needs inline_depth(0).
