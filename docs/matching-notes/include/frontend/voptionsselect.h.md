# Matching notes: include/frontend/voptionsselect.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0xEF170 (p13_fe added): this=ESI, header=EAX, centreX=XMM1, body on the stack, ret 4; returns
true (`mov al,1` at the ret; every caller ignores it: esc395). include/frontend/menudesc.h.

esc69: the bool form is only a forceinline forwarder. As an out-of-line function it was a second
symbol in the final link (finallink_esc68 0x1B49F0, called by SetItemOn instead of 0xEF600).

esc69: forceinline forwarder. Two out-of-line names for 0xF0CB0 made finallink alias the int name to
the bool definition (src-other-name), and the alias target kept plain thiscall (esc68 rule 1).

0xF0D30 (this=ESI, on=AL, item=EDI; W4C added): shows an item as disabled (!on) and refreshes it.
esc117: item before on. Register args are set up in reverse declaration order, so with (on, item)
LTCG wrote item's EDI before reading `on`, which kept a caller's EDI-homed `this` live across the
EDI write and moved it to EBP / the stack (0x85880).
