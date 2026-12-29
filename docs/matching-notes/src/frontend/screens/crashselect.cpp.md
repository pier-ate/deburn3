# Matching notes: src/frontend/screens/crashselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00073C60 FeExitScreen

---- screens_007.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00073c60
Called from the game-mode code at 0x2628C.

esc483: Start expands CB3ScrollVSelectComponent::Setup 0xE2D80 completely, with the sprite Allocs
(0x1C1580 free-list take), CFeSprite::SetImage, MoveBar(0) and CFeSpriteSetup::SetupBar 0xFB810 all
inline; the only call left is Func_E3140 per row. The copies below follow src/frontend/widgets/
scrollvselect.cpp (Setup, SetupSetImage, SlideBar) and SetupBar; the inlined width reads 0x56A8CC where
the out-of-line Setup reads 0x571890.

matching (i3s): the heap through the layer, the used list through its own pointer

m26w: the layer comes as its byte offset in the layer table (layer * sizeof(CFeHeapLayer)): once the caller turns its
variable into the offset in place, the table is the base of the address as in the game (31 -> 25)

matching (m38x, 25 -> 2): equal arms; the compare leaves no code, but `a` gets its register before the bar height

`float *range = (float *)&bar->m_28;`
matching (i5s, 60 -> 37): both ends through one pointer

`float gain = w->Raw<MATCH_VOLATILE float>(0x4C);`
matching (k4s, 37 -> 31): loaded before +0x44

esc632 behaviour fix: true here, unlike Setup 0xE2D80's false (the game's Start stores
`mov byte ptr [0x550c16], 1` at 0x73F7B, w = 0x550BBC, before the Func_E3140 row loop, which reads it).

`layer *= sizeof(CFeHeapLayer);`
m26w: from here on the byte offset

## 0x00073CE0 C_vt_003ABEBC::Start

