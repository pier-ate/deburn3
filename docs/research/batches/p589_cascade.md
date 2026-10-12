p589_cascade report

Links: start build/finallink_p589 (B0 roots 3; class B 306 fns), end build/finallink_p589c (B0 roots 3; class B 329 fns; the rise is not from these edits:
a per-function state comparison of finaldiff.json p589 vs p589c shows only 3 state changes, identical -> masked-equal for 0x24DF0, 0x194400, 0x194430, none in a file I touched;
the harness ledger counts also moved with other agents' edits). No root fixed; no link state changed by my edits.

Roots analysed
- B0: 0x1BAF10 LobbyGameCallback, 0x1C8DA0 CPackedTexture::Unfixup, 0x155720 CMusicStream::Init: not touched (causes unchanged from p587 report; budget went to the WStrFormat hub).
- Cascade hub WStrFormat 0x1B2FF0 (harness MATCH; orig arg4 in EBX, ours stack): about 25 harness-MATCH callers (0x72290, 0x62b00, 0x2C080, 0x589E0, 0x7E900, 0x97FF0, 0xC5AC0, 0x641C0, 0x17C0A0 ...) differ only at their call to it.
  ebxhunt hunt 0x1B2FF0 returns several culprit sets, resolved one at a time:
  1. online_002.obj: OpenOnlineScreen98E80 (NONMATCHING draft). Its request param arrived in EBX (volatile request without CONV_STACK) and it held no zero in EBX.
     Edits: CONV_STACK(request), request reloaded at each use (macro `params`), `void *volatile screen` (gives the game's xor ebx,ebx at entry), no CVec2 local (offset.x/.y stores).
     Result: harness count unchanged (0 of 1, still differs), ebxhunt `show`: 98E80 convention same as original, WStrFormat still lacks EBX. Zero now lives in EBX in the harness body.
  2. C_vt_003ABF9C.obj: Func_B1EA0 (aligned, 'A'/'oA') -> FormatRankField 0xB23F0 -> FormatTime 0x63FD0 -> FormatArgs 0x641C0 -> WStrFormat. Added the esc44 wrapper FormatRankFieldW (static __forceinline) at its call in Func_B1EA0 (WRAP edge from `ebxhunt path`).
     After this, the next hunt dropped C_vt_003ABF9C and flow_001 from the culprit set.
  3. C_vt_003AB490.obj (FeTitleApplyStyle 0xC8CD0 -> WStrFormat via FeTitleSetStyle 0xC8F10 / SetText 0xC9240 chain): remaining culprit; no aligned ancestor. The draft FeTitleApplyStyle is NONMATCHING (1 build only before this). Its harness has WStrFormat as a stack-only stand-in (6 stack args, `call 0x10003460`) so the harness cannot show the game's `xor ebx,ebx; call WStrFormat`.
     A struct-with-name-pointer rewrite (game's dead [ebp-0x18] store) was tried once and reverted (frame 0xDC vs the game's 0xD8, no gain).
  The hub does not resolve within this budget: after fixes 1 and 2 `ebxhunt show` still reports WStrFormat orig=ebx all=-.
- Fresh link p589c: nothing worse than p589 from these edits (see above).

TU counts (progress --force, before -> after)
frontend/online/online_002.cpp 0/1 -> 0/1; frontend/online/C_vt_003ABF9C.cpp 5/15 -> 5/15; frontend/widgets/C_vt_003AB490.cpp 5/13 -> 5/13 (net unchanged; FeTitleApplyStyle source restored to its original text).

New rules
- A NONMATCHING draft that calls an EBX-param callee (WStrFormat arg4 = 0) must hold the zero in EBX itself: a request/screen param homed in EBX (volatile pointer read once) takes the register. Making both params volatile (read from the stack each use) gave the game's `xor ebx,ebx` at entry.
- `ebxhunt hunt` can list a culprit object whose own call is only part of the cause: commenting the call out changed the culprit set to the next one (C_vt_003ABF9C + flow_001), so remove culprits in rounds and re-hunt.
- A concurrent finallink run can fail with C1083 `_CL_` permission denied on a TU (widgetmgr.cpp) and then report pass 1 ICE/no image: rerun into a new dir.
- ebxhunt `snap --dir D` needs D/obj; finallink dirs keep the .obj files at the dir root, so use `snap --objs D` (my first snap with --dir failed; the previous snapshot in build/ebxhunt/snap was used for all hunts, plus `cc` of the edited TUs).

Split corrections: none.
Merge items: none (no shared header touched).
Proposed symbols.csv rows: none.
Pack/tool gaps: finalclass.tsv has no marker for "chain root"; ebxhunt snap's default objs path (<dir>/obj) does not exist in the current finallink layout.

Files changed
src/frontend/online/online_002.cpp
src/frontend/online/C_vt_003ABF9C.cpp
