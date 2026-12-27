# Matching notes: src/frontend/online/C_vt_003ABE74.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const CVec2 kScrollPosition(krListPosX + krGameListExtentX + 8.0f, krGamesY);`
0x0056EFD8 600 112 (q28x: the second term is loaded first, 0x29B860)

## 0x000A9560 __declspec

FUNCTION: 0x000a9560 ?IsBelowLimit@COnlineScreen3ABE74@@
k3o: `extern inline` (a COMDAT): Slot0 0xAA4D0 reloads ECX after the call although the function never writes it.

## 0x000A9590 IN_OBJECT

FUNCTION: 0x000a9590 ?Activate@COnlineScreen3ABE74@@
(formerly not matching: )
NONMATCHING score 89 (esc188: 193 -> 187 `this` on the stack (CONV_STACK_THIS; mode/filter follow it),
-> 99 driver caller with a dead double instead of the ONL_ALIGNED_FRAME CVec2 (it re-homed SetHelp's help=EBX,
which hides the game's split EBX zero web: `xor ebx,ebx` per arm of the SetCurrentScreen head), -> 89 the
title read through one `strings` local. Left: mode/filter loaded into ECX/EAX swapped; the ShowTextPanel
float-pair temporaries at [ebp-8]/[ebp-4] in another order; the entry loop walks &e->m_20 (+0x80) where the
game walks e (+0x60). Tried: `m_mode == 1` (same), CONV_STACK(mode) / CONV_STACK_ASM(mode) (same or worse).
esc153 was 201 -> 193 by the by-reference ShowTextPanel height and the real WStrFormat.) Body written from
the whole disassembly.
Opens the lobby game list: makes the screen current, allocates the row text buffers, lays out the
help box, the title text box and its panel, clears the nine entries and starts the game-list query.

## 0x000A98E0 COnlineScreen3ABE74::ShowLobbyError

`FE_SET_PROMPT_DIRECT(2, g_textBank->strings[g_netSession.ErrorTextId(errorCode)], 0, false);`
pads for SetPromptTexts (esc97)

## 0x000A9A90 OnlineAddGame

FUNCTION: 0x000a9a90 ?OnlineAddGame@@YA_NPBDHHIHHHHHHHHHEPAVCOnlineScreen3ABE74@@@Z MATCH
MATCH (m1p 16 -> 0): the tenth entry's address behind a ternary with equal arms (16 -> 11), then the replaced entry
as two full member paths instead of a slot pointer (11 -> 0; without the ternary that form had not helped).
Before (i5o 217 -> 16): the parameters are the lobby client's fifteen scalars, not a struct by value;
`(kind >> 24) & 0xFF` on a signed word keeps the format's byte load separate from the group's dword load
(`kind >> 24` on an unsigned one shares it: 151); track id and m_28 are one 12-byte record copied whole.
Left: the replaced entry's address, game `lea eax,[edx+ebp]; cmp [eax+0x90],-1; lea edi,[eax+0x60]`, ours
folds both offsets, and the register rotation in front of it. Tried: 16 entry forms (pointer, reference,
helper, cast base + 0x50 * n), 5 compare forms; k2o: 31 pairs of a slot form and a compare form, none below 16.
Callback of the game-list query: filters one found session (video format, distance class, full, flags,
the filter) and inserts it into the table, keeping the tenth slot as the "worst" for the sort.
Returns false once the join progress is shown (stop listing), true to continue.

m1p: the ternary decides nothing (equal arms, an address only) and leaves no instruction; it turns the
EAX / ECX / EDX rotation to the original's.

esc44_parked: ShowResults realigns its frame (CVec4 colour copies); called directly from it, the
SetRow* callees lost their register `this` (ltcg-matching.md esc43 rule 4). Reached through forceinline
wrappers holding no aligned object, they keep it.

esc602: ShowResults (realign16 in both binaries) calls Func_D4700 through an inline candidate. Written directly,
the calls took AddHint 0xD3F30 / Func_D45E0 0xD45E0's EBX `this` away for the whole program (keep-ddmin round 2
named this object, stubbing named ShowResults; sublink with the wrapper: both EBX = game). esc568's rule.

## 0x000A9D10 COnlineScreen3ABE74::ShowResults

FUNCTION: 0x000a9d10 ?ShowResults@COnlineScreen3ABE74@@ m17s 3 -> 0: m13l's equal arms on the label address (1), and the same address
formed once in front of the row's product, which turns the base / index order of the lea. Older: m10l 12 -> 3: the row's offset after k.
i9o 93 -> 19: the "no games" box is
ShowTextPanel's caption arm (textpanel.h, the sprite re-read from its member), and the list set-up stand-in 0xE2880
uses the list first. Left: a scratch-register rotation from the colour loop on; 45 forms, none below 19.
m4p 19 -> 12: the old row's number in a local before the colour loop; the rotation behind it is gone. Left: the loop's set-up
is `lea eax,[edi+1]; imul` (game `mov edx,edi; imul`, displacement 0x4f0 for 0x360). 42 forms.
k2o (19, unchanged): 28 forms of the position clamp (an inline SetCount: 23 at best).
w55b 374 -> 93: (1) the five-row colour
loop is a do-while (VC 7.1 fully unrolled the `for (k < 5)` form, the game's loop is rolled: 374 -> 274);
(2) harness stand-ins in C_vt_003ABE74.results.cpp now have the game's conventions: SetupFontText 0x1C1B20
this=ESI font=EAX height=XMM2 ret 0x14 (the stub took only the font in EAX, ours had no pushes: 274 -> 244; a
CVec2-local body cost 0xAA2F0 its MATCH, scalar stores do not) and Func_ED090 0xED090 first=ECX this=EDI (the
`keep` web must outweigh `this`: 244 -> 114); (3) `int count = m_count;` read once for m_selCount / the clamp, as
the game loads the dword once (114 -> 93). Left: the game copies the font-text sprite pointer ESI -> EDI before
the SetupFontText call and reads the size through EDI (so the texture id goes to a stack slot), and
scratch-register rotations that follow; `Raw<CFeSpriteDef *>(0x30)->` re-read and a named copy gave identical code)
Called when the game-list query has results to show. With none it shows the "no games" text box and
state 2; otherwise (unless the screen is in mode 1) it sorts the entries, fills the nine rows,
opens the list and scroll bar, highlights the selected row and prompts "join" or "full".

