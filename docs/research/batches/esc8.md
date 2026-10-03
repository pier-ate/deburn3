esc8: FeSetPrompt inliners (the prompt callbacks left by esc7). Opus, about 45 tool calls.

RESULT: 12 of the 13 assigned callbacks now MATCH. Neither FeSetPrompt nor SetPromptTexts needed a change:
include/frontend/online/onlinefe.h is untouched. The cause was in the callers' source shape. One shared stand-in fix
(SetPromptTexts) was also needed for 2 of them.

va | size | status | attempts | note
0x94E90 LobbyPromptCb0 | 0x80 | MATCH | 1 | one FeSetPrompt per branch
0x94F10 LobbyPromptCb1 | 0x80 | MATCH | 1 | same
0x95010 LobbyPromptCb3 | 0x80 | MATCH | 1 | same
0x95090 LobbyPromptCb4 | 0x80 | MATCH | 1 | same
0x95110 LobbyPromptCb5 | 0x80 | MATCH | 1 | same
0x95E60 LobbyPromptCb6 | 0x80 | MATCH | 1 | same
0x94DF0 LobbyPromptCb2 | 0xA0 | MATCH | 1 | same (esc7's screen-arg register difference went away too)
0x94F90 LobbyPromptCb7 | 0x80 | NONMATCHING | 1 | only EnterBrowse's `this`: the game uses EAX, ours EDI (TU-wide EnterBrowse problem, see below)
0xADF10 PromptCallbackA | 0x80 | MATCH | 2 | one FeSetPrompt per branch
0xAC920 PromptCallbackB | 0x80 | MATCH | 1 | same
0xA9420 OnlinePromptCallbackA | 0xA0 | MATCH | 4 | per-branch calls + SetPromptTexts stand-in CVec2 -> CVec4
0xA94C0 OnlinePromptCallbackB | 0xA0 | MATCH | 1 | same
0xB01F0 OnlineSetLeavePrompt | 0x80 | MATCH | 1 | CCC90 once, then `if (v) FeSetPrompt(A) else FeSetPrompt(B)`

Per-TU harness (before -> after): C_vt_003AC0F0 5/7 -> 7/7; C_vt_003ABF94 1/14 -> 8/14; online_004 8/14 -> 10/14;
C_vt_003ABE14 4/5 -> 5/5. `python tools/progress.py frontend` printed no DRIFT lines. Total 1652 matched (it was 1636
at the last full run, which includes other agents' work). All 13 drivers that define ONL_PROMPTTEXTS give the same
per-function results with the old and the new SetPromptTexts stand-in, except the two gains in online_004
(build/agent_esc8/base.txt vs all16.txt).

NEW RULES (in docs/research/ltcg-matching.md "Tail-merged inline copies: one call per branch (esc8)", plus 2 lines
in docs/RULES.md):
 1. Some if/else arms end in the same inlined call, and the game shows one shared tail after them. The source made
    the call in each arm, and the compiler tail-merged the inlined copies. One call after the if/else (with the text in
    a variable or a ternary) gives a different register allocation and schedule. Signature of the merged form:
    - the else arm uses another register for its loads (mov edx,[g_textBank]);
    - the second button (ECX) is zeroed before the first (EDX);
    - `mov ecx,this` comes before `xor al,al; push 2`.
    With a common call before the branch (0xB01F0), the merge also hoists the first g_promptButtons load and
    `xor ecx,ecx` above the branch.
 2. A stand-in for a callee with an `and esp,-16` frame (SetPromptTexts 0xCBE40) should hold a 16-class local
    (CVec4), not a CVec2. A CVec2 makes it W (R7b). With one more W callee (D4700), that turned the R7c `push ecx`
    pad of 0xA9420/0xA94C0 into `and esp,-8`. Experiments that did not help: D4700 -> deleted double (still realigns),
    and a CCC90 without the CVec2 (fixes the callbacks but loses 0xA8E60/0xA93B0).

SOURCE/HARNESS CHANGES:
 - src/frontend/online/C_vt_003ABF94.cpp, C_vt_003AC0F0.cpp, online_004.cpp: the callbacks call FeSetPrompt (and
   Func_CCC90) in each branch. NONMATCHING removed from the matched ones. The Cb7 note was rewritten.
 - src/frontend/online/C_vt_003ABE14.cpp: OnlineSetLeavePrompt as described above.
 - harness/frontend/online/online_standins.h: the SetPromptTexts stand-in holds a CVec4 (was a CVec2) under
   ONL_ALIGNED_CALLEE.
 Backups are in build/agent_esc8/bak/.

MERGE ITEMS / OPEN:
 1. onlinefe.h FeSetPrompt: no change needed. Ignore esc7's suggestion to declare button2 first; that was a symptom
    of the merge.
 2. C_vt_003ABF94 EnterBrowse 0x95430 (driftbisect: never matched at its last edit). The game passes `this` in EAX
    and copies it to ESI, while ours homes it in EDI. CloseBusyDialog, PollDialog4/8/14 and LobbyPromptCb7 have the
    same problem. The driver calls it on the constant g_screen. Next step: call it through a runtime pointer, and
    look at the "param forwarded from two call sites arrives in EAX/ECX and is copied" rule (RULES.md). Not
    attempted.
 3. Other FeSetPrompt or SetPromptTexts inliners with an if/else (C_vt_003ABE04 1/4, C_vt_003ABF34 20/30,
    C_vt_003ABF9C 0/1, password 1/2): worth a cheap pass applying rule 1.

SPLIT CORRECTIONS: none.
SYMBOLS: no new addresses.
