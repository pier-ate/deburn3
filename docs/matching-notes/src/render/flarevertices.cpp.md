# Matching notes: src/render/flarevertices.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000328F0 HEADER_INLINE

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CFlareQuadVertex g_flareQuad[4];`
0x004D9198 (dp1: this and the two arrays below from lensflare.cpp: they stand between these)

`CVec2 g_flareScreen;`
0x004D9200 (q34x: two pairs, not four floats: their constructor puts them between the vectors)
