# Matching notes: src/race/movetreeleaf.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

race/movetreeleaf. Part of crashcamera.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x00163DF0 FlowMoveLeaf

`CVec4F g_camRight(1.0f, 0.0f, 0.0f, 0.0f);`
0x00414AD0 (q33x: from core/vecdata.cpp; only camera files read them, but the

`CVec4F g_camForward(0.0f, 0.0f, 1.0f, 0.0f);`
0x00414AF0 (q38x: nothing reads it)

(q38x: from camera/cameratuning.cpp, for the same reason; q27x) All 16 numbers: only the first was there, so HermiteBasis read 15 numbers of the
neighbours and a camera between two key frames stood anywhere.

`CVec4F g_hermiteK[4] = {`
0x00414B00 (q34x: vectors with a constructor, as its block says)
