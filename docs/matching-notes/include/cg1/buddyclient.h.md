# Matching notes: include/cg1/buddyclient.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

ea6c: the four setters return int in the library (-3 no api, -5 a handler is already set, 0; include/eaonline/buddyapi.h)

0x1BDA80 (this=ESI; ret 0x10). language is an int (stored as a byte): the caller 0x962C0 pushes
g_language's register as is; a char parameter made ours copy it with `xor ecx,ecx; mov cl,al` (esc151).
