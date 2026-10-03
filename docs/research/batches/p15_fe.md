REPORT p15_fe  (11 MATCH / 12 attempted / 12 assigned)

va | size | status | attempts | note
0x0006F760 | 0x3d | MATCH | 1 | FlowState108_6F760(result): SetState(5B0,0) unless 0x24 -> SetState(6F8,1)
0x0006EBA0 | 0x47 | MATCH | 3 | FlowState164_6EBA0 (__stdcall result=EAX, state stack); needs the aligned-callers recipe below
0x000E2D30 | 0x49 | MATCH | 3 | C_vt_003AB588::Init; the Register() inline did NOT match, open-code (short)g_feNextLayer / += 2 / list link, do-while loop on Raw<char>(0x58)
0x0006EE90 | 0x50 | MATCH | 2 | FlowState17C_ShowEventPrompt(state=EAX) (like AC170's, compares 4,3,5 only)
0x0006EC60 | 0x53 | MATCH | 3 | FlowState17C_6EC60 (__stdcall); case order 0x14,3,1 gives the original block order; alignment recipe needed
0x0006F700 | 0x5a | MATCH | 6 | FlowState108_6F700 (result=EAX, state=ESI); switch cases written 0x2c,0x24,3
0x0006F620 | 0x67 | MATCH | 1 | same shape as 6F700 (m_pick 5, case 3 opens COnlineScreen6E20 0xB4650 with the CgsID at 0x565D58)
0x0006F690 | 0x67 | MATCH | 1 | same shape (m_pick 6, case 3 = COnlineScreen3AC084::Activate(CgsID 0x565D60) on g_screenMgr.m_s9500)
0x0006EA50 | 0x6c | MATCH | 4 | FlowState164_6EA50; case 1 stores the value read from 0x561104 to g_menuFlow+0x6AC AND passes it as SetState's arg (EDI)
0x0006ED80 | 0x74 | MATCH | 4 | FlowState17C_6ED80; see volatile-read rule
0x0006F470 | 0x81 | MATCH | 2 | FlowState108_6F470 (state=EAX, result=ECX); switch{0x24,3} then default code inline
0x0006F500 | 0x85 | NONMATCHING | 8 | only the pos-1 computation/branch order: the game does movzx edx,[0x5601b4]; dec edx BEFORE loading+pushing the CgsID (push ecx; push eax) and jumps (je) between `push 5`/`push 6`; ours branches before the loads. tried: if/else, switch(pos){case 1}, ternary arg (x2), int mode local, if(pos==1) first, switch(result) layout. Everything else (prologue, layout, calls) matches.

progress.py: C_vt_003AC108 5/6, C_vt_003AC164 2/2, C_vt_003AC17C 3/3, C_vt_003AB588 1/1.

NEW MATCHING RULES
1. (BIG) A flow handler whose original pushes EDI (or ESI/EBX) at the TOP although only one path uses it, and/or has a dead `push ecx`, is in ALIGNMENT MODE; our build instead shrink-wraps the push into the using block ("push edi" right before the SetState block, plain `ret` elsewhere). This is why AC170 0x6E410 was NONMATCHING "only the prologue". Fix = reproduce alignment mode in the driver: (a) every stand-in the handler calls that is aligned in the game starts with W4A_NEEDS_ALIGNED() (harness/frontend/flow/w4a_align.h) placed AFTER its parameter's first use (before it, the param moves out of EAX: Show's prompt went EAX -> ECX); (b) add TWO noinline ExtraCallerA/B helpers in the driver that call each such stand-in (or the handler's callee, e.g. ShowEventPrompt) and call them from HarnessEntry (cases 2,3). With only one caller the stand-in keeps its own `and esp` and the caller stays unaligned. Do NOT put W4A in HarnessEntry itself: that changed SetState's convention (arg went to the stack, `push 1`). With this, 0x6F700/0x6F620/0x6F690/0x6F470 (frameless, no push ecx) all matched with no source change. Likely applies to AC170 0x6E410 and any other "NONMATCHING prologue pushes EDI before the test".
2. `x==4||x==3||x==5` compiled to ONE register load; the game does `cmp dword [mem],imm` per test. Reading through `volatile int *k = &g_xnetLink.m_18; if (*k==4||*k==3||*k==5)` reproduces it (0x6ED80). Probably the cause of AC170 0x6E370 Mode4's NONMATCHING ("memory compare per test"): earlier attempt used volatile on the global; try the local volatile pointer inside the case block.
3. SetState(id, arg) where the game passes a loaded value as the arg: `int v = *p; store = v; SetState(id, v)` gives `mov edi,[p] ... mov [..],edi ... call` (0x6EA50).
4. switch layout: case blocks sit in the source order of the case labels, the compare chain is ascending; default code goes directly after the compare chain, before the case blocks (0x6F470: switch(result){case 0x24:..return; case 3:..return;} then the default code).
5. Widget Init: open-code Register as (short)g_feNextLayer; g_feNextLayer += N; link; the Register() inline gave a second load of the layer counter (0xE2D30).

SPLIT CORRECTIONS: none found.

MERGE ITEMS (header owners)
- include/frontend/widgetmgr.h: ADDED `void Init();  // 0xE2D30` to class C_vt_003AB588 (after Func_E3980).
- NEW header include/frontend/flow_p15.h: COnlineScreenSelection (g_screenMgr+0xC9C0 view: m_04, m_08, m_10, Func_B2520), COnlineScreen6E20 (Open(CgsID), 0xB4650), OnlineListOpenOn 0xADFE0, OnlineSettingsOpen 0xB0460, OnlineFriendsActivate 0xAB850. Owners of screenmgr.h / onlinescreens.h may fold these into the real screen classes (g_screenMgr.m_sC9C0 is C_vt_003ABE84, m_s6E20 is C_vt_003AC084 per screenmgr.h although 0xB4650 is a different class' member; m_s6E40 C_vt_003ABF9C, m_sBDA0 C_vt_003AC094, m_sD020 C_vt_003AC0F0).
- New files: src/frontend/flow/C_vt_003AC108.cpp, C_vt_003AC164.cpp, C_vt_003AC17C.cpp, src/frontend/widgets/C_vt_003AB588.cpp; harness/frontend/flow/C_vt_003AC108.drv.cpp, C_vt_003AC164.drv.cpp, C_vt_003AC17C.drv.cpp, harness/frontend/widgets/C_vt_003AB588.drv.cpp. The flow drivers define their own C_vt_003AC1xx::OnMessage stub (menuflow.drv.cpp does too; they are separate harness cases).

PROPOSED config/symbols.csv ROWS
0x0006F760,FlowState108_6F760,func,eax=result,likely,p15_fe,C_vt_003AC108 result handler (sets state 5B0 / 6F8)
0x0006F700,FlowState108_6F700,func,eax=result esi=state,likely,p15_fe,C_vt_003AC108 handler (m_pick 4)
0x0006F620,FlowState108_6F620,func,eax=result esi=state,likely,p15_fe,C_vt_003AC108 handler (m_pick 5; case 3 opens 0xB4650)
0x0006F690,FlowState108_6F690,func,eax=result esi=state,likely,p15_fe,C_vt_003AC108 handler (m_pick 6; case 3 = AC084::Activate)
0x0006F470,FlowState108_6F470,func,eax=state ecx=result,likely,p15_fe,C_vt_003AC108 handler
0x0006F500,FlowState108_6F500,func,eax=result ecx=state,likely,p15_fe,C_vt_003AC108 handler (NONMATCHING branch order)
0x0006EBA0,FlowState164_6EBA0,func,eax=result state=stack ret 4,likely,p15_fe,C_vt_003AC164 handler: opens g_screenMgr+0xD020
0x0006EA50,FlowState164_6EA50,func,eax=result state=stack ret 4,likely,p15_fe,C_vt_003AC164 handler: state 928 / ABDFC activate
0x0006EE90,FlowState17C_ShowEventPrompt,func,eax=state,likely,p15_fe,C_vt_003AC17C sub-state 2 prompt (also called from 0x6ECC0)
0x0006EC60,FlowState17C_6EC60,func,eax=result state=stack ret 4,likely,p15_fe,C_vt_003AC17C handler
0x0006ED80,FlowState17C_6ED80,func,eax=result,likely,p15_fe,C_vt_003AC17C handler: leaves + CXNetLink::Disconnect (tail jmp)
0x000ADFE0,OnlineListOpenOn,func,stdcall (list settings) ret 8,likely,p15_fe,online list screen open on g_screenMgr+0xBDA0
0x000B4650,COnlineScreen6E20::Open,func,this=eax vehicle=stack ret 8,likely,p15_fe,sibling of AC084::Activate; this = g_screenMgr+0x6E20
0x000B0460,OnlineSettingsOpen,func,stdcall (screen mode vehicle) ret 0x10,likely,p15_fe,settings screen g_screenMgr+0x6E40 open (mode 5/6)
0x000B2520,COnlineScreenSelection::Func_B2520,func,this=esi,likely,p15_fe,g_screenMgr+0xC9C0 no-arg call
0x000AB850,OnlineFriendsActivate,func,this=eax,likely,p15_fe,activation of g_screenMgr+0xD020 (C_vt_003AC0F0); uses an ebp frame
(0xE2D30 is already in the file.)

CTXPACK GAPS / CORRECTIONS
- The pack gave no hint that a top-of-function `push edi` without push ecx is alignment mode; a note on functions with partial EDI use would have saved most attempts.
- Callee screens by address (0x5601B0, 0x5601D0, 0x565D50, 0x565130, 0x5663B0, 0x55DF50, 0x56014C, 0x561104) printed as `?`: I derived g_screenMgr member names by subtracting 0x559390. ctxpack could print `g_screenMgr+0x..` / member names for .data addresses inside g_screenMgr.
- 0xB4650 is listed as TU online_002 with "no decl"; it is the member twin of COnlineScreen3AC084::Activate (this=EAX, CgsID on stack).
- 0x6EE90's second caller (0x6ECC0, not in this batch) is what makes the 2-caller alignment recipe work.
