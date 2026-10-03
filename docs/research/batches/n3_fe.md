Report n3_fe (Sonnet) -- TUs C_vt_003AC130 (2/2 matched) and C_vt_003AC170 (7/9 matched in this batch)

va | size | status | attempts | note
0x0006F0C0 | 0x20 | MATCH | 3 | FlowState130_PromptResult (stdcall, result=EAX, state on stack). Identical twin written as PromptResult2 (the game has two call sites, ICF folds them)
0x0006EEE0 | 0x90 | MATCH | 4 | C_vt_003AC130::OnMessage (needs W4A aligned stand-ins for 0xA6EE0 and 0x6EF70)
0x0006E0C0 | 0xc2 | MATCH | 5 | FlowState170_Mode0 (jump-table; case order 0x14,0x15,1,3; if(m_80){..}else{..}; copy loop with the source as induction variable)
0x0006E1B0 | 0x67 | MATCH | 2 | FlowState170_Mode1 (needs aligned stand-in for 0x95F10 with `this` used before the W4A call)
0x0006E340 | 0x28 | MATCH | 3 | FlowState170_Mode3 (switch with case 3 body written twice)
0x0006E370 | 0x67 | NONMATCHING | 8 | block order: game puts the case-3 body right after the dispatch and compares [g_xnetLink+0x18] from memory each time
0x0006E3E0 | 0x21 | MATCH | 2 | FlowState170_Mode5 (case 1 and case 3 each with its own SetState call)
0x0006E410 | 0x66 | NONMATCHING | 9 | only prologue: game pushes EDI before the result test, we shrink-wrap it
0x0006E480 | 0x39 | MATCH | 1 | FlowState170_Mode7
0x0006E680 | 0x42 | MATCH | 3 | FlowState170_ShowLobbyError (m_aborted store written before the ErrorTextId call)
0x0006E6D0 | 0x58 | MATCH | 2 | FlowState170_ShowEventPrompt (two full Show calls, if/else)
Counts: 9 matched / 11 attempted / 11 assigned.

New files: src/frontend/flow/C_vt_003AC130.cpp, C_vt_003AC170.cpp; harness/frontend/flow/C_vt_003AC130.drv.cpp, C_vt_003AC170.drv.cpp.
Helpers are free functions (not class members) with a local view struct (SFlowState130/170 : CState) for the state fields, so no class change was needed in menuflow.h.

New matching rules
- A linker-folded pair of identical functions (two call sites to one address, bodies identical) must be written as two distinct functions with identical bodies in the source; otherwise the compiler tail-merges the two call blocks inside the caller (0x6EEE0: call 0x6F0C0 twice).
- Two case labels with identical bodies (Mode5, Mode3): write each case with its own body (case 1 and case 3 each calling SetState) instead of stacking labels; the stacked form shrink-wraps `push edi`, the separate form pushes edi before the dispatch like the game.
- `if (b==1) x=m88; if (x==3)` pattern (dec eax / je / sub eax,2 / jmp / cmp mem,3) = `switch(b){case 1: if(m88==3){BODY} break; case 3: BODY; break;}` with BODY duplicated.
- Stand-in recipe for a callee taking messageId in EBX with `this` and one param on the stack: two extra locals each used 3x after calls (they take ESI/EDI), messageId used 2x after calls with a clean first use (store to sink before the first clobber) -> EBX.
- A callee stand-in that must take `this` in EAX: store (int)this to a sink BEFORE W4A_NEEDS_ALIGNED(); otherwise `this` lands in ECX.
- Calling a callee that pops a bool arg loaded from memory: declare the stand-in parameter `bool` (gives `xor edx,edx; mov dl,[m]; push edx`); `int` + (unsigned char) cast gives movzx.
- Declaration order of two locals can swap `mov eax,imm` and `lea edx,[esi+N]` in a pointer-difference copy loop (declare the source pointer first).
- Alignment frame (`push ecx` dead slot in a helper) came from the 0xA52F0 and 0x95F10 stand-ins carrying W4A_NEEDS_ALIGNED(); Show/FC9F0/SetState/B3020/A4900 do not.

Split corrections: none. NOTE: 0x6E220 (sub-state 2 handler, size 0x120) and 0x6E4C0 (OnMessage, slot 0) and 0x6EF70 (sub-state 0 handler of AC130, size 0x150) are in these TUs but not in this batch; the driver defines empty/stand-in bodies for them.

Merge items (all additions)
- include/frontend/online/screens_online_004.h: added `void Open();  // 0xA6EE0 (this EAX)` to COnlineScreen3ABDF4.
- include/frontend/online/screens_C_vt_003ABE34.h: added `void Activate();  // 0xB3020 (this ESI)` to COnlineScreen3ABE34.
- Header owner: C_vt_003AC130 / C_vt_003AC170 in menuflow.h could replace m_data with the fields in SFlowState130 (m_mode at +0x18) and SFlowState170 (see src/frontend/flow/C_vt_003AC170.cpp: m_name +0x18, m_4A, m_7C, m_80, m_82, m_88).
- include/frontend/online/screens_C_vt_003AC08C.h: Activate(int,int,bool) for 0xA4900 looks wrong: the call at 0x6E464 passes this + 2 stack args (ret 0xC). I used a local free __stdcall OnlineListOpen(screen, a, b) stand-in.
- g_seriesTable+0x12F (0x463D4B, a byte), g_race+0x2E1D8 (0x4D5378) and g_netSession+0x30DCB (0x5A374B) are accessed through raw byte offsets in the source (no named fields yet).

Proposed symbols.csv rows (confidence low; names are roles)
0x0006F0C0,FlowState130_PromptResult,func,stdcall_eax_stackthis,medium,n3_fe,C_vt_003AC130 result handler modes 1/2 (ICF-folded twin)
0x0006EEE0,C_vt_003AC130::OnMessage,func,thiscall,high,n3_fe,online lobby menu flow state
0x0006E0C0,FlowState170_Mode0,func,custom_eax_ecx,medium,n3_fe,sign-in flow sub-state 0
0x0006E1B0,FlowState170_Mode1,func,custom_eax_stackthis,medium,n3_fe,sub-state 1
0x0006E340,FlowState170_Mode3,func,custom_eax_ecx,medium,n3_fe,sub-state 3
0x0006E370,FlowState170_Mode4,func,custom_eax,medium,n3_fe,sub-state 4 (NONMATCHING)
0x0006E3E0,FlowState170_Mode5,func,custom_eax,medium,n3_fe,sub-state 5
0x0006E410,FlowState170_Mode6,func,custom_eax_ecx,medium,n3_fe,sub-state 6 (NONMATCHING)
0x0006E480,FlowState170_Mode7,func,custom_eax,medium,n3_fe,sub-state 7
0x0006E680,FlowState170_ShowLobbyError,func,custom_eax,medium,n3_fe,sets m_88=7 shows lobby error
0x0006E6D0,FlowState170_ShowEventPrompt,func,custom_eax,medium,n3_fe,sets m_88=6 shows event prompt

Context pack issues
- Size of 0x6E0C0 is 0xc2 in the pack, 0xed in the task (jump table data counted); the harness matched with 0xc2 extent.
- Pack's convention for 0xA4900 ("Activate(int,int,bool)" decl) contradicts the call site; the pack should flag decls whose stack-arg count differs from the probed convention.
- The pack does not list non-batch functions in the same TU that the batch functions call (0x6EF70) with their disassembly; had to read it separately.
- Caller list showed only direct calls; the helper callers live in 0x6E4C0 (jump table at 0x6E660), which no pack covers.
