# Matching notes: include/camera/camerarig.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

quat and pos as one CQuatPos. The game writes the pose with CQuatPos::FromMatrix through
&out->quat: it keeps out+0x20 in a callee-saved register across the GetQuat call and stores pos
through it (+0x10), which is why its GetQuat sites set up ECX (a copy of that register) last
(esc118: 0x15DA10 38 -> 23).

The camera object of vtable 0x3A93D0 (slots: 0 0x15B160, 1 NullFunction 0x20CD0, 2 0x15B270, 3 0x249B0,
4 0x15B540). Placeholder names; only the fields 0x15B270 touches are named. The CCamRig above is a
separate view of the same family with a different layout (no vptr).
q30x: slots 0 and 1 are the family's base, shared by 0x3A9384, 0x3A93D0, 0x3A94FC, 0x3A975C, 0x3A9C28 and 0x3AA0C4. Slot 3 takes one stack
argument and does nothing in every class but 0x3A93BC (0x249B0, `ret 4`).

0x159C90 (not decompiled): basis=EAX, dir=ECX, f=XMM1, out/g on the stack, caller-pop. Transforms
(sin(f), g, cos(f)) * dir->w by the basis rows 0-2 with dir as the origin row, into *out.
Parameter order (out, dir, basis, f, g): f2b's MATCH of the caller 0x15A970 (the old basis-first order did not).
