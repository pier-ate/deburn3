p370_fron report
================
va | size | status | attempts | note
0x000DF6E0 | 0x27a | NONMATCHING | 4 | C_vt_003AB4D0::Func_DF6E0 (new decl, this=ECX). Frees 5 sprite blocks (layers m_layer, +1, +2, +3, +10) via an own static __forceinline FreeBlock copy of CFeTexDict::FreeInline (the header inline is a COMDAT called out of line when expanded 5 times), then parks the picker at g_layoutPoints[LayoutBase(region)+pos]. Structure and nearly all instructions agree; differs: order of the two spilled sums (+2 -> ebp-4 must be computed before +10 -> ebp-0xc), a reload of +2 before the first list store, and `this` lands in EDX vs ECX in the harness.
0x00099B90 | 0x288 | NONMATCHING | 4 | COnlineScreen3ABECC::Func_99B90. Block structure matches; differs: register choice in the pair copy (game idx=EDX,a=ECX,b=EDX; ours EAX/EDX/EAX), position of the hoisted g_fe_557838 load, last group uses ESI where the game reuses EDI, and the tail call target stub (Func_9A3A0 stub takes this in ECX, game EAX; same known issue as Slot0).
0x000D6320 | 0x28b | NONMATCHING | 1 | C_vt_003AB570::Func_D6320, first draft only (decl changed void -> bool, returns true). Ours keeps this in ESI (game EAX copied to ESI), frame 0x4c vs 0x38 (more CVec2 temporaries).
0x000E0740 | 0x2a5 | not-attempted | 0 | budget; disassembly is a picker "show current entry" setup (this=EBX, EBP frame, static CVec2 at 0x7547F0/F4 with init flag 0x7547F8, calls Play, Alloc x2, GetEventTrack, FindTrackIndex, EventKindText, SetFontText, FeSlotSlideTo, FindEventVehicle, SetupIcon). Existing driver stub of Func_E0740 left in place.

New matching rules
- A header `inline` method expanded >= 5 times in one function (CFeTexDict::FreeInline) is emitted as an out-of-line COMDAT called with a custom convention (call 0x10001000, push this); write a local `static __forceinline` copy of the body in the .cpp to get the inlined blocks (0xDF6E0).
- A stand-in whose body is identical to an inline's body (Free = FreeInline) can be folded; not the cause here but keep an eye on it.
- Spilled "layer + k" sums (lea reg,[esi+k]; mov [ebp-n],reg) appear when two such locals are declared at the top of the function; they reproduce the game's frame size (sub esp,0x10) but the emission order of the two leas did not follow declaration or first-use order.

Split corrections: none.

Merge items (shared headers)
- include/frontend/widgetmgr.h: C_vt_003AB570::Func_D6320 changed from void to bool (original returns AL=1; ret 0xC). Stand-in harness/frontend/screens/C_vt_003AC03C.drv.cpp updated to return true.
- include/frontend/C_vt_003AB4D0.h: added `void Func_DF6E0();`.
- include/frontend/online/screens_C_vt_003ABECC.h: padding replaced by fields (m_list CFeListPos +0x04, m_maxDisabled +0x14, m_disabled +0x18, m_sink +0xF0 (new struct COptionSink), m_pairs +0x120, m_6e8/m_6ec/m_6f0/m_6f4, m_701/m_702, ItemLocked()). Offsets of existing fields unchanged (m_textIds 0xA0, m_optionIds 0xC4, m_count 0xE8, m_f4 0xF4, m_mode 0x6E4). No size check exists for this class.
- harness edits: ABECC driver: removed the Func_99B90 stub, added Menu* stand-ins, g_language, CFeListPos::Next, FE_STANDIN_MENUACCEPT/PLAY; AB4D0 driver: CallDF6E0 helper, g_feHeapLayers definition (+escape), Func_E0740 stub kept; AB570: new harness/frontend/widgets/C_vt_003AB570.d6320.cpp (SetPromptText, GetFeIcon, SetupIcon stand-ins, g_font, g_feTextureId, six float globals), drv defines FE_ALLOC and calls Func_D6320.

Proposed symbols.csv rows
0x000DF6E0,C_vt_003AB4D0::Func_DF6E0,function,thiscall(this=ECX),medium,p370_fron,frees the picker sprite blocks and parks it at the layout point
0x00099B90,COnlineScreen3ABECC::Func_99B90,function,custom(this=EAX),medium,p370_fron,option list input: accept/back/up/down/left-right
0x000D6320,C_vt_003AB570::Func_D6320,function,custom(this=EAX;stack a/index/c;mode=EBX;ret 0xC),medium,p370_fron,builds the milestone icon sprite; returns true
0x00571538,g_fe_571538,data,float,low,p370_fron,D6320 anchor x (a==0)
0x00571518,g_fe_571518,data,float,low,p370_fron,D6320 anchor y (a==0)
0x005714DC,g_fe_5714dc,data,float,low,p370_fron,D6320 anchor x (a!=0)
0x005714B4,g_fe_5714b4,data,float,low,p370_fron,D6320 anchor y (a!=0)
0x005714A0,g_fe_5714a0,data,float,low,p370_fron,D6320 prompt text pos x
0x005714C0,g_fe_5714c0,data,float,low,p370_fron,D6320 prompt text pos y

Context pack gaps
- Pack did not name 0x4aed44 = g_race.input.m_b38 (found via onlinescreens.h OnlineScreenAccept); the "g_onlinePlayers[4]" label is wrong.
- The 0x99B90 pack didn't point out that the accept/back tails are the OnlineScreenAccept/OnlineScreenBack inlines (found by grepping the sound ids).
- tryfn prints diff blocks BEFORE their function header line (the last block belongs to the header that follows it); for a TU with many differing functions the target's block is hard to find. A per-function filter would help.
- Func_E0740 stub in the AB4D0 driver and the matching convention notes were fine; no pack for FeSlotSlideTo's signature (decl missing).
