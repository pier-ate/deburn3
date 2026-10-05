esc28 - disabled callee bodies (#if 0) that cost a matching caller

va       | size  | result                       | attempts | note
0x52AB0  | 0x22D | NONMATCHING (still disabled) | ~14 | CHud::Setup. Body itself is close (harness: only the ESI/EDI swap of its note). Cost to 0x53300/0x53420 bisected: ANY CVec2 local in Setup, even with Setup dead/uncalled, makes LTCG move `player` of the CHudWidget3AB32C/CCrashBreakerWidget/CStrikeWidget::Init stand-ins from EDX to the stack (also for the realign16 stand-in). Setup without CVec2s, or with them but without the LayoutA/B calls, keeps both MATCH. Calling Setup from an ALIGN_PROVIDER helper gives Setup the game's frame but does not fix the callees. Fix belongs in the stand-ins/driver alignment model; not found.
0x53300  | -     | MATCH (kept)                 | -   | only against the disabled Setup.
0x53420  | -     | MATCH (kept)                 | -   | as 0x53300.
0x538B0  | -     | (differs either way with Setup enabled; MATCH kept with Setup disabled) | - | game: ResetView realigns itself (and esp,-8) although its only caller Setup is entry-aligned.
0x5EC40  | 0x457 | NONMATCHING (still disabled) | ~16 | PickEventCar. Enabled + driver stub removed -> 0x5F4A0 differs (data->track copy: lo=EDI/hi=EBP, loads hoisted; game lo=EBP, store, hi=EDI). Bisect trigger: the inline CarIdAt() 64-bit select inside a loop (stub + that loop alone flips it). Not triggered by: plain g_carIds[i] loops (lo/hi/both), one select outside a loop, the same select loop in a driver function (even over g_carIds). Not fixed by: PickEventCar moved to file end, SCarId struct copy of the halves, removing the driver's direct Setup*/PickEventCar calls (game calls them only from Start/SetupSingleRace). 0x5F7B0 has the same lo/hi symptom already with the stub: one unsolved tie in the Setup* family.
0x5F4A0  | -     | MATCH (kept)                 | -   | only against the stub.
0x12C3F0 | 0x136 | not-attempted (disabled)     | 0   | budget went to the two bisects above; esc25's state stands (this=ECX vs game EAX; game keeps best on the stack with -1 materialised in EDX).
0x163630 | 0x183 | not-attempted (disabled)     | 0   | budget; esc25 recipe in the source note stands.

Counts: 0 bodies enabled, 0 new matches; 2 of 4 targets attempted. Per-TU counts unchanged:
cameratuning 13/26, physics_002 11/26, hud_009 11/15, eventrecords 5/10 (build/agent_esc28/{before,after}_*.json).

Whole-program check (task's "does the caller match in ltcgfull?"): no. With Setup enabled, ltcgfull had
0x53300/0x53420/0x52AB0/0x538B0 all differing, but so are 0x12C5F0, 0x163C90 and 0x5F4A0 with their callees still
disabled (their own callers are undecompiled, so standard conventions/unresolved externals); ltcgfull cannot
arbitrate these four. NOTE: build/ltcgfull/ltcgfull.json was last written by my run with CHud::Setup enabled
(1787/3268); re-run ltcgfull before relying on it.

New matching rules (docs/research/ltcg-matching.md, "Disabled callees" section, "esc28 follow-up"; RULES.md R3d):
1. Stack-alignment classification sees dead /GL functions: an uncalled function with a CVec2 local still changes
   how its NEED callees pad their calls (here: a stand-in's register param re-homed on the stack, R7a). Only #if 0
   removes a definition for alignment purposes. Evidence: hud_009 variants v1-v9 (build/agent_esc28/v*.cpp, run with
   build/agent_esc28/hv.sh): v4 (no CVec2) / v9 (CVec2, no LayoutA/B calls) MATCH, v5/v6/v8 (one CVec2) differ.
2. A disabled callee can cost a sibling it never calls; bisect its body before blaming its convention. Evidence:
   eventrecords variants e1-e14 (build/agent_esc28/e*.cpp): e8/e14 (CarIdAt select in a loop) flip 0x5F4A0;
   e10-e13, driver probe Esc28Probe do not.

Split corrections: none.
Merge items for header owners: none.
Symbols rows: none new.

Files touched:
- src/hud/hud_009.cpp: note only (esc28 line under the #if 0 header of CHud::Setup).
- src/game/eventrecords.cpp: note only (esc28 bisect lines above the PickEventCar #if 0).
- docs/research/ltcg-matching.md: "esc28 follow-up" paragraph in "Disabled callees (esc25)".
- docs/RULES.md: R3d.
- harness files: tried and restored byte-identical to the originals (backups build/agent_esc28/bak/).
Scratch: build/agent_esc28/ (h.sh / hv.sh harness runners, variant sources, ltcg1*.txt).

Suggested next steps: (a) hud: make the Init stand-ins robust to a W grandparent (try real-shaped frames: 3AB32C
Init = EBP + sub 0x20 + push ebx/esi/edi, Strike = sub 0xc + push ebx/edi; or decompile the real Init bodies
0x4EDC0/0x4F020/0x54630 into the harness), then enable Setup with case `CallSetup(){ALIGN_PROVIDER(); g_hud.Setup();}`
and drop CallLayoutA/B + g_cbReset; (b) eventrecords: attack the shared lo/hi tie on 0x5F7B0 first (it fails with
the stub too) - a fix there likely carries 0x5F4A0 through PickEventCar's enabling; permuter candidate.
