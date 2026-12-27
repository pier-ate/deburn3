# Matching notes: src/render/shadow.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

shadow (config/tu_split.csv tu 80, 0x43350-0x43FC0, .CRT$XCU segment 74).
Only the small state helper is decompiled so far. Not yet attempted: 0x43350, 0x43570, 0x43850,
0x43920 (16 callers), 0x43BF0 (texture-bind helper, texture in EAX, 18 callers), 0x43D40,
0x43DF0, 0x43EC0 (needs a SetVertexShaderConstant4 stand-in: register in ECX, data in EDX) and
0x43EF0.
(q37x) All code reads this file's copy of the header's -3 (0x003879E4): its name for the other files.

(dp1) Set by DrawGlobe (frontend/render/fe3d.cpp) around its textured and its grid pass; they stand between this file's flags in the game.

`float g_debugQuadAlpha = 0.0f;`
0x004A1D34 (q34x: from fx/C_vt_003B122C.cpp)

out = a * b is XGMatrixMultiply 0x1CF153 (xgmath.h, stdcall; esc230: it was declared here as RwMatrixMul, a
name with no body, so the final link called a trap). The shader-constant draw is RenderWare (0x1D7D50, cdecl).

`extern DWORD       g_debugVertexShader;`
0x00460764 (vertex shader handle/FVF of the debug lines; DWORD as radialblur.cpp, which creates it through D3DDevice_CreateVertexShader: esc350)

## 0x00043B80 ResetAlphaBlend

(p5x: 0x43EC0 DrawShadowConst5, an inline function, stands with its only caller in track/track_002.cpp.)

## 0x00043EF0 DrawDebugLines

`SShadowPosVert g_shadowVerts[8];`
0x0054F058 (q33x: from core/zerodata.cpp)
