# Matching notes: src/frontend/render/render_007.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000F9320 CFeSpriteDef::SetupVehicleIcon

FUNCTION: 0x000f9320
(id=EBX direct, ret 0x14: esc10 R7d. The pos.x store lands before the pos.y spill only with the `off` local
and 1.0 read from the incomplete array g_k3B168C[] (ddc project's form; esc240): literal 1.0f scores 8.)
Callers 0xBCDC8. size=EDI, id=EBX (kept as a byte at +0x30), this=ESI.

The strip's origin is an expression temporary in the game (w50i: by-reference parameter, then the address).

## 0x000F9410 DrawFeIconSprite

FUNCTION: 0x000f9410
h8p 117 -> 0. TransformPoints 0x48090 is an `extern inline` COMDAT (render_024.cpp), so the zero is re-xored after the call.
Draw callback: a (possibly rotated) textured quad centred in the sprite rectangle.
