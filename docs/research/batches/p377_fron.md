Batch p377_fron report
va | size | status | attempts | note
0x000D5AD0 | 0x2c2 | NONMATCHING | 1 | C_vt_003AB5D0::Release; loops/frees right (11x2, 5x2, 3 singles, 64-bit counters); game keeps layer in EDI with shared layer<<4 temp, ours ESI shifted in place
0x000D3590 | 0x2c4 | NONMATCHING | 5 | C_vt_003AB5C8::Open; v=EAX/this on stack right after ctor-style IntToWStr stand-in; remaining: allocator pointer copy eax->ecx->edi and jmp-over-pad at loop head
0x0008A340 | 0x2c6 | NONMATCHING | 3 | DrawPromptText (placeholder name); structure and calls agree; game's CVec maths goes through stack round-trips, pointer-form min helper
0x000D2D50 | 0x309 | NONMATCHING | 5 | C_vt_003AB5C8::LayoutMeters (new member); game spills row counter, SetupMeter d on stack in ours (R7d alignment context)
Progress after: C_vt_003AB5C8 3/6 (was 3/4 annotated), C_vt_003AB5D0 6/11, C_vt_003ABF04 11/19: no regressions.

New matching rules / findings
- 0xD3590/0xD2D50: nested switch(row){switch(col){case 1,2,default}} getters over a 3x3 table whose cells are 5 ints (column 0 stride 0x14 at 0x44D170; columns 1/2 interleaved, row stride 0x28 at 0x44D1C8). Four getters (c,a,b,d) in Open; the "rest" d-a-b-c getter must be its own switch with all four loads in each arm (that is what the game does in 0xD2D50).
- 0x8A340 is a text-draw routine: local CHudSprite spr is the this of SetPromptText (EDI), then spr.draw(&out, &spr.u) is the `call [esp+0xb4]` (spr+0x3C); not an uninitialised pointer as Ghidra shows.
- Calling a header-inline helper out of line (WStrCpy) in a function that also needs other inlines: use the driver HARNESS-LINK /d2:"-inlT56 -inlfcsw20", not #pragma inline_depth(0) (which also stops CVec2 operator inlining).
- tryfn.py prints every function's diff for the TU regardless of the VA arguments (long output); read the line numbers after the "differs" marker lines.

Split corrections: none.

Merge items
- include/frontend/C_vt_003AB5C8.h: added `void LayoutMeters(); // 0xD2D50` (TU-owned class header).
- harness/frontend/screens/C_vt_003ABF04.drv.cpp: added HARNESS-LINK -inlT56 line (affects whole TU; progress unchanged at 11/19).
- harness/frontend/widgets/C_vt_003AB5D0.drv.cpp: removed the Release() stand-in (real body now in src).
- New harness files: harness/frontend/widgets/C_vt_003AB5C8.meter.cpp (real SetupMeter + 2D stand-ins), harness/frontend/screens/C_vt_003ABF04.text.cpp (HudFontTextWidth stand-in, real WStrCpy/WStrCat).

Proposed symbols.csv rows (placeholder names)
0x000D2D50,C_vt_003AB5C8::LayoutMeters,function,thiscall-stack,medium,p377_fron,builds three meter sprites from the settings cell for the current index
0x0008A340,DrawPromptText,function,cdecl,medium,p377_fron,text prompt draw: clip text to width, SetPromptText into local sprite then spr.draw
0x0044D170,g_settingsCol0,data,,medium,p377_fron,3 cells x 5 ints stride 0x14 (column 0 of the 3x3 settings grid)
0x0044D1C8,g_settingsCol12,data,,medium,p377_fron,[3][2] cells x 5 ints (columns 1 and 2; row stride 0x28)
0x005711FC,g_meterPosY,data,,low,p377_fron,float[3] meter anchor y (runtime-filled)
0x00571208,g_meterPosX,data,,low,p377_fron,float[3] meter anchor x (runtime-filled)

Context pack gaps
- 0xD2D50 had no name/mangled symbol and no declaration; had to add a member. 0x8A340's pack lacked the argument meaning (5 stack args) and that the `call [esp+0xb4]` is spr.draw.
- Pack listed the 0x44D1xx table words as separate unknown globals; a cell-stride grouping (5 ints) would help.
- Pack for 0xD5AD0 did not mention the harness stand-in Release() in the driver must be removed once the real body exists.
