# Matching notes: src/frontend/screens/C_vt_003ABFD4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`int g_soundMenuTexts[2] = { 414, 413 };`
0x003EAFD0 text numbers of the second list's two entries (q27x: was read as the bare address 0x3EAFD0)

The 16-aligned frame of 0x828F0 without an __m128-class object in the body itself: a dead CVec4 written
in Func_828F0 made it an aligned holder (esc570) and took FindSound 0x1C9E50's EBX id away in the whole
program (through StartEffectsTest 0x141D20); in a forceinline helper it still gives `and esp,-16` (esc591).

## 0x000828F0 C_vt_003ABFD4::Func_828F0

FUNCTION: 0x000828f0 ?Func_828F0@C_vt_003ABFD4@@ (MATCH m5b 2 -> 0: the first title in equal arms. History: m1c 17 -> 2, ~80 forms: count is a plain int whose last store (3) alone is volatile; all three volatile 59, `= 2` and `= 3` 116. Left: the first title in EAX (ours EDX). No gain (all 2-3): equal arms on the title, the text bank or its table, a title / table local, one title local shared by the three rows, the body set-up in a helper. Older: h17d 17 unchanged, 37 forms: a plain int count 116 wherever it is set, a `short` count 58 (zero stays in EDI, count in memory; a movsx too many); the whole of Open expanded with mode 7 (backgroundopen.h) also 17 and needs no SoundScreenAlign16. h16d 28 -> 17: the list through a pointer, the last loop's bound read once into a local; two of the three `volatile` locals dropped (a, c: same code). Left: the title in EAX (ours EDX), the three set-up instructions of the fill loop. In the game count is an ordinary local spilled to [esp+0x14] (EAX keeps it over the fill, reloaded only where rep stosd clobbers it), with 0 in EDI and 3 in EDX; a plain int takes EDI (116-121 in 15 forms), CONV_EXPOSE 65. MATCH_VOLATILE `count` stays for review. h10d 44 -> 28: `count = 2` before the first row. h6d (44 kept): 37 with the row count and the prompt mask as
`volatile int` (then zero stays in EDI and 3 in EDX as in the game), not kept: volatile without a match; plain ints 76 at best over 1,000
forms. Older: prologue/this=EBX/and esp,-16 reproduced via a dead CVec4 local, but the original keeps a live 16-byte object (sub esp,0x18 with count/a/c at [esp+0x14..0x1c]) and shares edi=0 / edx=3 constant registers; ours uses eax/ecx for the zeros and keeps a/c in registers; tried: no CVec4 (and esp,-8 only), ALIGN_UNTRUSTED_CALL driver, dead CVec4; esc390: the driver's IsShowingReplay stand-in now reads `this` (+0x2E1D0) so it keeps the game's this=EAX (`mov eax,0x4A71A0` before the call): 115 -> 106; left: ours hoists the m_rows[1]/m_rows[2] = 1/2 stores above the m_body1/m_body2 stores (the game keeps them last, constant in ECX), the rep-stosd tail order and the case-1 SetText argument registers)
h2l (44, unchanged). Tried: count / a / c as plain ints (160; only count plain 155), as one aligned array, struct or
union (160), exposed (122); each case with its own copy of the body or of the last call (164..414); the first title in
a local (44); the count re-read for the list store (60).
f12d 106 -> 44:the row kinds stored through one walking pointer (`int *row = &v->m_rows[1]; *row++ = 1; .. *row = 2`:
the stores then stay after each body's stores and share the mode's constant register, 76), `a` assigned before
each SetText call (the game stores [esp+0x1c] before the call: 60), the list count read into a `short rows` local
before pos is cleared (44). Left: body0/body1's title load reuses EAX in the game (ours takes the third register),
the fill loop computes `3 - count` after the `lea edi`, count is re-read before the `xor edi,edi`, and the last
loop keeps count in EDI (ours re-reads the volatile each pass). Lead, not tried (needs an ltcgfull run, esc570):
count/a/c sit at +4/+8/+0xC of the 16-aligned 16-byte slot at [esp+8], read like plain members (cached in EDI
across Func_82F30): one aligned local aggregate {?, count, a, c} instead of three volatiles + SoundScreenAlign16.
Activation (this EBX, `x` on the stack): lays out the headings and the option rows by game mode
(replay / crash set-up: one row; options: two rows; else three), opens the header widgets and
starts the speaker or effects test, then shows the value of every row.

matching: the equal arms emit no instruction, but take this load out of the EAX / ECX / EDX rotation (m5b)

`*(volatile int *)&count = 3;`
matching (m1c): count is stored in its stack slot here
