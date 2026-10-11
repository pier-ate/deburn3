Batch p519_mix report

TU counts (python tools/progress.py <tu>):
  render_023: before 1/1, after 1/2 (new function NONMATCHING; 0x45EE0 still MATCH)
  entitymgr:  before 23/37, after 23/38 (new function NONMATCHING; no regression)
  playercarrumble (checked, includes entitymgr comments only): 24/56 cached, unchanged

va | size | status | attempts | note
0x000474D0 | 0xbbf | NONMATCHING | 2 | DrawScreenBlur2(const float *p), real source in render_023.cpp (was the B3_MVP draft Mvp_DrawScreenBlur2_474D0, removed; MVP caller in entitymgr.cpp now calls DrawScreenBlur2). Plain-float version of the draft; the game builds every tap through CVec2-style temporaries copied via integer registers (unrolled x4, pow on x87 through 0x244E9C, 0x14C frame). Ours: first attempt had Mvp_GmInt as an out-of-line custom-convention function (eax=offset); made the three helpers __forceinline (second compile). ~610 diff lines remain. Prologue (and esp, fld -1.1 / 3.0 constants) agrees.
0x001AB820 | 0xc07 | NONMATCHING | 2 | SDebugWallBuffer::GatherWalls(int player) (this=ECX, ret 4), written from the full disassembly (anchor/re-anchor on the player's split, distance fade of the 0x754B30 wall colour, walk to the end of link chain 0, back 15 nodes, then GATHER_QUAD along chain 1 with near wall triangles and faded debug quads, then BuildWalls). Compiles and links in the harness; all of the body differs: this arrives in EAX (game ECX), frame 0x104 vs 0xa4, colour/CVec4 constructors out of line under inline_depth(0) (needed for Clamp 0x13B80 / Vec4Cross 0x328F0 / Normalise 0x11640 / NormaliseLength 0x2C0D0 to stay calls). Not wired into the MVP draft of 0x117870 (Mvp_PlayerCarUpdate_117870 in playercarrumble.cpp still leaves out the 0x1AB820 gather; its call would be GatherWalls on car+0x1590 with [in+0x27D0], not done: untested in xemu).

Files changed
  src/render/render_023.cpp (shared helpers moved out of B3_MVP; real DrawScreenBlur2; old Mvp_DrawScreenBlur2_474D0 deleted; 0x461C0 draft and FeViewPassB stay under B3_MVP and still use the shared helpers)
  src/debug/entitymgr.cpp (SDebugWallBuffer: pad0000 -> SWallTri quad[42], new fields quadCount 0x24C0, vertCount 0x24C4, lastSplit 0x24D4, fadeIn 0x24D8, nearPlayer 0x24D9, offset checks added; SRacerRoadView, SWallColour, GatherWalls and macros added before BuildWalls; B3_MVP caller of the blur pass now calls DrawScreenBlur2)
  harness/render/render_023.drv.cpp (calls DrawScreenBlur2 with a volatile param pointer)
  harness/render/render_023.blur.cpp (new: SetPixelShaderConstant, RwXbDrawWithState (PIN_FUNC), RestoreBackBuffer, SetPlainTexturedPassStates stand-ins)
  harness/render/render_023.crt.nogl.cpp (new: includes ai_014.ftol2.nogl.cpp, plain-C _CIpow stub, no asm)
  harness/debug/entitymgr.drv.cpp (HarnessEntry7 -> GatherWalls)
  harness/debug/entitymgr.vec.cpp (new: includes src/gamemodes/gamemodes_016.cpp for CVec4::NormaliseLength)

New matching rules / observations
  - Under inline_depth(0) even __forceinline constructors stay calls (SWallColour ctor, static-init guard shape lost). A function that needs both out-of-line header inlines and an inlined local constructor cannot be written inside the pragma region; try wrapping out-of-line callees through noinline stand-ins instead (not tried).
  - `static CVec4 col(...)` shape in the game: guard bit 0 of the dword after the object (0x754B40 after 0x754B30..3C) and four movss stores = a function-local static with a dynamic constructor.
  - tools/tryfn.py prints each function's diff BEFORE its status line (the "differs" line belongs to the block above it).
  - GatherWalls and AddDebugQuad share `this`: the debug buffer is one object (quad[42] at 0, tri[42] at 0xA80, vertex buffer at 0x1500, counts at 0x24C0/0x24C4/0x24C8); AddDebugQuad's EDI buffer is the caller's this.

Split corrections: none. 0x474D0 and 0x1AB820 lie inside their TU ranges.

Merge items for header owners: none (no include/ changes).

Proposed symbols.csv rows
0x000474D0,DrawScreenBlur2,func,custom,tentative,src/render/render_023.cpp,second speed-blur pass; params in EDI
0x001AB820,SDebugWallBuffer::GatherWalls,func,thiscall,tentative,src/debug/entitymgr.cpp,this=ECX ret 4; gathers wall quads for the player
0x00754B30,g_wallDebugColour,data,,tentative,src/debug/entitymgr.cpp,function-local static CVec4 of GatherWalls (guard dword 0x754B40)

Context pack gaps
  - Pack listed 0x244E9C as non-LTCG "?" (it is the jump to _CIpow); stand-in lived in camera/cameratuning.drv.cpp (a drv file, not includable).
  - 0x1AB820's pack did not say that its `this` is the same object as AddDebugQuad's EDI buffer and BuildWalls' this (found by reading the callee conventions).
  - Pack header said entitymgr 37 functions, harness now counts 38 with GatherWalls.
