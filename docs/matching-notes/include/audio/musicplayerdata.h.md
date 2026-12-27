# Matching notes: include/audio/musicplayerdata.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x00155630 (this on the stack, unused; `a` in EAX, `b` in EDI, path on the stack; ret 8): picks
the bank for the current track of the event/vehicle picker (g_widgetMgr+0x70). Declared
(path, b, a) (esc125): the caller sets a (EAX) up before b (EDI) = b declared before a, and the
stack param declared first keeps the a=EAX/b=EDI split; (a, path, b) had the reverse set-up order.

0x001554A0 (this on the stack, unused; a=EAX, path=ECX, b=EDX; ret 4): picks a random bank path (p96_aud).
Declared (b, path, a): that order gives the game's a=EAX/b=EDX (esc129).

0x00155590 (a=EAX, b=ECX, this unused on the stack, path on the stack, ret 8): replay/random bank picker.
esc585: path declared FIRST (b=ECX, a=EAX to its right): the caller 0x154800 builds path's push in EDX,
skipping both register args (esc561); (b, a, path) left it in EAX (0x154800 18 -> 7, 0x155590 MATCH kept).

`void Func_155590(char *MATCH_VOLATILE path, int *b, int *a);`
MATCH_VOLATILE: path reloaded from its slot at each use (esc173: plain pointer loses MATCH 0x155590)
