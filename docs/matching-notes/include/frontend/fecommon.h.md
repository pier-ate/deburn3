# Matching notes: include/frontend/fecommon.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x1C57C0 is FeCameraSetup below (esc263: the camera is its last parameter, not `this`).
0x1C58A0 is FeCameraSetupScaled below (esc263, as FeCameraSetup).

0x1C58A0 (render2d/batch2d; placeholder name): FeCameraSetup plus scale/size at +0x28; camera=ESI, size=ECX,
scale=EDI, pivot=EBX, out/anchor/colour on the stack (ret 0xC). esc263: the game's 3 call sites set ESI first
(esi<edi<ecx*<ebx*), so the camera is the last parameter, as FeCameraSetup.

0x1C57C0: camera=ESI, out=EAX, size=ECX, pivot=EDI, anchor and colour on the stack (ret 8).
Fills `out` as a sprite at anchor - pivot * size, drawn by 0x1C59A0. Parameter order (pivot before size)
from the commutative multiply's load order (esc205/esc209). esc263: every game call site sets ESI (the camera)
before ECX/EDI, so the camera is the LAST parameter of a free function, not `this` (a member sets `this` up
last, R9). __stdcall: callee-pop (a plain free function returned with `ret`). No inline CFeCamera::Setup
forwarder: under `#pragma inline_depth(0)` (0xB9620) it stayed out of line.
