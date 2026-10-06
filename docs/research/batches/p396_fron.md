p396_fron report

va | size | status | attempts | note
0x000F0910 | 0x392 | NONMATCHING | 2 | C_vt_003AB4C8::Release. Structure/free sequences/FreeChildren calls agree. Game: this=EDI, layer=EBP, layer+1/+3/+4 as explicit lea+shl; ours this=EBP, layer ESI/EDI, +k folded into displacement.
0x00082350 | 0x393 | not-attempted | 0 | CExtrasSlide::Show: batch tool-call budget spent on the other three.
0x000F59B0 | 0x396 | NONMATCHING | 5 | DrawGlobeQuads (three black quad strips). Game: mesh ptr ESI, colour EDI, frame 0x24, vertex stores interleaved; ours quad ptr in EBX, frame 0x18.
0x00081BB0 | 0x3E5 | NONMATCHING | 7 | FormatGoalText (real size 0x3E5, pack says 0x460). Prologue, jump table, cases 0-10 and 12-29 match; only case 11 differs (own copy with DX temp in game; ours merges its minus-sign arm into the 1..10 tail).
RefreshGoalTexts 0x82290 still MATCH after replacing its FormatGoalText stand-in with the real function; whole-TU progress: screens_021 5/8, fe3d 3/6, C_vt_003AB4C8 7/10 (no matched function regressed).

New matching rules
- inline_depth(0) around a function also stops __forceinline helpers expanding: use a macro for helpers that must expand in the same function that needs WStrCpy out of line (FormatGoalText).
- A shared "format signed int" tail for switch cases: goto into the last case label puts the tail after that case (as in the game) but changes the neg-arm layout; break-to-after-switch puts it at the end. The game has case 11 (a+b) and case 13 as separate full copies with a different temp register.
- Vertex-struct stores through `g_globeMesh->quad[i].x` are re-read per store when &g_globeMesh is in a harness_escape array; the game doesn't, so don't escape it (fe3d driver). A packed colour written as CRGBA chars then stored must be `unsigned` in the vertex struct, otherwise char stores alias the global and force reloads.
- harness stand-in for IntToWStr: a leaf that stores dst/value first keeps dst=EAX; the old "digits[16]" leaf moved dst to the stack once a second caller existed.

Split corrections
- 0x81BB0 FormatGoalText ends at 0x81F95 (size 0x3E5), not 0x460; the jump table is at 0x81F98.

Merge items (headers)
- include/frontend/fecommon.h: FormatGoalText now returns bool (was void; game returns AL=1). Stand-in in harness/frontend/screens/screens_021.drv.cpp updated (it was replaced by the real function).
- include/frontend/fe3d.h: added #include "core/colour.h", struct SGlobeVertex (0x20 bytes, CheckSize), CGlobeMesh::quad[4] at +0x19230 (appended after pos[]), and `void DrawGlobeQuads(const CVec4 *where)`.
- harness/frontend/render/fe3d.drv.cpp now has HARNESS-LINK d3d8ltcg.lib ... (real D3D lib for SetVertexShaderConstant4).

Proposed symbols.csv rows
0x000F59B0,DrawGlobeQuads,function,cdecl(stack: CVec4*),low,p396_fron,three black quad strips behind the globe (SetVertexShaderConstant4 0x70 + RwXbDrawWithState x3)
0x000F0910,C_vt_003AB4C8::Release,function,thiscall(ECX),medium,p396_fron,frees the 4x9 item sprites, arrows, label nodes; virtual slot 1
0x0044D150,g_44D150,data,,low,p396_fron,goal 0 value (FormatCountText)
0x0044D15C,g_44D15C,data,,low,p396_fron,goal 11 value part A (with 0x44D160)
0x0044D160,g_44D160,data,,low,p396_fron,goal 11 value part B
0x0044D168,g_44D168,data,,low,p396_fron,goal 14 value (bank text 10)
0x0044D1B8,g_44D1B8,data,,low,p396_fron,goal 15 value (bank text 0xAD)
0x0044D1BC,g_44D1BC,data,,low,p396_fron,goal 13 value
0x0044D1C0,g_44D1C0,data,,low,p396_fron,goal 12 value
0x0044D134,g_44D134,data,float,low,p396_fron,best distance A (goals 20-22)
0x0044D13C,g_44D13C,data,float,low,p396_fron,best distance B (goals 23-25)

Context pack gaps
- FormatGoalText size listed as 0x460, real 0x3E5.
- Pack gave no struct for the globe vertex area (+0x19230) nor the CViewCamera fields +0x48/+0x4C (two floats read as dwords).
- Some already-defined symbols were reported as "no decl" (g_44D14C, g_goalExtraCount, g_numGoalsDoneB, g_settingsCol0 cells) although they exist in src files; the placeholder names exist in config/symbols.csv.
