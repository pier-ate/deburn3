# Matching notes: src/cg1/online/pool.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

online/pool. Part of spheretree.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x001BEF30 CPool::Init

FUNCTION: 0x001bef30
Carves `memory` into `count` aligned elements of `size` bytes and chains them; each one is
filled from `init` when given.
g21: memoryBytes (the bytes available at `memory`) is never read here, and LTCG drops it from the convention
(EAX / EBX / ESI + 3 pushed, ret 0xC as the game); the callers' argument expressions are what the game's
code shows (InitPoolView2D 0x1C17F0 42 -> 9, InitSpriteView 0x1C6660 MATCH without a volatile). In the
whole-program link this function lost EBX to two aligned holders above InitSpriteView (loadscreen 0x63050's
deleted __m128 temporary, hud/timewidget Construct's CVec4 locals): fixed there, 58 -> 17.
k3s 17 -> MATCH: m_stride and m_count stored in both arms of `if (init)`. Only the pair works (m_stride alone in
both arms, or m_count alone: 17). About 50 other forms (loops, declarations, types) had left the EBP / EDI swap.
