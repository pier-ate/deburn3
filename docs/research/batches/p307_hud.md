Batch p307_hud report

va | size | status | attempts | note
0x00055400 | 0x88b | NONMATCHING | 6 | StrikeScoreDraw (src/hud/strikeout.cpp). Semantics follow Ghidra: FeTextRectsB -> bind font texture -> 4 outline draws (+-off) in black, 1 draw in sprite colour, scale corners about the sprite centre by ctx->scale, additive pass (Set2DMode 1/0) in white*timer*alpha. Prologue (and esp,-16, ebp frame), call set-up and callee conventions match; diff is frame size (game 0x74, ours 0x54) from more CVec2 operator temporaries, ESI/EDI homes swapped (game ESI=ctx, EDI=spr), first offset (inv*K)*size.x reassociated by us to (inv*size.x)*K. Tried: CVec4 col via _mm_setzero_ps vs scalar stores, operator- negation vs float locals, index vs pointer loop, stepwise d=*p-c, ctx-first declaration. Good permuter candidate.
0x00057040 | 0xf32 | not-attempted | 0 | StepBarWidget (src/hud/hud_012.cpp; harness stand-in only). 958 instructions; needs the undecompiled callee 0x57FA0 (0x3a5 bytes, in the same TU) and ~25 unmapped racer/session/CBarWidget field offsets (racer+0x10D0 rank, +0x135C, +0x13AC/0x13B0/0x13B8 lap-time ring, +0x1394, +0x16CC, +0x1418/0x141C, +0x1920, +0x1A98; widget +0xB4,0xD4,0xD8,0x114,0x118,0x11F..0x124,0x130,0x134,0x140,0x141). Not worth a blind retry budget in this batch; Ghidra pseudo-C is at build/decomp/hud/hud_012.c lines 3-586 (the "0x57050" block at 589 is a second, overlapping decompilation of the same code).

New matching rules
- Draw-callback ctx (sprite+0x20 block) for font text sprites = {font*, text*, invWidth, timer(+0x2C), scale(+0x30)}; CFont's texture is at font+4 (render/eatrax.h CFont.texture, but hudwidget.h defines a conflicting small CFont, so strikeout.cpp uses a local CStrikeFontView {int; C2DTexture *texture;}).
- 0x54FB64 = kStrike_64 (0.0625f), the offset factor of the outline draws.
- variants.py replaces a function up to the NEXT `// FUNCTION:` line, so any struct/extern block between two annotated functions is swallowed: keep such blocks above the function being varied.

Split corrections
- Pack says StepBarWidget is 0xf32 bytes (disassembly ends 0x57f72); the batch's 0xf60 is wrong. Ghidra's function list has 0x57040 (0xd) + 0x57050 (0xbd3) for it; the real entry is 0x57040.

Merge items (headers)
- none (no include/ changes). src/hud/strikeout.cpp now includes frontend/fesprite.h and defines CStrikeFontView/CStrikeTextCtx locally.
- harness/hud/strikeout.drv.cpp: removed the StrikeScoreDraw stand-in (now the real body), added stand-ins FeTextRectsB (0x1C4FA0), Set2DMode (0x1C82E0), definitions of g_2dCorners/g_2dUVs and a harness_escape_2d array, and an address-take of StrikeScoreDraw in HarnessEntry. tools/progress.py hud strikeout: 11/23 matched (unchanged, no regression).

Proposed config/symbols.csv rows
0x0054FB64,kStrike_64,data,none,medium,p307_hud,static float 0.0625f TU constant used as the score text outline offset factor (strikeout.cpp)

Context pack gaps
- ctxpack names 0x54fb64 "kStrike_50+0x14?" and "no decl" although src/hud/strikeout.cpp already has kStrike_64 for that name scheme (0x54fb64).
- ctxpack did not say tryfn prints a function's diff BEFORE its status line.
- No Ghidra size warning for StepBarWidget: Ghidra splits it at 0x57050.
