# Matching notes: include/audio/dspfilter.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

cvttss2si in inline asm (esc83): the operand is a memory variable, so the product is stored and
converted from its slot (`movss [x],xmm0; cvttss2si eax,[x]`, 0x152B00). Result left in EAX.

The game stores the product back to the argument's stack slot and converts from memory
(`movss [x],xmm0; cvttss2si eax,[x]`): the conversion is inline asm too (TruncSS; esc83 MATCH
0x152B00, 0x152B50).
