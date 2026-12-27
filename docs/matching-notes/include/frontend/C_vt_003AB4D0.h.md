# Matching notes: include/frontend/C_vt_003AB4D0.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`signed char m_8e4;`
+0x8E4 state byte (0, 1, 2 blink, 3, 5, 6 parked); esc635: was bool, which made Func_E1CA0's `m_8e4 == 2` / `== 3` always false to the language (C4806; VC7.1 still emitted cmp al,2)

`CVec2 Position() const { return CVec2((float)x, (float)y); }`
the game expands it at every use, also inside comparisons (m49x, 0xDB4E0)
