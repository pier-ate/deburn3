i8o (Opus): online menu screens, seventh pass (branch wave-i)

va | size | status | attempts | note
0x95510 | 586 insns | MATCH 262 -> 0 | ~110 | C_vt_003ABF94.cpp; also in the link. List set-up as the solved Activate 0x90FC0; behaviour fix
0xA4CB0 | 384 insns | MATCH 198 -> 0 | 24 | C_vt_003AC08C.cpp; also in the link. CONV_ALIGN_NEED + `break` + store order
0x977D0 | 192 insns | MATCH 56 -> 0 | ~365 | C_vt_003ABE04.cpp; also in the link. Rules 6, 7
0x932B0 | 380 insns | NONMATCHING 97 -> 6 | ~190 | C_vt_003ABF94.cpp; 0 IN THE LINK. rule 5. Harness: one scheduling pair before FormatWithText
0x9E880 | - | NONMATCHING 14 -> 13 | ~32 | C_vt_003ABE7C.cpp; 0 IN THE LINK. i8a's form (rule 7)
0x9D580 | 795 insns | NONMATCHING 109 -> 8 | ~75 | C_vt_003ABE7C.cpp; i8a's form (rule 7). Left: string table in EAX (game ECX); request.b one row early
0x8E8D0 | 446 insns | NONMATCHING 142 -> 10 | ~32 | eatos.cpp; rule 5. Left: EDI/EBP crossed in the length failure, ESI/EDI set-up order at the last call
0xA16E0 | - | NONMATCHING 14 -> 8 | 1 | C_vt_003ABF34.cpp; i8a's form
0x9CB60 | 622 insns | NONMATCHING 705 -> 55 | ~330 | C_vt_003ABE7C.cpp; rules 1-4. Left: one cause, the font-text sprite's register (see OPEN)
0xA3D80 | 286 insns | NONMATCHING 66 (unchanged) | ~80 | C_vt_003ABF34.cpp; see OPEN
0x923F0 | - | MATCH, unchanged | 3 | see OPEN
Read (diff only), nothing tried: 0xAEE30 57, 0x96BA0 42, 0x95190 39, 0xAA4D0 327, 0xA4220 18, 0xA9A90 16.
Not attempted: 0xA9D10, 0xABE10, 0x90FC0, 0x9C910, 0x9C360, 0xB1660, 0x9EE60, 0x9BF20, 0xA3460, 0xA1AC0, 0x9F790.

RULES
1. i7o's rule 1 again: i6o's 0x9CB60 draft scored 960 on the old stand-ins and 242 once all of them and the clamp / loop forms were in.
2. DirtySock getters (LobbyRequestGetId 0x1B35F0) are native code: the stand-in belongs in a .nogl.cpp file. As /GL code LTCG sees that it
   writes nothing and drops the reload of the request pointer after the call.
3. Typed struct members instead of RawAt<T>(this, off) let VC move a load across a store into another table: SJoinView's cells fixed the
   second row loop, `ticks` as a member the first rows.
