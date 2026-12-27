# Matching notes: src/frontend/screens/C_vt_003AC0D0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- screens_022.cpp until q2x (tools/filemerge.py) ----

## 0x00082FC0 C_vt_003AC0D0::Func_82FC0

FUNCTION: 0x00082FC0 ?Func_82FC0@C_vt_003AC0D0@@QAE_N_N@Z (i4s 6 -> MATCH: the loop's items / style / kind through the inline SetPadMenuBody. History: h17d 6 unchanged, 23 forms: a SetBody helper for the row 214, items / style through slots 7-13; the whole of Open expanded (backgroundopen.h) 7: the fader block right, the item type's index order turns. f38s 18 -> 6: the expanded Open block stores through a `CB3BackgroundComponent &fader` reference while lo/hi are read from g_widgetMgr.m_w0000.m_layer itself, 0x72600's form; a `w` pointer for the layer reads alone gives the same; the store order inside the block and the lo/hi order do not reach the code. Left, 2 rows: the loop's items/style stores are swapped; ours needs style before items in the source to get the game's &body[i].style pointer. The pointer is the address of the first store of an immediate after the title: title, m_04, items, style gives &items, title, kind, items gives &kind, title, items, kind/m_0e, style gives &items. With items before style still &items for: the item records as a TU static / function static / const table entry / symbol + offset, a `void *items` local, enum or const style, an array-typed body, do-while or != loop, the strings index written other ways; any pointer or reference local into body[] unrolls the loop, 224-226. History: esc589 24 -> 18: the loop's strength-reduced pointer follows the first constant store after the title in source order (title, items, style = &items; title, style, items = &style, the game's lea eax,[edi+0x14]); left: items/style emitted in that order where the game stores items first with &style as the base (every order tried: items before style gives &items), and the Open block's lo/hi register order (a layer local / hi = lo + 1 / inline indices 45-75); permuter --gen mix 450 s: 18; esc531 64 -> 24: returns true (the game's `mov al,1` at 0x83258; both callers ignore it), which also stops ours duplicating the Refresh tail into the x arm; left: the four-player loop's strength-reduced pointer is &body[i].style in the game (lea eax,[edi+0x14]), &body[i].items in ours (a `SMenuBody *b` local 226, style stored first 118); in the expanded Open block the game loads g_feFlag_55927D after lo/hi (m_64 store first 36, hi before lo 24); draft: the harness build keeps this on the stack (ret 8, no and-esp realign16 frame) where the game takes this=EAX with x on the stack (ret 4, and esp,-16); so every register/offset below the prologue is shifted; tried: ALIGN_PROVIDER in the driver, a 16-aligned local in the Open stand-in, a `self` copy of this at entry; also unchecked: store order of the body fields and the expanded Open block; esc98: 262 -> 238 with the `and esp,-16` + pad frame now right: SetItem is called with an int (the bool overload is an inline forwarder, which hides the W callee 0xEF600 from the provider count, esc97) and the expanded Open block holds CONV_ALIGN16_OBJ like the real Open's 16-aligned object; this stays on the stack (not the driver: no ALIGN_PROVIDER, or a pointer `this`, change it); esc417: 186 -> 64: no long-lived body/header pointer locals (esc402) gives this=EAX/ret 4; BEHAVIOUR FIX header->columns = 4 in the four-player arm; player is the else-loop counter; header assigned per arm; g_textBank escaped in the driver (the game re-reads it in the loop); left: the constant 2 CSE'd into ECX, the expanded Open block's register order)
f7d (18, unchanged). Loop: a `unsigned char *st = &body[player].style` pointer taken before the items store, or
items from a `void *items` local outside the loop: 24; items before the title 115; the title read into a local 106.
Open block: the flag read into a local, a `fader` reference with layer/lo/hi locals, m_64 stored after m_style: 18.
(The current lo/hi form is the one that MATCHES 0x72600, whose game code is `movsx esi; lea eax,[esi+1]; add esi,2`;
this function's game code keeps the layer in ECX with two leas, so its source differs from 0x72600's.)
f38t (6, unchanged): style stored before the title 106 (the constant 2 is CSE'd into EDX for the whole function).
Shows the controller options. x = in game: one menu entry for the pad of the local player;
otherwise four entries, one per player. (this=EAX, x on the stack.)

esc402: the body block re-addressed from `this` at each use, no long-lived pointer local

`header->columns = 4;`
esc417 behaviour fix: the game stores 4 here (0x830B6)

f38s: the stores through a `fader` reference, the two layer numbers read from the widget itself
(0x72600's form): the layer stays in ECX and the flag is loaded after lo/hi (18 -> 6)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

## 0x00083270 C_vt_003AC0D0::Slot0

FUNCTION: 0x00083270
f42i 83 -> MATCH: (1) the Button12 arm calls PlayFeBackSound() in EACH mode arm, not once after the if / else: the
game's two mode arms jump into the select arm's tail at different points (`jmp +0xd3` in front of the 557A68 store,
`jmp +0xe4` at the sound test), which needs every arm to end in its own copy of the sound; with one shared call the
sound-flag load stays in the joined block and cannot rise above the arm's stores (83 -> 29); (2) `(char)` on
Button12's int result (`test al,al`, as 0x82C30 in C_vt_003ABFD4.cpp); (3) SetItem's int overload with
`(int)!padSwitch[slot]` (`xor ebx,ebx; test dl,dl; sete bl; push ebx`): the forceinline bool overload converts
the bool afterwards (`sete dl; movzx edx,dl; push edx`) and its early push also crossed the OnMessage registers.
f42l (whole-program link 26 -> MATCH, harness unchanged): the arm's stores in the GAME's emitted order (select:
m_accepted, 557A6C, timer, phase, 557A68) and the Button12 arm's phase / timer stores inside each mode arm (the
game emits them between `test eax,eax` and the `jne`: hoisted from both arms, with the m_mode load in front). The
harness reorders these stores freely (its globals do not escape); the link keeps the source order of stores to
escaped globals and only hoists the loads.
History: w51j 290 -> 83: (1) `slot = !m_b3b[player] ? (char)-1 : padIndex;` (both ternary arms char: the
pad index now stays a byte in BL (`mov bl,[..]; movsx ecx,bl`) instead of `movsx edi,[..]`, which also stops the constant 1
being hoisted into EBX: 290 -> 224; `!c ? -1 : pad` is the game's arm order: 83); (2) PlayFeBackSound() inside each of the
three arms (select, Button12, back) instead of once after the chain: the game's arms each load the sound flag, VC merges
the identical tails itself and the arms then share the stores like the game (224 -> 91); statement order inside an arm
changes nothing (VC reorders the stores); left: the game hoists `movss xmm0,[g_feFadeDuration]` and `mov al,[g_sfx.m_backStarted]`
above the arm's stores (select: before `mov [esi+5c],1`), ours loads them after (and puts g_feFade.m_result = 1 first);
esc523 389 -> 321: the pad index is a named char local reused by the toggle's
`m_b3b[player] ? padIndex : -1` (char result, `or al,0xff; movsx`), the toggle and SetItem flag re-read padSwitch[slot]
(the game forwards DL: `sete dl` .. `test dl,dl; sete bl`); left: ours hoists the constant 1 into EBX (the game keeps
padIndex there) and has this in EDI (game ESI, pad in ECX). Earlier: draft. Register allocation differs throughout (the game keeps this in ESI and the pad in ECX, reloads player for the toggle); the 0xEF600 stand-in (scale in XMM5) is unverified.
