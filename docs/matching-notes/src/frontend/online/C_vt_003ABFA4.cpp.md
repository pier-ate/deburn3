# Matching notes: src/frontend/online/C_vt_003ABFA4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000A66A0 COnlineScreen3ABFA4::Activate

FUNCTION: 0x000a66a0 ?Activate@COnlineScreen3ABFA4@@
(esc244, ddc: CONV_STACK_THIS, the line count / scroll height / view pointer locals before Init, and the driver's
ONL_SETUP_F0EA0_NEED + ONL_OPEN_NEED (0xD0150 and 0xB9620 hold aligned locals: W callees, so Activate realigns
as a provider). History while it differed: esc188 115 -> 91: the Setup 0xD0150 stand-in now gets this=EDI, pos=EBX as the game (a busier local takes ESI), which splits the EBX zero web like the game's, and the Init 0xE2880 stand-in takes C_vt_003AC0C0's matched form; left: the frame below (CONV_ALIGN_NEED in the Setup/Init stand-ins and ONL_ALIGNED_CALLEE in the driver did not bring it). Earlier: the game has an `and esp,-8` EBP frame with an unused 4-byte local, so `this` stays at [ebp+8] and ESI/EBX allocation shifts; same unexplained frame as 0x73AE0/0x7E960/0x85170; tried: dead CVec2 local (removed with the frame), double temp for ceil, named struct)
Called by the online flow state 0x6EC49 (this on the stack): shows the text box and the
"accept / decline" menu, and starts the download.

## 0x000A6820 COnlineScreen3ABFA4::Slot0

FUNCTION: 0x000a6820 ?Slot0@COnlineScreen3ABFA4@@UAEXXZ
i1o 87 -> MATCH: whole conversion per arm in the poll, the cue's played arm frees the text itself, the other one shares the
poll's free (PollTextDownload returns bool), the view position through a pointer. (History: w56b 91 -> 87: scroll up/down `int pos = m_view.pos; unsigned short rows = NumRows(); m_view.pos = pos -/+ 1; m_view.count = rows` stores pos (+0x18) before count (+0x1A) as the game; tried: `s->m_text = g_fe_57C1C4; s->m_text[length-1] = 0` gives the game's `mov edx,ecx` copy but after the store and `[eax+edx-1]` (93, kept the named buffer local); the remaining diff is the cross-jumped poll copies (the game's state-3 copy jumps into state 2's negative-length block +0x420 and empty-text block +0x44a, and keeps its own `call [alloc]`); w34b 137 -> 91 (skeleton 27 -> 14, insns 406 -> 411 of 413): state 3 only skips the block header (state 2 converts the text as downloaded: SkipBlockHeader is called only in the second copy, behaviour fix), scroll up/down through `int pos = m_view.pos; count = NumRows(); pos = pos -/+ 1` (the game loads the old pos with movzx before the call; `unsigned short` gives `mov si,[..]`), box re-open `rows = NumRows(); pos = 0; count = rows` (pos stored after the call) but the poll's own order count then pos; left: the two poll copies are not cross-jumped like the game's (its state-3 copy jumps into state 2's negative-length block +0x420 and empty-text block +0x44a; ours keeps its own negative block and our state-2 alloc call is shared), buffer pointer copy `mov edx,ecx` before the terminator store, register homes. Older: 384 diff lines; frame (and esp,-8, ebp pushed twice), switch table, call order and callee conventions agree, register homes differ: the game keeps constant 1 in EBX (state store, both items[].enabled byte stores, second RefreshItem index) and loads Selected() once into EBP, ours uses immediates and ESI/ECX; same unexplained frame as Activate 0xA66A0; tried: one transcription, stand-in conventions fixed (Func_D5DA0 this=ESI, RefreshItem width XMM5))
Slot 0 (phase 5 only), by state: 0 reading (accept moves the cursor to the answer menu, up/down
switch between the two texts), 1 answer menu (up/down scroll the text, back returns to reading),
2 and 3 waiting for the download of the first / second text.