4. A 5-pass colour loop the game keeps rolled = do-while (a `for` is unrolled five times: 714 -> 242 with rule 1's repairs).
5. Do not write a shared tail by hand (`text = ..; goto prompt;`). Expand the helper in every arm (FeSetPrompt; BadEntry + CheckForm +
   return) and let VC merge the copies: it then keeps the copy the game keeps and gives the text the game's register.
   0x932B0 78 -> 16, 0x8E8D0 142 -> 10. Grep `goto prompt` / `goto showPrompt` for more (none left in frontend/online, screens, online).
6. A two-field setter (SetListPosCount(list, 0, n)) in EVERY arm, also the arm where the first store looks common, keeps the zeroes as
   immediates; `m_list.pos = 0;` in front of the branch puts the zero in a register for the whole block. 0x977D0 56 -> 12.
7. i8a's `X ? X : 0` on a loaded pointer (0x9D580, 0x9E880, 0xA16E0) also gives 0x977D0 12 -> 0, but only with BOTH help texts in that
   form; either alone stays 12. Test the sites of one function together. It hurts 0x932B0 (6 -> 36), 0x8E8D0 (12) and 0xA3D80 (99).
8. A list-widget set-up expanded in place: take the code of a solved one (0x90FC0) and climb over the statement order. Its SetupBar
   stand-in needs a second call site (with one, LTCG passes `this` in EAX; the game uses the stack): 28 -> 11.
9. CONV_ALIGN_NEED can score worse alone and still be right: 0xA4CB0 198 -> 296 alone, 33 with case 0's `return` as `break`.
10. A harness residue can be 0 in the link (0x932B0 6, 0x9E880 13). tuscore.py on a relink shows false rows for `[reg*4 + address]`
   operands (0x95510 "18"): use dllcmp.py --mask or relink.py's gained / lost list.

OPEN
- 0x9CB60 55, 0xA9D10 93, 0xB4770 36: around SetupFontText 0x1C1B20 (this = ESI) the game keeps a second copy of the sprite pointer in EDI.
  About 85 forms of the caller and of the stand-in tried, none gives it. Stand-ins that end in extra calls or loops through `this` reach 42, but
  they are not the game's body: not used. Unread lead: the MATCHing CB3VSelectComponent::RefreshItem 0xF1160 has the same copy (call 0xF1251).
- 0xA3D80 66: `mode` and the lap count are loaded into EAX / AL and copied, the game loads EDI / BL directly. `mode` assigned before the
  +0x1384 clear fixes the first, but then `this` is reloaded late (83). The vehicle arm keeps a dead `add eax,0x5ad`: 14 forms, none.
- 0x923F0 in the link: both arms calling PollDialog4 merge in the harness (0 -> 48, three forms), so the two equal functions are right and the
  difference is the linker folding them (/OPT:ICF). Not changed.

LINK (relinks of build/ltcgfull_i6, 2 of 3 used)
- i8o_a: gained 6 = 0x932B0, 0x95510, 0xA4CB0, 0x9E880 (this batch), 0x8F580, 0xA2640 (i7o's, snapshot older); lost only 0x1314D0 (the
  known false alarm). Also 0x9CB60 637 -> 59, 0x9D580 105 -> 15, 0x8E8D0 144 -> 12, 0xA16E0 14 -> 8, 0x977D0 56 -> 12 (before rule 7's form).
- i8o_b (final sources): gained 7 = the six above + 0x977D0; lost only 0x1314D0 (the known false alarm).
- Process note: i8o_a was started before I had checked for other links; it ran beside another agent's (i8x1). Memory was 3.6 GB free, both finished.

BEHAVIOUR
- 0x95510: the roster list's down arrow sat above the first row (a `* 0.0f` copied from the up arrow); now below the last row, as 0x95C99.
- 0x95510 `joinable` stays unset when the buddy is not found; the original does the same (je at +0x1AA). Not a new form.

UNSAFE FORMS: none added. CONV_ALIGN_NEED (existing macro) added in 0xA4CB0.
MERGE ITEMS: none required. 0xB4770 (src/online/online_003.cpp) shares the first OPEN cause.
SYMBOLS: none.

CHECKS: progress.py --force on all six TUs, all.py cmp over 300 functions: 0 lost. switchcheck SAME 11, annbind clean, constset / fieldcheck /
storec --sites 0 rows, argroles 0 findings.

FILES
src/frontend/online: C_vt_003ABE7C.cpp, C_vt_003ABF94.cpp, C_vt_003AC08C.cpp, C_vt_003ABE04.cpp, C_vt_003ABF34.cpp, eatos.cpp
harness/frontend/online: C_vt_003ABE7C.drv.cpp, C_vt_003ABE7C.update.cpp, C_vt_003ABE7C.sprintf.nogl.cpp, C_vt_003ABF94.roster.cpp
