# Matching notes: src/frontend/widgets/totalwins.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q18x) the game multiplies twice: `x * 0.25f * 0.5f` is folded to 0.125, a product in brackets is not

esc535: a CVec2 temporary built in a call's argument list (the original's `&CVec2(..)`).

## 0x000CD350 C_vt_003AB580::Setup

FUNCTION: 0x000cd350 ?Setup@C_vt_003AB580@@QAE_NPBUCVec2f@@0@Z
(h6w 8 -> MATCH: the harness has to escape &g_textBank, as the whole program does; the source already matched in the
whole-program link. Earlier notes: h5w 68 -> 33:the bar through the inlined SetSplitBar with its size stored through a CVec2 pointer; 8 once SetPromptText takes (font, pos, pivot, colour, a, b, c, height, text, d, maxWidth): the two u / v zero stores then sit two instructions early, tried 10 forms of them (24-80); before: esc567 74 -> 68: the setup stand-in file no longer escapes &g_textBank (tools/escprune.py);esc387 111 -> 80: the game reads left/top (top + 1.0, sharing texScale's 1.0) and zeroes u/v BEFORE it divides for texScale, so `barTop` and the two zero stores come before `texScale`, all after the heap bumps (barTop then texScale before the stores 99; texScale before barTop 119). Left: XMM numbers only (game 0.5 = XMM5, midY = XMM4, grid width = XMM6; ours XMM6/XMM5/XMM4), the h*0 load order and the push order of SetPromptText's args. Frame 0x18 like the game (esc47: pos/pivot in a block). Tried before: CVec2f struct copies for the rect, texScale before the heap, u/v scale temporaries, early barX/barY, pivot hoisted; esc535 80 -> 74: title text read into a local first + pos/pivot as TempVec2 argument temporaries (temporaries alone 80, title local before named pos 77); left: the game pushes FLT_MAX before the draw store and loads the title before `push 0`, ours after the pushes)
Lays the tally widget out in the rectangle (a = top-left, b = size): six sprites (title text,
two names, two numbers, a backing bar) and the two number buffers; LayoutTexts fills them.

`{`
esc535: the title read first, pos/pivot as argument-list temporaries (80 -> 74)

## 0x000CD560 C_vt_003AB580::Release

FUNCTION: 0x000cd560 (h13w 13 -> 0 with FreeInLoop, f38n's body, which f38n had not applied; the notes below are older. w21d: twin 0xCB560 (matched, FreeInline in a loop) reads m_layer INSIDE the loop and hoists nothing (`shl edx,4; lea esi,[edx+esi+4]` per iteration), so it cannot show the game's hoisted `mov edi,eax` form; twin 0x1C1610 is the same free body out of line; nothing to port; only the hoisted block-list offset differs: game `mov edi,eax` + in-loop `lea edx,[edi+ecx+4]`, ours hoists layer*16+4; tried: short layer 27, pointer walk + down counter 14; esc204 (fieldcheck FIELD lead, same addresses: not a wrong field): open-coded Free through a CFeHeapLayer pointer gives the game's `mov edi,eax` but adds +4 to every list access (13), list pointer first 13, `(int *)&layer + 1` 13, m_layer read per call 35, pointer walk 14; esc283: FreeInline 13; open-coded with `int off = m_layer * 16` and list = (char *)m_layers + off + 4 gives the game's loop body exactly (lea edx,[edi+ecx+4]) but loses the `mov edi,eax` copy (movsx edi directly) and moves the pushes (18; off after the m_active store 16); suspect: the shape of the inlined FeFree stand-in in harness w3b_feheap.h, not this body; best score 13)
The game hoists only layer*16 out of the loop and adds the block-list offset in the loop (`lea edx,[edi+ecx+4]`); with FreeInline LTCG hoists layer*16+4 (the same difference as 0xEEFD0).
f38k (still 13, 55 forms through a TU-local forceinline copy of Free, build/agent_f38k/cd560_a.py .. cd560_g.py):
every spelling of the list address is canonicalised to m_layers + (layer*16 + 4) before the hoist: a CFeHeapLayer
*slot local + `&slot->blocks`, `(m_layers + layer)->blocks`, `&(&m_layers->blocks)[layer * 2]`, raw byte sums in
both orders, a layers pointer local, the list / slot / layer passed by pointer, reference, `*const &` or `const
int &`, nested helpers, a member Free on a second base class (this adjusted by 4), unsigned / short / char index
types (24-27 with a narrow type). List declared before block: 25. What does give the game's head and loop body: a
LIVE use of m_layers[layer] in front of the loop (`m_active = m_layers[layer].mode != 0`: `shl eax,4 .. mov
edi,eax`, `lea edx,[edi+ecx+4]`), i.e. layer*16 as a value computed before the loop and only +4 added inside; an
unused slot / mode local, an empty if and a branch on the just-cleared m_active are removed too early to leave
it (13). 0xEEFD0's `shl` sits behind the count test, so the game's value is a hoist, not a statement.
f38n (still 13; docs/research/batches/f38n.md): a Free body with two pointers, `CFeHeapLayer *slot =
&m_layers[layer]; CFeBlockList *list = &slot->blocks;`, the used-list store through `list` and a heap access
through `slot->blocks.heap`, scores 0 here (slot has two uses when the loop is optimised, so only layer*16 is
hoisted, and the heap address is then found equal to list). Not applied: the same body breaks every straight-line
single expansion (the real out-of-line Free 0x1C68C0 0 -> 45 and 0xEE490's conditional singles 52 -> 75 take the
slot as base), and 22 body forms give either the loop or the straight-line code, never both. The game groups
layer*16 with +4 at none of its 100+ inlined sites (build/agent_f38n/scan2.py), so the cause is not in one caller.
Slot 1: free the six sprites (FeFree inlined).

The two numbers shown (0x004D4960) are a member of g_game.crashSetup2P, past the CRaceSetup part
(game/teamcrashtally.h, f42h: the view moved there). f42d: they must be read as a member of the g_game object
(symbol + offset + 4i), not as a stand-alone `int g[2]`: only then does the strength reducer hang the read off
the `this`-relative walker (`mov eax,0x4D4928; sub eax,this` .. `[eax+edi]`).
The member offset must also split as the game's does: the game's constant is 0x4D4928 (= the numbers - 0x38),
i.e. the innermost object starts at crashSetup2P + 0x190 and holds the numbers at +0x38, the same offset as
CTallyTextView::numbers, so both reads share the `0x38 + 4i` induction value (one member at +0x1C8: 23, the
walker starts at m_sprites instead).

esc510 (esc501): the call goes through a forwarding forceinline helper so IntToWStr keeps dst=EAX, value=ECX.

## 0x000CD5E0 C_vt_003AB580::LayoutTexts

FUNCTION: 0x000cd5e0 (f42d 79 -> MATCH: (1) the two numbers read as a nested member of g_game.crashSetup2P whose innermost offset is 0x38 (see STeamCrashTally above): 79 -> 12, with every array indexed (s_columns too; a stand-alone `int g_fe_4D4960[2]` gets its own pointer, in any loop form: 79-167); (2) `float c = s_columns[i]; x = c * v->width + ..` loads the column first (12 -> 6; both orders of the one-line product load the width first); (3) the text scales as `g_fe_407880 / spr->size` (CVec2 operator/) not CVec2(a.x / b.x, a.y / b.y): the last scheduling row (6 -> 0). Older notes: f10d: the game has three induction values:the s_columns pointer in [ebp+8] (also the exit test, cmp 0x397280), the name walker in [ebp-8] and the numbers walker `this+0x38+4i` in EDI, with g_fe_4D4960[i] read as [EDI + (0x4D4928 - this)] (i*4 rewritten on the numbers walker), which gives that walker one more use than `this` and so EDI (this EBX); ours gives g_fe_4D4960 its own pointer in [ebp+8] (walker EBX, this EDI). s_columns[i] indexed again: 125 (one i*4 counter for s_columns and g_fe_4D4960, numbers walker apart). Next: a form where only g_fe_4D4960 hangs off the numbers walker. esc510 143 -> 79:the IntToWStr stand-in clobbers XMM0-7 (the game spills x around the call and loads 0.7/1.2/2.0 per iteration: 116), IntToWStrFwd forceinline forwarder (dst=EAX/value=ECX, conv SAME), s_columns walked by a pointer (85), yB before the pivots (79). Left: callee-saved homes swapped (game this=EBX pushed first and loaded at once, m_sprites walk in EDI; ours this=EDI, walk EBX, all three pushed at entry) and the g_fe_4D4960 offset IV (game `0x4D4928 - this` in [ebp-0xc]). Older note: the body's calls and structure agree, but the game takes `this` from [ebp+8] into EBX (ret 4) and reuses that slot as the table pointer, with only 0.5/1.0 hoisted; ours has this in EDI (as a member with an aligned caller), hoists 0.55/2.0/0.7/1.2 into XMM5-7 and walks the arrays by index; tried: CVec2 aligned caller, CVec4 caller (adds and esp,-8), index loop)
Writes the number under each column's player name (the name above, the number below).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
