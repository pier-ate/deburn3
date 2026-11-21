w49ai (Opus escalation): 6 assigned, 0 matched, 1 improved (0xD5AD0 179 -> 123), 0 MATCH lost (tuscore --cmp on all six TUs)

va | size | status | attempts | note
0xD5AD0 | 0x2C2 | NONMATCHING 179 -> 123 | 8 | byte-offset helper FreeSpriteAtOffset: shift shared, +4 folded per lea, size = game's; left EBP/EDI swap, lea operand order, entry pushes
0x189D50 | 0x414 | NONMATCHING 176 | 1 | alphaScale (4-byte local) sits under dirScale in the game's named-local region, ours in the spill region: the 0x10 frame gap; function-scope decl no change; slot map in the FUNCTION note
0x130C80 | 0x84B | NONMATCHING 175 | 3 | game keeps dz in XMM0 across V and W, divss just before z0/z1; dz-early variant 224
0x1A3470 | 0x47F | NONMATCHING 169 | 2 | game keeps lo in ESI (nextPoint shares its slot); declaration order no change; lo carried variable 276
0x1A1E0 | 0x3A5 | NONMATCHING 168 | 3 | 0x20 frame gap = unshared (1,1,1,1)/255 temps; explicit block no change; unit before scale 170
0x19D400 | 0x309 | NONMATCHING 168 | 5 | every expression form compiles to the same code; XMM numbering not reachable

New matching rule (proposed one line for docs/RULES.md; evidence in docs/research/batches/w49ai.md):
- (w49ai) A shared sub-expression VC folds a constant into (`layer*16 + 4`) is split by a named byte offset: `int off = layer * sizeof(T);` in the loop body and a helper adding `off + offsetof(T, field)` to the base (reloaded per use): VC shares only the shift and folds the +4 into each lea (0xD5AD0 179 -> 123; `&base[layer].field` and `(char *)&base->field + layer*16` CSE the whole sum).

Split corrections: none.

Merge items for header owners / other TUs:
- src/frontend/widgets/C_vt_003AB500.cpp FreeSpriteLayer (call sites ~1998/2002/2022, and other widgets with the same free): try the byte-offset form (not touched here, outside the batch's files).

Proposed config/symbols.csv rows: none.
