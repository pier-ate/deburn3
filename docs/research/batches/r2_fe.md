r2_fe report (12 functions assigned; 11 MATCH in harness, 1 NONMATCHING)

va | size | status | attempts | note
0x000BDED0 | 0x20 | MATCH | 2 | C_vt_003AB4E0::CanStepForward (this=EAX): `if (c) return true; return false;` form
0x000BDEF0 | 0x19 | MATCH | 2 | CanStepBack, same form
0x000BDF60 | 0x22 | MATCH | 3 | CanPageBack: three separate early-return ifs (mode!=9, state!=0, page>0 -> true)
0x000BE030 | 0x37 | MATCH | 1 | BeginStepBack (state 0, pos>0 -> state 1, time 0, pos--)
0x000BEAE0 | 0x2c | MATCH | 1 | EntryFlag(index=EDX): byte of two 12-byte tables (+0x13 / +0x103)
0x000CD7D0 | 0x1e | MATCH | 3 | CFeIdPair::Is(type,index): this=EAX, ret 8: needs CONV_STACK on both args and an INT return (bool gives mov al,1 / ret 8 mismatch)
0x000CDFC0 | 0x39 | MATCH | 2 | SelectPage2 (pair table index 1)
0x000CE000 | 0x39 | MATCH | 1 | SelectPage3 (index 2)
0x000CE040 | 0x39 | MATCH | 1 | SelectPage4 (index 3)
0x000D0020 | 0x36 | MATCH | 3 | SetTextUtf8(text=EDX, flag): 64-char UTF16 stack buffer, Utf8ToUnicode, then SetText (0xD0060, this on stack, text=ECX, flag on stack, ret 8)
0x000D0120 | 0x21 | MATCH | 3 | Func_D0120(value=EAX), this=ECX: needs the TRUE CED80 signature (flag uchar, a bool, b bool)
0x000769F0 | 0x296 (table says 0x1f) | NONMATCHING | 6 | C_vt_003ABF74::Activate, full body written; frame is `push ebp; mov ebp,esp; and esp,-16; push ecx` (unexplained, same family as 0x7E960/0x85440) and stores are scheduled differently. Tried: aligned CVec4 local in Setup stand-in, unused CVec4 / CVec2 / double locals, hand-expanded SetCurrentScreen, item store order.

New matching rules
1. A callee that takes a byte-wide bool as an int-looking argument: the caller loads `xor reg,reg; mov reg8,[mem]` only if the callee's parameter is declared bool. Passing bool/char/uchar members to an `int` parameter always gives movzx. 0xCED80 is Func_CED80(unsigned char flag, bool a, bool b) (this on stack, ret 0xC). This is the cause of the 0xA3000 ShowDetail "xor eax,eax; mov al,[x]" NONMATCHING in wave4-frontend-online.md (try the bool signature there).
2. bool return shapes: `return a < b;` after an early return gives `xor ecx,ecx; setl cl; mov al,cl`; `if (a<b) return true; return false;` (or ternary ? true : false) gives plain `setl al`. Same for 0xBDED0/BDEF0/BDF60 (wave2-misc item 10 confirmed).
3. A function whose result is used as int by its callers (CFeIdPair::Is, 0xCD7D0) is `mov eax,1 / xor eax,eax`: declare it int, not bool. CONV_STACK on its args keeps both on the stack with ret 8 (this=EAX).
4. Member with `this` on the stack + text in ECX + flag on the stack (0xD0060): CONV_STACK_THIS(), CONV_STACK(flag), and in the stand-in take `text` into ECX with a pinned-member Touch call (use text BEFORE the call, not after, or it moves to ESI).
5. Table of constants in another TU (g_fePageIds 0x3973C4): in the harness define it with a dynamic initialiser (volatile seed) or LTCG folds the values into the callers.

Split corrections
- config/function_starts_vtable_agent.csv: 0x00076A10 is a false function start (inside C_vt_003ABF74::Activate, 0x769F0..0x76C86). I REMOVED that line (backup: build/agent_r2_fe/fsv.bak). Without it tools/harness.py truncates Activate at 0x76A10. config/tu_split.csv already starts TU 197 at 0x769F0; the function size 0x1f in the task list came from this false start.
- symbols.csv: 0x769F0 size is 0x296.

