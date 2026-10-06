Batch p366_fron report
======================

va         | size  | status         | attempts | note
0x00090C50 | 0x258 | NONMATCHING    | 6        | COnlineScreen3ABF3C::Func_90C50 (new). Block layout, calls, convention (this EAX->ESI) now equal; only register allocation differs (shared prompt tail: text EBX / button idx EDI, game EDI / EBX; strchr arg EAX vs EDX). src/frontend/online/eatos.cpp
0x000DAC70 | 0x25b | NONMATCHING    | 4        | C_vt_003AB4D0::Func_DAC70 (new). Frame (and esp,-16 / sub 8 / count slot [esp+0xc]), switch, this=ESI all match; float allocation differs (game t=XMM2, hoisted 0/0.5/1/2 in XMM4/5/3/6; ours t=XMM3, rotated loop)
0x000E1CA0 | 0x26e | NONMATCHING    | 3        | C_vt_003AB4D0::Func_E1CA0 (new, this+dt on stack, ret 8). Callee set-ups, sin, tables, convention match in shape; ours has 0x44 frame vs game 0x34 (game overlaps its CVec4/CVec2 temporaries), count reg and constant load order differ
0x000B0AC0 | 0x25d | not-attempted  | 1 draft  | draft saved in build/agent_p366_fron/b0ac0_draft.cpp (NOT in src). Integrating it into the TU harness collides: harness/frontend/online/C_vt_003ABF9C.*.cpp already define a stand-in COnlineScreen3ABF9C::Func_B0AC0 (LNK2005) that Slot0 0xB0A30 uses, and 7 callees need stand-ins (CLobbyClient::RequestRankTop/Range/Users real bodies from src/cg1/online/online_004.cpp, CBuddyClient::GetBuddyName/IsPending real bodies, strncpy nogl, Func_B1A70). Reverted to keep the TU linking.

Counts: matched 0 / attempted 3 / assigned 4. progress.py eatos 11/12, C_vt_003ABF9C 4/9, C_vt_003AB4D0 8/21 (all equal to before; no regression).

New matching rules / observations
- An uninitialised float used after a loop (`float t;` assigned only inside `for`) reproduces the game's `movss xmm2,[esp+N]` load from the loop-count's stack slot (0xDAC70): write the variable at function scope, uninitialised.
- A dead `CVec4 aligned; (void)aligned;` local at the top gives the game's `and esp,-16 / sub esp,8` frame for a function that only holds loops and calls (0xDAC70; the frame matched exactly).
- SetItemOn(item,false) expanded in the caller (0x90C50) = read Items()[i].type, skip type 0/6, SetItem(i, 0, g_fe_572104[type]) (XMM5 scale) written by hand; the out-of-line SetItemOn is not used there.
- CheckEmail partially inlined (0x90C50): one path tail-calls 0x90F00, the last path expands IsEmailValid + SetItemEnabled: write `CheckEmail(); return;` in the error arm and the expansion at the end (the else-order in layout then follows source order of positive nested ifs: strchr('.') { strchr('@') { valid-block; error-block } } missing-block).
- CFeFlashSprite::SetPhase (0xD7730) is expanded twice in 0xDAC70: a static __forceinline copy (FlashWave) inlines, calling SetPhase out of line (NONMATCHING, not inlined by the budget) does not.
- CVec4 has no 4-float constructor: a CVec4 temp is built member-wise (x,y,z,w stores), `a = b` gives movaps.

Split corrections: none.

Merge items (header additions only; existing declarations untouched except padding replaced by fields)
- include/frontend/online/screens_eatos.h: COnlineScreen3ABF3C: m_pad04 split to add `unsigned short m_phase` (+0xB8), `unsigned short *m_typed` (+0xD0), `char m_dd` (+0xDD), declared `void Func_90C50()`. Offsets unchanged (m_date still +0xBC, m_text +0xD4, m_state +0xDC).
- include/frontend/C_vt_003AB4D0.h: added Func_DAC70(), Func_E1CA0(float) (this on the stack, ret 8), accessors Spr(i) (+0x18C), Flash() (+0x1BC), SprParent() (+0x228), Flag8E8(), Clock() (+0x9B0), structs SPickList5 / SPickList2, externs g_fe_419B90, g_fe_41A360, g_fe_39F530 (declared non-const; const data in the game).
- include/frontend/online/screens_C_vt_003ABF9C.h: added `void Func_B1A70();` (this EBX).
- harness: harness/frontend/online/eatos.drv.cpp (SetItem XMM5 stand-in, g_fe_553F44, g_fe_572104, ONL_PROMPTTEXTS), new harness/frontend/online/eatos.f90c50.cpp (real UnicodeToUtf8/WStrNCpy), harness/frontend/widgets/C_vt_003AB4D0.drv.cpp (FE_ALLOC, g_race, g_feTexDict, SUiPanel::Init stand-in, tables, CallDAC70/CallE1CA0), new harness/frontend/widgets/C_vt_003AB4D0.e1ca0.cpp (FindVehicleIndex, FindTrackIndex, GetEventMember, g_vehicleIds raw storage).
- src/frontend/widgets/C_vt_003AB4D0.cpp and eatos.cpp include new headers (uilist.h, eventrequest.h, vehicledb.h, events.h, textbank.h, unicode.h, wstring.h): other harnesses that include these src files as callees may need g_fe_5715B0, g_fe_553F44, g_fe_572104 definitions (all are only referenced inside the new functions).

Proposed config/symbols.csv rows
0x00090C50,COnlineScreen3ABF3C::Func_90C50,function,custom(this=EAX),medium,p366_fron,typed e-mail check: UnicodeToUtf8 + WStrNCpy then length/'.'/'@' validation and prompts
0x000DAC70,C_vt_003AB4D0::Func_DAC70,function,custom(this=ESI),medium,p366_fron,blink waves of the entry sprites; cues sfx once when clock in 0.6-0.8
0x000E1CA0,C_vt_003AB4D0::Func_E1CA0,function,stdcall(this+dt on stack ret 8),medium,p366_fron,tints the list panel and points it at the current entry's point list
0x00419B90,g_fe_419B90,data,,medium,p366_fron,per-vehicle panel point lists: five dwords per entry {?,?,?,items,count}
0x0041A360,g_fe_41A360,data,,medium,p366_fron,per-event panel point lists: {items,count} (9/12/7 per region)
0x0039F530,g_fe_39F530,data,,low,p366_fron,per-track float scale (x0.2 for the panel f argument)
0x005715B0,g_fe_5715B0,data,,low,p366_fron,scale of the entry blink clock (g_fe_5715A8+8)

Context pack gaps
- Pack did not say 0xB0AC0 already has a stand-in defined in the TU's harness (b0e50/slot0 files) that makes a real definition collide; ctxpack should flag "target already stood in by harness file X".
- Pack listed the 0x90C50 callee CheckEmail (0x90F00) as callee, but the game inlines its body at the end of the function and tail-jumps to it elsewhere (partial inline): not visible from the call list.
- Pack lacked the g_widgetMgr+0xBAC item list structure (Items()[0].type); found via SetItemOn in the existing source.
- ctxpack marks Func_E1CA0's convention as "__stdcall free function": it is a member with this on the stack (CONV_STACK_THIS), dt second.
- tryfn prints diffs for every function of the TU, not only the requested one (long output).
