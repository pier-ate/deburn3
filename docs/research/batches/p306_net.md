p306_net report
va | size | status | attempts | note
0x000FAE00 | 0xa06 | NONMATCHING | 5 | DrawFePanelEx decompiled in src/net/net_004.cpp (structure, calls, globals agree; ~500 diff lines from the prologue: game has spr=EAX/ctx=EBX, one early colour movaps load, two separate wide-table mulps (ours CSE), CVec2-temp corner maths with different slots). Tried: scalar vs CVec2-operator corners, colour-copy-first, select-then-multiply, *= form. Candidate for the permuter.
0x000FAD30 | 0xc7 | MATCH (pre-existing, still matches) | 0 |

New matching rules: none confirmed. Observations: orig corners 8 (=c9-s) and the CVec2 stores to g_2dCorners are CVec2 operator temporaries (movss->stack->mov ecx->store); UV copies are per-float movss through registers.

Split corrections: none.

Merge items: none (no shared header changes). Driver harness/net/net_004.drv.cpp: removed DrawFePanelEx stand-in, added panel dependency stand-ins and HarnessPanelEx. DrawFeColouredQuad declared locally in net_004.cpp and net_002.cpp (not in a header; suggest adding to include/cg1/twod.h).

Proposed symbols.csv rows:
0x005579D0,g_fePanelColourWide,data,CVec4,low,p306_net,colour table used when ctx->wide set in DrawFePanelEx
0x005727F8,g_fePanelUvA,data,CVec2[2],low,p306_net,panel UV pair A
0x005727E0,g_fePanelUvB,data,CVec2[2],low,p306_net,panel UV pair B
0x00572838,g_fePanelUvC,data,CVec2[2],low,p306_net,panel UV pair C
0x00572814,g_fePanelShade,data,float,low,p306_net,half-extent factor
0x00572808,g_fePanelWideScale,data,float,low,p306_net,scale in wide mode
0x00409800,g_fePanelEdge32,data,CVec2,low,p306_net,edge scale 32,32
0x00409808,g_fePanelEdge16,data,CVec2,low,p306_net,edge scale 16,16

Pack gaps: ctx layout (scale CVec2, flags, wide) and texture indices g_feIconTextures[0x95..0x98] (g_carSlots+0x654..) not in pack; the pack says "src: 1 matching" but the draw callback needed the driver reworked (stand-in DrawFePanelEx conflicted).
