# Matching notes: src/cg1/render2d/rendertarget.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001C8C10 CRenderTarget::Create

The `and esp,-8` frame comes from a deleted CVec2 (esc34, CONV_ALIGN_OBJ). The offset pair is written
through a float pointer: plain member stores let the scheduler put the calls' `add esp,0x38` before them.
FUNCTION: 0x001c8c10

## 0x001C8CF0 CRenderTarget::CreateFromRasters

---- movie_002.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x001c8cf0
