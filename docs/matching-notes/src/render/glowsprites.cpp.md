# Matching notes: src/render/glowsprites.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00042BC0 DrawGlowPool

FUNCTION: 0x00042bc0 DrawGlowPool (esc668 MATCH: 98 -> 4 by esc667 rule 1 (the sprite position p in its own block closed after TransformPoint, t declared before the block: all 70 stack-slot rows gone), 4 -> 0 by the view target read into a pointer local before ToMatrix (ECX/EDX swap); not it: `CVec4 p = ..` 173, p.v = 98, t assigned without the block 98, p at function scope 98, eye declared last 162, corners through a const-ref helper or block-scoped 98; a camera local 63, a CQuatPos pointer/reference local 6. Before: esc421 199 -> 98: the four vertex colours stored first, then each corner computed and stored into its vertex, then the uvs (game order: c0 -> q[0].pos right after the colour stores; 106), `g_k384208 >= Abs(range)` (the game's `comiss k,abs; jae`), g_2dBoundTexture escaped in the driver (the game re-reads pool->max after storing it; 98); left: 70 stack-slot rows only (game low->high: t copy, d, t, eye, q, c0, c2, c3, c1, p, right, up, m; ours p lowest and c1/c0 swapped): declaration orders of c0..c3 (c1032, c3210), p hoisted to function scope: all 106 unchanged, so the slot order does not follow declarations; the 12-byte longer code (disp32 slots) adds a loop-head pad; tried per-corner q blocks (151), positions then the rest (152); earlier: frame 0x1a4 vs 0x1e4: game keeps the ToMatrix return temp at esp+0x1b0 separate from m (0x140); ours returns straight into m (0x80); q[4] and c0..c3 hoisted to function scope (199, was 204); tried: ctor-init m (248), temp CMatrix then copy (283, 236 hoisted), eye before m (260), right/up first (204), q hoisted before view, d hoisted; suspect: the separate return temporary the game has; best score 199)

`CViewTarget *tg = g_graphicsManager.m_currentView->m_target;`
esc668: a pointer local (game: view in ECX, the result slot's lea in EDX)

`CVec4 p;`
esc668: its own block, closed after TransformPoint takes its address (esc667 rule 1)

`if (g_k384208 >= Abs(s->range))`
esc391: the game reads the 2^-16 const at 0x384208 (was 1.52590219e-05f); esc421: k first (`comiss k,abs; jae`)
