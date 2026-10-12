p571_promote report

va | size | outcome | attempts | note
0x14B600 CAudioGame1150::Func_14B600 | 0xEAE | NONMATCHING (harness-visible, out of B3_MVP) | 3 | CONV_STACK_THIS; 28 UnregisterValue unrolled (head now same shape as game up to the zero-in-EBX difference); the game keeps 0 in EBX for the whole function (xor ebx,ebx at entry; cmp eax,ebx / mov [..],bl) where ours uses test and uses EBX for cfg; frame 0x14c vs 0x110. Needed a Find stand-in (this=EDI, var on stack) and /FORCE:UNRESOLVED in the driver.
0x367C0 DrawLightTrails (was Mvp_DrawTrail_367C0) | 0x19xx | NONMATCHING (harness-visible, out of B3_MVP) | 3 | frame 0x114 vs 0x204, register allocation differs from the prologue on; history loop head and push-buffer code same shape. Only CoronaFxDraw 0x17F7E0 stays under B3_MVP now (guard moved to just before it).

TU counts (before -> after, progress.py --force):
 audio_015 20/48 -> 20/48
 render_006 3/11 -> 3/11
 physics_002 16/58 (rebuilt, unchanged), audio_014 28/53 (rebuilt), boottask 18/20 (rebuilt)
 (the total attempted count rose by the two new harness-visible functions; no MATCH lost)

Rename: Mvp_DrawTrail_367C0 -> DrawLightTrails (name already in config/symbols.csv 0x367C0); only reference was inside render_006.cpp.

Files changed:
 src/audio/audio_015.cpp
 src/render/render_006.cpp
 harness/audio/audio_015.drv.cpp   (HARNESS-LINK /FORCE:UNRESOLVED, call of Func_14B600)
 harness/audio/audio_015.p571.cpp  (new: CValueRegistry::Find stand-in)
 harness/render/render_006.drv.cpp (HarnessEntry3 calling DrawLightTrails)
 build/agent_p571/ (scratch), build/reports/p571_promote.txt

New rules: a 28-way unregister run is written unrolled (the game unrolls it; a table loop rolls). The old CTrackAudio stand-in for 0x14B600 in C_vt_003AD188.p314.cpp is unaffected (that harness does not compile audio_015).
Merge items: none (no shared header changed). No symbols.csv rows.
Pack notes: no ctxpack existed for this task.
