p514_mix report

Baseline / final (python tools/progress.py <tu>):
  render/C_vt_003AB368.cpp           before 10/26   after 10/27 (one function added, still 10 matching, no regression)
  frontend/screens/C_vt_003ABED4.cpp before 5/11    after 5/12  (same)

va | size | status | attempts | note
0x00048C00 | 0xADA | NONMATCHING | 4 | BoostFlameEdge. Real harness-visible source in src/render/C_vt_003AB368.cpp (after the B3_MVP block, before SMvpGlyph). Structure, loop nest, CRandom steps (6 per quad pair, steps 3 and 5 discarded, local generator seeded a=-0x2B9D6F9 b=0x2B9D6F8), x87 Sin/Cos, CVec2-temporary point stores and the Draw2DTriangles(6, col, origin, pts, uvs) call follow the disassembly. Body 0x9B3 vs 0xADA bytes, frame 0x294 vs 0x2E4; the game spills more CVec2 temporaries and hoists 0.5/0.0 into XMM7/XMM3 at entry. Tried: scalar float stores (0x1F4 frame), CVec2 temporaries per point (0x264), SinCosVec2 call -> forceinline copy SinCosVec2Inl (0x294).
0x000837F0 | 0xA67 | NONMATCHING | 3 (builds + 2 shape fixes) | C_vt_003ABED4_Layout. Real source in src/frontend/screens/C_vt_003ABED4.cpp right after Activate; Activate now calls C_vt_003ABED4_Layout (the placeholder Func_837F0 declaration is gone, harness stand-in removed). Functionally complete: every store, the 15 cells, the table and the Func_ECB60(0, 560x240, 40x128, 0x0, true, table, cellsEnd) call + Func_84570(this) follow the disassembly. Diff 445 lines: game addresses every field as [esi+off] in the order style/group0/group1/group2, ours takes cols/cells/style as base registers. Next idea: a view struct SSongView over the screen storage so every store is v->field.

Attempts above count compile-and-compare runs.

New matching rules / observations
- 0x48C00 shows what a CVec2 ctor-temporary store looks like: every `movss [esp+X],xmm; mov r,[esp+X]; mov [dst],r` pair is `dst = CVec2(a, b)` (or a CVec2 operator result) copied through a temporary; writing the points as `q[k] = CVec2(...)` with `jit + CVec2(..)`, `CVec2(..) * 0.5f`, `at - half` reproduced that pattern (scalar stores did not) and moved the body from 0x1F4 to 0x264/0x294 frame.
- 0x486E0 SinCosVec2 is expanded inline inside 0x48C00 (fsin/fcos pairs stored then copied via GPRs into a CVec4 local): call a static __forceinline copy, not the out-of-line function.
- 0x837F0: `movss [esp+X],xmm; mov r,[esp+X]` pairs next to plain `movss [esi+off],xmm` stores are CVec2 ctor temporaries (`m_x = CVec2(a, b)`); a CVec4 built from four float stores is `CVec4 z; z.x=z.y=z.z=z.w=0`, and the 4-dword copies from 0x5577E0/F0 are `CVec4 c = g` (GPR moves).
- A single-caller big function (0x837F0) is inlined into its caller under LTCG even with a different convention: the harness needs a second call site (done in the drv, HarnessEntry).
- tools/harness-style label gotcha: a comment between `// FUNCTION: 0x..` and the definition that contains a hex token (e.g. "0x84570") makes the harness resolve that token as the symbol ("?0x84570@@: symbol not found"). Keep the FUNCTION line directly above the definition and put prose before it.

Split corrections: none.

Merge items (headers): none (no include/ changes).

