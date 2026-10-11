p476_near report (1 of 10 matched)

va        | size | status      | attempts | note
0x0012F9B0 | 134 | MATCH       | 2 | AddHit: fixed. NONMATCHING annotation dropped. physics_002 14/58 -> 15/58 (progress.py).
0x0017F6E0 | 70  | NONMATCHING | 4 | ClearLists: only movzx/add order. Tried q=&p->m_0c pointer walk (do-while on unsigned / ushort / int n--), p!=e pointer-end loop (18 diff lines, worse than base). Unchanged.
0x00104840 | 80  | NONMATCHING | 6 | Func_104840: game stores flag after `lea esi` and m_212 after xorps. Tried &m_160 pointer local before/after, flag via unsigned char local, z created before/after memset (best 5 diff lines, no match). Unchanged.
0x000B95B0 | 97  | NONMATCHING | 3 | Init: `mov dl,1` still hoisted. Tried separate 0x67/0x66 stores, unsigned char stores, named bool t (all 7 diff). Unchanged.
0x0018D020 | 178 | NONMATCHING | not retried (same `mov edx,1` hoisting pattern as 0xB95B0/0xD7F00; 8 orderings already tried in its note)
0x000F2010 | 290 | NONMATCHING | 3 | InitFeGlyphUvs: entry `xor eax; push esi; xor ecx` order. Tried for-loop (448 diff, pointer IV), ua/ub pointer walk (67), `i != 11` (3, same as base). Unchanged.
0x001B0500 | 331 | NONMATCHING | not retried (XMM3/XMM4 equal-standing swap, R8c unsolved; heavily tried in note)
0x001B0820 | 413 | NONMATCHING | not retried (`mov eax,1` sunk; if/else shapes already tried)
0x000CB040 | 420 | NONMATCHING | 3 | Refresh: hoisted-constant XMM numbers. Tried float y = s_arrowY at top / after the first block (53/83 diff), pivot after pos (10 diff vs base 9). Unchanged.
0x000D7F00 | 466 | NONMATCHING | not retried (same lazy-constant pattern)

New matching rule
- AddHit 0x12F9B0: when the game computes idx*0x30 (shl ecx,4) first and a separate (idx*3+9)*16 lea for a sub-field store, write the field pointer as float arithmetic on the object: `float *d = (float *)obj + (idx * 3 + 9) * 4; d[0]=dir[0]; d[1]=dir[1]; d[2]=dir[2];`. Use a slot pointer (SPartHitSlot *h = &obj->m_hits[idx]) ONLY for the pos store; the later w/kind stores must go through `obj->m_hits[idx]` again, else the compiler folds +0x80 into h and the offsets become +0x1c/+0x20 instead of ecx+0x9c/0xa0.

Observation (unsolved, shared by 0xB95B0, 0x18D020, 0xD7F00)
- In all three the game loads the small constant register (`mov dl,1` / `mov edx,1` / float-typed `xor edx,edx`) immediately before its first use, ours hoists it to the head of the store run. Source-level knobs tried by earlier agents and by me (chained assign, named local, bool/int/char, store reorder) do not move it. Likely a constant created at a different IL point in the game (e.g. inside an inlined helper), not a store-order effect.

Split corrections: none.
Merge items: none (no header or signature changes). Files edited: src/physics/physics_002.cpp only (AddHit body + FUNCTION line).
Proposed symbols.csv rows: none.
Pack/tool notes
- tools/variants.py replaces everything up to the next `// FUNCTION:` (including intervening structs/externs), so variant blocks must re-include such trailing declarations (vehicle_001 CSlotEase, widgets extern line); physics_002 AddHit is followed by a 70-line struct so I tested by editing src directly.
- tryfn.py prints the full TU's diffs, with a function's diff text appearing BEFORE its status line; grepping the status line and reading upward is easy to get wrong (the lines directly above the header belong to the previous differing function).
