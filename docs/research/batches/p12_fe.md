Report p12_fe (Sonnet)

va | size | status | attempts | note
0x000F0CB0 | 0x31 | MATCH | 3 | C_vt_003AB4C8::SetItemOn; `unsigned char type` local; SetItem stand-in needs an aligned CVec2 local (gives the dead push ecx/pop ecx)
0x000F0CF0 | 0x39 | MATCH | 5 | C_vt_003AB4C8::SetSeparatorOn (placeholder name); `int off=0; if(!value) off=1; SetItem(item, *(bool*)&off, ..)` -- the type pun avoids the setne and the stack spill of a bool local
0x000F0DF0 | 0x77 | MATCH | 1 | NOT AB4C8: it is C_vt_003AB558::Init (this=EAX, mgr+0xAC4; called from 0x6076E). Register(4) + two 9-entry zero loops + m_C4=-1.0f. Defined in src/frontend/widgets/C_vt_003AB4C8.cpp (range 0xEF060-0xF0E70) with a local layout struct C558Init
0x000EFED0 | 0xB5 | MATCH | 3 | C_vt_003AB4C8::MoveBar(float t) (same job as C_vt_003AB558::MoveBar); SetupBar constant is 68.0f (0x42880000), the pooled 136.0f is only in `base`. Needs the REAL SetupBar (harness includes src/net/net_005.cpp) -- a hand stand-in swapped pivot/anchor registers
0x000F0D30 | 0xC0 | NONMATCHING | 6 | SetItemEnabled: 6 lines differ, items-record pointer registers (orig lea eax,[edx+ebx], items base in EDX; ours EAX/EDX swapped in both blocks)
0x000C6690 | 0x82 | MATCH | 3 | C_vt_003AB530::Show; needs `int layer = m_layer;` first (loads movsx before the stores / before g_feTextureId); dead push ecx/pop ecx came from InitGlobeSprite stand-in holding an aligned CVec2 AND >= 2 noinline aligned-frame callers (CallerA/CallerB) in the driver
0x000C7C20 | 0x34 | NONMATCHING | 8 | C_vt_003AB530::Func_C7C20(int target): orig copies target into ESI in the first branch and builds 4-(x!=1) as neg/sbb/add 4; ours subtracts in place and does mov edx,4/sub. Registers this=ECX target=EDX only obtained by declaring it __fastcall + PIN_METHOD in the driver (a plain member gets this=EDX target=ECX... swapped)

Counts: 5 MATCH / 7 attempted / 7 assigned.

New rules
- A hand-written SetupBar stand-in (even copying the shape) assigns anchor/pivot to the wrong registers (anchor=ECX): #include the real src/net/net_005.cpp (as C_vt_003AB538.drv.cpp does), define g_barHeight and DrawFeBar.
- Byte-sized bool local passed to a stack bool param: `bool off` spills to the stack, `int off` + `!= 0` adds setne; passing `*(bool*)&off` of an int 0/1 gives the raw `push ecx` (0xF0CF0).
- A member whose original convention is plain this=ECX + arg=EDX with no ret N (no stack): LTCG on a plain member picks this=EDX/arg=ECX when the arg is used first in compares; the pinned __fastcall member (PIN_METHOD with a `void (__fastcall C::*)(int)` typedef) fixes the registers but not the code shape (0xC7C20).
- Dead push ecx/pop ecx in a function calling an aligned-frame callee: also needs >= 2 noinline caller helpers with FE_ALIGNED_FRAME in the driver (widgets/widget_standins.h macro), as in RULES; a single HarnessEntry with the aligned local is not enough (0xC6690).
- tools/variants.py replaces the function up to the next `// FUNCTION:` marker: keep helper structs ABOVE the function, or they get eaten.
- Variants runs take ~40 s each; run them in one batch and wait for the file (stdout is only flushed at the end).

Split corrections
- 0xF0DF0 (0x77 bytes) belongs to C_vt_003AB558 (its Init), not C_vt_003AB4C8. It sits at the end of tu 331's range (0xEF060-0xF0E70) as the 0xE2D30/0xEF060 pattern suggests the Init was placed in the previous TU's range; src/frontend/widgets/C_vt_003AB558.cpp starts at 0xF0E70. Candidate: move 0xF0DF0 into the 003AB558 TU file (tu 332 start 0xF0DF0) -- then tu 331 ends at 0xF0DF0.
- (unchanged) 0xEF060 C_vt_003AB4C8::Init is still filed in C_vt_003AB528.cpp.

