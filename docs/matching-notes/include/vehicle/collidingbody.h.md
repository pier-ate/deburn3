# Matching notes: include/vehicle/collidingbody.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

A surface id word: surface type in the low byte, flags in the high byte. The setter is a masked clear and an or
(h1c): `lea eax,[eax+edx*2]; mov byte ptr [eax],0x26` in 0x122D00 and `and byte ptr [m],0` in 0x11AEF0 are its two
halves after constant folding; a bit-field or byte member store folds the address instead.

`void BodyContactStep();`
0x109EA0's body (forceinline, playercarphysics.cpp; esc681): the function is CVehicleBaseView::Func_109EA0 (vehiclesim.h)
