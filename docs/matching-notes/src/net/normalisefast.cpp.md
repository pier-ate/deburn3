# Matching notes: src/net/normalisefast.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000FF030 __declspec

m34x: `extern inline` (COMDAT), like ClampedDotR 0xFF0E0 and CVec4::NormaliseLength: a header inline the game never expands
here. Its callers count the call as a change of ECX, which gives every earlier load into ECX one more successor in the
scheduler (EngineListenerResponse 0x149DB0 -> MATCH with its natural x, y, z copies).
FUNCTION: 0x000FF030
