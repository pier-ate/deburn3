# Matching notes: src/frontend/screens/screens_011.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00077DC0 Func_77DC0

FUNCTION: 0x00077dc0 (h2l MATCH 23 -> 0: the dead `mov al,[0x57BD1E]` before Func_D4700's pushes is an if / else whose
two arms are the same call: the arms are merged after code generation, which deletes the test and the branch but not
the load. Volatile reads, empty class arguments, ternaries and `if (x) {}` do not give it (23-47). Older steps: the
list fields through a `CFeListPos *list` local (esc377 83), bool return and a `CMenuItem *it` per item (esc535 56), each
item's text and enabled flag read into locals before the two stores (f9d 23).)
Starts the main menu (SELECT OPTION: BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER /
XBOX LIVE / DRIVER DETAILS; mgr on the stack, ret 4): makes it the current screen in phase 2,
fills the five items (texts 0xD0, 0xD1, 0xD2, 0x90, 0xD3) and their help lines (0xD4..0xD8),
lays out the menu, the title (text 0xC9), the help bar and the scroll text, stops the front-end
movie and puts the music back to mode 1.

Straight-line in the game: the text bank pointer is reloaded for every string (the stores alias it).
esc535: each item filled through its own `CMenuItem *it` (the game's text store comes before the enabled byte).