Files changed
  src/render/C_vt_003AB368.cpp (BoostFlameEdge, SinCosVec2Inl, tuning externs g_boostFlameTint, g_bfEdge408/410/414/41C/494/4B0)
  harness/render/C_vt_003AB368.flames.cpp (BoostFlameEdge stand-in removed; added data definitions and a Draw2DTriangles stand-in: tris=EAX, colour=ECX, origin/pts/uvs on the stack)
  src/frontend/screens/C_vt_003ABED4.cpp (C_vt_003ABED4_Layout, layout record structs, includes cg1/fenode.h frontend/fedraw.h frontend/feicons.h frontend/fecommon.h, prototype of Func_84570 moved ahead of Activate, Activate calls the layout)
  harness/frontend/screens/C_vt_003ABED4.drv.cpp (Func_837F0 stand-in removed, second call to C_vt_003ABED4_Layout)
  harness/frontend/screens/C_vt_003ABED4.layout.cpp (new: Func_ECB60, the six cell callbacks, g_fontSmall, g_font, g_feTexture4646C8, g_feColour5577E0/F0, g_feColourSelected, g_feCameraTarget)

Caveats for the MVP link
- The tuning floats of 0x48C00 (g_bfEdge408..4B0) and g_boostFlameTint are extern with the address in a `// 0x..` comment on the declaration line; check build/mvp/data_zero_report.txt (0x54F408/410/414/41C/494/4B0 are XCU-initialised .data: the MVP link must copy them, the placeholders are not defined in src).
- g_feColour5577E0 / 5577F0 / g_feTexture4646C8 / g_fontSmall are declared extern in C_vt_003ABED4.cpp; g_feColourSelected, g_font, g_fontSmall and g_feTexture4646C8 are also declared elsewhere (screens_C_vt_003ABF34.h, feicons.h, C_vt_003AC094.h, C_vt_003AB4C8.cpp): same types, one definition each in the real link.
- The cell function names FeDrawCell / FeDrawCellText / DrawFeCellTextFit are the void() declarations other screens already use (screens_C_vt_003ABE74.h, C_vt_003AC094.cpp); the callbacks differ in real signature across TUs, only the address is stored.
- mvpcallcheck: verify that C_vt_003ABED4_Layout is bound to 0x837F0 (symbols.csv name already C_vt_003ABED4_Layout) and BoostFlameEdge to 0x48C00 (x=XMM2: a custom convention; the MVP link must treat it like the other BoostFlame* helpers).

Proposed config/symbols.csv rows (addresses not yet in the file, as far as checked)
0x00048C00,BoostFlameEdge,function,custom:spr/level/small=stack x=xmm2,medium,p514_mix,boost flame trailing edge: 10 (small 5) rows of 3 jittered quads via Draw2DTriangles (NONMATCHING)
0x003FCAB0,g_boostFlameTint,data,CVec4,medium,p514_mix,colour factor multiplied into the flame strip colour (1 1 1 1)
0x0054F408,g_bfEdge408,data,float,low,p514_mix,boost flame edge sag factor
0x0054F410,g_bfEdge410,data,float,low,p514_mix,boost flame edge spin range
0x0054F414,g_bfEdge414,data,float,low,p514_mix,boost flame edge x scatter low
0x0054F41C,g_bfEdge41C,data,float,low,p514_mix,boost flame edge y scatter high
0x0054F494,g_bfEdge494,data,float,low,p514_mix,boost flame edge y scatter low
0x0054F4B0,g_bfEdge4B0,data,float,low,p514_mix,boost flame edge x scatter high
0x005577E0,g_feColour5577E0,data,CVec4,low,p514_mix,bar tint of the soundtrack screen rows
0x005577F0,g_feColour5577F0,data,CVec4,low,p514_mix,second bar tint of the soundtrack screen rows

Context pack gaps (for tools/ctxpack.py)
- The pack's symbol for 0x48C00 had no declared name besides the one in C_vt_003AB368.cpp:336 and showed the data externs as "no decl"; 0x3FCAB0/0x3FCAC0 are CVec4s next to g_boostFlameSize, not g_shotMaxDist+N.
- "Func_ECB60 stand-in" lists three other drivers' stand-ins but ABED4's harness had none for it (no stand-in files for Func_ECB60 or the six cell callbacks in this TU).
- The ABED4 pack did not say the Layout stand-in in the drv was a placeholder named Func_837F0 (symbols.csv says C_vt_003ABED4_Layout).
- Pack's tryfn hint: tryfn prints every target of the TU and the label line comes AFTER its diff block.