matching (m17s): formed twice. The first one, in front of `row`, gives the address its number (`[row + this]`); the
second, in two equal arms, keeps `count` in EAX over the row's product, which then takes EDX as in the game.

`int row = old * 0x190;`
m10l: byte offset of the row's five labels, after k (12 -> 3)

## 0x000AA2F0 COnlineScreen3ABE74::ShowJoinProgress

esc66 (esc44 wrapper): called straight from Slot0's aligned body, ShowJoinProgress 0xAA2F0's callee
WStrFormat 0x1B2FF0 lost EBX in the final link (tools/ebxhunt.py).

Slot0 case 3's text box and panel on m_w4A30: BuildText(mode=true) + the panel of ShowTextPanel, expanded as the
game does (esc570, esc500: a helper, so that its CVec2 temporary is not an aligned object of Slot0 itself).

Slot0 aligns its frame (CVec4::operator= returns by value), so its direct calls into the sound code took EBX away
from CSoundBankList::FindSound 0x1C9E50 and its 12 callers in the whole-program link (esc568's rule). The calls go
through these wrappers, which hold no aligned object (k1o; relink: 0 lost).

## 0x000AA4D0 COnlineScreen3ABE74::Slot0

FUNCTION: 0x000aa4d0 ?Slot0@COnlineScreen3ABE74@@ (k3o MATCH 186 -> 0: IsBelowLimit a COMDAT, the three back
tails kept apart / shared as in the game: see case 1 and case 2)
k1o (327 -> 186): plain `*(CVec4 *)dst = colour` copies in case 1 (the game's out-of-line CVec4::operator= calls,
frame 0x34) with every direct g_sfx call of Slot0 through a Join* wrapper; without the wrappers the copies cost
13 audio MATCHes in the link (FindSound 0x1C9E50 loses EBX, esc568's rule).
Per-frame update of the game browser (virtual slot 0): runs only in screen phase 5 and dispatches on the
state: 0 waits for the query, 1 is the table (select, join, back, move), 2 the buddy prompt, 3 the
"searching" box, 4/6 the room selection replies, 5 the join reply, 7 and 8 the room lookups.

`return;`
k3o: the arm's own return lets the compiler share this tail with MenuBack's

k3o: MATCH_VOLATILE keeps these two arms apart from case 1's; read plainly, the compiler merges
the equal arms of the two cases (186; about 60 other forms of the arms merge too).

BEHAVIOUR FIX (b2x): the byte at +0x05 (0xAAAA9 reads 0x572985), as in the other online pages; was m_active (+0x04)

## 0x000AAD00 OnlineInitTable

FUNCTION: 0x000aad00 ?OnlineInitTable@@YAXPAVCOnlineScreen3ABE74@@@Z
(formerly not matching:  esc197 452 -> 76: only the entry block's schedule (the game loads 238/-1/24/11 into XMM1/0/3/2 and materialises the 0.0f in XMM1 after the 70.0f store; ours loads 238 in XMM0, hoists xorps xmm1 to the top and rotates every single-use constant through XMM0) and the `xor edi,edi` / `lea` order in the k==2/3 arm differ; same as Func_9E160 0x9E160; fixed: column loop with an array index, not a `c` pointer local (that unrolled it), 1.0f not 5.0f, cell index written as `j * 5 + k` at every use (an `r` local before the k branches kept k from folding per arm), bar addressed through TableBar() per statement and g_fe_557740 copied as two 8-byte integer structs; tried (hk4_23, all 76 or worse): entry store order with the neg CVec2 copied early / late / first (80), constants as early 11/24 stores (88), named const float locals (76), float locals for neg split 1578/157C (76); column loop as a rolled do-while (76, same as the counted for); suspect: the game keeps 238/-1/24/11 live in XMM1/XMM0/XMM3/XMM2 across the entry block, ours reloads one constant at a time (regalloc of hoisted constants, esc48-style); best score 76)
Sets up the table's column geometry and its 10 x 5 grid of labels and cells (this=EAX): row 0 is the
caption row (text ids from g_onlineRowTexts), the other rows get the item colour, a pointer into the
row's text slots and the draw callbacks.

## 0x000AB2A0 COnlineScreen3ABE74::SetRowCount

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`extern const int g_onlineRowTexts[16] = {`
0x00394158 (q3x: 16, not 11: the caption row 0xAAD00 reads [11 + col])