Merge items (include/)
- include/frontend/widgetmgr.h, C_vt_003AB530: REPLACED `char m_data[0xb4]` by named fields (layout identical, total 0xC0): m_pad0C[0x14], m_sprite (+0x20), m_pad24, m_54, m_58, m_5c (int), m_60, m_64 (float), m_pad68; ADDED `void __fastcall Func_C7C20(int target);` (0xC7C20, this=ECX, target=EDX; pinned in the driver).
- include/frontend/widgetmgr.h, C_vt_003AB558: ADDED `void Init();` // 0xF0DF0.
- include/frontend/C_vt_003AB4C8.h: ADDED struct CItem4C8 (0x14 bytes; type +0xD, disabled +0xE) before the class; ADDED methods SetSeparatorOn(int,bool) 0xF0CF0, MoveBar(float) 0xEFED0, Func_EF450(int item,int firstWord,bool selected) 0xEF450 (this on the stack, ret 0x10; not decompiled), Items() accessor (m_10 is a pointer stored as int).
- Needs externs (declared in the cpp only): g_fe_572104 float[], g_fe_572034, g_fe_572070 (0x572104 per-item-type scale table with index 6 = 0x57211C; 0x572034; 0x572070).

Files created: src/frontend/widgets/C_vt_003AB4C8.cpp, src/frontend/widgets/C_vt_003AB530.cpp, harness/frontend/widgets/C_vt_003AB4C8.drv.cpp, harness/frontend/widgets/C_vt_003AB530.drv.cpp. Progress: C_vt_003AB4C8 4/5, C_vt_003AB530 1/2; C_vt_003AB558, C_vt_003AB528, widgetmgr, C_vt_003AC0D0, C_vt_003ABDEC unchanged. online_003 (0xA6140) was already "differs" in build/after_sweep.json.

symbols.csv rows (only new addresses)
0x000F0CF0,C_vt_003AB4C8::SetSeparatorOn,func,"this=edx item=eax value=stack ret 4",likely,src/frontend/widgets/C_vt_003AB4C8.cpp,"placeholder name; SetItem for a type-6 item with !value"
0x000F0D30,C_vt_003AB4C8::SetItemEnabled,func,"this=esi on=al item=edi",likely,src/frontend/widgets/C_vt_003AB4C8.cpp,"NONMATCHING 6 lines"
0x000F0DF0,C_vt_003AB558::Init,func,"this=eax",matched,src/frontend/widgets/C_vt_003AB4C8.cpp,"belongs to the 003AB558 TU"
0x000EFED0,C_vt_003AB4C8::MoveBar,func,"this=eax t=stack ret 4",matched,src/frontend/widgets/C_vt_003AB4C8.cpp,"placeholder name; like C_vt_003AB558::MoveBar"
0x000C6690,C_vt_003AB530::Show,func,"this=esi",matched,src/frontend/widgets/C_vt_003AB530.cpp,""
0x000C7C20,C_vt_003AB530::Func_C7C20,func,"this=ecx target=edx",likely,src/frontend/widgets/C_vt_003AB530.cpp,"placeholder name; NONMATCHING"
0x000EF450,C_vt_003AB4C8::Func_EF450,func,"this,item,firstWord,selected on the stack ret 0x10",likely,,"not decompiled"
0x00572104,g_fe_572104,data,float[],likely,,"per-item-type scale used by C_vt_003AB4C8::SetItemOn (index 6 = 0x57211C)"

Context pack corrections
- 0xF0DF0 was listed as a TU-331 (AB4C8) function with no class; the caller (0x6076E, mgr+0xAC4) shows it is C_vt_003AB558::Init. ctxpack could resolve `this` from the caller's `lea eax,[edi+N]` against CWidgetMgr member offsets.
- 0xC7C20 class unknown in the pack; the caller `mov ecx,0x555c90` (= g_widgetMgr+0x5D60) identifies C_vt_003AB530.
- The pack's SetupBar note "regs[ecx edx]" didn't say pivot=ECX/anchor=EDX is only reproduced by the real body.
