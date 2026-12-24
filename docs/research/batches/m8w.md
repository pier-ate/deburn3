m8w (Opus): front-end widgets and screens. 3 new MATCH, 0 lost.

va | size | status | before -> after | builds | note
0x80BD0 | - | MATCH | 16 -> 0 | 43 | CExtrasCredits::Show: BLOCK_BORDER behind the two mode stores, the layer read in the middle of SetCurrentScreen, hi in equal arms
0xCC080 | - | MATCH | 8 -> 0 | 11 | LayoutPrompt: the sum in a local before the byte read, volatile on the first operand only
0xC1BD0 | - | MATCH | 17 -> 0 | 57 | CB3ChatDisplayComponent set-up: addresses and constants as locals in front of a BLOCK_BORDER, constants read from memory
0x85F70 | - | NONMATCHING | 17 -> 17 | 137 | OVER THE 60 LIMIT (noticed only afterwards). Best scratch form 7, in the note: only the layer's register is left
0xE5570 | - | NONMATCHING | 16 -> 16 | 21 | the score arm right with one store after the if, but row / parent then swap homes (30)
0xE7A70 | - | NONMATCHING | 20 -> 20 | 12 | 13 at best
0xCBE40 | - | NONMATCHING | 6 -> 6 | 24 | volatile / store orders / equal arms 6-16
0xD3060 | - | NONMATCHING | 6 -> 6 | 10 | 11-127
0x7C060 | - | NONMATCHING | 15 -> 15 | 12 | 20-111
0xBDD90 | - | NONMATCHING | 33 -> 33 | 18 | 33-88
0xC07E0 | - | NONMATCHING | 12 -> 12 | 11 | 12-34 (2 did not compile)
0x8BFF0 | - | NONMATCHING | 33 -> 33 | 31 | 30 at best (the known volatile form)

Read, not built: 0xEBE20 0xBEC10 0xEFF90 0xBBB90 0xC9460 0xCA8F0 0xE8BC0 0xE5B90 0xF1410 0xEF600 0xCF2E0 0xD2020 0xB53F0
0x837F0 0x759F0 0x82010 0xC9B00 0xD6D20 0xC8F10 0xDDCF0 0xED530 0xD8530 0xBCBA0 0xDF960.
Task 2 (0xCCC90 0xB6F90 0xCE2B0 0xD4C80): not attempted.

NEW RULES
1. Stores that sink below later ones: put the BLOCK_BORDER at the END of their block, behind its last store, not at the
   misplaced store. They sink because the scheduler's block runs on to the next call (0x80BD0: 16 -> 8 alone).
2. `hi = lo ? layer + 2 : layer + 2` after `lo = layer + 1` keeps hi from being merged with layer (0x80BD0 7 -> 0 with
   the layer read behind the current-screen store; 0x85F70 17 -> 12).
3. A sum of two loads followed by a byte load: the sum in a local before the byte read, with a volatile read of only the
   FIRST operand (0xCC080 8 -> 0; on the second 13, on none 15).
4. The game computes several addresses and loads float constants in front of a row of stores: name them all as locals,
   write a BLOCK_BORDER, then the stores in the game's order. An address that still moves down to its store gets equal
   arms on a live value. The constants must be read from memory (g_k.. in rdataconst.h, defined in a .nogl.cpp harness
   file): a literal, also in equal arms, is loaded behind the border (0xC1BD0: 17 -> 12 -> 15 with the border -> 0).
5. If a constant is read from memory at one place of a function, all its uses of that value must go through the same
   symbol, else the score keeps 2 (one game address, two of ours). Read it where the game loads it: for an inlined
   AddChild between the block pop and the node set-up (0xC1BD0).
6. A MATCH that uses g_feLobby and g_widgetMgr in one function fails only in the whole-program link (g_feLobby 0x5560F0 is
   g_widgetMgr.m_w61C0): use C_vt_003AC044.cpp's #define (0x80BD0).

CHECKS
progress.py --force and tuscore --cmp for every changed TU: 3 gained, 0 lost. argroles clean on the three, gate 0 errors,
annbind clean, switchcheck SAME. branchmap, fieldcheck and constset read NONMATCHING functions only: they had nothing to check.
gate's one [alias] warning (C_vt_003AB540.crt.nogl.cpp:16) is a misread: it takes the literal's `f` for a name.
Two relinks on ltcgfull_i16. First: 0xCC080 and 0xC1BD0 gained, 0x80BD0 not (rule 6). Second, after that repair: 4048 -> 4051,
0x80BD0 0xCC080 0xC1BD0 0x1824C0 gained, 0x12AD60 lost. 0x12AD60 is the known rename; 0x1824C0 (corona.cpp) is not from
these files (I did not look into it).

BEHAVIOUR: no difference from the game found or introduced.
MERGE ITEMS: none (no shared header changed). SPLIT CORRECTIONS: none. SYMBOLS: none.

FILES
src/frontend/screens/C_vt_003ABFB4.cpp, src/frontend/widgets/C_vt_003AB540.cpp, src/frontend/widgets/C_vt_003AB5A0.cpp
harness/frontend/widgets/C_vt_003AB540.crt.nogl.cpp (defines g_k3A7F34 and g_k3B168C without /GL)
notes only: src/frontend/screens/C_vt_003ABEE4.cpp, C_vt_003ABEEC.cpp, screens_030.cpp;
src/frontend/widgets/carstats.cpp, C_vt_003AB4E0.cpp, C_vt_003AB500.cpp, C_vt_003AB5C8.cpp
