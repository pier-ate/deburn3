# Matching notes: include/score/scoregate.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x162350 (src/camera/cameratuning.cpp): per-axis 1 / (to - from), FLT_MAX for a near-zero extent.
this=ECX, hidden return in EAX. A member (esc102): every game call site sets up the return slot
before `this` (a member's slot follows `this`; a free function's comes first and is set up last).
