# Matching notes: include/frontend/onscreenkeyboard.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc661: declared (b, a): both game sites load a (EAX) before b (ECX), and arguments are set up right to left (R9).

`bool Is(CFeIdPair o) const;`
0xCD7D0 (this=EAX, the pair by value on the stack, ret 8; m55x: was two ints)

m55x: the special keys are separate named pairs, not an array: a load of an array element waits for every earlier store
through a pointer, a load of a named object (or of a member of one) does not, and 0xCF2E0 stores m_18 behind the loads.
(q37x) Ten objects, not one struct of ten: the run begins at 4 mod 8, and an object of 64 bytes or more stands on 8 bytes.

0xCED80 (this, a and b on the stack, flag=AL, ret 0xC): Func_CED80B below (esc54 removed the int view).

`void Func_CF0D0(bool flag, CFeIdPair page);`
0xCF0D0 (i2x: the page id is one by-value pair; the int form is no longer defined)

`unsigned char m_18;`
+0x18 one-shot shift, 0 / 1 (m55x: a byte, not a bool: 0xCF2E0 stores the int result of its toggle)
