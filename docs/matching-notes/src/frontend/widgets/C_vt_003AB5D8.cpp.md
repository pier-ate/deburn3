# Matching notes: src/frontend/widgets/C_vt_003AB5D8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000E2880 C_vt_003AB5D8::Init

FUNCTION: 0x000e2880
(esc224: declared (anchor, pivot, list, height), the register params after the stack one with the EAX one
last, gives the game's entry (57 -> 12); the clamp then steps back by perEntry * the clamped thumb, which
re-reads m_step as the game does: MATCH. Earlier: esc49's (pivot, list, ...) gave list=ECX, pivot on the
stack; sv80_09's (list, pivot, anchor, height) 52.)
Sets the scroll bar up beside a list: two arrow sprites and a thumb sized to one entry (at
least 10 pixels high).
