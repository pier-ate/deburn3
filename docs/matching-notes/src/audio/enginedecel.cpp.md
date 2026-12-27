# Matching notes: src/audio/enginedecel.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0013E910 CEngineDecel::UpdateVoice

The game calls the audio engine's plain constructor out of line here (CgsSoundParams, 0x1CD180,
this=EAX) and expands the inline CSoundParams() in Start: two types, not an inliner choice (esc39).
FUNCTION: 0x0013e910
Moves the voice with the car, or forgets it once it has finished.
