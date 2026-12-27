# Matching notes: src/cg1/string/unicode.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The three tables lie among the constants of row 539, src/cg1/input/pad.cpp (q37x); which file's functions these are is open (row_functions.csv, "low").

## 0x001B2C60 Utf8ToUnicode

FUNCTION: 0x001b2c60 ?Utf8ToUnicode@@YAXPBDPAGH@Z
CONV_STACK(size) puts size on the stack (dst=EAX, src=EDX as the game). esc68: index the table with
`*src` itself, not a `first` copy: the case-3 read of *src then CSEs with the index's zero-extension
(game: `movzx esi,cl`, index in ECX, case 3 `mov eax,esi`), and one `while (a && b)` keeps one exit tail.
k2t: a plain function, not esc514's `extern inline`: two callers keep XMM values across it (0x8BFF0 XMM0 at
0x8C0F9, 0xA1AC0 XMM0-6 at 0xA1F93). In the link 0x8BFF0 86 -> 33.

## 0x001B2CE0 Utf8ToUnicodeChecked

FUNCTION: 0x001b2ce0
esc538: extraBytesToRead is a UTF8 (unsigned char) local, not an int: with the narrow type the game's
homes follow (dst EAX, srcEnd EBP, size in its stack slot; 99 -> MATCH; `unsigned short` gave 14 with a
`movzx si` load). esc405: the table is indexed with `(UTF8)*src` (esc68).
