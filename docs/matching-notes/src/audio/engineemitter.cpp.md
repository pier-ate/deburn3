# Matching notes: src/audio/engineemitter.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00159060 SBalance::PlaceEmitter

FUNCTION: 0x00159060 ?PlaceEmitter@SBalance@@
(esc508 132 -> MATCH: the busy query is RwSoundHandleBusy(voice->m_handle) (0x159083 pushes [voice+0x14]: behaviour
fix, it was called with the voice), case 2 sets `active` or returns from inside the arm (the game's own `pop ebx;
ret` after the flag test), volScale copied right after volL, and `ratio` as if/else (`float ratio = 1.0f;` before
the test hoisted the 1.0 load above it and swapped the 0.0/1.0 XMM registers for the whole function).)
