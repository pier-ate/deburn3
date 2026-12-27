# Matching notes: src/frontend/flow/C_vt_003AC1A8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC1A8: the game's source file of row 175 of config/xcu/header_profiles.csv. Part of flow_019.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

A 64-bit id from its two halves (stored apart in the lobby records). The union form matters: a shift / or composes
the value in registers, dword stores into the target schedule differently (0x6D100 22 -> 0).

## 0x0006D100 C_vt_003AC1A8::OnMessage

FUNCTION: 0x0006d100 ?OnMessage@C_vt_003AC1A8@@ (h15c 22 -> 0: both ids through JoinId, m_mode stored first. Tried before: esc301, with m_mode = 2 right after the g_fe_463B00 store: track as two dword stores into g_tourTrack 26, all four as dword stores 26, track+event as two CgsID locals 29 (no extra insns, the event copy takes EDX/ESI), 64-bit compose 52/54, patched-hi copy 39; m_mode late + dword stores 25; frame, dispatch, jump table and every call match; only the state-1 arm's four tour stores schedule differently: game loads 9C/B0, stores track.lo, loads B4, stores track.hi, loads B8, pushes the two screen constants, then stores event.lo/hi; ours interleaves with three registers and sinks the m_mode store to the call; tried: CgsID 64-bit compose (track: worse), lo/hi locals per pair, direct dword stores, event as one CgsID copy (same), m_mode=2 after the tour stores (26->25), escaping g_tourTrack/g_tourEvent/g_fe_463B00; suspect: scheduling/aliasing of the request block view; best score 25. esc110: the game's eax/ecx-only sequence is two back-to-back 64-bit copies (lo/hi load, store, next pair); the track built in a CgsID local and copied whole gives 22; with m_mode=2 right after the g_fe_463B00 store (where the game has it) the m_mode store lands right but the copies spread to EDX (26), and the local + early m_mode moves the msg-0 arm's registers (35))
Message handler of the keyboard-result state: msg 0 clears the request block (g_screenMgr.m_s4BFC+4),
msg 3 resets the lobby session and reopens the keyboard, msg 5 acts on a screen result (a) by the
sub-state (m_mode): 0..2 go through the lobby list set-up, 3 returns to the previous screen.
