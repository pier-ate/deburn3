# Matching notes: src/world/statictrack.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Config path prefix and the config path buffer, placeholder names (q37x: in front of the code, as the text stands behind the functions' in the game).

## 0x0019AE10 UpdateTrackBloom

FUNCTION: 0x0019ae10
(history: was NONMATCHING; matches with real CLock-sized lock slots and the real CStaticWorld::Relocate in the harness (dds1); the game pushes ESI lazily (only around the inlined strcat/copy, at +0x8C, pop at +0x141) while mine pushes ESI at entry; frame size and trimmed[20] now match; tried: trimmed 16/20/24, size hoisted vs in block, path before trimmed, TryAcquire per arm (kept, 73->56), size via one CLock local (113), Load per arm (78), int owner local (56), ternary, CgsID cast; suspect: ESI shrink-wrap of the copy loop; best score 56)
Per-frame state machine of the track bloom: registers the settings, claims the owner's buffer,
streams "<track>static.dat" and relocates it. Returns true when the state is settled.
