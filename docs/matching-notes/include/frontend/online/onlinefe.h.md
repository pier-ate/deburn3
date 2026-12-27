# Matching notes: include/frontend/online/onlinefe.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The same, written out at the call site (esc97). LTCG's stack-alignment NEED test (a caller is NEED when it calls a
W function directly, depth 1) runs on the call graph before inlining: through FeSetPrompt (inline or
__forceinline) the caller only calls FeSetPrompt, so SetPromptTexts (W in the game) does not make it NEED. Use
this form where the game's caller is NEED through SetPromptTexts (OnlineShowBackPrompt 0xB4520 pads for it).

0x00567820 / 0x00567822 are g_menuFlow.m_state630.m_80 / m_82 (frontend/menuflow.h; esc132).

The session's callbacks for that request: second names of Func_FD710 and NotifyLobbyEvent (0xFD710, 0xFD720; netsession.cpp, which
ties them together with a linker alias). b4x: with the real names here the whole-program link closes a call cycle through
xblserver.cpp / C_vt_003ABE7C.cpp and 29 session functions lose their register parameters (NetPlayerAddSlot 0x1B7160).
