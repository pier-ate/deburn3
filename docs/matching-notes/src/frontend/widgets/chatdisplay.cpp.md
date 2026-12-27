# Matching notes: src/frontend/widgets/chatdisplay.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000C1970 CB3ChatDisplayComponent::Func_C1970

CGt2dFrame::AddChild (0x1C1530) expanded: the game inlines it here.
esc473: the block pop is an early-return helper (game `cmp eax,ebx; jne; xor eax,eax; jmp`, as
C_vt_003AB4C0's FeTakeBlock).

The node's set-up; `one` (1.0f) is read by the caller between the block pop and this (m8w).

## 0x000C1BD0 CB3ChatDisplayComponent::Func_C1BD0

m8w 17 -> MATCH (57 builds): the header's stores in the game's order with the extent copied as two integers (12), the
three addresses and the constants 10.0f / 1.0f as locals in front of a BLOCK_BORDER, the first two addresses with equal
arms (15; without the arms 16-29), and both constants read from memory (g_k3A7F34 / g_k3B168C[0], defined without /GL
in the harness: a folded literal is loaded behind the border, 15) and 1.0f read between the block pop and the node
set-up. The game's 0xC1C75 and 0xC1CD1 read the same 0x3B168C, so all the 1.0f of the function go through it.
FUNCTION: 0x000c1bd0 ?Func_C1BD0@CB3ChatDisplayComponent@@
History before the match (i8x 20 -> 17:the first row's flag written off `this` (i8a found it with a `table ? table : 0` base: the same code); 96 forms with the extent copy's place and form: none better; h14w 22 -> 20, the link's score: the driver's two draw callbacks no longer fold; 577 store orders: one point better at most, not kept; h6w: 16 store orders, 26-58, none better)
h5w 38 -> 22: the cell callbacks indexed as cellData[i * 2 + k] (26: the row loop matches), the table header as one
typed struct (22 in this store order; a 420 s hill-climb over 14 store positions: 21, not kept). Left: the header
block only: the game computes &colData, &cellData, &rowData in ECX / EDX / EAX first and loads extent between the
pointer stores. An inlined Set() with 3 or 7 parameters: 37-39 before the callback change.
esc473 284 -> 38: (1) the inlined AddChild's block pop is an early-return helper (TakeBlockInline: the
game's `cmp eax,ebx; jne; xor eax,eax; jmp`), the node set-up with `block++` first and the parent store
first, and the caller's second rectangle reset goes through m_root read once (ResetRectInline(m_root):
two reset blocks with the m_root store between, as the game); (2) the row arrays are this-relative
MEMBER arrays indexed by the loop counter (cells[2][10] at +0x1B0, callbacks[10][2] at +0xC0, buffers
[2][10] at +0x7F0, as macros over `this`), not local base pointers: the compiler then builds the game's
three walked pointers and spilled countdown itself, and keeps 0 in EBX (local base pointers: 143/146);
(3) tex read before the flag stores. Left: scheduling of the +0x24/+0x28/+0x20 lea/stores around the
+0x858 copy, and the callback IV base (game edi+0xD0 = [i][1].text, ours edi+0xC4 = [i][0].text; a
switch gives 0xD0 but switch code, 121; arms setting only `cell` + common stores: 126). Tried also:
int-split copy of +0x10 (same), +0x20 store next to +0x30 (40).
f9d: the stores in the game's literal order (+0x24, +0x28, three 10.0f, +0x20, +0x10, [+0x30], 0x18, 0x1C, 0x2C,
+0x14 as two int copies) 40; with the +0x30 store through a `widths` pointer 47; the pointer form alone 42.
esc197 304 -> 284: g_feFade.m_texDict.m_textureId read once into a `tex` local (the game keeps it in ESI
across both Allocs; ours reloaded it). Its 9-entry column loop already matches the game's shape.
Left: the game keeps the constant 0 in EBX (`xor ebx,ebx` at entry, bl stores, `cmp eax,ebx` in the
expanded AddChild) and stores the 1s as immediates; ours puts 1 in BL and tests with `test`
(tried: `block->next = 0` in the !u arm, no change); the game's row loop is a countdown with three walked pointers
(long buffer, cell, callback; the short buffer read at [long-0x28]) and one counter spilled at
[esp+0xC], ours indexes (133 diff lines). Tried: switch vs if/else-if for the cell arms,
array-indexed rows, five walked pointers (worse), peeled first entry of the 12-byte table.
Set-up of the log widget: allocates the two sprites and the clip node, lays the box out
(0xC1630), and gives the ten rows their two text cells (colour, height 23, the small font, the
row's short/long buffer holding a space) with the cell draw callbacks.

`Raw<SLogTable>(0x10).rowData[0].flag = false;`
i8x: off this, not `table` (20 -> 17)

i * 2 + k, not [i][k]: the walked pointer then starts at the second column (h5w: 38 -> 26)

## 0x000C21F0 CB3ChatDisplayComponent::Func_C21F0

FUNCTION: 0x000c21f0 ?Func_C21F0@CB3ChatDisplayComponent@@QAEXH@Z (h15w MATCH 6 -> 0: FeWrapLine takes the font first; esc573 tried: cursor declared at the
top, `while (true)` (113), the text through a `**pc` pointer, text+font locals (6); permuter 600 s mix: 6;
convverdict's FeWrapLine DIFF (ours lacks ECX) is a probe artefact: the call set-up rows agree; esc252 124 -> 6 (ddc's form): next/buf declared at the top, guarded do-while over a row pointer walking down from +0x818 + n*4 (name row = row[-10]), `from` copy of cursor after FeWrapLine; left: the game loads cursor before g_graphicsManager.m_fontSmall for FeWrapLine (a font local: no change); before: frame 0x88 vs 0x8c: the game spills the row counter i and keeps `next` in EDX across the memcpy (len in EBX), mine keeps i in EBX and reloads next from the stack after the stores; the rest of the shape and XMM4 limit match; tried: i>=1, i outside for, split condition, end local, cursor assigned before the copy; esc322: the game's other FeWrapLine site 0xC2162 loads the font first, this one the cursor first (loop head); `line = cursor` local, font local, `CFont *&` font reference, `cursor` through a pointer or a reference local, text+font locals: all score 6; class: argument load order at a loop head, best score 6)
f3b (still 6, 11 variants): the tail of the inner loop as an `if (*next != 0) { .. }` block, a forceinline
WrapSmall(cursor, text, limit, next) wrapper, text/font locals assigned at the loop head, `&cursor` in a pointer
declared outside the loop, no `from` copy (cursor read directly), `rest = next` local, `*cursor` in the first
break test, the result kept in a float: all 6; a loop-carried `text` local 32, a by-value wrapper 51.
The widget keeps two parallel tables of text rows: short strings (+0x7F0, 0x22 bytes each) and
long ones (+0x818, 0x80 bytes each, one-based from this side). Every long row wider than the box
is cut to its first wrapped line; the remainder moves down one row at a time through the rows
above it, the short rows alongside.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
