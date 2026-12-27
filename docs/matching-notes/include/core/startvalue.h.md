# Matching notes: include/core/startvalue.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

StartValue: a constant that is stored at start-up, not kept in the file (b5x).

Hundreds of the game's layout numbers (0x54F3xx, 0x56xxxx, 0x57xxxx) lie in .bss and get their value from a start-up
initialiser of their own (`movss xmm0,[0x3B1EAC]; movss [0x54F43C],xmm0`), although it is a plain number. `float g_x = 26.0f;`
would put the bytes into .data. Through an inline function the compiler makes the same initialiser as the game's.
Port: any compiler may fold it; the value is the same.
