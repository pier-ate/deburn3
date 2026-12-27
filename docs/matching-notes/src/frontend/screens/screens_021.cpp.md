# Matching notes: src/frontend/screens/screens_021.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const wchar_t kNoGoalText[] = L"---";`
0x003913F8 (p5x: a constant array in the game)

## 0x000818F0 C_vt_003ABEB4::Show

esc73: the goal list's three realigning functions (Slot0, Func_82010, RefreshGoalTexts) each held an aligned
object in their own body, which took WStrFormat 0x1B2FF0's EBX param (arg4) away in the whole program through
RefreshGoalTexts -> FormatGoalText -> FormatCountText -> FormatInt 0x589E0. The game realigns all three and keeps
EBX: its aligned objects sit in inlined helpers (SetArrows' end cases), so the objects moved there.
SetArrows(1) / SetArrows(2) of CB3TableComponent (widgets_009.cpp), inlined in Slot0 in the game.

esc44 wrapper for the draft Func_82010 (its CVec2 layout locals are in its own body).

## 0x000819A0 C_vt_003ABEB4::Slot0

A macro (historical: an inline_depth(0) region around WStrCpy would have kept a helper out of line; esc41 dropped that region).

The game calls the plain WStrCopy (0x1B2DF0, R6e) out of line here (esc41: was inline_depth(0) around WStrCpy).

## 0x00081BB0 FormatGoalText

FUNCTION: 0x00081bb0 FormatGoalText
h17d: 11 in the whole-program link, where LTCG sees the call-free SelectedTrackA/B -> FindTrackIndex ->
GetTrackNameId chain as pure. GetTrackNameId 0x158680 (camera/camera_001.cpp) writing its result through a pointer to
its own local makes it 0 there too (relinked).
h4l 106 -> MATCH: cases 19, 21, 22 and 24 set `text` and break to one WStrCopy after the switch; VC then merges case
22's car lookup into case 19's and leaves case 25, which copies for itself, alone. Tried before (97-274): a copy in
every case, a goto into case 19, the lookup as one inline helper, if / else instead of early returns.
Writes goal `goal`'s name (mode 0) or its current value text (mode 1) into `out`.

`CONV_STACK(out);`
goal=ECX, mode=EDX, out on the stack as in the game (esc73)

`WStrCopy(out, kNoGoalText);`
esc391 BEHAVIOUR FIX: every fallback is L"---" (0x3913F8, 0x81E55), was L"--"

`SGoalHook      hooks[5][2];`
+0x68C per row: the description's, the name's (m23w: two dimensions, 0x82010 8 -> 0)

## 0x00082010 C_vt_003ABEB4::Func_82010

FUNCTION: 0x00082010 ?Func_82010@C_vt_003ABEB4@@QAE_NXZ
m23w 8 -> MATCH: the hooks are a two-dimensional array, hooks[row][column], not hooks[2 * row + column].
Older notes: (m22w 8 unchanged, 24 builds: `m_2C = 0` at each place among the draw / drawText / row stores, plain, volatile and in equal arms, 8-85. m15w 8 unchanged, 40 builds: a `void **hook` walked in the for header (`i++, hook += 6`) gives the game's loop base, but DrawFeCellFitB then sits in EBX (19-23). m9w 8 unchanged, 33 forms: the walked pointer's base follows the second field reference in source order; dead stores and reads don't move it. m6c 8 unchanged, 7 forms with BLOCK_BORDER 29-52. m4c 8 unchanged, 36 forms: `m_2C = 0` as a volatile store after both .row stores gives the game's order but for that store, which then stands behind the draw / drawText stores; k2s 17 -> 8: the head stores as
plain assignments in member order, no AssignRef (the +0x674 / +0x638 addresses then hold EAX / ECX and every head value goes
through EDX as in the game). Left: the last `m_2C = 0` three rows early; about 100 forms of the hook stores: 8 at best.
Before: h6d 28 -> 17: the text scale
g_fe_56BD78 read at every use, no local (zero and g_k3A35C4 then take the game's XMM3 / XMM2). Tried on top, all 17: `neg` as
a local, the +0x674 / column addresses in locals, the head stores through pointers or references, every place of the two
m_2C stores. h4l 54 -> 28: the second loop
written through full member paths, cell by cell and then hook by hook, no row pointers (52); a climb over the head
block's statement order (42), then both AssignRefs first (28). Left: the m_630 / m_634 values take EAX/ECX (game EDX twice), and the last `m_2C = 0` is one row
early. Tried: inlined setters for the columns, cells, hooks and list (67-219), `nrow` as a pointer (77), AssignRef on
the column / m_680 / m_2C stores (28-47), other orders for the CVec2 locals (32-34).
w52i: returns bool true as the game (`mov al,1` at 0x82285; the caller 0x8198D ignores it). esc638 72 -> 64:
AssignRef on the m_630 and m_634 head stores.)
Builds the goal list: the column table, the name and description cells and the list widget.

`v->hooks[i][0].draw = (void (*)())DrawFeCellFitB;`
m23w: [row][column], not [2 * i + column]

The empty row of RefreshGoalTexts. The deleted CVec4 (conv.h) keeps the game's `and esp,-16` frame without being
an aligned object of RefreshGoalTexts' own body (esc73; an empty helper holding only the CVec4 lost the frame).

## 0x00082290 RefreshGoalTexts

esc504: forwarding inline for Show's SetHelp call (esc500 case 2): written in Show, whose CVec4 colours make it
an aligned holder, the call re-homes SetHelp 0xCA090's help (game EBX) to the stack.

## 0x00082350 CExtrasSlide::Show

FUNCTION: 0x00082350 ?Show@CExtrasSlide@@QAE_NXZ
f38e 6 -> MATCH: the goal scan is the inlined AllGoalsMet 0x828C0 body reading the group from the member the loop
has just stored (`m_movie = i; if (!GroupGoalsMet(m_movie))`): the index is then zeroed before the walker is
copied from the outer induction (`xor eax,eax; mov ecx,edx`), which no local-pointer or `i * 5 + j` form gave.
History (MVP draft: the call sequence, convention and loop match; the game's 60 constant stores to the local tables are scheduled differently (its xmm0..xmm2 hold 48/0.5/160 from the entry and the stores interleave with the loads) and its frame is 0xF4 (ours 0xF8, the four ints at F+4); tried: loop init (rolled), unrolled in table order, unrolled in the game's store order, CVec2 arrays with ctor temporaries (worse), reversed local declaration order, ids-first store order, CVec4 colour loop (all 202), goal pointer local (202), counting inner loop (232, worse); suspect: the game keeps this in EBX across the calls (push ebx after the constant loads) while ours pushes ESI/EDI at entry, so the loop/local homes differ; best score 202.
esc472: 202 -> 143: behaviour fix (the game clears this+8, m_08, before the group loop) and the goal scan written as the
game's pointer loop with `break` (edx = &met[i*5], ecx walks it, no `j < 5` re-test). Left: the conv verdict says
DIFF(regs): the game passes this in EAX and copies it to EBX after the constant stores (push ebx/esi/edi scheduled
late), ours takes this in EBX directly and pushes ESI/EDI at entry; SetHelp 0xCA090 also gets help on the stack (game
EBX). Tried: CVec4 colours -> plain float struct (112, but `and esp,-8`: the game's colours ARE 16-aligned at
A-0x40), CONV_ALIGN16_OBJ in the body (143) or in a call-free helper (112, -8 again), calling Show from a noinline
driver helper with an escaping CVec4 (this goes to the stack, ret 4: 125). Next: find why LTCG gives this EBX-direct here)
esc504: answered by esc500: SetHelp written in the aligned body; through ExtrasSetHelp both conventions are SAME (this
EAX copied to EBX after the constant stores, help=EBX), frame 0xF4 as the game, 143 -> 111. Left: the XMM choice of
the constant stores (game: 48 in XMM0, 0.5 in XMM1 from the entry, XMM2 the rotating temp; ours rotates XMM0).
f12d 111 -> 15: the table stores in natural index order (the scheduler itself sinks the 48s and emits the game's
y0 y1 y2 x0..x3 y3 order: 69), the pivots block between positions[0] and positions[1] (0.5 then owns XMM1 from the
entry and the temporaries rotate in XMM2 as in the game; pivots after the positions: 56, after the colours: 69), and
the loop's colour stores through `CVec4 *c = &colours[i]` (the induction pointer is then anchored on .z as the game's
`lea edi,[esp+0xc8]`; direct colours[i].x stores anchor it on .y). Left: the game zeroes j before `met` is copied
(`xor eax,eax; mov ecx,edx`): j declared first, or both in the for header, flip the convention (this arrives in
EBX, frame 0xF8: 126); the help text goes through EAX and is stored before the list push (a named text local and
the three stores inside ExtrasSetHelp: no change).
f15a 15 -> 6: ExtrasSetHelp stores the text LAST (list.pos, list.count, text): the text then stays in EAX and its
store is emitted before the list push, as the game's. Left (2 moved rows): `xor eax,eax` (j) before `mov ecx,edx`
(the met walker). Every form that initialises j before met (declaration order, for header, while / do-while, an
explicit group pointer, unsigned j, `!= 5`, met++ in the body) lets c2 merge the two inductions into
`cmp [ecx+eax],bl` with a zero register from the entry (127-139, the convention flips with it); index forms
(met[j], g_calculatedData.m_targetMet[i * 5 + j], a bool[][5] view) do the same; met first with while / do-while: 6, `met++, j++`
8, unsigned j 9, a down counter 18.
f18a (6, nothing moved): the scan as a forceinline helper keeps the walker first too (HasOpenGoal(const bool *) with
a for header 6, with met++ in the body 8; taking the group index 127; DimIfOpen(met, colour) 15); `met` named
before the m_movie store 8.
Opens the extras slide: resets the fade when the front end is on its previous screen, makes this
slide current, shows the background fader, the header, the goal group icons (dimmed for a group
with an open goal) and a blank help bar.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
