# Matching notes: src/frontend/screens/moviegains.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`p.m_fade = g_sfxScaleC;`
esc632: the music fade global (game movss [0x3EC930]; written at 0x153BA5), not 0.455f

A call-free helper for the CVec4 copy: the aligned temporary of operator= stays out of Show's own body
(R11/esc43: it re-homes the EBX `this` of Stop 0x153310 and others onto the stack).
The game calls CVec4::operator= (0x116A0) out of line here: inline_depth(0) inside the helper keeps the
operator a call while the helper itself inlines (esc254 from ddc; as ClearRow's OnlineCopyColour).

## 0x00071000 CCarUnlockScreen::Show

FUNCTION: 0x00071000 ?Show@CCarUnlockScreen@@QAE_N_KHH@Z
(esc254 from ddc 128 -> 19: CopyVec4 under #pragma inline_depth(0) gives the game's out-of-line CVec4::operator=
0x116A0 call and its sub esp,0x14 frame, nameId as a ternary, lo/hi read before the widget stores; esc328 19 -> MATCH,
harness stand-ins only: Setup 0xB8850 in the esc127 store form (eax/ecx/edx, caller-pop), Func_BFCB0 with two
locals in ESI/EDI so `this` arrives in EBX, Func_BA1C0 using `this` twice (it went to the stack) and the
AudioBeginFrame/AudioEndFrame stand-ins given distinct bodies (they folded into one address))
Shows the car-unlock screen: registers the movie gains once, switches the music to mode 3 and stops it,
starts both unlock streams (intro bank song 1, movie bank song 0x21), then sets up the showroom car view
(m_w60C0), the name help line, the description text and the fader.

`const unsigned short *help = g_textBank->strings[nameId];`
esc142 help-bar form
