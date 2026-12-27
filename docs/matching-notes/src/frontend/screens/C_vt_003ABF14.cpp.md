# Matching notes: src/frontend/screens/C_vt_003ABF14.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Front-end screens (config/tu_split.csv tu 244, 0x8D740-0x8DC60: headers H1 H2 H3 H5 H4 H6).
Func_8D790's SetMode(0) skips the m_mode == 4 test (esc421): CMusicPlayer::SetModeForwarded (g1).

## 0x0008D760 XNetLinkTakePending

The title sprite's set-up through a wrapper with no aligned object (esc44: keeps SetupFull's three
register params, this=EAX/pivot=ECX/anchor=EDX, under the caller's CVec2 locals, R11).

The same for C_vt_003AB510::Func_EE710 (this=EBX, esc57).

## 0x0008D790 Func_8D790

FUNCTION: 0x0008d790 ?Func_8D790@@YG_NPAVC_vt_003ABF14@@@Z
(esc421 199 -> MATCH: `char` loop counters keep both player loops as runtime loops (CInput::GetPads'
form; an int counter unrolls and folds the array away); SetupFull through the esc44 wrapper (R11);
behaviour fix: the (0, y) vector is the ANCHOR (EDX) and (0, 0) the PIVOT (ECX), the draft had them
swapped; the inlined SetMode(0) forwards the stored mode: SetModeForwarded.)
Starts the splash screen: makes it the current screen (phase 0), stamps the online players with the
clock, sets up the title backdrop sprite, opens the front-end widgets and drops the music to mode 0.

## 0x0008DA30 C_vt_003ABF14::Slot0

FUNCTION: 0x0008da30 ?Slot0@C_vt_003ABF14@@
(sv67_09/esc139: the old residual, `or al,0xff` before `mov ebx,1`, was ButtonAPressed's declaration
order; it matches with (bool edge, char player), R9.)
Idle splash screen (phase 5 only): after 90 s without input it leaves with the back cue; in
state 0 accept (any pad, edge) after a 2 s delay either asks the link prompt (a pending link
event) or leaves forward; in state 1 accept does the forward exit directly.
