# Matching notes: include/physics/physicsdebug.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The untextured branch of SetDebugTexture, inlined at its call sites: stage 0 unbound and both
stage-0 ops SELECTARG1 (diffuse). MERGE ITEM: belongs with SetDebugTexture in the render headers.
esc525: __forceinline: CBootTask::Render (0x134D0) inlines it at 0x1352A even past the game's -inlT56 budget.
