Batch p20_fe report

va | size | status | attempts | note
0x000CCF00 | 0xe8 | MATCH | 3 | PlaceLabel(index EDX, x, flag): y mem-add inside each branch; style=1 stored before m_5C=0
0x000CCFF0 | 0xae | MATCH | 2 (+24-permutation variants run) | PlaceIcon: locals declared uv1, uv0, pivot, pos
0x000CD0A0 | 0xe5 | MATCH | 2 | MoveBar(t): y = offset + this->0x50 folded in each branch
0x000CD2A0 | 0xb0 | MATCH | 3 (8-variant run) | Poll: CONV_STACK(player); `mode != 8` tail; !accept ? Select : Accept; field-- written as f = f - 1
0x00067A90 | 0xb0 | MATCH | 4 | C_vt_003AC12C::OnMessage; cases written 5, 3, 0

New matching rules
- `y = a*b + this->f` written separately per branch (`y = (float)i*40.0f + Raw<float>(0x50)`) gives `addss xmm,[mem]`; `y = ...; y += Raw<float>(0x50)` gives load-then-add (mem loaded to a second XMM).
- Stores of locals passed by pointer follow declaration order here, not stack-slot order: SetImage args matched with decl order uv1, uv0, pivot, pos (stack slots then come out uv0 -0xc, pos -0x14, uv1 -0x1c, pivot -0x24).
- Branch-assigned `style = 1; ... else style = 0` (explicit else) avoids a hoisted flag register; inside the branch put `style = 1` BEFORE the memory store.
- A byte `player` param that the original keeps on the stack and loads once into BL: CONV_STACK(player) (otherwise it arrives directly in EBX).
- `ushort f; f--` gives `dec word [mem]`; original `xor eax,eax; mov ax,..; dec eax; mov [..],ax` = `f = f - 1` (same for +1) with a `&& f != 0` compare.
- Stand-in for this=EDI with no args (CInput::ReleasePlayers 0x21920): copy CGameObjStartup::Shutdown's shape (local n, two calls, read ((int*)this)[k] + n after each). Writing through this or a counted local put this in ESI/stack.
- A __stdcall stand-in taking a pointer needs CONV_STACK(arg) or LTCG moves it to EAX.

Split corrections: none. (0xCCC90 and the large 0xCC080/0xCC440 functions of C_vt_003AB5A0 are still unassigned/undecompiled; the TU range 0xCBE40-0xCD350 holds SetPromptTexts 0xCBE40 too, not in this batch.) The harness extent of 0xcd2a0 was correct (0xb0).

Merge items (header owners)
- include/frontend/widgetmgr.h, class C_vt_003AB5A0: added PlaceLabel(int,float,bool) 0xCCF00, PlaceIcon(int,float) 0xCCFF0, MoveBar(float) 0xCD0A0 (placeholder names). Already applied (add-only).
- Candidates for shared headers: `void __stdcall Func_77DC0(CScreenMgr *)` (0x77DC0, screens_011, this on stack, ret 4, only caller 0x67B2C) and `void Func_67B40(int c)` (0x67B40, EAX) are declared locally in src/frontend/flow/C_vt_003AC12C.cpp.
- CRaceObj has no field for g_race+0x2D09C (bool, read by the flow state at 0x67AD6); accessed via cast. CScreenMgr bytes at +4 (dword) and +8..+0xC (bytes) are unnamed screen-state fields of m_s0000.
- Data globals defined in src/frontend/widgets/C_vt_003AB5A0.cpp: g_promptPadX/Y (0x4077D0/D4, 4.0), g_promptIconW/H (0x4077D8/DC, 42/32; (CVec2*)&g_promptIconW is passed to SetImage). g_promptIconTex[] (0x4645EC) is extern (defined in the driver). Statics: kPromptScale 0.6 (0x570CC4), kBarEdge 640 (0x570C84), kBarSlide = kPromptScale*40+g_promptPadX (0x570C8C); 0x570C88 (2.5) belongs to the TU but is used by 0xCC440.

Files created
- src/frontend/widgets/C_vt_003AB5A0.cpp, harness/frontend/widgets/C_vt_003AB5A0.{drv,input}.cpp
- src/frontend/flow/C_vt_003AC12C.cpp, harness/frontend/flow/C_vt_003AC12C.{drv,state,input}.cpp (state = flow_013.state.cpp include; input = game_006+game_002 + ReleasePlayers stand-in)
- progress.py: C_vt_003AB5A0 4/4, C_vt_003AC12C 1/1, widgets_003 1/1 (no regression).

Proposed config/symbols.csv rows
0x000CCF00,C_vt_003AB5A0::PlaceLabel,function,thiscall,medium,p20_fe,row label font text (this ECX; index EDX; x and flag on the stack; ret 8)
0x000CCFF0,C_vt_003AB5A0::PlaceIcon,function,thiscall,medium,p20_fe,row icon via CFeSprite::SetImage (this ECX; index EAX; x on stack; ret 4)
0x000CD0A0,C_vt_003AB5A0::MoveBar,function,thiscall,medium,p20_fe,highlight bar slide via SetupBar (this EAX; t on stack; ret 4)
0x000CD2A0,C_vt_003AB5A0::Poll,function,thiscall,high,p20_fe,cursor poll (this EDI; player and accept on stack; ret 8)
0x00067A90,C_vt_003AC12C::OnMessage,function,thiscall,high,p20_fe,flow state slot 0 (this ECX; ret 0x10)
0x004077D0,g_promptPadX,data,,medium,p20_fe,float 4.0 (+4 g_promptPadY)
0x004077D8,g_promptIconW,data,,medium,p20_fe,float 42.0 (CVec2 {42,32} with g_promptIconH at 0x4077DC)
0x004645EC,g_promptIconTex,data,,medium,p20_fe,CTexture* per prompt row
0x00570C84,kBarEdge,data,,medium,p20_fe,static float 640 of C_vt_003AB5A0.cpp (dynamic init)
0x00570C8C,kBarSlide,data,,medium,p20_fe,static float 0.6*40+4 of C_vt_003AB5A0.cpp (dynamic init)
0x004D423C,g_race_2D09C,data,,low,p20_fe,bool inside g_race (g_race+0x2D09C) read by flow state 0x67A90

Context pack gaps
- The ctxpack gave no value for TU-local statics (0x570C84/0x570C8C) or .data floats (0x4077D0..); I had to scan the .CRT$XCU initialisers (xbedata --xcu 9900 100 + xbedis on each) to find 0x570C8C = 0.6*40+4.
- 0x77DC0 callee was reported as "ECX read at 77dc6" but that is a dead alignment `push ecx`; the real argument is the stack `this` (caller pushes g_screenMgr). ctxpack could flag "first read is push ecx".
- Pack did not mention that game_006.cpp/game_002.cpp need stubs (flow_005.input.cpp has them) and that profile_003.cpp cannot be included (10 more unresolved externals).
- The pack said CInput callee g_input (0x4ae20c) has "no decl"; in src it is g_race.input.
