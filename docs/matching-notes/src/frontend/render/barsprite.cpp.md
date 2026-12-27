# Matching notes: src/frontend/render/barsprite.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`CVec2 g_barTipSize(12.5f, 14.0f);`
0x00409880 (dp1: one vector with a constructor, by its block; it was two floats)

## 0x000FB810 CFeSpriteSetup::SetupBar

`r.x = s.x * g_barTipWidth;`
q17x: 0xFB94A reads the variable 0x409880; it was the literal 12.5f until the caller named its size by reference

## 0x000FB900 DrawFeBar

FUNCTION: 0x000fb900 ?DrawFeBar@@YAXPAUCFeSpriteDef@@PAX@Z (i5s 167 -> MATCH: `tail` is a CVec2 (distance, 0) added with += (an 8-byte object goes to the game's slot 0x28), pts[5] set before pts[2]. Older notes: w55d 495 -> 167, 187 insns both: levers that paid: scaled = `spr->size * *(const CVec2 *)ctx` (operator*, the result copied through two integer registers into a memory local: the game's `mulss [eax]` + `mov [esp+8],ecx`), arrow through a file-local forceinline helper with a named `r` (495 -> 406), uv rows per field and the three adjacent UV pairs (7/8, 9/10, 1/2) as `const CVec2 &` copies through GPRs (322 -> 224), pts[1] = pos + head and pts[2] = pts[1] - arrow as operator results, the other corners per field / Set() (direct movss stores), pts[3] = pts[0] + arrow, pts[5] = size + pos (operand order) with pts[4].x = pts[5].x, pts[4].y = pts[0].y; left: frame order. The game's slots are scaled/arrow 8, operator temps + head 0x10, +/- temps 0x18, origin 0x20, tail 0x28; ours puts tail lowest (0xC, the highest reference count: w6a) and shifts every set up by 8; tail as an expression twice (no local) = 260, origin/tail declaration order = 215, a `const CVec2 &` wrapper for scaled = 468, `scaled * g_barTip` with a CVec2 global at 0x409880 (12.5, g_barHeight at +4: the game's pair is adjacent .data) = 418, the UV row order and the Set() stores are the remaining scheduling rows; earlier p554: frame 0x28 and the g_2dCorners scratch layout are the game's; tried: the MVP draft's local arrays (frame 0xF4))
Draw callback of the bar sprite: a fading strip of the arrow texture along the bar, drawn twice
(the second time with the strip moved to the right edge).

`const CVec2 &scaled = barSize;`
q17x: read through a reference its x is loaded before g_barTipWidth, as at 0xFB941 (by the object's own name: 14)
