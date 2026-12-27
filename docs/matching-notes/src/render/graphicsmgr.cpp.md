# Matching notes: src/render/graphicsmgr.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The vertex shader declarations Construct passes to D3D: an array ends with 0xFFFFFFFF. (q14x: from shaderdata.cpp; the game has them here,
between two of the file's own numbers.)

Vertex shader microcode and pixel shader definitions, and what stands behind them in .data (q31x: not const, and in this file: they lie
between the data of skids.cpp and timewidget.cpp).

`unsigned g_3EAD54 = 0xFF80C0FF;`
0x003EAD54 a colour (q27x: nothing reads it)

`float g_3EAD5C = 0.3f;`
0x003EAD5C (q27x: nothing reads it)

Copies one packed image to `dst`, fixes up both tables and registers the resources (all inlined in 0x3C8A0).
The game calls Fixup out of line for the first image and expands it for the other two, so there are two helpers. (q36x) They take the
words by value: a reference to a font takes its address, and InitBlurEffects 0x2EF90 then no longer moves its loads over stores in the
whole-program link. The order inside `[entries + offset]` follows the numbers of the address temporaries: it needs the null test inside
the helper (only the small font has one), the `const &` on `copy` and the second `const int &k`.

## 0x0003C8A0 CGraphicsManager::Construct

FUNCTION: 0x0003c8a0 (MATCH, m3b 1 -> 0: FixupInline indexes through a `const int &`; the last row was in the loop AFTER it. i4b 696 -> 1: the masked video flags are used once more after the widescreen test, by something that
  leaves no code: OpenRenderWare takes them as parameters it never reads. That gives the game's `movzx eax,al; and eax,1;
  cmp eax,1; sete al`, keeps the 1 as a register constant from the top of the function, and with that `this` wins EBX and
  arrives in EAX (ours had it on the stack). The first image has its own helper that calls Fixup, the raster store comes
  before `target`, CreateFromRasters is the real body in the harness. Older attempts:
  docs/research/batches/w35.md, h11b.md.)
Brings up the graphics: RenderWare (OpenRenderWare), the blur targets, the packed shader images, every
vertex/pixel shader the game uses, the cube probe, the 640x480 frame target, and a 0.95 gamma ramp.

math.h's inline powf: the exponent is (double)0.95f (.rdata 0x3B20F8 = 0.949999988), not 0.95 (f25a)

## 0x0003D690 CGraphicsManager::OpenRenderWare

FUNCTION: 0x0003d690 ?OpenRenderWare@CGraphicsManager@@QAEXHH@Z (MATCH: PAL_60Hz set keeps 60 Hz, and the PAL arms share one
Brings RenderWare up in the video mode the console is set to (PAL50/PAL60/NTSC, 480p HDTV,
widescreen), then clears and swaps the first two frames to blank the screen.
Neither parameter is read (the flags are read again below); 0x3C8A0's code shows that something uses them.
