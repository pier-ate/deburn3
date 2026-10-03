Batch p5_fs report (12 functions assigned; 11 MATCH, 1 NONMATCHING)

va | size | status | attempts | note
0x00088CC0 | 0x26 | MATCH | 1 | C_vt_003ABEA4::Slot0 (shared with C_vt_003ABF04 slot 0); calls UpdateOnlineScreen (0x8A730) via reinterpret_cast to COnlineScreen3ABF84
0x0007BDD0 | 0x27 | MATCH | 1 | FormatBankText(out, ...) variadic wrapper; calls 0x7CC90 (args=EAX) with text id 0x3B5
0x00087830 | 0x2c | MATCH | 1 | Func_87830; needs aligned-frame stand-ins for 0xC8A60/0x61F20/0xE9C50 for the push ecx
0x000892F0 | 0x3b | MATCH | 5 | CompareSortRecords (cdecl qsort callback, pin with PIN_FUNC); early-return order "!b.valid -1; !a.valid 1; b>a -1; a>b 1; 0" matches, nested-if forms give ja/jbe block order wrong
0x00087B40 | 0x5d | MATCH | 1 | CMaskScreenView::Func_87B40 (bool param reused as the bool passed to 0x87600)
0x000877D0 | 0x60 | NONMATCHING | 5 | ScreenSetMask: only the dead push ecx/pop ecx (alignment pad) missing; all else identical; tried aligned CVec2/CVec4 caller helpers, extra helper callers, lo/hi vs __int64
0x00087AD0 | 0x6e | MATCH | 1 | CMaskScreenView::Func_87AD0
0x00087C30 | 0x71 | MATCH | 2 | CMaskScreenView::PromptConfirm (text loaded first; g_textBank escaped in driver)
0x00087CB0 | 0x71 | MATCH | 1 | CMaskScreenView::PromptSelect
0x00087BA0 | 0x88 | MATCH | 1 | CMaskScreenView::Func_87BA0
0x00088720 | 0x95 | MATCH | 1 | Func_88720: leave screen (session slot 37 == 5 || IsGameOwner -> MarkPlayersPending2), phase 3, PlayFeStartSound inlined
0x00087860 | 0x9a | MATCH | 3 | CMaskScreenView::RefreshButtons; mask must be a local unsigned __int64 (the second "xor edi,edi" is the 64-bit assignment 0x40000)

New files: src/frontend/screens/screens_026.cpp, src/frontend/screens/C_vt_003ABEE4.cpp, harness/frontend/screens/screens_026.drv.cpp, harness/frontend/screens/C_vt_003ABEE4.drv.cpp,
include/frontend/screens_026.h, include/frontend/C_vt_003ABEE4.h (all new; no existing header touched).
Not decompiled but stood in (same TU): 0x87600 (this=EDI, bool on stack, ret 4), 0x87900 (this=EBX, a=AL, list=ECX, id on stack, ret 4; aligned frame).

