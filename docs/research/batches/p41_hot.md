Batch p41_hot report
va | size | status | attempts | note
0x000D45E0 | 0x119 | MATCH | 5 | Func_D45E0; needed a real stand-in for 0xF24A0 (SetupFlagBox, anchor/pivot declared in that order so ESI=pivot; stand-in: busy ECX at entry so this=EAX, use flags only after the call)
0x000D3F30 | 0x14a | NONMATCHING | 9+ | AddHint: only xmm5/xmm6 swapped (screen-phase x vs 0.5 constant); same instruction sequence otherwise. Candidate for permuter.
0x000D4180 | 0x15e | NONMATCHING | 2 | Func_D4180(bool): only the button {0.5,0.5} pivot stack slot differs (game reuses [ebp-0x1c]). Candidate for permuter.
0x000CC080 | 0x3bf | NONMATCHING | 4 | LayoutPrompt: full body, convention (7 stack, ret 0x1c) and and-esp frame match; register caching/reload and local slot order differ.
0x000D4C80 | 0x4fd | NONMATCHING | 2 | Func_D4C80: full semantic body (11-slot layout pass shrinking hint text sprites), first compile only, not compared line by line; game unrolls the neighbour scans x4.

Counts: matched 1 / attempted 5 / assigned 5. D5D0 TU progress 5/10 (was 4/6 matching functions of the old count; D45E0 new), A5A0 TU 4/7 unchanged. dupsyms checked.

New matching rules
- A stand-in whose `this` must be EAX with a stack param: busy ECX at entry (`g_sink <<= g_sink2`), do all `this` stores before the first opaque call and use the stack param only AFTER the call (otherwise the stack read goes to EAX and `this` becomes ECX).
- Two pointer params to the stand-in: ESI = LAST-declared. The caller's local slot order follows the call's arg set-up order (last param's local gets the lowest slot): for 0xF24A0 declare (anchor, pivot) so pivot (0.5,0.5 at [ebp-0x1c]) lands in ESI.
- `and esp,-16` in a function whose locals look like two CVec2 pairs (pivot then anchor adjacent, 16 bytes at esp+0x20: 0.5,0.5,320,y): the game has ONE CVec4 holding {pivot, anchor} (LayoutPrompt 0xCC080 loop and the final text-box call {pos, pivot}). Reproduce with `CVec4 pts; pivot=(CVec2*)&pts.x; anchor=(CVec2*)&pts.z`.
- A real (non-stand-in) function with all callers visible loses its stack convention in the harness: add CONV_STACK() to every param of the real body (done for LayoutPrompt) or the compile takes custom registers.
- Hint-row code (0xD3F30/0xD4180/0xD45E0): text sprite at +0x1C+4*slot, button sprite at +0x48+4*slot; per-slot default scale table at 0x397AF8 (floats); button sizes g_feButtonSizes[slot].x.

Split corrections: none.

Merge items (header owners)
- include/frontend/widgetmgr.h: C_vt_003AB5D0::Func_D4180 changed int -> bool param (the game reads byte [ebp+8]); only stand-in was in harness/frontend/widgets/C_vt_003AB5D0.drv.cpp (removed). Please accept.
- include/frontend/feicons.h: added CFeSpriteDef::SetupFlagBox(const CVec2 *anchor, const CVec2 *pivot, int flags) for 0xF24A0 (not decompiled; stand-in in C_vt_003AB5D0.drv.cpp).
- New externs declared locally in src/frontend/widgets/C_vt_003AB5D0.cpp (no header): g_fe_57131c g_fe_571318 g_fe_57134c g_fe_571394 g_fe_571348 g_fe_571368 g_fe_57132c (floats at those addresses), g_hintScale (0x397AF8 float[11], rdata). src/.../C_vt_003AB5A0.cpp: g_promptBoxTextH (0x570C64).
- Harness: removed stand-ins AddHint/Func_D4180/Func_D45E0/Func_D4C80 from C_vt_003AB5D0.drv.cpp (now real); removed LayoutPrompt stand-in from C_vt_003AB5A0.drv.cpp and added a SetupTextBox stand-in + net_004.cpp include there. Other TUs (C_vt_003AC0C0.stubs etc.) were not touched.

Proposed symbols.csv rows
0x000D3F30,C_vt_003AB5D0::AddHint,function,thiscall-custom,medium,p41_hot,this=EBX slot=EDI scale=XMM1 ret 4; adds a hint row (text sprite +0x1C+4*slot, button +0x48+4*slot)
0x000D4180,C_vt_003AB5D0::Func_D4180,function,thiscall-custom,medium,p41_hot,this=EDI alt flag on stack ret 4; prompt label with button glyph 5
0x000D45E0,C_vt_003AB5D0::Func_D45E0,function,thiscall-custom,high,p41_hot,this=EBX flag=CL textId on stack ret 4; label + flag-box sprite (+0x9C/+0xA0)
0x000D4C80,C_vt_003AB5D0::Func_D4C80,function,thiscall-custom,medium,p41_hot,this=ECX kept; squeezes hint text widths against neighbours (order table 0x397B24)
0x000CC080,C_vt_003AB5A0::LayoutPrompt,function,thiscall-custom,medium,p41_hot,this=EDI 7 stack args ret 0x1c; boxA=size boxB=anchor boxC=title anchor
0x000F24A0,CFeSpriteDef::SetupFlagBox,function,thiscall-custom,low,p41_hot,this=EAX pivot=ESI anchor=EDI flags stack ret 4; and esp,-16 frame; sets 4 flag bytes at +0x20
0x00397AF8,g_hintScale,data,,medium,p41_hot,float[11] default scale per hint slot
0x00397B24,kHintOrder,data,,medium,p41_hot,int[11] {5 8 0 9 6 7 4 3 10 2 1}
0x0057132C,g_fe_57132c,data,,low,p41_hot,float width limit
0x00570C64,g_promptBoxTextH,data,,low,p41_hot,float height of prompt title text box

Context pack errors/gaps
- LayoutPrompt: boxA/boxB/boxC are really size/anchor/title-anchor CVec2 pointers (SetupPanelEx's size=ESI=[ebp+8]); pack's float* names are placeholders. 0x4077DC is g_promptIconH (defined in the same TU), not "g_promptIconW+4?".
- 0xF24A0 had no decl and was listed with convention regs[eax esi edi]; I had to infer pivot=ESI/anchor=EDI from the caller.
- Pack said the callee 0x1C2790 SetupTextBox stand-in exists for A5A0: it was only in other TUs' harness files (online stubs); A5A0 needed its own.
- ctxpack didn't flag that 0xD4180's stack param is a byte (bool), not int.
