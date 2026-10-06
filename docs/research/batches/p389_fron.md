Batch p389_fron report

va | size | status | attempts | note
0x000C1630 | 0x32F | NONMATCHING | 8 | Func_C1630(int style) this=EDI. Four style arms match; case 2/3 movss position and tail (frame 0x18 vs ours 0x20, CVec2 temporaries) differ. TU 2/5 -> 2/5 matched (no regression)
0x000CED80 | 0x347 | NONMATCHING | 6 | Func_CED80B(flag,a,b), defined as the real-signature variant. Everything matches except the last 10 instructions (flag in AL / bank in EAX, table in ECX, value via EDX vs ours CL/EAX)
0x000CF2E0 | 0x230 | NONMATCHING | 3 | Func_CF2E0 structure/calls right; game holds zero constant in EBX (cmp [mem],bl) and stores the three saved flag bytes directly; ours keeps xor state in BL
0x000B34F0 | 0x348 | NONMATCHING | 3 | Func_B34F0; head now matches (n local); list loop pointer-walk vs index form differs, later offsets shift
Counts: 0 matched / 4 attempted / 4 assigned. TU status after: C_vt_003AB540 2/5, C_vt_003AB5A8 12/26, C_vt_003ABE34 5/13 (all earlier matches intact).

New rules / observations
- ED80 shows loops in text-bank cell fills match with `for (...; j++, idx++)` (idx in the for header gives inc order esi,edx,edi,ecx).
- A function whose first args are 2 adjacent ints and calls CFeIdPair::Is(&type) was declared (int type,int index) in the header: the real one takes CFeIdPair by value. I kept the int,int declaration (19 callers) and cast `(const CFeIdPair *)&type`.
- CF2E0: the game's zero-in-EBX constant register could not be induced (== 0 forms, volatile saved flags both failed; volatile moved type into EBX).
- A style-table function with an aligned CVec2 local called from an aligned (CVec4) caller needs ALIGN_PROVIDER() in that caller stand-in plus ALIGN_NEED() in the callee stand-ins to lose `and esp,-8` (C1630).

Split corrections
- 0xC1630 listed 0x340 bytes; code ends at 0xC195F (jump table 0xC1960..0xC196F follows).
- 0xCF2E0 listed 0x356 bytes; code ends 0xCF510 (0x230 bytes).

Merge items (header owners)
- include/frontend/C_vt_003AB540.h: ADDED `void Func_C1630(int style);` (placeholder name, this=EDI style=EAX).
- include/frontend/C_vt_003AB5A8.h: merge item r2_fe stands: Func_CED80 (int a,int b) is superseded by Func_CED80B; src now defines Func_CED80B only (Func_CED80 stand-ins in other harness files still exist, unused by this TU). Func_CF2E0 should take CFeIdPair by value (callers: online_004.cpp x2, C_vt_003ABE14/54/F34/F94.cpp); currently (int,int).
- Harness: removed CED80B and CF2E0 stand-ins from harness/frontend/widgets/C_vt_003AB5A8.drv.cpp (now real in src) and added g_textBank there; removed B34F0 stand-in from harness/frontend/online/C_vt_003ABE34.drv.cpp and added a CInput::GetPads real-body copy. harness/frontend/widgets/C_vt_003AB540.drv.cpp got SetupAnchoredRect + SetupPanelEx (include of net_004.cpp) stand-ins, preset globals, and C1BD0 now calls Func_C1630 inside ALIGN_PROVIDER(). Other harness files that include these src files: C_vt_003AB540.crt.nogl.cpp, and src/frontend/widgets/C_vt_003AB5A8.cpp is included by online harnesses? (none found besides its own drv); other online harnesses define their own Func_CF2E0/CED80B stand-ins, unaffected.

Proposed symbols.csv rows
0x000C1630,C_vt_003AB540::Func_C1630,func,custom(this=EDI;style=EAX),low,p389_fron,help-box layout preset (4 styles) + sprite setup; calls SetupAnchoredRect/SetupPanelEx/Func_C21F0
0x00406C90,g_fe_406C90,data,CVec2[4],low,p389_fron,help box layout preset style 2
0x00406CB0,g_fe_406CB0,data,CVec2[4],low,p389_fron,help box layout preset style 3
0x005701F0,g_fe_5701F0,data,float,low,p389_fron,runtime-initialised style 2 height (stored at widget+0xA8)
0x005701FC,g_fe_5701FC,data,float,low,p389_fron,runtime-initialised style 3 height (stored at widget+0xA8)
0x00557980,g_feListColour,data,CVec4,medium,p389_fron,colour passed to SetupAnchoredRect

Context pack issues
- 0x3B03FC was labelled g_fxMsgTable[15] but is a pooled float literal 9.0 here; 0x3980F8 is 16.0.
- CF2E0 callee list showed Is() "this=EAX, ret 8" but did not say the args are a by-value CFeIdPair (address of the stack arg passed as this).
- No row for g_widgetMgr+0xc8c Setup args in B34F0 (list/items registers) - found via B3340.
