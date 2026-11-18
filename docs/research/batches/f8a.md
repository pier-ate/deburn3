# Batch f8a (pattern sweep: f7 menu-entry pointers and the Open block's lo/hi form, offline frontend)

2026-11-19. 0 MATCH, 0 lost (tuscore on C_vt_003ABEEC: 0 changed / 0 gained / 0 lost; progress.py on the C_vt_003A* TUs
unchanged: ABEBC 3/4, ABFB4 2/3, ABEEC 9/10, AC044 3/6). The sweep found almost nothing to apply: the assigned TUs
have few NONMATCHING functions and none of them is a menu builder in the f7d sense.

## What was in scope

| TU | functions NONMATCHING now | menu-entry sweep applicable? |
|----|---------------------------|------------------------------|
| C_vt_003ABEBC.cpp | 0x73CE0 Start (602) | no: the entries are written in a 100-iteration loop (`item++`), not as fixed `m_items[k]` stores |
| C_vt_003ABEEC.cpp | 0x85F70 Activate (73) | moot: the 7-entry local arm and the n-indexed arm already match row for row |
| screens_027.cpp | 0x89DC0 (21) | no menu entries; 0x89C70 (three entries per page) is already MATCH |
| C_vt_003ABFB4.cpp | 0x80BD0 Show (not built in the harness) | n/a (Open block cannot be measured) |
| C_vt_003AC044.cpp | 0x717B0 OpenCarShow (431), 0x71F30 (30), 0x720B0 (106) | Open block tried, see below |

## Functions

| va | size | before -> after | status | note |
|----|------|-----------------|--------|------|
| 0x85F70 | 1141 | 73 -> 73 | NONMATCHING | remaining rows: the first Slot38 site (`mov eax,[eax+0x1b8]` + `mov ecx,eax` vs the game's `mov ecx,[eax+0x1b8]`) and the jump offsets it shifts. Two more forms, both 73: the call through the (unused) `ActivateSessionBool(mode, 0x98)` helper; `bool slot38 = g_session && mode && mode->Slot38(); if (!slot38)`. Note added above the function. |
| 0x717B0 | 832 | 431 -> 431 | NONMATCHING | Open block as 0x72600's lo/hi form (two reads of `g_widgetMgr.m_w0000.m_layer`, both declaration orders): 431, gives `lea eax,[ecx+1]; add ecx,2`. The game has `lea esi,[ecx+2]; lea eax,[ecx+1]` (a third form: neither the single `layer` local, which gives `lea edx,[eax+2]; inc eax`, nor lo/hi). Reverted to the single-local form. The function's real problem is elsewhere: the game's signature is ten stack words (`ret 0x28`, no register parameter) and ours nine (`ret 0x24`, EDI), so most of the 431 is the missing parameter / call set-up. |
| 0x73CE0 | 1898 | 602 -> 602 | NONMATCHING, not touched | loop builder; the note already lists the left-over rows (ECX dummy for FormatVehicleSlotText, EDI zero register, tex/layer swap) |
| 0x89DC0 | 276 | 21 -> 21 | NONMATCHING, not touched | already has the lo/hi form (f7d tried 9 forms on `this` ESI vs EDI); nothing new |
| 0x80BD0 | - | not measurable | not-compiling in the harness | Show's Open block uses the single `layer` local; the function is only built in B3_MVP / B3_FINAL_DRAFTS, so the lo/hi form cannot be scored here (needs harness stand-ins for 14 callees). Left as is. |

## Findings

1. The Open-block lo/hi rule (f7d point 4, 0x72600) is not universal: OpenCarShow's game code is a third shape
   (`lea esi,[ecx+2]` then `lea eax,[ecx+1]` from one register). Shapes seen so far: (a) `movsx esi; lea eax,[esi+1];
   add esi,2` = two reads of the member through the global (0x72600), (b) `lea edx,[eax+2]; inc eax` = one `layer` local,
   (c) `lea esi,[ecx+2]; lea eax,[ecx+1]` = the game in OpenCarShow; the source form that produces (c) is still open
   (a single read whose register stays live, e.g. the layer value also used after the two stores, is the first thing to try
   once the function's parameters are right).
2. f7's menu-entry pointer sweep only pays where the builder writes `m_items[k].text/.enabled/.highlight` for fixed k and
   then calls Setup; of the five TUs only Activate (0x85F70) and Func_89C70 (0x89C70) have that shape and both already
   match in those blocks.

## Merge items / follow-ups

- None for RULES.md beyond one line: "Open block shapes: single `layer` local = `lea edx,[eax+2]; inc eax`; two reads of
  the member = `lea eax,[esi+1]; add esi,2`; OpenCarShow 0x717B0's game shape is `lea esi,[ecx+2]; lea eax,[ecx+1]` (open)".
- 0x717B0: fix the signature first (ten stack words, game `ret 0x28`; ours has a ninth word and EDI as register param),
  then re-sweep the Open block.
- The remaining menu-builder candidates are in the lowprio online TUs (C_vt_003ABDEC, ABE04, ABE34, ABFAC, online_003,
  online_005) as listed in f7d.

## Files changed

- src/frontend/screens/C_vt_003ABEEC.cpp (note only above Activate; code reverted to the original)
- src/frontend/screens/C_vt_003AC044.cpp (note only above OpenCarShow; code reverted to the original)
- Scratch: build/agent_f8a/ (h.py helper, abeec.json score snapshot).
