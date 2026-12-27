# Matching notes: src/hud/escapedistance.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000503D0 CB3HUDEscapeDistance::Update

Distance left for a racer to cover (inlined into Refresh).
esc678: __forceinline (the whole-program link called an out-of-line copy from 0x503E0; the game has none).

esc682 (esc568 wrapper): Refresh holds CVec4 locals; its direct IntToWStr call took the hub's dst=EAX away in
the whole-program link (build/agent_esc682/scan1.py).