New matching rules
- A 64-bit mask test "(mask & 0x419E9003) != 0" on a __int64 param emits "and ecx,imm; xor edx,edx; or ecx,edx" -> compare the whole unsigned __int64, not two halves. A local unsigned __int64 assigned a small constant gives a second "xor reg,0" for the high half (0x87860).
- Reading the halves of an __int64 member through "(unsigned)(m >> 32)" makes a shrd/_allshr call; use a union { unsigned __int64; struct { lo, hi } } in the view struct.
- Param bool reassigned and passed on (a = cond; callee(a)) reproduces "mov byte [esp+N],v / mov edx,[esp+N] / push edx" (the param's own stack slot is the variable).
- A fn that is the sole callee-saved user (stand-in) takes this=EDI by one local with MORE uses than this (it takes ESI); two locals push this to EBX. Count uses after calls, not declaration order.
- Stand-in with a byte param (signed char) puts it on the stack: declare the param int to get EBX (movsx at the call site).
- Alignment mode: a helper that holds an aligned CVec2 and CALLS the target gives the target the push ecx pad (0x87860) but not always its caller (0x877D0 stayed unpadded). Do not call the targets' other callees from the aligned helper: an aligned caller above them re-homes their direct EBX params on the stack (0x61F20, 0xC8A60).
- A stand-in param meant for EBX needs: early memory read of the param (never written), inline "__asm xor esi,esi / xor edi,edi", and the aligned frame on the callee for the push ecx of its caller.

Split corrections: none. (0x87600 and 0x87900 look like proper function starts; 0x87600 has a jump table at 0x877A4.)

Merge items (header owners)
- include/frontend/screenmgr.h: C_vt_003ABE3C (g_screenMgr.m_s0D28 = 0x55A0B8, size 0x50) is documented only as vptr + m_data[0x4c]. The real layout (include/frontend/screens_026.h CMaskScreenView): +06 ushort button count, +30 u64 mask, +38 int prompt kind, +3C float, +44 int, +48..+4D bools. Suggest merging into the class (and the methods 0x87600, 0x87860, 0x87900, 0x87AD0, 0x87B40, 0x87BA0, 0x87C30, 0x87CB0) when the TU is fully decompiled.
- C_vt_003ABEA4 / C_vt_003ABF04 share Slot0 at 0x88CC0; defined once in screens_026.cpp as C_vt_003ABEA4::Slot0 (C_vt_003ABF04::Slot0 needs the same address, no second definition yet).
- Free functions declared in screens_026.h for other TUs (Func_E9C50, Func_E6780, Func_E6B70, Func_E54F0, Func_E59A0 on C_vt_003AB500; Func_61F20; Func_C8A60) should become members once those TUs are decompiled; they must keep the register conventions (see header comments).

Proposed config/symbols.csv rows (addresses not already present)
0x00087600,CMaskScreenView::Func_87600,func,"this=edi flag=stack ret 4",unverified,p5_fs,mask-screen update (jump table at 0x877A4)
0x000877D0,ScreenSetMask,func,"screen=eax mask=stack ret 8",nonmatching,p5_fs,stores mask/flags then RefreshButtons; missing push ecx
0x00087830,Func_87830,func,"no args",matched,p5_fs,
0x00087860,CMaskScreenView::RefreshButtons,func,"this=eax",matched,p5_fs,
0x00087900,CMaskScreenView::Init,func,"this=ebx a=al list=ecx id=stack ret 4",unverified,p5_fs,aligned frame; calls MakeCurrent 0x6FC90
0x00087AD0,CMaskScreenView::Func_87AD0,func,"this=eax list=ecx a=stack ret 4",matched,p5_fs,
0x00087B40,CMaskScreenView::Func_87B40,func,"this=eax list=ecx a=stack ret 4",matched,p5_fs,
0x00087BA0,CMaskScreenView::Func_87BA0,func,"this=eax a,list=stack ret 8",matched,p5_fs,
0x00087C30,CMaskScreenView::PromptConfirm,func,"this=eax",matched,p5_fs,
0x00087CB0,CMaskScreenView::PromptSelect,func,"this=eax",matched,p5_fs,
0x00088720,Func_88720,func,"no args",matched,p5_fs,leave-screen (phase 3) + start sound
0x000892F0,CompareSortRecords,func,"cdecl a b",matched,p5_fs,qsort callback (valid byte +0, float key +8)
0x00088CC0,C_vt_003ABEA4::Slot0,func,"this=ecx virtual",matched,p5_fs,shared with C_vt_003ABF04 slot 0
0x0007BDD0,FormatBankText,func,"cdecl variadic",matched,p5_fs,text id 0x3B5 via 0x7CC90
0x0007CC90,FormatTextArgs,func,"args=eax out fmt rest=stack cdecl",unverified,p5_fs,formats with integer arg array

Context pack gaps
- 0x87900's pack entry has no convention note for the this-in-EBX shape; I read the callers (a=AL, ecx forwarded, id pushed) from 0x87B40/0x87AD0 disassembly.
- The pack shows 0x55A0B8 as a constant but never says it is g_screenMgr.m_s0D28 (C_vt_003ABE3C); found by 0x55A0B8 - 0xD28 = g_screenMgr.
- harness --show prints the diff BEFORE the function label line (easy to misattribute); a tool printing label first would help. build/agent_p5_fs/seg.py extracts one function's block.
- Pack did not flag that 0x7BDD0's single stack-address (&a3) + EAX (&a2) is a variadic wrapper.
