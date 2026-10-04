p47_hot report

va | size | status | attempts | note
0x00153310 | 0x80 | MATCH | 3 | CMusicPlayer::Stop (this=EBX). Defined in src/audio/audio_020.cpp via CMusicPlayerImpl fields; stand-ins: removed the old Stop stand-in, added CMusicPlayerImpl::Func_1530D0 (0x1530D0, this=EAX); CMusicStream::Stop stand-in now takes this in ESI (two uses after an opaque call).
0x001C19A0 | 0xb6 | MATCH | 1 | CFeSprite::SetImage. Body moved from harness/frontend/widgets/fe_setimage.h into src/cg1/render2d/render2d_005.cpp; the render2d_005 driver no longer includes fe_setimage.h (other drivers still do, as a stand-in).
0x0012B280 | 0xeb | NONMATCHING | 8 | CPartEffects::FlashPart: only difference is `this` arriving in ECX then copied to ESI (push esi/pop esi/pop ecx) where the game receives it directly in ESI. Body, switch, loop and all call set-ups match. The batch said 0x108 bytes; the code ends at 0x12B36B (0xEB), the rest is the jump table.
0x000B4650 | 0x120 | MATCH | 4 | COnlineScreen6E20::Open. Needed return type bool (mov al,1 inside the callee): flow_p15.h Open changed void -> bool, and the stand-in in harness/frontend/flow/C_vt_003AC108.drv.cpp updated (that TU still 10/10).
0x000ED140 | 0x131 | NONMATCHING | 6 | C_vt_003AB4A8::Func_ED140 (also vtable slot 1 Release). Everything matches except the second loop start index: the game does `not cl; movzx edi,cl; shr edi,4; and edi,1` with the count already in ECX and compares ecx; ours folds to shr ecx,4; and ecx,1 and compares to memory.
0x0006AAC0 | 0x12f | NONMATCHING | 5 | CFlowState3AC150::Enter0: the m_20/m_24 zero stores use ECX (xor ecx,ecx before push esi) and EBX is cleared later; ours shares one zero in EBX and clears it first. Rest looks the same (not compared past the shift). The batch said 0x148 bytes; code ends at 0x6ABEF.

Summary: 3 MATCH, 3 NONMATCHING of 6 assigned/attempted.

New matching rules
- A virtual function that is also called directly (0xED140 = Release slot 1 + Func_ED140): to keep this=ECX in the harness, address-take it with PIN_METHOD in the driver (the stub Release in the driver does not do it).
- A bool-returning callee whose caller sets AL itself: still check the callee for `mov al,1` before `ret` (0xB4650 was declared void).
- For a function whose only harness caller can be inlined (single call site in the driver), call it twice or the symbol vanishes ("symbol not found"); and the // FUNCTION annotation may use just the `?Open@COnlineScreen6E20@@` prefix.
- `0.0f < x` and `x > 0.0f` both give `movss xmm0,x; comiss xmm0,[const]` for a stack float; the game's `xorps xmm0,xmm0; comiss xmm0,[x]; jae` is `if (x <= 0.0f) return;` as an early return (0x12B280).
- A callee-saved `this` that arrives in ECX and is copied to ESI even though it is used after every call: unsolved for 0x12B280 (tried inline casts vs local, member reloads, CONV_STACK on part).

Split corrections
- 0x12B280: ends at 0x12B36B (size 0xEB) and the jump table 0x12B36C..0x12B387 follows; batch size 0x108 included table + padding.
- 0x6AAC0: ends at 0x6ABEF (size 0x12F); jump table 0x6ABF0..0x6AC07 follows.
- src/online/online_002.cpp (0xB4650-0xB4770) and its driver harness/online/online_002.drv.cpp created (tu_split row 276).

Merge items for header owners
- include/frontend/flow_p15.h: COnlineScreen6E20::Open changed from void to bool (signature change; stand-in in harness/frontend/flow/C_vt_003AC108.drv.cpp updated to return true).
- include/audio/musicplayerdata.h: added CMusicPlayerImpl::Func_1530D0 (0x1530D0, this=EAX). Also CMusicPlayer::Stop is defined through casts to CMusicPlayerImpl: fold the two classes.
- include/physics/partfx.h: added CPartFx::Func_129D00(int type, float duration, float intensity) (this=EAX, intensity in XMM1, ret 8) and CPartFx::Func_12A210(float intensity, float duration, int flag) (this=EAX, ret 0xC).
- include/frontend/C_vt_003AB4A8 (widgetmgr.h): Func_ED140 and Release are one function (0xED140); Release stubs in harness/frontend/{widgets/widgets_007,widgets/widgets_009}.drv.cpp and online_standins.h, and Func_ED140 stubs in online drivers, can become one definition. src now defines Func_ED140 only; Release is still a driver stub.
- include/frontend/C_vt_003AC150.h: CFlowModeView lacks a named byte at +0x72 (m_flag72); Enter0 reads it through a char* cast.
- include/frontend/widgetmgr.h CFeWidget: Release of widgets_007 etc. unchanged.

Proposed symbols.csv rows (only addresses not already in the file; check before merging)
0x001530D0,CMusicPlayer::Func_1530D0,function,custom(eax=this),low,p47_hot,stream state machine advance called by Stop
0x00129D00,CPartFx::Func_129D00,function,custom(eax=this;xmm1=intensity;ret 8),low,p47_hot,called by FlashPart for part types 0/1
0x0012A210,CPartFx::Func_12A210,function,custom(eax=this;ret 0xc),low,p47_hot,called by FlashPart for part type 4
0x0012B280,CPartEffects::FlashPart,function,custom(esi=this;eax=car;ret 0xc),medium,p47_hot,NONMATCHING this in ECX
0x000B4650,COnlineScreen6E20::Open,function,custom(eax=this;ret 8),high,p47_hot,MATCH
0x001C19A0,CFeSprite::SetImage,function,custom(ecx=size;edi=pivot;edx=uv1;ret 0x18),high,p47_hot,MATCH
0x000ED140,C_vt_003AB4A8::Func_ED140,function,thiscall,high,p47_hot,also Release slot 1
0x0006AAC0,CFlowState3AC150::Enter0,function,custom(edi=this),medium,p47_hot,NONMATCHING

Context pack gaps
- online_002 (src/online/): the pack gave the wrong stand-in dir hints; the include paths for the new driver are ../frontend/fe_standins.h and ../frontend/online/online_standins.h (relative to harness/online/); ctxpack could say so for TUs without a driver, and suggest the nearest sibling driver (online_001.drv.cpp).
- 0x1530D0 callee "same TU, not yet decompiled" had no declaration suggestion; I had to pick a class (CMusicPlayerImpl). 
- The pack for 0xED140 flagged "virtual: slot 1" but not that the driver needs PIN_METHOD on the non-virtual alias.
- 0xB4650: the pack's `already declared` void return was wrong (callee sets AL=1); a "returns al/eax set in callee" hint from the disassembly would help.
- The pack listed FindTrackIndex/g_trackVariantNameIds callee inline helper GetTrackVariantNameId (include/camera/tracktables.h) only as a callee; it was useful but had to be grepped.
