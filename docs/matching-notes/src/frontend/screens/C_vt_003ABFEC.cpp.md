# Matching notes: src/frontend/screens/C_vt_003ABFEC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00078160 C_vt_003ABFEC::Func_78160

esc62: prompt 2 (0x3EBCA8/AC), as the SetPromptTexts id; [4] matched only the address-masking harness

## 0x000782C0 C_vt_003ABFEC::Slot0

Restarts the full-screen fader (g_widgetMgr.m_w0000) in `style`; the same block as C_vt_003AC06C.cpp's
FeFaderBegin (it realigns the caller's frame `and esp,-16` through a 16-byte object the optimiser deletes).
esc328: written through a reference local with the layers read as two g_widgetMgr.m_w0000 member reads (the
esc326 rule, the 0x8B210/0x74C60 form).

## 0x000782F0 CMovieScreen::Play

FUNCTION: 0x000782f0 ?Play@CMovieScreen@@QAE_NHH_N@Z
h4l: matched by `g_feFade.m_strings.m_next += len` in case 5 and the milestone in a local of its own.
History before the match: w50f 166 -> 81: cases 1/2/4 set textId and style BEFORE the Func_CA200 call (the game's stores sit between the call's argument load and the call), cases 9/10 modify `movie` itself (`if (movie < 2) movie = 1 - movie; v = movie + 0x23`, no copy `m`: arg already holds the original), case 3 stores textId, style, arg in that order, case 8 sets m_0f before m_fade. Left: the game spills s2 (the kPlayText5b string) to [esp+0x28] with v at [esp+0x2c], frame sub 0x24 against ours 0x14, v/arg slot order; tried w50f: s2 declared before s1 (87 -> worse). w25d 181 -> 166: case 5's `need` is the SAME local as the cases' movie id
`v` (the game's default arm reads [esp+0x2C], which is also the slot FormatInt(&v, ..) writes: one address-taken local, no `need`);
the text-heap length is computed before g_feFade.m_strings.m_next is read (the game's `mov esi,[0x559278]` sits after both strlen loops);
`int arg = movie` after the m_fade store (the game's `mov [esp+0x24],ebx` at 0x78392 is after `movss [esi+8],xmm0`). Left: the game
spills s2 (kPlayText5b string, EAX when loaded: the base register is its result) to [esp+0x28] before the strlen loops while ours
keeps it in EDX, so ours has 5 frame slots (sub 0x14) against the game's 6 (sub 0x24); ours loads the milestone value before the
s2 add. Before w25d: esc522 307 -> 181 with no source change: the three conv-DIFF stand-ins in the driver now have the real bodies' register shapes (Func_154A0 passes its movie block to a noinline ESI-param helper, so this=EDI; Setup stores arg once (EDX); Refresh keeps layer+1 live next to this (EDI)): conv SAME for every callee. Left: frame 0x14 vs 0x24 (the game spills movie to [esp+0x24] after the switch and keeps two string pointers in [esp+0x28]/[esp+0x2c]), the per-case SetHelp argument stores before the CA200 call (ours after). esc328 345 -> 330: FeFaderBegin in the esc326 form (reference local, both layers read from g_widgetMgr.m_w0000, __forceinline); register homes: the game keeps movie in EBX, the constant 5 in EDI and `this` in ESI, with a 0x24 frame; ours has movie in EDI, 5 in EBX, this reloaded from [ebp+8] and a 0x14 frame (the game spills movie/text/style/flag to 0x1B..0x2C); same shape, tables and calls; tried: style=5 in cases 8/9 (constant now kept in a register), 2 builds)
Starts movie `movie` of kind `a` (1..6, 8..11) on the movie screen (g_screenMgr.m_s37E4): makes it the
current screen, stops the loader's movie, picks the title/help texts and fade time of the kind, restarts the
full-screen fader and sets up the caption widgets. b = the button is not needed. movie=EAX, this/a/b on the
stack (ret 0xC).

`int  v;`
esc635: unset for a outside the cases, as in the game (0x7863B)

`int arg = movie;`
w25d: the game stores it here (0x78392), after the m_fade store

`g_feFade.m_strings.m_next += len;`
not `= dst + len`: the game keeps `format` in its stack slot (81 -> 0)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
