Batch p430_mix report

va | size | status | attempts | note
0x0003A840 | 0x28f | NONMATCHING | 6 | CLightVolume::DrawInstances, promoted out of B3_MVP (src/render/render_010.cpp, LightVolumeDrawInstances; driver harness/render/render_010.drv.cpp + stand-ins harness/render/render_010.shaderconst.cpp; the draft Mvp_DrawInstances_3A840 is removed, the MVP caller DrawInstances now calls the real function). Prologue (eye/dir CVec4 copies + operator- asm), range tests, PS/VS constant calls, loop tail match. Left: the 4x4 product loop hoists matrix rows 0,2,3 into XMM5-7 where the game hoists rows 2,3 only (XMM6/7), so shuffle registers and the loop-head pad differ (~80 diff lines of the loop). Permuter candidate.
0x001C5500 | 0x2b2 | NONMATCHING | 5 | DrawFeCaptionTextB (src/cg1/render2d/render2d_005.cpp, stand-in in the driver removed). Structure, frame size, the two 2-pass ring loops and the call/pop sequence agree after hoisting the size/outline/shadow/black/col set-up above FeTextRectsB (the game computes it before the call). Left: CVec2 product-temporary slots and operand load scheduling (same temp-slot swap as 0x1C23E0 / 0x1C5230 / 0x1C5330). Permuter candidate.
0x00162A90 | 0x2db | NONMATCHING | 3 | PlaceAt stays a B3_MVP draft (DISABLED-FUNCTION). Compiled for real it gets p=EAX with pos, lens, stream all on the stack (game: pos=ECX copied to EDI at entry, lens/stream stack), which regresses matching caller Place 0x162A30 (cameratuning 18/42 -> 17/43, re-measured). Tried: removing the guard + stand-in, pos dereferenced before WorldSectionAt, pos copied to a local first. Guard, stand-in and comment restored; cameratuning back to 18/42.

Progress filters after my edits: cameratuning 18/42 (unchanged), render2d_005 22/51 (unchanged, 22 before), render_010 0/1 (new TU, driver created).

New matching rules
- A function that calls a same-TU callee first (FeTextRectsB) but whose game code computes all float set-up before the call: the set-up locals are declared before `int n = FeTextRectsB(..)` (0x1C5500); only `col.w *= a2` stays after the test.
- `CVec4 dir = F<CVec4>(gm, 0x690); negDir = -dir;` inside its own block, then `CVec4 eye = ...`, shares the dir/eye copy slot as the game does (0x3A840 prologue now matches).
- Loop entry in 0x3A840: `int n = count; if (n <= 0) return; ptr = m;` then `for (; n > 0; n--, ptr += 4)` reproduces the game's `jle exit; mov ebx,[ebp+0x10]` guard-then-IV (advancing the parameter `m` moved `all` to the stack).

Split corrections: none.

Merge items for header owners: none (no include/ changes).
Stand-in/driver changes: harness/cg1/render2d/render2d_005.drv.cpp lost its DrawFeCaptionTextB stand-in (the real body is in src now; src line 254 already takes its address). New harness/render/render_010.drv.cpp and harness/render/render_010.shaderconst.cpp (SetPixelShaderConstant 0x34E9A0 with ALIGN_NEED, SetVertexShaderConstant4 0x34F8F0).
No existing declaration signature changed. The old static name Mvp_DrawInstances_3A840 is gone; src/render/render_010.cpp still has the other drafts (3AAD0 etc.) under #ifdef B3_MVP, now starting after the promoted function.
MVP build not re-run by me (not asked for a link); LightVolumeDrawInstances keeps the draft's body and sits under an ordinary // FUNCTION: 0x0003A840 annotation, so the MVP link should map it the same way as other annotated functions.

Proposed symbols.csv rows: none new (0x3A840 already present).

Context pack gaps
- tryfn prints every differing function of the TU, not only the target; the target's block is far down the output (had to write the output to build/ and grep).
- The pack's "symbol not found" for a FUNCTION line with a made-up symbol (CLightVolume::DrawInstances): the symbol column must be a real map name or absent; ctxpack could say so for functions without a map symbol.
- The pack did not say that 0x162A90 already has a disabled draft in src/camera/cameratuning.cpp (line ~964) and a harness stand-in that Place 0x162A30 depends on.
- The pack did not list that harness/cg1/render2d/render2d_005.drv.cpp already had a stand-in for DrawFeCaptionTextB (the "stand-in" grep for the target itself was empty).
