# Matching notes: src/audio/engineparamlimit.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001595A0 HEADER_INLINE

FUNCTION: 0x001595a0
prev in EDX, cur in ECX, limits in EAX. A header inline (include/audio/engineaudio.h), out of line in
every caller: a COMDAT, so the callers assume it clobbers EAX/ECX/EDX (esc227/esc229: 0x14A0D0).
