# Matching notes: include/audio/sfxplayer.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc683: g_sfx.Play through an inline candidate, for callers with a realigned (`and esp`) frame. Such a caller
calling Play (or a cue member) directly takes FindSound 0x1C9E50's id out of EBX in the whole-program link
(tools/hubscan.py named 21 objects); the call expanded from a __forceinline helper does not (esc568's rule).
The caller's own code is the same either way.
