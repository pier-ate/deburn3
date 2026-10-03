esc7: the dead `push ecx` pad in address-taken prompt callbacks (Opus, about 112 tool calls)

RESULT: root cause found (rule R7c). The pad now matches in all 13 assigned callbacks and in 2 direct callees. +2 MATCH.

va | size | status | attempts | note
0x94E90 LobbyPromptCb0 | 0x80 | NONMATCHING | 6 | pad fixed; left: FeSetPrompt regs (shared, see below)
0x94F10 LobbyPromptCb1 | 0x80 | NONMATCHING | 1 | as Cb0
0x95010 LobbyPromptCb3 | 0x80 | NONMATCHING | 1 | as Cb0
0x95090 LobbyPromptCb4 | 0x80 | NONMATCHING | 1 | as Cb0
0x95110 LobbyPromptCb5 | 0x80 | NONMATCHING | 1 | as Cb0
0x95E60 LobbyPromptCb6 | 0x80 | NONMATCHING | 1 | as Cb0
0x94DF0 LobbyPromptCb2 | 0xA0 | NONMATCHING | 1 | pad fixed; left: register of the screen arg (eax vs edi) + FeSetPrompt
0x94F90 LobbyPromptCb7 | 0x80 | NONMATCHING | 1 | pad fixed; left as Cb0
0xADF10 PromptCallbackA | 0x80 | NONMATCHING | 1 | pad fixed; left: FeSetPrompt regs
0xAC920 PromptCallbackB | 0x80 | NONMATCHING | 1 | as above
0xA9420 OnlinePromptCallbackA | 0xA0 | NONMATCHING | 1 | as above
0xA94C0 OnlinePromptCallbackB | 0xA0 | NONMATCHING | 1 | as above
0xB01F0 OnlineSetLeavePrompt | 0x80 | NONMATCHING | 1 | pad fixed; left: hoisted g_promptButtons load (was already annotated)
0xABB20 PollPrompt4 | 0x?? | MATCH | 2 | BuildMenu stand-in: ALIGN_NEED() instead of a live CVec2 (this=EAX)
0xAC720 PollTab2 | 0x?? | MATCH | 1 | same driver fix
0x8CDB0 C_vt_003ABF1C::Slot0 | 0x40 | NONMATCHING | 2 | CONV_ALIGN_NEED + switch + true virtual call: still frameless (scratch only, src untouched)
0xA7130, 0xD3AD0, 0x69340, 0x8B300, 0xB5A40, 0x2D8F0 | - | not-attempted | 0 | budget; see triage below

Per-TU progress (harness, before -> after): C_vt_003AC0F0 3/7 -> 5/7; online_004 8/14 -> 8/14 (same set, checked
per function); C_vt_003ABE14 4/5 -> 4/5; C_vt_003ABF94 1/14 -> 1/14. NOTE: ABF94 was already 1/14 before esc7.
EnterBrowse, CloseBusyDialog and the PollDialogs differ in this/arg registers, not in frames. Something shared
(widgetmgr.h or online_standins.h, both edited recently) seems to have regressed this TU. Someone should look.

