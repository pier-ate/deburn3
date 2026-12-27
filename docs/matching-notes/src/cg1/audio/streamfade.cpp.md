# Matching notes: src/cg1/audio/streamfade.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

audio/streamfade: the game's source file of row 586 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x001CDBC0 CSoundPlayer::Func_1CDBC0

FUNCTION: 0x001cdbc0
esc201 (441 -> MATCH): a rolled 16-iteration loop with an `unsigned` counter, the element indexed in the body;
VC unrolls it 8x itself (the game's `mov esi,2` trip counter; an int counter unrolls without it: 73, unsigned
char does not unroll: 985). The step caches the target pointer and each `from` in locals (no reload after the
out stores).
Advances the 16 stream-group level fades by d seconds.
