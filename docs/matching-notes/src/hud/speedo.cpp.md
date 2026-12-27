# Matching notes: src/hud/speedo.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Speedometer widget (provisional; config/tu_split.csv tu 108, 0x59850-0x59D20, .CRT$XCU seg 102).
(q37x) All code reads this file's copy of the header's 2.2369363 (0x0038994C, m/s to mph): its name for the other files.

## 0x00059840 __declspec

---- from scorelist.cpp (tools/filemerge.py --move) ----
FUNCTION: 0x00059840
esc519 test: `extern inline` (0x16C4B0 spills an XMM value across it).

## 0x00059850 CB3HUDSpeedo::Init

FUNCTION: 0x00059850
The number position is built field by field (y, then np, then x inside the colour block): np taken between
the two keeps the font in ECX and unit->pos.x loaded after the y sum, as the game has them (ddc's form, esc245).
