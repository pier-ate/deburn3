# Matching notes: src/frontend/online/C_vt_003ABE7C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const CVec2 kScrollBarOriginPixels(krListX + krTablePixelWidth + 8.0f, krGameListAnchorYInPixels);`
0x0056EA90 600 112 (q28x: the second term is loaded first, 0x298D00)

Requests the next page of the game list. Func_9C360 and UpdateList hold aligned CVec2/CVec4 objects of their own;
a call written in an inline helper carries no aligned context (esc500), so ListGamesRange's LobbyParseInts
0x1B8EF0 keeps its EBX parameter in the whole-program link (esc570).

## 0x0009C360 COnlineScreen3ABE7C::Func_9C360

m4p (10): AssignRef on the clears 10-26, hand-written copy loops 21-103; 17 forms.
m14l (10): the second entry or its name in a local at five places 10; destinations in locals 41, the clear path first 311.
m10l (10): equal arms / references on the copied names, loop heads, volatile page stores 10-126; 18 forms.
FUNCTION: 0x0009c360 ?Func_9C360@COnlineScreen3ABE7C@@ (m17s 10 -> 0: the name copies written out with a renamed walker, and a.m_3C stored
through b, the base of the stores in front (55 forms). Older: esc252 140 -> 10 (ddc's form): the title length as an index loop `while (title[len] != 0) len++;` before `text = g_feFade.m_strings.m_next; g_feFade.m_strings.m_next += len + 0x20;` (the heap load now follows the loop), strcpy to `(char *)this + off`, and the two tables as one list (b = list[n + 9], a = list[n] declared after b's stores); left: the strcpy intrinsic's address operand order ([eax+esi] vs [esi+eax]) and one push placement before the 0x243215 call (ddc 10 too; esc278: strcpy to &RawAt<char> or to a named dst local, `a` declared next to `b`, a named b.name local: all 10); esc153 181 -> 173 from the by-reference ShowTextPanel height; esc177 173 -> 141: the two name copies are the strcpy intrinsic (`sub ecx,eax; lea esi,[ecx+0x15C4]` pointer-difference loop), and the SelectRoom stand-in now uses this. Left: the text-heap pointer is loaded before the title WStrLen loop (game: after it, EAX; moving the load after the loop, as a statement or via an inline allocator, strength-reduces the loop to a pointer walk, 169); Func_9E160 gets this in ECX (game EAX; that callee is unmatched); the tail reloads this into EAX not EDI. Earlier: the game keeps this in ESI and a zero in EBX for the whole body; tried: do-while pointer walk (rolled the loop), CONV_STACK_THIS; best score 141)
m13l (10, unchanged): other strcpy forms, equal arms, title loops 10-126.
Opens the friends list (the "join friend" screen): allocates the screen's text blocks, shows the
title, the help bar and the text box with its panel; remembers the host and room names of a game
being joined and asks the lobby to move to its room, or else clears both tables and asks the
lobby for the list of games.
f38u (all 10): the second sprintf's `push edx` stays below the b-entry stores with both entry clears as inline
helpers, either one alone, the b tail stores as an inline, `a` declared first, a name-pointer local, and the
b tail stores + `a.m_3C = 0` as one inline or one comma statement.
esc326 class: SIB base/index order of the strcpy copy loop (esc316 skip class; the game's other three strcpy
loops at 0x6CD06/0x14B6C0/0x1D2B5B have ours' order) + one push scheduled late; a hand-written `*d++ = *s++`
loop compiles to the same 10, an explicit `s[diff]` / `*(char *)(diff + (int)s)` difference loop 22.

esc121: the header-inline ShowTextPanel (frontend/textpanel.h).

matching (m17s): the two copies written out; the walker under a second name (equal arms) is numbered behind the
distance, which gives the game's `[s + off]`. The equal arms on `diff` keep the game's sub / lea pair apart.

`(&b - 9)->m_3C = 0;`
a.m_3C (m17s: reached from b, like the stores in front; the push then moves up as in the game)

## 0x0009C910 OnlineListGameCb

FUNCTION: 0x0009c910
m14s 16 -> MATCH: m12l's form (pair as one 8-byte copy, `k = m_count * 9` as index) lacked only the `lea` of the store's
address. The address in a local that the store uses in two arms, with the address itself in the condition, keeps it; no `?:`
in its initialiser, which brings the `add esp,0xC` in front of it. Earlier notes: docs/research/batches/m9l.md, m12l.md.
Lobby game-list callback (cdecl; `screen` = the user pointer): for a game of kind 4 (the low three
bits of `kind`) on a known track, appends an entry to the screen's first table. The entry is usable
(valid) unless its value is too far from the lobby's "fles" value for the difficulty class (g & 0xFF:
1, 2, 3 = 1000, 2000, 5000).

m14s, only for the match; the #else says what it does. i and j are neighbouring stack parameters here.

## 0x0009CB10 COnlineScreen3ABE7C::IsEntryJoinable

The join screen's tables and counters as UpdateList (0x9CB60) uses them. Typed members, not RawAt<T>: VC then knows
that a store into one table does not change another one and moves loads across it, as the game does (i8o).

IsEntryJoinable's test (0x9CB10) expanded in UpdateList. Every field goes through the full table path: an entry
reference kept its address in a register (i6o).

SetRowLabel (0x9E740) through a wrapper without aligned objects (esc43/esc44): called from UpdateList's
aligned frame it would otherwise take `this` on the stack and lose its match.

esc602: UpdateList and Slot0 (both realign16 in both binaries) call Func_D4700 / Func_D5DA0 through inline
candidates. Written directly, the calls took AddHint 0xD3F30 / Func_D45E0 0xD45E0's EBX `this` away for the
whole program (keep-ddmin round 3 named this object; no single stubbed function fixed it, the two wraps together
did). esc568's rule; the twin screen C_vt_003ABE74 needed it in ShowResults.

m3p: the equal arms leave no instruction. The test is one more use of `sprite`, which then gets EDI for the whole
block; without it the constant 0 keeps EDI and the sprite is spilled (score 106).

## 0x0009CB60 COnlineScreen3ABE7C::UpdateList

FUNCTION: 0x0009cb60 ?UpdateList@COnlineScreen3ABE7C@@QAE_NXZ
(m3p 55 -> MATCH: the "no games" text is ShowTextPanel's caption arm, with one equal-arm argument in ListCaptionText)
Per-frame refresh of the game list: once the lobby request has delivered its entries (the
callback 0x9C910 filled the first table), copies them to the second table, rebuilds the rows,
colours them by whether they can be joined, moves the selection highlight and the scroll
markers and shows the help text. After 60 frames without entries it asks the lobby again.

## 0x0009D490 COnlineScreen3ABE7C::JoinEntry

esc66 (esc44 wrapper): called straight from Slot0's aligned body, FormatWithText 0x62B00's callee WStrFormat
0x1B2FF0 lost EBX in the final link (tools/ebxhunt.py).
esc575: Slot0 is an aligned holder (the by-value CVec4 copy temporaries of its colour stores, esc570), so every
sound call written directly in it carried the aligned context down to FindSound 0x1C9E50, which lost its EBX param
in the whole-program link (ltcgfull sublink audioengine + C_vt_003AD188 + C_vt_003ABE7C). The g_sfx calls go through
these forceinline helpers (esc500/esc568: a call written in an inline candidate carries none). Moving the colour
copies into a helper instead also fixed FindSound but shrank Slot0's frame by 0x10 (harness 109 -> 230).

The CVec2 temporary of Slot0's written-out ShowTextPanel, out of Slot0's body as in C_vt_003ABE74 (esc570).

## 0x0009D580 COnlineScreen3ABE7C::Slot0

FUNCTION: 0x0009d580 ?Slot0@COnlineScreen3ABE7C@@ (MATCH k2o, also in the link: 0x62B00 takes (dst, fmt, text), 2 -> 0. History: i8a / i8o 109 -> 8: `fmt` as `X ? X : 0`; best score 109 (95 with the old opaque 0x1B81B0 stand-in); esc151: the text box in the join-result arm calls SetupTextBox through m_30 as BuildText does, 144 -> 140)
k2o 8 -> 2: the harness's Join stand-in reads the request instead of keeping it.
esc410 (140 -> 109): the GetPads loops as `bool pressed = false; if (p) pressed = .. != 0; if (pressed)` (the
game's setne/test, as C_vt_003ABE14), 140 -> 97; the help text as one SetText call per arm (the game's three
arms load into EAX/ECX/EDX and share the push tail), 97 -> 95; 0x1B81B0's stand-in a pinned (this=ECX) leaf that
keeps ECX (the game's `mov edi,ecx` after the call) plus JoinEntry's request store order a,b,c,name,password.
Left: the FormatWithText load order (as 0x9E880, its +2 bytes shift every jump), `oldPos` in EAX vs EDX, and the
request.b store one slot early. Tried here: ternary SetText argument (same), cursor declared before oldPos (same),
store orders a,b,password,c,name (117) and the original a,password,b,c,name (121 with the pinned stand-in).
Per-frame update of the online game list screen (vtable slot 0). Only runs in front-end phase 5.
m_state: 0 browsing the list, 1 waiting for the join result, 2 closing (after "back"),
3 starts the join (password entered), 4 the search text box, 5 the password dialog.
Shared tails: the lobby error (cases 1 and 3) and the two ways out of the screen (state 0's
"back" and state 2's) are goto labels.
NONMATCHING: frame, convention, case order and every call sequence agree (295 of 798 diff lines left,
most of them displacement-only after the first real difference). What differs: (1) the FormatWithText
argument load order (same as 0x9E880); (2) the text-box parameter block stores in case 4 (game: offset.y,
a, b, offset.x, scale, font, size; ours another order) and texture/box homes (game EBX/ESI, ours ESI/EDI);
(3) case 3 loads g_fe_463B74 early (ECX) and the stand-in of 0x1B81B0 keeps ECX in the game
(`mov edi,ecx`); (4) scheduling of the m_b38 / m_started loads in case 1; (5) padding before the GetPads
hk2_20 (score 140, no change): the game's GetPads loops test `p->menu.rep[14].pressed` as setne al/test al
(a bool from `pressed != 0`, as in C_vt_003ABE14.cpp:216), ours cmp/jne; the join arm loads fmt before this+0x1274
in the game (ours loads dst first). Untried: `bool hit = p->menu.rep[14].pressed != 0` inside the null test.
loops (`lea esp,[esp]` vs `mov edi,edi`).
tried: bool IsEntryJoinable (loses its own match, `mov al,1`), (char) casts at the call sites (kept);
function-scope request/name locals (frame 0x84 -> 0x94, kept); text select as nested ifs vs the
IsEntryJoinable-style condition (the latter kept); Up/Down as separate returns vs one shared highlight tail
(shared kept); do/while colour loop; request store orders.

esc121: ShowTextPanel (frontend/textpanel.h) written out: the panel's texture read, then
BuildText's own read (`root`) and its store order.
(the header inline itself is declined in this large function: a call, 326)

esc151: through the member, as in BuildText.

## 0x0009E160 COnlineScreen3ABE7C::Func_9E160

FUNCTION: 0x0009e160
esc273: matched by writing the j==2/3 arm's Label.text = 0 first (moves the zero's xor ahead of the
cell index lea); the header row reads g_onlineColCaptions (0x3938F0), not g_onlineRowTexts2.
Earlier fixes: entry block in ddc's sequential store order, cell index `i * 5 + j` at every use,
Bar(i - 1) per statement, g_fe_557740 as two 8-byte integer struct copies, rowData[2].x/.w = 10/105.
Lays the five-column table out: the column and row tables, then for each of the ten rows the
cells, labels and bars (row 0 is the caption row; column 0 holds the row's highlight bar).

`Label(i * 5 + j).text = 0;`
esc273: first in source (the game still stores Cell.draw first)

## 0x0009E880 COnlineScreen3ABE7C::Func_9E880

FUNCTION: 0x0009e880 ?Func_9E880@COnlineScreen3ABE7C@@ (MATCH k2o, also in the link: 0x62B00 takes (dst, fmt, text), called through JoinFormat. History: w54b: the text array and name as one local struct (text first 14, name first 18), fmt before the store and dst inline in the call 27; the load of this+0x1274 is still hoisted above the text[0] store (the game keeps it after: an address-taken stack slot store the game's load cannot pass); only the FormatWithText arg load order: the game loads the text bank/fmt chain, stores text[0], then loads this+0x1274 and pushes it after the add esp; ours loads this+0x1274 first; tried: fmt local, dst local, array assigned vs initialised, inline fmt; esc84: fmt local before an assigned array (worse, 18 rows), __forceinline FormatJoinText(screen, fmt, name) helper (same 6 rows); sv51_09: `const UTF16 *t = name; F(&t,..)` and forceinline (name,fmt,dst)/(dst,text,fmt) wrappers all 14; wrapper (dst,text,name,fmt) storing text[0] inside loads the chain first but the store goes after the push (27); suspect: scheduler tie, maybe an accessor/inline on the dst member; best score 14)
Confirms the typed password (state 5): joins the entry, then swaps the dialog for the "joining"
message (the typed name formatted into the text, plus a panel behind it).

## 0x0009EA00 COnlineScreen3ABE7C::HideDialog

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
