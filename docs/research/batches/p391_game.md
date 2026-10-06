p391_game report
va | size | status | attempts | note
0x0005CA10 | 0xFFC (task said 0x132B; disassembly ends 0x5DD3B, last pop at 0x5DD39) | NONMATCHING | 1 | DrawGradientQuads: compiles+links in harness; 668/672 lines differ. Game frame 0x454 vs ours 0x294: the game hoists 16 lerped colour floats and expands every clip case with inline Lerps, builds strips through shared tails 0x5DC3A/0x5DC48/0x5DC55 (not separate functions: tails inside this function; ctxpack listed them as callees). Ours is a structured rewrite (GradientAt helper, cut loop), not a line-level reconstruction.

New rules: none.
Split corrections: function 0x5CA10 ends at 0x5DD3B (size 0xFFC), next function 0x5DD40. 0x5DC3A/0x5DC48/0x5DC55 are labels inside it (ctxpack callee list wrong).
Also: annotation of 0x5DD40 had stale mangled name (...@@1000HM@Z), harness said "symbol not found"; fixed to ?DrawFadeQuads@@YAXPBUCVec4@@PBUCVec2@@100111HM@Z, so it now compares (differs, as before per its note).
Merge items: none (no include/ changes). Added to src/game/game_010.cpp: local decl of Draw2DColouredVerts (identical to include/cg1/twod.h) and extern CVec4 g_promptPalette[3][4] (0x3FFA80, placeholder). Driver harness/game/game_010.drv.cpp: stand-ins for Draw2DColouredVerts, g_promptPalette, HarnessEntryGradient.
Symbols rows:
0x0005CA10,DrawGradientQuads,function,custom,low,p391_game,dir=EAX span=ECX uvs=EDX 6 stack args; four-stop gradient quad strips
0x003FFA80,g_promptPalette,data,,low,p391_game,3 styles x 4 CVec4 colour stops (styles 1..3)
Context pack gaps: size/callee list wrong for 0x5CA10 (labels inside function shown as callees); ctxpack did not name Draw2DColouredVerts (0x1C7960) though declared in include/cg1/twod.h.
