Batch p44_hot report

va | size | status | attempts | note
0x000C9240 | 0x12b | NONMATCHING | 8 | C_vt_003AB490::SetText. Convention, frame, callee set-up, Alloc, tail all match. Differs: (1) store order inside the two rect-reset groups (game: pos stores first / parent store first; mine: xmm0 stores first, xmm1 zero stores last, whatever the source order); (2) game returns bool (mov al,1), shared decl is void (7 harness stand-ins). Release 0xC97F0 still MATCH.
0x000CDDD0 | 0x1a2 | NONMATCHING | 6 | C_vt_003AB5A8::Func_CDDD0. Whole show path and prologue match. Only the hide path on screen phase 5 differs: game tests a|b from eax/ecx (a loaded first) and copies to esi/ebx only on the taken path; mine loads b,a straight into ebx/esi. TU 7/8 (the 7 previously matching still match).
0x000D3AF0 | 0x1b9 | NONMATCHING | 5 | C_vt_003AB4A0::Refresh. Everything matches except the final `mov al,1` (game returns bool, decl is void). Release 0xD3E40 still MATCH.

Counts: 0 MATCH / 3 attempted / 3 assigned. Refresh and CDDD0 are one-line and one-block near misses (permuter candidates).

New matching rules
- Inlined CFeNode::AddChild (0x1C1530) followed by a second identical "reset rect" group on the same node: the compiler only keeps both store groups if the second group is done through `m_18->` via a helper taking the sprite pointer (static __forceinline FeResetRect(CFeSpriteDef*)), not via the local node pointer (which lets it delete/sink the first group). Writing each field as m_18->x reloads m_18 per store (wrong); the forceinline helper reproduces "one ecx for the group, reload between groups".
- Per-call CVec2 locals for SetupPanel: the game's stack slots (size -8, pivot -0x10, anchor -0x18, then size2 -0x18, pivot2 -0x10, anchor2 -8) come from TWO scopes, each declaring its own pivot (size, pivot, anchor in the first; size2, pivot2, anchor2 in the second). One shared pivot gives wrong slots and wrong XMM numbering; the scoped form fixed both (0xD3AF0).
- Leaf copy stand-in (dst=EAX, src=ECX): touch dst first in the stand-in body or the compiler assigns dst=ECX.
- bool-returning widget methods declared void (SetText 0xC9240, Refresh 0xD3AF0) leave exactly one `mov al,1` diff; fixing needs the header return type and the 7 stand-ins each changed together.

Split corrections: none.

Merge items for header owners
- include/frontend/widgetmgr.h: C_vt_003AB490::SetText (0xC9240) and C_vt_003AB4A0::Refresh (0xD3AF0) return bool in the original (mov al,1). Change `void` to `bool` together with the stand-ins (SetText: harness/frontend/online/online_standins.h:64, screens/C_vt_003AC03C.drv.cpp:48, screens_006.drv.cpp:19, screens_009.drv.cpp:39, screens_010.activate.cpp:37, screens_021.drv.cpp:80, screen_standins.h:160; Refresh: online_standins.h:96, C_vt_003AC03C.drv.cpp:70, screens_006.drv.cpp:44, screens_009.drv.cpp:60, screens_010.activate.cpp:47, screens_021.drv.cpp:91, screen_standins.h:172). Not done here (other agents' files).
- include/frontend/C_vt_003AB5A8.h: ADDED `void Func_CDAD0(int arg);` (0xCDAD0, this=EBX, arg on the stack, ret 4, realign16).
- Float globals defined by hand in the TU files (datadefs block not touched): C_vt_003AB490.cpp g_fe_570710 g_fe_5707f4 g_fe_570774; C_vt_003AB4A0.cpp g_fe_5712dc g_fe_5712a0 g_fe_571268 g_fe_571288 g_fe_5712c4. datadefs.py regeneration should absorb them (they are TU-owned data).
- Not-yet-decompiled callees given local declarations in src (rename when decompiled): FeTitleSetStyle (0xC8F10, __stdcall(w, style), ebp8 frame), FeTitleLayoutText (0xC9370, this=ESI, text on stack, ret 4, ebp8 frame) in C_vt_003AB490.cpp; FeSpriteFunc_1C4A60 (0x1C4A60, sprite=ESI, caller-pop) in C_vt_003AB5A8.cpp; FeCopySprite (0xD3CB0, dst=EAX, src=ECX, leaf) in C_vt_003AB4A0.cpp. Their harness stand-ins are in the three drv files.
- Uses CFeWidget::Raw<T>(offset) for C_vt_003AB5A8 +0x35C, +0x1FA1, +0x3210..+0x3218 and C_vt_003AB5D0 +0x10..+0x18 (names unknown; 0x35C is a draw callback = DrawFeIcon, 0x1FA1 a bool, 0x3210/14/18 the saved prompt hint triple).

Proposed config/symbols.csv rows (only if not already present)
0x000C8F10,FeTitleSetStyle,func,stdcall(widget;style) ret 8,low,p44_hot,C_vt_003AB490 style setup; called first by SetText 0xC9240; ebp8 frame
0x000C9370,FeTitleLayoutText,func,this=esi text on stack ret 4,low,p44_hot,C_vt_003AB490 text layout; called last by SetText 0xC9240; ebp8 frame
0x000CDAD0,C_vt_003AB5A8::Func_CDAD0,func,this=ebx arg on stack ret 4,medium,p44_hot,Init of the music-player panel (allocs m_48/m_4C); realign16
0x001C4A60,FeSpriteFunc_1C4A60,func,sprite=esi caller-pop,low,p44_hot,called by Func_CDDD0 with m_4C; ebp8 frame
0x000D3CB0,FeCopySprite,func,dst=eax src=ecx caller-pop,medium,p44_hot,copies a CFeSpriteDef (leaf; mov dwords + movaps); used by Refresh 0xD3AF0
0x00570710,g_fe_570710,data,float,low,p44_hot,C_vt_003AB490 title pos x (runtime-initialised)
0x005707F4,g_fe_5707f4,data,float,low,p44_hot,C_vt_003AB490 title size x
0x00570774,g_fe_570774,data,float,low,p44_hot,C_vt_003AB490 title size y
0x005712DC,g_fe_5712dc,data,float,low,p44_hot,C_vt_003AB4A0 root y offset when g_feScreenPhase==0
0x005712A0,g_fe_5712a0,data,float,low,p44_hot,C_vt_003AB4A0 panel size y
0x00571268,g_fe_571268,data,float,low,p44_hot,C_vt_003AB4A0 panel size x
0x00571288,g_fe_571288,data,float,low,p44_hot,C_vt_003AB4A0 first panel anchor y
0x005712C4,g_fe_5712c4,data,float,low,p44_hot,C_vt_003AB4A0 second panel anchor y

Context pack gaps
- Pack said 0x55CBA0 had no name: it is g_screenMgr.m_s3810 (found via grep of screenmgr.h/lobbyflow.h); ctxpack could resolve .data addresses inside g_screenMgr/g_widgetMgr by offset.
- 0x550CB0..0x550CC8 resolved to g_widgetMgr.m_w0D80 (good); its +0x10..+0x18 fields are private m_data, no names.
- Pack did not say that 0x1C1530 CFeNode::AddChild is what the inlined node-alloc sequence at g_feTextureId+0x40 is; found by reading render2d_005.cpp.
- Pack said 0xFA780 SetupPanel "can be included", but net_002.cpp needs a driver's worth of globals (g_feWhite, DrawFePanel); I copied its real body into the harness instead.
- The pack's TU info "1 annotated (1 matching)" hid that Release of each TU is the only matched fn; fine.