FUNCTION: 0x00073ce0 ?Start@C_vt_003ABEBC@@QAE_N_NHHH@Z (m38x 25 -> MATCH, 69 builds: the zero and the pitch follow from the bar's tail: `a` had to be coloured before g_barHeight, one more use in equal arms does it (StartSetupBar, 25 -> 2); three never-run bar slides in front are the symbols that turn the row loop's two addresses (2 -> 0). HISTORY: m35x 25 unchanged, 12 builds: dead reads of the table, the offset or the pitch 25, the row offset in front of the loop under two names 145. m31w 25 unchanged, 22 builds: 190 to 640 more symbols (rule 211, 66 to 221 dead locals) turn the row loop's two addresses: 23, so an inlined layer of the original is missing; nothing turns XMM4 / XMM5 (names, zero and pitch declared, read or used otherwise 25-107). m26w 31 -> 25, 30 builds: `layer` becomes the byte offset in place after the row loop; left: the row loop's two addresses (`layer1` in place is folded into layer * 16 + 16, 145) and pitch / zero in each other's XMM5 / XMM4 (slide as a parameter, literal, re-read, declared earlier: 25-54). m22w 31 unchanged, 17 builds: never-run StartNewSprite / StartSlideBar / StartScrollSetup in front and the layer offsets as locals in four orders, all 31. k4s 37 -> 31: volatile read of the bar's gain fixes
the tail; left: XMM4/XMM5 exchanged between the zero and the pitch, the index order in the four block takes. i3s 127 -> 60: the early pop after sprintf is the
NEXT callee's aligned entry (Utf8ToUnicode holds an 8-aligned object: ALIGN_NEED in the driver, 116; the whole-program
link scored 116 already); the row entry through SetItem, the taken block's heap / used list through two pointers, the
bar's vectors in MoveBar's order (60). Left: [edx+eax+4] index order in the four block takes (9 address forms, no
change) and the bar tail (gain kept in a register, 21 forms no change). i2d 127 unchanged, 33 forms: the game pops sprintf's arguments at once, no form of the call does that here. h15d 127 unchanged, 12 forms (gain / a products, index order, locked / text order): the game cleans the stack right after sprintf here and in 0x57040 only, cause unknown. h11d 326 -> 127: the menu set-up in the form of the matched Setup 0xE2D80 (SetImage takes its vectors by const reference, MoveBar as its own inline), the list through StartSetList, items by index, driver escapes &g_feArrowTexture. Left: `add esp,0xc` right after sprintf, the bar tail's XMM homes. Older: w52i: returns bool true as the game (`mov al,1` at 0x74441 before the epilogue; callers 0x6A11C / 0x6B3EC / 0x6B469 / 0x6B557 / 0x6C8F5 ignore AL, 0x6A11C is `call; pop esi; ret`), return type in the decorated name; w52d 571 -> 456 (insns 460 vs 466): StartSetImage takes pivot and size as FOUR FLOATS (CVec2 is align(8): by-value C2719) and builds its CVec2s inside, instead of const CVec2 * to the caller's locals: the pointer form kept both locals in stack memory (+0x28/+0x2c temps) where the game folds the (17,9)/(0.5,0.5) constants into XMM; scalar `pos` gave the same code (left as a pointer). Left: sprintf pop (`add esp,0xc` before push 0x1e), the zero register EDI/EBX in the Alloc compares (`cmp ecx,edi` vs ours `test`), index slot [esp+0x14] (game) vs [esp+0x10], XMM numbering/scheduling in the bar tail. w49u 602 -> 571: the `t.empty[0] = 0` store dropped (the game stores only t.str = 0 before sprintf; Utf8ToUnicode writes the terminator); no effect: the real Utf8ToUnicode leaf in the driver, PIN_FUNC(sprintf) as screens/saveprofile's driver, a named `nil` pointer for the Alloc compares (const-folded), count stored before pos (597, worse); left: the game pops sprintf's 12 bytes at once (`add esp,0xc` before `push 0x1e`) while ours defers it to one `add esp,0x10` after Utf8ToUnicode (lea offsets +0xC), the zero register EDI in the Alloc compares (ours keeps (layer+1)*16 in EDI, the game in [esp+0x18]). w23d: returning bool (header screenmgr.h `bool Start(..)` + 3 driver stand-ins in flow/partycrash/flow/twoplayer/C_vt_003AC1F0) 602 -> 598 only; an uninitialised first argument for FormatVehicleSlotText(dummy, i) loads ECX from a slot (607); the zero register: the game uses EDI (xor edi,edi) for the Alloc compares after `this` is spilled; older: esc483 1476 -> 603: Setup 0xE2D80 expanded through the TU-local StartScrollSetup copy (Allocs, SetImage, MoveBar(0), SetupBar all inline, Func_E3140 the only call; conv now SAME), one SetText per title arm with g_textBank in a local (the game tail-merges the calls), IsLocked, `index` is the one counter from the start, the id compared as two dwords; left: the ECX the game leaves unset for FormatVehicleSlotText's dummy (ours xor ecx), tex spilled/layer in EBX vs ours swapped, the game's 0 register (EDI) in the Alloc compares, SetImage size stores +0xC before +8, MoveBar's t=0 read from .rdata while slide is XMM4; the trailing `mov al, 1` suggests Start returns bool (0x6A121 caller tail); id (b, c) is really one CgsID param (callers push a 64-bit pair))
w61b 452 -> 397 (insns 467 vs 466): (1) StartScrollSetup keeps `int layer1 = layer + 1` as its own local for the row
Allocs: VC otherwise folds (layer + 1) * 16 into layer * 16 + 16 and holds layer * 16 in EDI, which pushed the zero
register into EBX across the whole function (the game keeps `layer` in EBX, shifts layer1 per use and re-zeroes EDI
inside each inlined Alloc): 452 -> 433; (2) harness: Func_E3140's stand-in clobbers only XMM0-3/ECX/EDX (the game's
body writes no more: xmmclobber.py) through a call-free noinline __asm helper instead of the opaque g_ssClob(), so the
pitch and zero stay in XMM across the row loop as the game's: 433 -> 409 (a store through an unknown pointer in the
stand-in turned its `this` into ECX: conv DIFF); (3) harness: PIN_FUNC(FormatVehicleSlotText) dropped, the real body is
in the TU and LTCG gives it EDX only (conv SAME) with no `xor ecx,ecx`: 409 -> 397. Left: sprintf pop (`add esp,0xc`
before `push 0x1e`), tex in ECX (game) vs EDX, XMM numbering of pitch/zero (game XMM5/XMM4, ours XMM7), the arrow
images' CVec2 temp stores and the size constants' load positions.
Opens the car-select screen: the 100 vehicle slots (plus the optional "any" row) with their
texts and lock flags, the title ("Select a car" or "Car n"), the menu bar and the prompts.
`flag` adds the "any" row first; `id` (b, c) is the vehicle that gets the cursor.

esc483 behaviour fix: the game sets the list position/count before the menu set-up (0x73EB9..0x73EF1:
pos = the picked entry, count = rows written); the draft passed m_list unset.

matching (m38x, moved here by o4x, 2 -> 0): never run and no code; 2 or 3 slides behind the set-up give the row loop's layer offset a
symbol number that puts the layer table first in the sum (rule 211). In front of it they also move `layer` itself (0 -> 6).

## 0x00074450 C_vt_003ABEBC::Slot0

FUNCTION: 0x00074450
(esc67: matches once Func_D5DA0 takes the mask as one unsigned __int64: the lo-then-hi loads follow from the u64 local)
Car-select screen update (virtual slot 0): while idle, Accept picks the entry (when it isn't locked),
Back leaves, Up/Down move the cursor; the prompt overlay then shows the entry's lock state.

## 0x00074680 FormatVehicleSlotText

FUNCTION: 0x00074680 (index arrives in EDX via a __fastcall dummy first param: PIN_FUNC in the driver; esc245: ddc's AllocFeText/WStrLen form)
Builds "<[-]index + 1>. <name>" in the front-end text heap and returns it; the name is text 0x5AD +
index (0x47B for a negative index).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
