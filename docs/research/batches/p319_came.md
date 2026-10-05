Batch p319_came report

va | size | status | attempts | note
0x0015F5E0 | 0xa9f | not-attempted | 0 | C_vt_003A9AB8 slot 2 (road-following camera: RoadFind/RoadWalk/BlendKeys + aim tail like 0x160080); too large for the 70-call budget after the other two; no source written
0x0015C130 | 0xcb8 | NONMATCHING | 7 | C_vt_003A9514::V04(out, dt): full semantics written (stick reads, 4 modes, Turn rotations, zoom). Diff: out hoisted into EBX (our Retarget/Setup stand-in conventions: slot pushed, Setup this/out on stack), frame 0x1a4 vs 0x194, mode-2 toggle compiled as setne/inc
0x00160B90 | 0xdfd | NONMATCHING | 4 | InitCamTuning(char *p): shape matches (strings, store values, Register/RegisterFloat calls, first block incl. EBP/stack-spilled entry); remaining = scheduling of the stores vs the push 0/group pushes and mov edi,g_valueDB per effect block (permuter candidate)
Counts: 0 matched / 2 attempted / 3 assigned. progress.py cameratuning 15/37 (was 15), players 1/5 (was 1): no regression.

Changes made
- include/camera/players.h: V04 declaration changed to V04(CCamOut *out, float dt) (the real signature, ret 8); the only stand-in (harness/camera/players.drv.cpp placeholder V04) was removed and replaced by Orthonormalise, g_onlinePlayers, g_audioTime definitions.
- include/camera/cameratuning.h: ADDED InitCamTuning(char *p) (0x160B90).
- src/camera/players.cpp: added CCamPad/CCamPlayerRec local structs, Turn/UnitSignF helpers, ABS_INTO macro, V04; Setup got __declspec(noinline) (V04 now calls it; LTCG inlined it otherwise); includes audio/soundmgr.h; inline_depth(255) around V04 then back to 0.
- src/camera/cameratuning.cpp: InitCamTuning placed after InitSlot (needs RegisterVector). harness/camera/cameratuning.drv.cpp calls it after UnregisterCamTuning.

New matching rules
- Abs() (maths.h, fld/fabs/fstp asm) is NOT expanded under #pragma inline_depth(0) even through a static __forceinline wrapper (a function holding __asm is never inlined). To get the game's inline fabs there, use a statement macro with the asm on a function-level float temp (`tmp = v; __asm fld tmp / fabs / fstp tmp`); the game shares one temp slot.
- A new real caller of a NONMATCHING stand-in-convention callee (V04 -> Setup) makes LTCG inline it: mark the definition __declspec(noinline) in src.
- `CMatrix cur; cur = ToMatrix();` under inline_depth(0) calls CMatrix::operator= out of line; the game reads the rows via EAX like the CopyMatrix macro would not (macro reads the local slot). Use `#pragma inline_depth(255)` around the function and keep operator*/Rotation/GetQuat out of line by their asm/size (they stayed out of line).
- ValueDB init blocks (InitCamTuning): named per-block pointers (`float *spring=f; float *damping=&f[4];`) reproduce the game's EBP-held pointer and the stack-spilled entry pointer; plain f[i] indexing does not.

Split corrections: none.

Merge items for header owners
- include/camera/players.h: C_vt_003A9514::V04 now (CCamOut *out, float dt).
- include/camera/cameratuning.h: added InitCamTuning.

Proposed symbols.csv rows
0x00160B90,InitCamTuning,function,custom(this=EAX),medium,p319_came,sets camera-effect spring defaults and registers them with the ValueDB (cfg path +0x240); caller 0x167291
0x0015C130,C_vt_003A9514::V04,function,thiscall ret 8,medium,p319_came,free-camera update (pad sticks; modes 0-3 orbit/follow)
0x0015F5E0,C_vt_003A9AB8::V02,function,thiscall ret 4,low,p319_came,slot 2 of the road-following camera (not decompiled)

Pack gaps
- Decompiled pseudo-C was found at build/decomp/camera/<tu>.c, not named in the pack (path hint would save greps).
- tryfn prints the diff of all TARGET functions of the TU, not only the requested one (V04 section was in the middle of a 950-line dump); a --only filter would help.
- Pack did not show that C_vt_003A9514::V04 takes a float dt (ret 8) while the header declared one arg.
