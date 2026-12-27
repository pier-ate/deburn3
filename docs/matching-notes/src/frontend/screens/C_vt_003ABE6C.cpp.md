# Matching notes: src/frontend/screens/C_vt_003ABE6C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00076010 C_vt_003ABE6C::Activate

FUNCTION: 0x00076010
Becomes the current screen (phase 0), stamps the pads' last-activity time and, depending on
the mode, either schedules the result commit or runs it now.
(esc698) No CONV_ALIGN_NEED() here: the dead double made Activate provider-capable, and LTCG's alignment pass
(preorder from the roots in link order) reaches it first from OnMessage 0x672C0, an unaligned root, where a
provider-capable function realigns (`and esp,-8`). The game's has no aligned object of its own.

## 0x00076110 C_vt_003ABE6C::Func_76110

FUNCTION: 0x00076110 ?Func_76110@C_vt_003ABE6C@@QAEXXZ
h17d 45 -> MATCH in the harness too (the source is unchanged): the driver's first root is now an unaligned caller of
Activate, as OnMessage 0x672C0 in the game, and the driver is linked first, so the alignment walk reaches this
provider-capable function unaligned. Earlier notes: (h5f: with CONV_ALIGN16_OBJ before the fader block it scores 0 in the whole-program link (18 without) and 45 in the harness (36 without), whose alignment walk gives it an aligned entry; a 5th W stand-in, HARNESS-ORDER drv-first, Slot0 called first and an unaligned Activate all stay 45. Only the frame differs (esc649: not the esc646 or 0x769F0 shape: a NEED16 Update stand-in, 4 W16 direct callees, and a second misaligned Activate call site (plain and ALIGN_UNTRUSTED_CALL) all left the `push ecx` pad: ours stays AE through Slot0's aligned call; batches/esc649.md) (esc328: the fader block is already in the esc326 form; CONV_ALIGN16_OBJ in the body before the fader or in a call-free inline helper there: 45, frame vanishes. Game evidence: Slot0 0x76270 enters it 8-aligned (`and esp,-8`), Activate 16-aligned, and no game callee here needs 16 without realigning (C9240/C8F10/D3AF0/BA100 ebp frames without and, B9C30/C4170 realign16 themselves), so the game's need-16 source is still unknown): the game has `push ebp; mov ebp,esp; and esp,-16; sub esp,8` where ours (an aligned-entry callee of Activate) pads with `push ecx`; body, call order and store order are the same; tried: (hk3_05: CONV_ALIGN16_OBJ at top 45, CONV_ALIGN_OBJ at top 36 = no change), dead CVec4 local,CVec4-holding stand-ins for Start/Func_C4170, ALIGN_NEED in the other stand-ins, HarnessEntry provider, CONV_ALIGN16_OBJ (61: frame vanishes), CONV_ALIGN_OBJ (52, no change), layer re-read per index (57); also left: layer+1 is formed by lea before layer+2 in the game, ours inc after; suspect: alignscan says entry not aligned (16 provider), so Activate must not align for it: the ebp8 callee stand-ins (SetText/FeTitleSetStyle/Refresh/Update, SS_NEED = W) make it NEED in ours; best score 52; esc113: fader lo/hi reads through the global at the top (esc112 rule) match the fader block, 52 -> 36, only the frame (B0, epilogue) is left; esc194: the fader block in a `static __forceinline` FeFaderBegin with CONV_ALIGN16_OBJ (the C_vt_003ABEEC form) also drops the pad and gives no realign, 45; the game's frame is realign16 although both callers align for it (alignscan mode=ALIGNED), the same "aligned-entry function that still realigns" shape as PollAuth 0x96520's `and esp,-8`; esc651: the game's `and esp,-16; sub esp,8` plus its two late pushes (esi/edi after the first jne) put every call at esp = 0 mod 16; CONV_ALIGN16_OBJ in the fader block with a 5th W stand-in (E5390), ALIGN_NEED in the CVec4 stand-ins Start/C4170 (769F0's Setup form) and a misaligned third caller (ALIGN_UNTRUSTED_CALL) all 45: the dead CVec4 drops the pad and gives no realign, the misaligned caller does not drop AE (one aligned caller is enough); best score 36)
Arms the leave timer, shows the caption for the pending request and opens the widgets.

`CONV_ALIGN16_OBJ();`
h5f: the game's `and esp,-16; sub esp,8` frame

## 0x00076270 C_vt_003ABE6C::Slot0

MATCH_VOLATILE: only form found (plain loses MATCH 0x76270)