Merge items (headers, additions only unless stated)
- include/frontend/C_vt_003AB4E0.h: m_0C[0x268-0x0C] replaced by named members, same layout (entries tables +0x10/+0x100, m_234, m_state +0x238, m_stateTime, m_prevPos, m_pos +0x244, m_count +0x248, m_page +0x258, m_mode +0x25C) plus the five new methods. Padding-only change; please review.
- include/frontend/C_vt_003AB5A8.h: added CFeIdPair + g_fePageIds decl, #include cg1/unicode.h, methods Func_CED80B, Func_CF2E0, Func_CF0D0, SetText, SetTextUtf8, SelectPage2/3/4, Func_D0120; m_0C pad replaced by m_page (+0x10), m_18..m_1B (bool), m_3208 (same layout). MERGE: replace Func_CED80(unsigned char,int,int) by Func_CED80B's signature (unsigned char,bool,bool) and update harness/frontend/online/C_vt_003ABF34.stubs.cpp, then re-check 0xA3000.
- include/frontend/screenmgr.h: none. screens_010.cpp now includes frontend/widgetmgr.h and game/racers.h.
- New externs declared in screens_010.cpp (not in headers): ForceCompletion(int) 0x76FD0 (in this TU, not yet decompiled), g_feTextHeap 0x559278 (unsigned short*; the screen text bump allocator).
- Harness: new stand-in file harness/frontend/screens/screens_010.activate.cpp (g_widgetMgr alias, g_raceState alias, SetText/Refresh/D4700/Setup stand-ins); screens_010.drv.cpp now defines FE_STANDIN_FADE and calls Activate.
- harness/frontend/widgets/C_vt_003AB5A8.drv.cpp rewritten with stand-ins for CED80B, CF2E0 (this=EAX), CF0D0 (this=ESI, flag=AL), SetText, Utf8ToUnicode, page table.

Progress check after edits (tools/progress.py): screens_010 16/17, C_vt_003AB4E0 6/6, C_vt_003AB5A8 7/7, widgetmgr 1/1, screenmgr 1/1, online ABF34 20/30, ABE54 2/2, ABF94 1/14, ABFAC 1/1, ABE7C 7/7 (no pre-run baseline for the online ones; only pad/added declarations changed in headers they include).

Proposed config/symbols.csv rows (none of these addresses were checked as absent except 0xCD7D0.. use grep before merging)
0x000BDED0,C_vt_003AB4E0::CanStepForward,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB4E0.cpp,"r2_fe"
0x000BDEF0,C_vt_003AB4E0::CanStepBack,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB4E0.cpp,"r2_fe"
0x000BDF60,C_vt_003AB4E0::CanPageBack,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB4E0.cpp,"r2_fe"
0x000BE030,C_vt_003AB4E0::BeginStepBack,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB4E0.cpp,"r2_fe"
0x000BEAE0,C_vt_003AB4E0::EntryFlag,func,"this=eax index=edx",likely,src/frontend/widgets/C_vt_003AB4E0.cpp,"r2_fe"
0x000CD7D0,CFeIdPair::Is,func,"this=eax type,index stack ret 8",likely,src/frontend/widgets/C_vt_003AB5A8.cpp,"r2_fe"
0x000CDFC0,C_vt_003AB5A8::SelectPage2,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB5A8.cpp,"r2_fe"
0x000CE000,C_vt_003AB5A8::SelectPage3,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB5A8.cpp,"r2_fe"
0x000CE040,C_vt_003AB5A8::SelectPage4,func,"this=eax",likely,src/frontend/widgets/C_vt_003AB5A8.cpp,"r2_fe"
0x000D0020,C_vt_003AB5A8::SetTextUtf8,func,"this+flag stack text=edx ret 8",likely,src/frontend/widgets/C_vt_003AB5A8.cpp,"r2_fe"
0x000D0060,C_vt_003AB5A8::SetText,func,"this+flag stack text=ecx ret 8",likely,,"r2_fe; callee of SetTextUtf8"
0x000D0120,C_vt_003AB5A8::Func_D0120,func,"this=ecx value=eax",likely,src/frontend/widgets/C_vt_003AB5A8.cpp,"r2_fe"
0x000CF2E0,C_vt_003AB5A8::Func_CF2E0,func,"this=eax type,index stack ret 8",likely,,"r2_fe"
0x000CF0D0,C_vt_003AB5A8::Func_CF0D0,func,"this=esi flag=al type,index stack ret 8",likely,,"r2_fe"
0x003973C4,g_fePageIds,data,,likely,,"r2_fe; 8-byte {type,index} pairs: (1,1)(2,1)(3,1)(4,1)(3,9)(4,2)(4,8)(4,12)(4,14)(2,11)"
0x00076FD0,ForceCompletion,func,,likely,,"r2_fe; handler of the debug-menu FORCE COMPLETION entry"
0x00559278,g_feTextHeap,data,,likely,,"r2_fe; screen text bump allocator (64 bytes per text)"
