# Matching notes: src/cg1/render2d/packedtexture.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001C8DA0 CPackedTexture::Unfixup

---- movie_003.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x001c8da0
Harness links the real d3d8ltcg.lib (esc15): LTCG gives BlockUntilNotBusy/IsBusy the resource in ECX.
Address -> offset: the inverse of Fixup (0x1C8E20), before the block is copied elsewhere.

## 0x001C8E20 CPackedTexture::Fixup

FUNCTION: 0x001c8e20
(esc15: matches with the real d3d8ltcg.lib linked into the harness; its D3DResource_Register inlines as in the game)
