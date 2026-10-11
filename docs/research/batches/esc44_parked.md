esc44_parked report (parked bodies made harness-visible without losing a TU match)

va | size | status | attempts | note
0x000A9D10 | 0x4d1 | NONMATCHING (harness-visible, was #if 0) | 1 build (+2 link fixes) | ShowResults, src/frontend/online/C_vt_003ABE74.cpp. TU 9/14 before, 9/14 after; same 9 MATCH set (SetRowHeader 0xAB130, SetRowLabel 0xAB240, SetRowCount 0xAB2A0 keep MATCH). Body itself not yet diffed/tuned.
0x001BCA20 | 0x679 | not changed (stays B3_MVP) | 1 probe | LobbyTranslateError, src/cg1/online/C_vt_003AC6F8.cpp. TU 90/95 before and after (probe reverted).
0x001659A0 | 0x54a | not changed (stays B3_MVP) | 1 probe | CFlowPartState::Func_1659A0, src/race/race_001.cpp. TU 19/41 before and after; with the body enabled 18/41 (Update 0x165940 lost). Probe reverted.
0x000453F0 | 0x4c5 | not changed (stays B3_MVP), cause found | 3 probes | DrawScrapes, src/render/sparks.cpp. TU 9/10 before and after; probes: real body 8/11 (Render 0x44E70 lost), volatile-mask probe 9/11 (Render MATCH back), `% 2` probe 8/11. Reverted; cause written into the source comment.

Per function

1. ShowResults 0xA9D10 (p470_mix)
   Cause: esc43 rule 4. ShowResults realigns (`and esp,-16`, CVec4 colour copies) and called SetRow* directly; as the
   pre-inlining direct caller it put their subtree into alignment mode and their register `this` went to the stack.
   (Original: SetRow* have only this one caller, convprobe: this=EDX/ECX/EDI, all caller-pop.)
   Fix: three `static __forceinline` wrappers (ResultsRowHeader/Label/Count) with no aligned object; the pragma
   around ShowResults changed from inline_depth(0) to inline_depth(1) so the wrappers inline while SetRow* stay out
   of line. #if 0 removed. Driver: noinline ResultsCaller() (plain, like Slot0 0xAA4D0 pushing this). New stand-in
   file for ED090 (this ECX, first EDI, 5 stack, ret 0x14), ED6C0, C_vt_003AB5D8::Init, the list globals,
   g_2dTextDrawB/SetupFontText (textpanel_stubs.h).
   MVP: the function was never in the MVP link (it was #if 0), it is now; its externs carry address comments
   (g_fe_56F050 etc.) for mvplink's alias step. No MVP caller/forwarder existed.
   Files: src/frontend/online/C_vt_003ABE74.cpp, harness/frontend/online/C_vt_003ABE74.drv.cpp,
   harness/frontend/online/C_vt_003ABE74.results.cpp (new).

2. LobbyTranslateError 0x1BCA20 (p484_mix) - not done
   Probe (body enabled, stand-in removed): 0x1BAF10 differs only in scheduling: ours `push ebx; xor ebx,ebx`, client
   loaded into EDX, the m_failed/m_busy stores before the call, m_resultCount after it; the game calls first, then
   reloads client into ECX and stores with EDX=0 kept across the call. With a memory-free callee the call is
   treated like arithmetic and sinks to its use. The game's LTCG did not do that although 0x1BCA20 touches no
   memory (checked: only cmp/jcc/mov eax,imm/ret within its 0x679 bytes). Same as esc43 rule 3; no new lever found
   within budget. Left as it was (B3_MVP draft + volatile-reading harness stand-in).
   Files: none changed (probe edits reverted).

3. CFlowPartState::Func_1659A0 0x1659A0 (p474_mix) - not done
   Probe: with the body harness-visible, Update 0x165940 passes this in EBX (game ESI): race_001 19/41 -> 18/41.
   The body differs from the game by an ESI/EBX swap: game this=ESI; best, the constant 4 and a zero constant in EBX
   (`mov eax,[esi+0x20]; xor ebx,ebx; cmp eax,ebx` before the timer block; zero stored to flow+0xAA0 and +0xC24);
   ws in EDI. Ours this=EBX; best/4/ws in ESI; zero stores are immediates. Likely esc50 (callee-saved zero needs
   enough zero stores): the inlined FlowTimerStart / `m_flags = 0x80` shapes have fewer zero stores than the
   game's. Other differences seen: the game reloads timer+0xA90 into ECX as the _allshl (0x245EE0) count; the
   game duplicates the `m_18 = dt + m_18` tail into the Build2 arm (xmm5 = dt); frame 0x118 matches.
   Not tried: forms of FlowTimerStart/flags stores that add zero stores. Left as it was.
   Files: none changed (probe edits reverted).

4. DrawScrapes 0x453F0 - cause found, not fixed
   Original: count EDX, list/type pushed (caller-pop); Render passes `mov edx,edi`.
   Cause: the constant 1. The game keeps it in ECX for the guard (`mov al,[g]; mov ecx,1; test cl,al`) and the
   inlined RwXbSetRenderState dirty=1 stores in the blend switch only; its inner loop has `and eax,1` immediate.
   Ours CSEs the switch's 1 with the loop's `(float)(j & 1)` into EDI (`and eax,edi`, re-materialised `mov edi,1`
   at the loop end), so the switch's scratch registers shift and count takes ECX.
   Proof: reading the mask from a volatile global instead of the literal 1 gave the game's guard code and count in
   EDX, and Render 0x44E70 MATCHED (sparks 9/11 with the body visible). `(float)(int)((unsigned)j % 2)` folds back
   into the same web (8/11). Still to find: a source form that keeps `and eax,1` but is not merged with the
   switch's 1 (ideas: the u value from a different expression the game may have used, e.g. a toggled int/bool
   carried across iterations, or a lookup; the RwXbSetRenderState inline itself is shared, don't change it).
   Also needed to enable it: the harness RwXbDrawWithState stand-in must be a .nogl.cpp (RW is not LTCG; the parked
   p350 driver defines it in the LTCG driver). Probe file kept at build/agent_esc44p/sparks.draw.nogl.cpp.
   Files: src/render/sparks.cpp (comment only: the cause above the DISABLED-FUNCTION note). Harness restored.

New matching rules (docs/research/ltcg-matching.md "esc44_parked", one line in docs/RULES.md)
- esc43 rule 4 (forceinline wrappers, inline_depth(1) not 0) also covers register-`this` leaf callees of a
  stack-`this` aligned caller (0xA9D10 -> 0xAB130/0xAB240/0xAB2A0).
- A literal constant shared between two regions (inlined RW render-state dirty=1 stores; a loop's `& 1`) can become
  one callee-saved web in ours and move a register param to another scratch register; the game keeps it scratch
  in one region (0x453F0, probe-proven).
- Func_1659A0: ESI/EBX swap of `this` traced to a zero constant in a callee-saved register in the game (esc50 family).

Split corrections: none.

Merge items: none (no shared header changed). harness/frontend/online/C_vt_003ABE74.results.cpp is new.

Proposed config/symbols.csv rows: none new (0xA9D10 row was proposed by p470_mix).

Budget: about 90 tool calls; 1 of 4 enabled (ShowResults); TU counts unchanged everywhere
(C_vt_003ABE74 9/14, C_vt_003AC6F8 90/95, race_001 19/41, sparks 9/10).
