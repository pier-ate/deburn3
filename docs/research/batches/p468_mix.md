Batch p468_mix report

va | size | status | attempts | note
0x001ADA40 | 0x31c | NONMATCHING | 2 | RenderStreamCube(CWorldStream*) in src/debug/entitymgr.cpp, real harness-visible source (was a partial B3_MVP draft Mvp_RenderStreamCube_1ADA40). Light-volume pass added (CLightVolume::Setup + DrawInstances/Lit per visible row-2 block, link offset within 2). Control flow, callees, stores, constants match; register allocation differs: the game keeps stream in EBP and the type index i and the block vis only in stack slots, ours gives EBP to vis (first loop) / i (second loop) and holds stream in ESI/stack. Tried: open-coded 17-block loop vs forceinline DrawCubeBlocks (no change).
0x0007A6C0 | 0x4c4 | NONMATCHING | 5 | C_vt_003ABFDC::Slot0 in src/frontend/screens/screens_014.cpp (new real source). First 230 diff lines match (frame via CONV_ALIGN_NEED, all keyboard-up arms, the Up arm). The Down arm's `g_sfx.Func_141400(); return;` is jump-threaded into the Up arm's identical block in ours; the game keeps its own copy with its own epilogue, so the rest is shifted by 12 bytes (every later instruction equal text). Tried: `&&` vs nested ifs, CONV_ALIGN_OBJ (wrong: ebp becomes the frame register, 3 saved regs instead of 4), (unsigned char) switch (fixes movsx -> movzx).
0x000453F0 | 0x4c5 | not-attempted | 0 | DrawScrapes stays the existing B3_MVP draft in src/render/sparks.cpp: its DISABLED-FUNCTION note says the harness version costs CScrapeMgr::Render 0x44E70's MATCH (count must arrive in EDX, ours ECX; p350 driver parked at research/parked/p350_sparks.drv.cpp) and 8+ attempts were already spent. Nothing changed.

Counts: matched 0 / attempted 2 / assigned 3. progress.py: screens_014 3/5 (no regression; Slot0 is the new 5th function), entitymgr 23/35 (unchanged 23).

Files changed
- src/debug/entitymgr.cpp: added DrawInstanceBlock (moved up from the 0x1ADD60 block, now before RenderStreamCube), DrawCubeBlocks, RenderStreamCube (0x1ADA40); Mvp_RenderStreamCube_1ADA40 (under B3_MVP) is now a one-line forwarder to RenderStreamCube (render/water.cpp and harness/render/water.lobby.cpp still use that name; I did not touch them).
- include/debug/entitymgr.h: added `void __stdcall RenderStreamCube(CWorldStream *stream);   // 0x1ADA40`.
- harness/debug/entitymgr.drv.cpp: added `RenderStreamCube(ws);` after RenderStreamDecals (0x3fcb4: push stream). No new stand-ins (Setup, LightVolumeDrawInstances/Lit, Render_Begin/End, SetStreamSource stand-ins already existed).
- src/frontend/screens/screens_014.cpp: includes (core/conv.h, audio/sfxplayer.h, frontend/felist.h, game/gameobj.h, game/input.h, game/raceobj.h), extern CViewSlot g_viewSlots[2] (0x4CFAD0), C_vt_003ABFDC::Slot0.
- harness/frontend/screens/screens_014.drv.cpp: removed the `C_vt_003ABFDC::Slot0() { g_ssClob(); }` stand-in, added noinline CallScreenFDC (CScreen *sc = &g_screen; Slot0(); Slot1();) called through a volatile pointer from HarnessEntry.
- harness/frontend/screens/screens_014.menu.cpp (new): includes screens_019.menu.cpp (real CInput menu bodies, page selectors, sound cues), plus Func_141400/Func_141440, real CFeListPos::Next, CViewSlot::SetName, g_viewSlots[2], g_profile, C_vt_003AB558::Release, C_vt_003AB5A8::Func_D0120 / SetText stand-ins.

New matching rules
- A `Func_X(); return;` arm that the game keeps as its own block (own epilogue) can be merged by our compiler into an earlier identical block when the later arm's conditional branch lands on a block start (Down arm jumps back to the Up arm's tail). Arms whose sound call follows a distinct widget call in the same block are never merged. Not solved by &&/nested-if rewrites.
- The 0x7A6C0 frame (push ebp; mov ebp,esp; and esp,-8; four callee-saved pushes with ebp reused as `this`) comes from CONV_ALIGN_NEED(); CONV_ALIGN_OBJ() makes ebp a real frame register (one fewer pushed register) and is wrong here.

Split corrections: none.

Merge items for header owners
- include/debug/entitymgr.h: added RenderStreamCube declaration (additive).
- render/water.cpp (lines 558, 623, 665, 703) could now call RenderStreamCube(CWorldStream*) directly and drop the Mvp_ alias and the harness/render/water.lobby.cpp stand-in; left alone because it is another TU.

Proposed config/symbols.csv rows (addresses to check against the existing file first)
0x001ADA40,RenderStreamCube,func,stdcall stack=stream ret 4,likely,p468_mix,"environment-cube pass: cull blocks, light chains B, light-volume instances; NONMATCHING (regalloc)"
0x0007A6C0,C_vt_003ABFDC::Slot0,func,this=ecx,likely,p468_mix,"name-entry screen update: keyboard widget input (keyboard up) or field select/accept/back; NONMATCHING (tail merge of Func_141400 arms)"

Context pack gaps
- DrawScrapes 0x453F0 was listed unattempted but already has a documented DISABLED-FUNCTION B3_MVP draft; ctxpack should list such cases as "existing draft, harness version known to cost a match".
- ctxpack did not point to the near-identical keyboard code in src/frontend/online/C_vt_003ABE14.cpp (State1) or the harness stand-ins in harness/frontend/screens/screens_019.menu.cpp; both were found by grepping callee names.
- tryfn prints a function's diff BEFORE its header line (diff body, then "0x... name: differs"); easy to misread as the next function's diff.
