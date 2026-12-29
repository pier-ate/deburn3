# Matching notes: include/audio/engineaudio.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x001595A0 (cur=ECX, prev=EDX, limits=EAX): cur = prev + clamp(cur - prev, min, max).
A header inline that the game never expands: an out-of-line COMDAT, so its callers assume it clobbers
EAX/ECX/EDX (CVehicleSoundSlot::Set 0x14A0D0 recomputes `lea ebx,[esp+0x1C]` after the call; a plain
function let the final link keep cur in ECX: esc227/esc229). Out-of-line copy marked in audio/engineparamlimit.cpp.
