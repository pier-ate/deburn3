w49ag report
va | size | status | attempts | note
0x8C670 | 0x2A2 | NONMATCHING 193 -> 73 | ~14 builds | BoardIconStrip: 0x20-byte SBoardQuad for `out`, `at` in an inner block (spr declared first)
0x5DD40 | - | NONMATCHING 199 -> 120 | ~5 builds | DrawFadeQuads: local `uv` walker copy of the uvs parameter (frame 0xA4 matches)
0xCC080 | 0x3BF | NONMATCHING 197 -> 173 | ~8 builds | LayoutPrompt: SPromptBarView overlay, `row` pointer for early stores and walked in loop
0x18CBC0 | - | NONMATCHING 182 -> 181 | ~5 builds | Func_18CBC0: lock size in a local; Alloc single-store form 411, size-before-index 240 rejected
Per-TU tuscore --cmp: 0 lost, 0 gained in C_vt_003AB5A0, screens_030, game_010, vehiclemodel.

New matching rules: see docs/research/batches/w49ag.md "Proposed RULES.md lines" (4 lines).
Split corrections: none.
Merge items: none (all changes file-local; SPromptBarView overlay could replace m_data[0x8c] in include/frontend/widgetmgr.h later).
Proposed symbols.csv rows: none.
