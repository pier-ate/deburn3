Batch p40_hot report

va | size | status | attempts | note
0x00063670 | 0x5d | MATCH | 2 | src/frontend/loadscreen.cpp, defined as CFeFade::Reset (declared in screenmgr.h, this=EAX); raw-offset body over the 0x557880 object (+0x1D8 widget list, +0x1E4 phase, +0x1F0 screen, +0x1F8 CFeStringPool)
0x000CBE40 | 0x231 | NONMATCHING | 8 | frame (and esp,-16), convention, control flow match. Diffs: this=EDI/tex+style=ESI in game (we swap), store/constant-load scheduling, final `mov al,1` (decl is void)
0x000CCC90 | 0x265 | NONMATCHING | 5 | prologue/layout match; null kept in EDI in game (EBX here), m_active stored as imm, active test via `mov al,[x]; test al,al`, tail `jmp 0xD5AD0` direct vs ours vcall
0x000D4700 | 0x57d | NONMATCHING | 8 | convention matches (Func_D5DA0 0xD5DA0 matches against it, was previously matched against a stand-in); game keeps -1.0f in xmm7, tail-dups push/call per arm in first chain, fade-phase block order, `mov al,1`
(0xCC080 0xC10 bytes, 0xD3F30, 0xD4180, 0xD45E0, 0xD4C80: not attempted, not in task; declared + stood in, see merge items)

Counts: 1 matched / 4 attempted / 4 assigned.

New matching rules
- A function with a 64-bit mask parameter ({a,b} two stack dwords, `this` stack, c in EDX) is natural over `unsigned __int64 flags = *(unsigned __int64 *)&a;` inside a (int a,int b,int c) declaration: gives the `and ecx,mask; xor edx,edx; or ecx,edx` test pattern and the plain [esp+8]/[esp+0xc] loads, without changing the mangled name.
- An `int id;` left unassigned on the no-match path reproduces the game's `mov ebp,[esp+0x14]` garbage load (0xD4700 section 1).
- A stand-in with this=EBX, slot=EDI, float in XMM1 (0xD3F30): locals `keep` (ESI first), slot (EDI), this (EBX), float used before XmmBusy1() and after, no opaque g_fp before the XmmBusy; the harness `XmmBusy` + sinks work, an opaque g_fp call makes the float stack-passed.
- `and esp,-16` frame on SetPromptTexts: dead `CVec4 x; x.v=_mm_setzero_ps();` plus a CVec2 temp in the body, called via ALIGN_UNTRUSTED_CALL(...) in the driver (the AE caller otherwise gives the push-ecx/ebp pad frame). ALIGN_NEED() stand-ins alone did not realign.
- A virtual slot's body with a non-virtual placeholder name (Func_CCC90 = Release) needs PIN_METHOD in the driver for this=ECX, and ALIGN_UNTRUSTED_CALL to drop the aligned-entry frame.

Split corrections: none.

Merge items (header owners)
- include/frontend/widgetmgr.h (ADDED only): C_vt_003AB5A0::LayoutPrompt (0xCC080, this=EDI, 7 stack args, ret 0x1c); C_vt_003AB5D0::AddHint (0xD3F30), Func_D4180 (0xD4180), Func_D45E0 (0xD45E0), Func_D4C80 (0xD4C80). Names are placeholders; the bodies are not decompiled (0xCC080 is 0xC10 bytes; src has no definition, harness stand-ins only) so ltcgfull will have undefined externals for all five until someone decompiles them.
- 0xCCC90 is C_vt_003AB5A0's vtable slot 1 (Release); the header declares Func_CCC90 and DECLARE_WIDGET_METHODS declares Release (undefined in src). Rename/merge: define Release as the body and make Func_CCC90 go away (callers call it directly with this=ECX).
- 0xCBE40 and 0xD4700 end with `mov al,1`: probably bool/int returns. Not changed (stand-ins in 4 harness files define void); decide when the header is next revised.
- g_promptLayoutA / g_promptLayoutB (0x4077A0 / 0x4077B8, 6 floats each) are now defined in src/frontend/widgets/C_vt_003AB5A0.cpp (non-static); 0x4077D0.. already were.
- loadscreen.cpp now includes screenmgr.h, feheap.h, fetext.h; CFeFade::Reset body writes beyond the 16-byte declared CFeFade (the real object is the 0x557880 front-end object; MERGE ITEM in screenmgr.h already notes it).
- harness: C_vt_003AB5A0.drv.cpp no longer defines the SetPromptTexts stand-in and now defines the globals/stand-ins for g_feTexDict/Alloc/Free/g_widgetMgr/Release/Func_D4700; C_vt_003AB5D0.drv.cpp no longer defines the Func_D4700 stand-in (src does).

Proposed symbols.csv rows
0x00063670,CFeFade::Reset,function,thiscall-eax,high,p40_hot,resets the 0x557880 front-end object (releases screen and active widgets, clears CFeStringPool +0x1F8)
0x000CC080,C_vt_003AB5A0::LayoutPrompt,function,custom-edi,medium,p40_hot,0xC10 bytes ret 0x1c this=EDI; lays out the prompt rows (placeholder name)
0x000D3F30,C_vt_003AB5D0::AddHint,function,custom-ebx-edi-xmm1,medium,p40_hot,this=EBX slot=EDI scale=XMM1 textId stack ret 4 (placeholder name)
0x000D4180,C_vt_003AB5D0::Func_D4180,function,custom-edi,low,p40_hot,this=EDI one stack arg ret 4
0x000D45E0,C_vt_003AB5D0::Func_D45E0,function,custom-ebx-ecx,low,p40_hot,this=EBX bool=CL textId stack ret 4
0x000D4C80,C_vt_003AB5D0::Func_D4C80,function,custom-ecx,low,p40_hot,this=ECX; keeps ECX (caller reuses it)
0x004077A0,g_promptLayoutA,data,,high,p40_hot,3 {x,y} pairs: first layout pass boxes
0x004077B8,g_promptLayoutB,data,,high,p40_hot,3 {x,y} pairs: retry layout boxes

Context pack gaps
- 0xCCC90 is listed as Func_CCC90 but is Release (virtual slot 1); pack did not say the harness drivers already stood in Release.
- Pack gave no hint that C_vt_003AB5A0.drv.cpp's own SetPromptTexts stand-in must be removed when the target is added (same for Func_D4700 in the 5D0 driver).
- Pack's CFeFade::Reset entry showed CFeObject (modec.h) and CFeFade (screenmgr.h) as separate declarations of the same address; only CFeFade has a caller in src.
- Pack did not flag that 0xD4700's `mov ecx,[esp+0xc]` pair is a 64-bit param (derivable from callers' `push 0; push 0x108`).