NEW RULE R7c (written to docs/research/ltcg-matching.md "Address-taken functions and stack alignment", and as one
line in docs/RULES.md):
 Taking a function's address in CODE counts as an aligned call edge when the taker is in aligned mode. The
 address-taken (cdecl) function then gets an aligned entry for its own stack-argument byte count, and pads its
 calls (`push ecx`/`pop ecx`). Addresses that appear only in DATA (vtables, static initialisers, i.e. the drivers'
 `void (*volatile g_pin)() = &Cb;`) and addresses taken in non-aligned functions give no aligned entry.
 Original evidence (alignscan --all, no-direct-caller game functions): referenced from code: 13 pad-only + 9 ebp8
 without `and`, 0 realign8. Referenced from data only: 81 realign8, 0 pad-only, 0 ebp8.
 Toy evidence: build/agent_esc7/toy/t20.cpp (Take0/1/2 aligned takers: the 2-arg callbacks pad, the 1-arg ones
 don't need to); t1/t2/t4/t5/t8/t19: data refs, non-aligned takers and non-/GL refs give no pad.
 Why the pad appeared "unexplained": the callbacks are called as cb(ok, user) (BuddyF0Callback 0x1BDFD0 pushes
 2 dwords), so they take 8 argument bytes. Declared with one argument, the parity needs no pad.
 Harness form: ALIGN_TAKE(stmt) in harness/common/align.h (new). It runs stmt in a NEED helper called from a
 provider helper. Drivers: drop static pin initialisers and direct calls to the callback; ALIGN_TAKE(g_x = &Cb).
 Side rules: (a) a stand-in made W with a live CVec2 can move the callee's `this` from EAX to ECX; ALIGN_NEED()
 (a deleted double) gives W without that (0xABB20/0xAC720). (b) In toy t6, CONV_ALIGN_NEED() in a data-referenced
 function with 2 W callees gives `and esp,-8`, which contradicts the conv.h comment. It did not reproduce on
 0x8CDB0.

SOURCE CHANGES (all within the assigned files):
 include/frontend/online/screens_C_vt_003ABF94.h, screens_C_vt_003AC0F0.h, screens_online_004.h,
 screens_C_vt_003ABE14.h: the callbacks take an added `void *user` (the real cb(ok, user) type). Mangled names in
 the FUNCTION lines are updated (YAX_N@Z -> YAX_NPAX@Z, YAXD@Z -> YAXDPAX@Z).
 harness/common/align.h: + g_alignTaken, ALIGN_TAKE(stmt).
 harness drivers C_vt_003ABF94 / C_vt_003AC0F0 / online_004 / C_vt_003ABE14: ALIGN_TAKE replaces the static pins.
 AC0F0's BuildMenu stand-in uses ALIGN_NEED(). Backups: build/agent_esc7/bak/.

MERGE ITEMS (owners of onlinefe.h / widgetmgr.h / the AB5A0 TU):
 1. FeSetPrompt (include/frontend/online/onlinefe.h): every inliner zeroes button2 (ECX) before button1 (EDX).
    Declaring `button2` before `button1` in FeSetPrompt fixes that in 0xADF10 (scratch
    build/agent_esc7/c0f0.cpp). Two differences are left in all ~12 inliners: the game loads `mov ecx,0x550DA0`
    (this) before `xor al,al; push 2`, and uses EDX for the else-branch g_textBank load. Probably the
    SetPromptTexts declaration or stand-in (0xCBE40, AB5A0 TU, being edited by another agent). Passing the widget
    as a parameter of the inline didn't change it. Not applied, because the header is shared and the AB5A0 agent is
    active.
 2. C_vt_003ABF94 regressed to 1/14 for non-alignment reasons (see above).

TRIAGE OF THE REST OF THE push-ecx LIST (from alignscan --hint; not attempted):
 0xA7130 Slot0 (virtual, data-referenced): `and esp,-8` frame; not R7c, the vtable-realign case (like 0x8CDB0, open).
 0xD3AD0, 0x69340: they have direct aligned callers (0x804D0, 0x692B0/0x69440), so plain R7b: call them from a
   provider; the callees 0xD3060 (ebp8) and 0x80BD0/0x82350 (realign16) need ALIGN_NEED in their stand-ins.
 0xA3000, 0xA1560, 0x8EF10, 0xE8B70, 0xD0860, 0x1633F0: check whether their address is code-referenced (R7c) or
   whether they are directly called (R7b); several are "this on the stack" register-homing cases rather than pads.
 Quick test: python - to find refs of the VA in orig/default.xbe (code = R7c; data only = vtable realign).

SPLIT CORRECTIONS: none.

SYMBOLS (no new addresses; these are signature corrections only, not new rows):
 0x00094E90..0x00095E60 LobbyPromptCb0/1/3/4/5/6, 0x000ADF10, 0x000AC920, 0x000A9420, 0x000A94C0, 0x000B01F0:
 cdecl (ok, user), with the second argument unused. Their address is stored to g_buddyClient+0xF0 (0x57C2BC) and
 called by 0x1BDFD0.
