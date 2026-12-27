# Matching notes: include/profile/records.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`unsigned char  date;`
+0x15 minute * 3 + second (up to 236), 0xFF = empty (m32x: unsigned, 0x1EFE0 / 0x1F450)

`unsigned short name2[9];`
+0x1C second column text (esc402)
