p233_hud report

va | size | status | attempts | note
0x00056DB0 | 0x28e | NONMATCHING | 5 | CBarWidget::Prepare (ps2 CB3HUDScore::Prepare). Body/stores/branches match; ESI/EDI/EBX homes swapped (game player=EBX loaded first, mask=EDI; ours player=EDI, mask=EBX) -> ~137 differing lines, all register cascade. Good permuter/near-miss candidate.
0x00055150 | 0x2a7 | NONMATCHING | 4 | StrikePipDrawNear. Guard/static, texture bind, Draw2DRects call set-up shapes right; loop-count/XMM allocation differ (~159 lines).
0x00056570 | 0x325 | NONMATCHING | 8 | StrikeIconHold (new stage callback between SpinIn and BurstOut). 42 lines: XMM constant allocation + one spill slot.
0x00051C70 | 0x364 | not-attempted | 0 | out of tool-call budget (hud_008.cpp; free fn, ECX/EDX + 2 stack, ret 8, calls CHudWidget::Init, inlined CFeTexDict::Alloc x4, ShowRaceTime 0x520D0).

Counts: matched 0 / attempted 3 / assigned 4. strikeout TU 11/19 (11/16 before; no regression). hud_012 4/5 and hud_009 11/15 unchanged.

New rules / findings
- A function-local `static float k = <compile-time constant>;` that the game guards (test byte [guard],1 / or / store, loaded from a pooled .rdata literal) is reproduced with an identity inline initialiser (`static float k = StaticInit(0.1875f);`, as gamemodes_007 StaticIdentity). Plain `= 0.1875f` or `= 3.0f/16.0f` is folded to .data (no guard); `= kGlobalConst` loads the dynamic global instead of the literal.
- LTCG chose the 3rd-declared register param as the stack param in a 4-int-param member (flags, anchor, X, Y): X goes to [ebp+8], Y to EDX, whatever the use counts (Prepare). So to get "param on stack, mask in EDX" declare the stack one 3rd. EDI/EBX homes then followed use count/order and came out swapped vs the game; unsolved.
- 0x56570/0x568A0 pair share the same text-sprite tail; Hold (0x56570) = squash stage (width curve sx, alpha byte at sprite+0x32, height curve sy), BurstOut (0x568A0) = grow stage.
- StrikePipDrawNear ctx = sprite +0x20 block {tex, time, count}; draws `count` pips spaced half.x apart, each phase offset by 0.1875 (static), pop-in when 0 < f < 0.25 (scale 2.5-6f, cos wobble, alpha 4f).

Split corrections: none. 0x56db0's TU per tu_split is strikeout.cpp (0x54610-0x57040) although the widget class is CBarWidget (hud_012.cpp / barwidget.h); vtable 0x3AB380 widgets 0x3FDC00/0x3FED50 are initialised by this Prepare (called from 0x52D50).

Merge items (headers; all additions or padding->field with offsets kept)
- include/hud/strikeout.h: CStrikeSprite pad32 split into `unsigned char m_32` (+0x32) + pad33; added CStrikePipCtx {tex,time,count}; declared StrikeIconHold(0x56570).
- include/hud/barwidget.h: CBarWidget padding replaced by named fields (m_20..m_2c, m_node +0x30, m_b4, m_c0, m_c4, m_racer +0xC8, m_progress +0xCC, m_playerIdx +0xD0, m_d4, m_d8, m_108, m_10c, m_114, m_118, m_11c[5], m_bonus +0x121, m_124, m_130, m_134, m_138, m_13c, m_13f..m_142); all existing members (m_slot, m_total, m_pos, m_on) keep their offsets; declared Prepare(int flags,int anchor,int player,int mask) (regs flags=EAX anchor=ECX mask=EDX player=stack; header order as it compiles). No CheckSize added (class has no known total size).
- harness/hud/strikeout.drv.cpp: removed the StrikePipDrawNear stand-in (now real); added stand-ins for Flush2D, D3DDevice_SetPalette, Draw2DRects, IsBonusEvent, CStageBase vtable, CBarWidget::Update; HarnessEntry calls Prepare and takes StrikeIconHold's address. Any other harness that #includes src/hud/strikeout.cpp now needs those (none found).
- src/hud/strikeout.cpp now includes cg1/twod.h, core/maths.h, hud/barwidget.h, cg1/fenode.h.

Proposed config/symbols.csv rows (not already in file)
0x00056570,StrikeIconHold,func,cdecl,medium,p233_hud,"stage callback of CStrikeIcon (squash stage); NONMATCHING"
0x00055150,StrikePipDrawNear,func,cdecl,high,p233_hud,"CStrikePip draw callback (count>0)"

Context pack issues
- 0x56db0 was listed as CB3HUDScore::Prepare with no class; it is CBarWidget (vtable 0x3AB380, include/hud/barwidget.h) - ctxpack could map the `this` instance address (0x3FDC00) to the class via hud_009.cpp externs.
- 0x4d5370 labelled `g_session` is g_race.current (raceobj.h:78); pack's "g_session CSnapSession*" is wrong for this TU.
- Pack gave no hint that the Alloc at the tail of Prepare is CFeNode::AddChild inlined (+ FeResetRect), not CFeTexDict::Alloc.
- 0x56570 had no name in the pack/header though 0x56550 StrikeIconRunning sits right before it.
