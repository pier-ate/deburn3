# Matching notes: src/frontend/online/C_vt_003ABE14.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000AFC00 OnlineShowPrompt

FUNCTION: 0x000afc00
Shows prompt 2 with one of three titles and clears the row flag of `index` in the buddy list if it is
on screen. esc296: one FeSetPrompt call per branch arm: the compiler merges the three calls and hoists
their common head (the first button id load and button2's zero) above the branches, which no single
call after a text variable reproduces (score 20); the merged call keeps the entry pad.

## 0x000B03B0 COnlineScreen3ABE14::State3

FUNCTION: 0x000b03b0 ?State3@COnlineScreen3ABE14@@
Not NEED (Poll, CCC90 and Play hold no aligned object), so Slot0 does not align for it: EDI is saved around the
Poll call only and case 1 reloads the widget address for CCC90 (esc96).
