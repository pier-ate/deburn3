# Matching notes: src/render/render_008.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00038C00 __declspec

FUNCTION: 0x00038c00
dst[i] = src[i].xyz * m (with translation), four lanes, in SSE asm. cdecl: everything on the
stack, since the asm names the parameters.
HAND-ASM: 0x38C00 has an EBP frame with no locals, the matrix pinned in XMM4-XMM7 and a
`dec ecx; jnz` loop over ESI/EDI (VC 7.1 counts up and compares).
MATCHING: a COMDAT (`extern inline`): CollideHulls 0x10AC20 reloads its spilled values after the call (i7v).
