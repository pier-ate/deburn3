Batch p424_mix report

va | size | status | attempts | note
0x000E2480 | 0x2f3 | NONMATCHING | 5 | C_vt_003AB4D0::NextEntry, src/frontend/widgets/widgets_005.cpp (new) + harness/frontend/widgets/widgets_005.drv.cpp (new). Forwards twin of PrevEntry 0xE21D0: control flow and calls equal; register homes differ (game this=EBP, region=EBX loaded at entry, count stored in the dead this slot [esp+0x50], frame 0x3c; ours this=EBX, region spilled, frame 0x40). Same unsolved blocker as PrevEntry. Tried: region local at top, m_region everywhere, pointer-walk list pointer (worse, frame 0x40), no CONV_STACK_THIS (worse).
0x000ADFE0 | 0x33b | NONMATCHING | 8 | OnlineListOpenOn, src/frontend/online/online_005.cpp (new) + harness/frontend/online/online_005.drv.cpp (new). First ~100 instructions equal incl. frame (push ecx pad, via ALIGN_PROVIDER + stand-ins without CVec2). Differs in: (a) help-bar text load/store schedule, (b) register order of the second-block prompt-text loads, (c) tail layout: game falls into the state=3 block with one shared "mov al,1 / ret 8" epilogue after it and the m_4b4=false arm at the end; ours duplicates the epilogue inline. Tried: pointer locals vs typed view struct, per-block strings locals, started-flag in two polarities, early return.

Counts: 0 matched / 2 attempted / 2 assigned.

Signature corrections (header edits, all stand-ins updated)
- include/frontend/C_vt_003AB4D0.h: NextEntry(int arg) -> NextEntry() (this on the stack, ret 4; the "arg" slot is the dead this slot). No other users.
- include/frontend/flow_p15.h: OnlineListOpenOn changed from `void __stdcall (void *list, void *settings)` to `bool __stdcall (void *screen, const char *name)`: the original returns true (mov al,1) and arg2 is a UTF-8 name (Utf8ToUnicode source, also passed to 0x21BD40). Updated stand-ins and the two call sites in harness/frontend/flow/C_vt_003AC108.drv.cpp (casts), C_vt_003AC130.drv.cpp, C_vt_003AC164.drv.cpp, flow_019.drv.cpp. progress.py: AC108 10/10, AC130 3/3, AC164 4/5, flow_019 3/8 (built after the edit; I did not have a before-number for flow_019 and AC164, they compile and link).
- include/cg1/lobbyclient.h: added `int LobbyTrackerRequest(void *tracker, int kind, const char *name); // 0x21BD40` (non-LTCG cdecl, 0 = accepted).

New matching rules / observations
- A callee that the original calls with pushed args (non-LTCG, 0x21BEA0/0x21BD40) needs PIN_FUNC in the driver, otherwise LTCG gives the stand-in a register convention and the caller's call-site differs (online_005 drv: the tracker tail went from 79 to 63 differing lines).
- Entry-aligned (push ecx) target: remove aligned objects from the non-listed callee stand-ins (Setup 0xF0EA0 CVec4, CCC90 CVec2 under ONL_CCC90/ONL_ALIGNED_CALLEE) else HarnessEntry-called target becomes an `and esp,-8` provider; ALIGN_PROVIDER() in HarnessEntry plus the already-aligned stand-ins of C_vt_003ABE7C.enter.cpp (#included) reproduced the pack's frame.
- Raw-offset screen fields: a local pointer pair (list, items) for the Setup call with items[1] written through a typed view of the same screen reproduced the game's lea/push order; using only typed view fields or only RawAt expressions did not.

Split corrections: none (0xE2480-0xE2780 and 0xADFE0-0xAE320 consistent with the disassembly; the last instruction of 0xADFE0 is at 0xAE316).

Merge items for header owners: the three header edits above.

Proposed config/symbols.csv rows
0x0021BD40,LobbyTrackerRequest,function,cdecl,medium,p424_mix,non-LTCG lobby tracker request (tracker; 0; name); returns 0 when accepted
0x000ADFE0,OnlineListOpenOn,function,stdcall,high,p424_mix,returns true; (screen; UTF-8 name)

Pack issues
- Pack declared NextEntry with an int arg and OnlineListOpenOn's second arg as "settings": the disassembly shows neither (only this on the stack, name is a UTF-8 string).
- Pack listed no stand-in for 0x21BD40 or 0xF0EA0's CFeListPos* overload; the existing C_vt_003ABE14.state1.cpp one was reusable as a template.
