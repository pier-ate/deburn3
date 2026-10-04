p49_hot report (batch budget of ~70 tool calls reached; 4 of 7 functions attempted, 1 MATCH)

va | size | status | attempts | note
0x0006AF90 | 0xF3 (pack: 0x178 listed) | MATCH | 2 | CFlowState3AC150::OnButton (button=EAX, this=ECX). Inner switch order in the source = memory order (case 4 Enter0 before case 3 AdvanceMode).
0x0006A7C0 | 0x108? | NONMATCHING | 4 | CFlowState3AC150::OnMessage. Case order (3,2,5,4), this=EDI/EBX hand-off, all calls match; only the m_20/m_24 zero-register / loop-counter sharing differs (see Enter1).
0x0006AC10 | 0x182 (0x198 listed) | NONMATCHING | 6 | Enter1: all cases and call set-ups match (incl. bool push via CFlowModeBoolView); differs in zero register for m_20/m_24 (game: xor ecx,ecx before push esi, counter xor eax,eax separate) and case-4 mask regs (game ebx=lo, ebp=hi like case 3; ours swapped).
0x000B3020 | 0x1AB | NONMATCHING | 3 | COnlineScreen3ABE34::Activate (now bool). Body matches except xor ebx placement before the g_feCurrentScreen compare, separate push 1 / count=1 immediates, and the SetHelp stand-in convention (harness issue).
0x0014EB00 | 0x1AB | not-attempted | 0 | out of budget
0x0006E4C0 | 0x19D (0x1C0 listed) | not-attempted | 0 | out of budget
0x000826F0 | 0x1C5 | not-attempted | 0 | out of budget

Progress checks: C_vt_003AC150 5/8 -> 6/11 (no regressions), C_vt_003AC170 7/9 unchanged, C_vt_003ABE34 3/5 (3 prior matches kept; Activate is the new attempted one).

New matching rules / observations
- `a bool param pushed from a call result with no bool conversion` (0x6AC10 case 0 pushes eax from slot 38 straight into the bool param of 0x6A480): reproduce with a view class that re-declares that vtable slot as `virtual bool` (CFlowModeBoolView in src/frontend/flow/C_vt_003AC150.cpp). VC7.1 rejects __thiscall function-pointer casts; a member-pointer cast gives a thunk call, not a vcall.
- Stand-in with this=EBX direct (harness/frontend/flow/C_vt_003AC150.drv.cpp Func_6A970): two locals live across g_onlClob() calls that are stored through `this` fields (m_20 = a; m_24 = a + b), NOT arithmetic on (int)this. Do not call W4A_NEEDS_ALIGNED in it (EBP frame + 4 live values pushes this to the stack). Inline __asm in a stand-in forces every param onto the stack.
- Zero-register sharing: `for (int i=0;...)` after `m_20=m_24=0` gives immediate stores + a separate xor; hoisting `int i=0` first makes the compiler use one zero register for everything in the function (EBX in OnMessage). The game is in between (zero register only for the two stores + counter, then immediates). Unsolved; candidate for the permuter (Enter0 0x6AAC0 has the same shape).
- Text-heap bump allocation: `T *p = g_heap; g_heap += n; arr[i] = p;` (read once, add in place) matches the game's mov/add/store; `g_heap = p + n` gives lea.

Split corrections: none. (Sizes in the task list for 0x6AF90 (0xF3), 0x6AC10 (0x182), 0x6E4C0 (0x19D) are the real extents, the pack already notes this.)

Merge items (header owners)
- include/frontend/C_vt_003AC150.h: ADDED CFlowState3AC150::OnButton, Func_6A970, Func_6AE80, Func_6A480 and free Func_6B130, Func_88890, Func_8B210 (declarations only). Enter1 comment updated.
- include/frontend/screens_026.h: ADDED CMaskScreenView::Func_87D30 (0x87D30, this=EAX).
- include/frontend/online/screens_C_vt_003ABE34.h: CHANGED COnlineScreen3ABE34::Activate from void to bool (the function ends `mov al,1`). The only stand-in (harness/frontend/flow/C_vt_003AC170.drv.cpp) was updated to return true.
- Please move FlowStartStep/ScreenSetMask style decls into menuflow.h later (already a merge item in the header).
- New harness files: harness/frontend/flow/C_vt_003AC150.state.cpp (copy of flow_013.state.cpp: FindState/SetState), harness/frontend/online/C_vt_003ABE34.widgets.cpp (shared screen stand-ins + g_feTextHeap, g_fe_46889C, C_vt_003AB490::Release/Slot0). C_vt_003AC150.drv.cpp rewritten HarnessEntry to call the real OnMessage; removed its Enter1/OnMessage stand-ins.
- src/frontend/flow/C_vt_003AC150.cpp includes frontend/flow.h, frontend/menuflow.h, app/feloader.h now.

Proposed config/symbols.csv rows
0x0006AF90,CFlowState3AC150::OnButton,function,thiscall(this=ecx;button=eax),high,p49_hot,online results step button handler (harness MATCH)
0x0006A970,CFlowState3AC150::Func_6A970,function,custom(this=ebx),medium,p49_hot,m_mode==1 per-frame update (not decompiled)
0x0006AE80,CFlowState3AC150::Func_6AE80,function,custom(a=eax;this=ecx),medium,p49_hot,m_mode==0 button handler (not decompiled)
0x0006A480,CFlowState3AC150::Func_6A480,function,stdcall-member(this+screen+flag on stack),medium,p49_hot,show screen (ret 0xC) (not decompiled)
0x0006B130,Func_6B130,function,cdecl,medium,p49_hot,leaf over g_netSession players (preserves ebp; not decompiled)
0x00088890,Func_88890,function,custom(mask=eax;screen on stack ret 4),medium,p49_hot,screens_026: set up C_vt_003ABEA4 screen
0x0008B210,Func_8B210,function,custom(mask=eax;screen on stack ret 4),medium,p49_hot,C_vt_003ABF04 screen setup
0x00087D30,CMaskScreenView::Func_87D30,function,custom(this=eax),medium,p49_hot,prompt action; clobbers EBP

Context-pack gaps (for tools/ctxpack.py)
- 0x6A7C0 was in the batch but the pack gave no disassembly for it (the TU section listed only 0x6AF90 and 0x6AC10); callees 0x6A970 and 0x6AE80 were not listed either.
- The pack's "(not decompiled)" stand-ins for Enter1/OnMessage already existed in the driver and had to be removed by hand.
- Pack lacked the jump-table/byte-index table contents for 0x6AF90 (read with xbedata.py --as byte/ptr).
- tryfn.py prints the diff body BEFORE its "0x...: differs" header line, and the side-by-side rows get misaligned after the first insertion, which makes reading hard.
