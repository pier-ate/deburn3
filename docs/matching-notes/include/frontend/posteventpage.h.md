# Matching notes: include/frontend/posteventpage.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0xE54F0 is the member CB3PostEventComponent::Func_E54F0 (this=EDI; esc54 removed the free view).

0x88230 (the view on the stack, ret 4; the argument is unused). The view travels in a one-member struct by
value: the whole-program link drops an unread scalar parameter (or an unused `this`) together with the caller's
push, an unread aggregate stays (esc688 / esc692).
