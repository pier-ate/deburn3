# Matching notes: include/cg1/childgroup.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

A small component that starts, stops and notifies a list of (child, data) pairs, vtable 0x3A9AEC,
0x50 bytes; src/cg1/render2d/refcounted_3a9aec.cpp (config/tu_split.csv tu 550). Instances are
embedded in g_game (0x4A71A0 + 0x2D2C0) and 0x54FF30 + 0x60E0. Placeholder names.
(p5x) This header pulls in nothing: every widget file includes it (frontend/component.h), and core/matrix.h behind it turned the ties of 0x5F0A0,
0x5FD30 and 0xBA6A0. The children and the placement's type are in cg1/groupchild.h.
