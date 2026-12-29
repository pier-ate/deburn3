# Matching notes: include/hud/signstyle.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The HUD's three text styles (.bss 0x0054F510), set by HudResetSigns 0x4DA90 (hud/hudcomponent.cpp, which defines the table). A text
sprite keeps a pointer to its style at +0x2C: the countdown (0x4FC8D) takes entry 1. (b4x: the countdown's entry was a second global,
g_hudFontStyle, that nobody filled in the whole-program link.)
