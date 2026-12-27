# Matching notes: src/frontend/flow/C_vt_003AC1C4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC1C4: the game's source file of row 167 of config/xcu/header_profiles.csv. Part of flow_018.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0006B920 C_vt_003AC1C4::OnMessage

FUNCTION: 0x0006b920 ?OnMessage@C_vt_003AC1C4@@UAEXHHHH@Z
h10c 36 -> 0: only the driver was wrong (g_frontEndRequest.m_crashParty, a field of the event request block, did not escape, so its load
passed the stores to m_18 / m_1c). Older history (h9c, 290 -> 36: the end-of-sequence code and the FlowStepB tail are written in both switches and merged by VC; `break` (not `return`) after the last statement of each case decides that the first copy is kept (276 -> 51); `list->pos--` on the member; one `fromMessage = true` after the inner if chain (51 -> 36). Left: ENTER's `cmp [ebp+0x10],K` is split into a load and a compare in ours; 21 spellings of that compare tried. Before that, 290 (esc327, was 310): the game has the case-7 end-of-sequence code and the case-3/4 FlowStepB tail once each (non-1c case 8 `m_1c = 1; jmp` into the former, non-1c case 3 jumps into the latter after its `movzx ecx,[pos]` with ecx = pos): two gotos with a shared pos local give exactly that code, but ours places both labelled blocks after the non-1c case 8 (its goto becomes the fallthrough) instead of in the m_1c switch; case 2 is ONE FlowStepB call on a char local set in both arms (the compiler tail-duplicates the call; the char phi lives in [esp+0xc], hence `mov byte [esp+0xc],cl; mov edx,[esp+0xc]; push edx`), now all rows equal. Tried: the 1-byte struct param (stack copy right, but temporaries built in the arg slot: 341), `b = 7; break` into one shared switch (no jump threading: 399), non-1c switch first with the labels in the else (404), inline helper twice, goto endSequence alone. Left also: the ENTER block's `cmp [ebp+0x10],K` / `mov cl,1` scheduling)
State at g_menuFlow+0x240 (the message/choice screens): runs a sequence of screen codes, stepping
through it with the screen results.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
