p480_mix report

va | size | status | attempts | note
0x000A4220 | 0x565 | NONMATCHING | 6 | OnlineArrowsDraw (cdecl, 4 stack args, ret caller-pop; convprobe agrees). Frame 0xF4 and call/instruction mix agree; game locals sit 0x10 higher (SOnlineIconCtx at +0x80, `one` +0x60, product +0x70) and CVec2 temporaries use different scratch slots. Tried: scalar vs operator forms, ctx CVec2/CVec4 assignment vs field/.v stores, SFeIconRect vs CFeSprite for out, product hoisted.
0x000C36F0 | 0x567 | NONMATCHING | 1 | C_vt_003AB518::Func_C36F0 (this=EAX, ret 4). Switch/jump table and states 1-3 agree. State 0: Func_C3D00 gets this in EAX in ours (game pushes it, stdcall stack); the sprite scroll loop is scalar in ours, via stack temporaries in the game (x via [esp+8], y via [esp+0xc]/[esp+0x14], clamp compared in memory), pointer in EDX and ESI as counter.
0x0017D1F0 | 0x596 | not-attempted | 0 | out of tool budget (about 70 calls)

New matching rules / observations
- A4220 is the 2-icon arrow draw callback; the game builds a local SOnlineIconCtx (size 0x34 padded to 0x40: colour, size, pivot, uv0, uv1, texture) and calls SetImage with pointers into it; out is an SFeIconRect (0x20), not a CFeSprite (frame size matched only with SFeIconRect).
- Func_C36F0 float argument arrives as int (dt bits); keep `int arg` so Slot0 0xC3550 stays MATCH (it does).

Files changed
- src/frontend/online/C_vt_003ABF34.cpp (includes, OnlineArrowsDraw appended at the end)
- include/frontend/online/screens_C_vt_003ABF34.h (added SOnlineTint, OnlineArrowsDraw declaration)
- harness/frontend/online/C_vt_003ABF34.drv.cpp (g_onlEsc2 size 4 -> 5, pin OnlineArrowsDraw in slot 4; defined g_46469C, g_feIconUVs[4], escape array g_onlEscIcon)
- src/frontend/widgets/C_vt_003AB518.cpp (Func_C36F0 real body, extern g_c518Clock, include C_vt_003AB5D8.h)
- harness/frontend/widgets/C_vt_003AB518.drv.cpp (removed the Func_C36F0 stand-in, #define FE_WIDGETMGR, defined g_c518Clock and escaped it)

Progress checks: C_vt_003AB518 4/9 matched (Slot0, IsDone, NextSprite, FeCentreNodes unchanged). C_vt_003ABF34 tryfn 24/44 matched, same as before the edit.

Split corrections: none. Note 0xC36F0 ends at 0xC3C57 (0x567 bytes), not 0x578; the batch size for 0x4220 is 0x565.

Merge items for header owners
- include/frontend/online/screens_C_vt_003ABF34.h: added SOnlineTint struct and OnlineArrowsDraw declaration (additions only).

Proposed symbols.csv rows
0x000A4220,OnlineArrowsDraw,function,cdecl,medium,p480_mix,row arrow-pair draw callback (two 9x11 icons; UV rects 2 and 3 of g_feIconUVs)
0x004D4234,g_c518Clock,data,,low,p480_mix,millisecond counter read by C_vt_003AB518::Func_C36F0 (inside g_race input block)

Context pack gaps
- Pack did not say that 0x4D4234 is unnamed (no decl); had to add one.
- No hint that a stand-in for Func_C36F0 existed in the driver (it listed no stand-in); found via grep.
- The harness needed FE_WIDGETMGR for g_widgetMgr (pack did not mention it).
