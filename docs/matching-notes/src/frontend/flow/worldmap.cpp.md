# Matching notes: src/frontend/flow/worldmap.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC13C: the game's source file of row 135 of config/xcu/header_profiles.csv. Part of crasheventtitle.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

q17x: places in the big objects (they were objects of their own, which nothing else wrote or read).

Event kind (g_eventRequest+0x3C) from the event-class id. esc480: a 64-bit switch (the game's binary
compare tree at 0x66E38 / 0x66F3B, expanded in both callers).

## 0x00066C40 C_vt_003AC13C::OnMessage

FUNCTION: 0x00066c40 ?OnMessage@C_vt_003AC13C@@UAEXHHHH@Z
h10c 34 -> 0: storage for the harness globals (34 -> 20), the state change written whole in every arm (VC merges the
tails: 20 -> 10), the ENTER mode set by if / else instead of a conditional expression (10 -> 0).
Older history (esc606 53 -> 34: the Func_1E3D0 stand-in in
crasheventtitle.callees.cpp now has the game's convention (flag=EAX, record=EBX, region on the stack), so Func_1E5C0 takes
record in EAX copied to EBX (R3f) and ENTER's profile/sel land in EBX/EDI as in the game; left: 12 scratch-register
rows (EAX/ECX/EDX picks after CgsIDToString and in the ENTER arms' Func_74940 set-ups; permuter 700 s: none);
w30b (read only, 34): all 12 rows are EAX/ECX/EDX picks and in two of the three groups ours is shifted one register
against the game (game ECX,EDX where ours EAX,ECX after the second CgsIDToString; game ecx=global/eax=sete where ours
edx/ecx in the ENTER arm's Func_74940 set-up: ours never uses EAX there although nothing of ours lives in it);
f5d (read only, 34): the three sites are not one rotation (id2's halves game ECX,EDX / ours EAX,ECX; the online
arm's sel + mode game ECX,EAX / ours EDX,ECX; the +0x1C compare and +0x18 reload game EDX,EAX / ours EAX,ECX);
f42a (read only, 34): fullscore's FULL-BETTER 20 is the same 12 rows scored by the whole-program scorer
(dllcmp --game --mask on build/ltcgfull_f41 lists the identical register rows): not a harness-context gap.
older: draft from the disassembly (mvploop14b); harness-visible since p563; esc480: arms in jump-table order (NOTIFY first, ENTER last; table 0x67254: 2, 0, 3, 0x49), the online flag re-read per use, g_eventRequest+0x118 re-read in the track loop, EventKindOf a 64-bit switch, FindState called in the id1==0 / id2==0 arms and inline in the online arm with ONE shared EnterState tail, while the both-ids arm has its own full ChangeState (the game's duplicate tail with `mov ecx,ebx`, 0x67026), callee stand-ins with the game's conventions (harness/frontend/flow/crasheventtitle.callees.cpp): 1232 -> 53; left: ENTER has profile/sel in EDI/EBX vs the game's EBX/EDI (the Func_1E5C0 stand-in takes record in EBX, the game's in EAX copied to EBX: R3f, needs a Func_1E3D0 stand-in with record=EBX), the ER_(0x3C)=2 store reuses the 2 of `+8 = 2`, CgsIDToString arg regs; best score 53)
The event-select state (g_menuFlow+0x1A8, screen g_screenMgr+0xCE0). ENTER: puts the profile name on view slot 0
and shows the event list (its mode depends on the state it came from). No UPDATE arm. Results: 0 = an event was
picked: find it in the event database (by the list's selected id), record it and its tracks in g_eventRequest
(+0x118 entry, +0x12C track pointers, +0xE8/+0x140 the first track key) and go to state 0x9441407ECBC88C0F (or
0x94414036C5AD5E97 when g_fe550886); 2 = refresh the list; 3 = back (state 0xC0); 0x49 = remember the list
position and go to state 0x94413FD6EF6E02D9.

k2x: the bound in the condition here too. As a named local it is numbered beside i, and the two reloads at the
latch then follow the symbols in front of the file (tools/padscan.py: right at 41 of 64 pads, now at 58)

matching (i3s): the bound in the condition, no local: the outer latch's two reloads then keep the
game's order in the whole-program link too (`mov edi,[esp+0x14]; mov edx,[esp+0x38]` 0x66D38)
