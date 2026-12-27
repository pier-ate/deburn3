# Matching notes: src/hud/scorelist.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`static const wchar_t kEllipsisText[] = { 0x2026, 0 };`
at 0x00389948 (q24x: a constant of the file, not a literal, which is one object for the program)

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

`#define g_fe_4608F4 ((void *)g_strikePipLayers[1])`
0x004608F4 icon texture (b6x)

CFeTexDict::Alloc (0x1C6850, render2d/batch2d) expanded: the game inlines it into Init's three sprite
allocations and calls the out-of-line copy from Func_58F80 (w32c: one `inline` definition could not do
both; the real body is the out-of-line one, this is the expanded form).

## 0x00058AD0 CB3HUDScoreList::Init

FUNCTION: 0x00058ad0 ?Init@CB3HUDScoreList@@QAEXXZ (h7d 225 -> MATCH: the real SetText in the harness 225 -> 185; both bars
through the inlined SetSplitBar with the sprite re-read from m_bars[] 185 -> 69; the racer loop's own counter `k`, not the
sprite loop's `i` 69 -> 50; m_50 cleared by a do-while, which gives its zero a register of its own 50 -> 0.
History before that: w51r 233 -> 225: the title text is read at the call, `SetText(.., g_textBank->strings[id])`, no `text` local (the game loads g_textBank after the colour join and stores colB right after the first three pushes; with the local ours loads it before the pushes); tried, no gain: a file-local `const CVec2 &` wrapper for pos/pivot as expression temporaries (233: the first/last block order is unchanged, pos/pivot stores still come before colB's), colA/colB/t declared at function scope (225, the frame stays 0x58 vs 0x68: t and colB still share one slot in ours, the game has t 0x40 / colB 0x50 / colA 0x60 apart), `for (k < 5) m_50[k] = 0` instead of five stores (259: ebx stays the zero register, the game zeroes the five stores with ECX and `xor ebx,ebx` after them). Left: ours hoists 210.0f into XMM6 (a free register in the loops; the game has XMM6/XMM7 as loop temporaries, the `(g-g)*32` product in XMM6, and reloads 210.0 per use), slot layout of colA/colB/t, the zero register of the m_50 stores. Older: w49ab 233 re-measured, insns 302 = 302, frame 0x68 vs 0x58: the game has 0x10 more (colA at the top of the frame, t 0x40, colB 0x50, pos/pivot 4-byte pairs); declaring colB before colA changes nothing (slot order follows use, not declaration); ours hoists 210.0f into XMM6 before the first loop (+1 insn row) where the game reloads it per use; esc616 373 -> 339: both bars' u/v through
`float *uv = &s->u` (hud/laptimer's esc107 form). Older: written from the disassembly; 272 diff lines from register homes: the game spills the view pointer to [esp+0x14] (ours keeps it in EBX), uses BL as the loop-1 flag temp, keeps n in EDI/EBX differently and has a 0x68 frame (ours 0x78: one extra CVec4 slot); inlined CFeTexDict::Alloc (harness: inline copy + pointer pin) matches in shape; tried: bool temp for racer flag, CVec4 t temp vs direct; esc441 429 -> 373: the driver's inline Alloc now has render2d/batch2d's FeMoveBlock link form (`used` read once, `b->next = used` in both arms: the game's two `mov [eax],ecx`); costs 0x58F80 1259 -> 1291 (it calls Alloc out of line); left: view in EBX (game spills it to [esp+0x14], then BL holds the finished flag), frame 0x78 vs 0x68; tried: the tail bar sprite in its own block (no change), H13_SETTEXT_SAME (372, 0x58F80 1298))

## 0x00058F70 CB3HUDScoreList::Update

`static __forceinline void HudNCpy(const UTF16 *src, UTF16 *dst, int size)`
i5p: source first, 0x58F80 517 -> 496

esc682 (esc568 wrapper): Func_58F80 holds CVec4 locals; its direct IntToWStr call took the hub's dst=EAX away
in the whole-program link (build/agent_esc682/scan1.py).

A new sprite in the widget's text and icon pool, for a row of the list.
matching (m62x): the parent is a parameter and the pool is read in here (0x590E5: root first, then the pool); see Func_58F80's note.

## 0x00058F80 Func_58F80

FUNCTION: 0x00058f80 ?Func_58F80@@YGXPAVCB3HUDScoreList@@@Z (m62x 249 -> MATCH, plain C++. (1) 249 -> 56: there is no `buf` local, the
text's address is written out at each use: a named pointer took EBX from w, the common value the compiler makes has a lower key, and
w, slot, racer, index and dict get the game's homes without the three exposed locals. (2) racer before index, slot before pos, the
sign behind the negation: 36. (3) CFeTexDict::FreeInline and AllocRowSprite with the parent as a PARAMETER and the pool read inside: one
value more in the block of the call, so `list` ties with `next` and is coloured first: 0. m57x-m5c's forms are in git.)
Written from the disassembly: the race standings, one row per unfinished racer in position order
(name left, distance to the finish or a retired icon right).
