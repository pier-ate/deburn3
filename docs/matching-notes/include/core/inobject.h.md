# Matching notes: include/core/inobject.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

A place inside one of the game's big static objects, for the names that src/ gives to their members (b6x).

The game has ONE object at 0x0060EA00 (CB3World); its clock, road network, cars, effects and race state are members of it.
Code decompiled before that was known declared each member as a global of its own. IN_OBJECT(g_world, 0x20, float *) is that
member as an lvalue: the same instructions, but the final link gets one object and not several hundred, most of which nobody
defines (they would read zero). Written by tools/membername.py. Prefer a real member (`g_game.current`) where the class has it.

0x0040E120, the sound manager's m_vehicleAudio (q34x). It was an object of its own, so its Func_13EF40 found the music player
(this + 0x34C8) in the memory behind it.
