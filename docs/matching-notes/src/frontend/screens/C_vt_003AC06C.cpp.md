# Matching notes: src/frontend/screens/C_vt_003AC06C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc504: the accept test as a forwarding inline (esc500 case 2): written in Slot0, whose CVec2 locals make it an
aligned holder, the ButtonAPressed call would re-home 0x179D0's edge (game EBX) to the stack.

Restarts the full-screen fader (g_widgetMgr.m_w0000) in `style` on its two heap layers. The same block
opens every movie/notice screen (0x782F0, 0x787C0, 0x64BD0, 0x86F70), and each of them realigns
`and esp,-16` with no 16-byte local of its own: the original's helper held a 16-byte object the optimiser
deleted. Kept in a helper that calls nothing, it realigns the caller without moving the callees'
EBX parameters to the stack (R11 / esc43; CB5F0's this stays in EBX as in the game).

## 0x00086F70 C_vt_003AC06C::Show

FUNCTION: 0x00086f70 ?Show@C_vt_003AC06C@@
esc113: matched once FeFaderBegin reads the fader's m_layer through the global separately for the layer,
layer+1 and layer+2, in that order (esc112's rule), and Show reads g_feFade.m_texDict.m_textureId before the fader
block (the game loads it into EDI ahead of the fader stores). Through `w->m_layer` the block stays different.
this=ECX, textId=EAX, style/arg/value on the stack, ret 0xC.
Becomes the current screen. Text 0xF90 opens the full-screen backdrop for the intro movies; any other text
is shown as a message in the caption widget. Returns true. The backdrop's rectangle is three plain float
pairs: CVec2 locals (forced 8-alignment) in this body would move CB5F0's this=EBX onto the stack (R11).

esc66 (esc44 wrapper): called straight from Slot0's aligned body, CB3FrontEnd::StreamReady 0x151D0's callee
CMovieFrame::Create 0x1C9200 lost EBX in the final link (tools/ebxhunt.py).

## 0x000871D0 C_vt_003AC06C::Slot0

FUNCTION: 0x000871d0 ?Slot0@C_vt_003AC06C@@UAEXXZ (f43d 43 -> MATCH: the inlined music-mode change is CMusicPlayer::SetModeReread (musicplayer.h: `old` set after `restarted`, the no-change test reads the member again; one load, copied to ESI: the game's `mov esi,eax` .. `lea eax,[esi-1]`). History: MVP draft from the disassembly; this=ECX; esc504: NoticeAccept wrapper, ButtonAPressed conv SAME, 57 -> 43; left: the inlined SetMode(0) copies the old mode (game `mov esi,eax` ... `lea eax,[esi-1]`, ours `dec eax`; 0x787C0 has the same, the matched SetMode(0) users 0x14860/0x14D80/0x67880/0x6C280/0x8D790 use `dec eax`), the rest are jump offsets from those 4 bytes)
f43f (whole-program link 8 -> MATCH, harness MATCH kept): the close arm's four leave stores (flag, phase, 557A60,
timer) are written inside EACH result arm, not once in front of the `step == 3` test: the game emits them between
`cmp [ebx+4],esi` and its `jne` (hoisted out of both arms; f42l's rule), the link keeps a store in front of the
test in front of the compare. In the arms the flag is written first: VC emits the hoisted pair as phase, flag (with
phase first in the source the byte store comes out first, 6, in the harness and the link alike).
f9d: the out-of-line SetMode 0x154110 compares with `cmp eax,[esi+0x5F8]` (m_mode re-read although `old` is in
ECX), but `if (m_mode == mode)` in the header's inline is worse here (a second load of the mode into ECX and `cmp ecx,edi`, still `dec eax`): reverted.
esc209: CFeCamera::Setup re-declared (out, anchor, colour, pivot, size), stand-in added in the driver (it was
unresolved, so all-stack): 311 -> 305.
Per-frame step while the screen is current (phase 5): 0 stops the front-end music and waits for the movie
to load and its stream to start; 1 opens the backdrop (message: a 64..352 box) or, for the movie, the plain
fade; 2 waits for a button when Show asked for one (or for the movie's end flag 0x4D4239); 3/4 close the
screen and the movie and report the result (3 = finished, 4 = skipped).
