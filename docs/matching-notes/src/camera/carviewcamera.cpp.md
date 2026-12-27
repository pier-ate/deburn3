# Matching notes: src/camera/carviewcamera.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A975C. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0015DC60 C_vt_003A975C::Prepare

0x000FF270 CMatrix::Orthonormalise (core/matrix.h; this = ESI), as 0x160080 needs (esc562): after a member call
VC re-leas `&a` for the next call (the game's lea eax,[esp+0x20]) where a free function's pointer argument stays CSE'd
in ESI. (esc564 made it the real member tree-wide, replacing esc562's TU-local CMatrixOrthoView.)

## 0x0015DCB0 C_vt_003A975C::V04

(q38x) A direction and three points in the form of the table's rows; nothing reads them.

(q33x: the two point tables, from core/vecdata.cpp)
