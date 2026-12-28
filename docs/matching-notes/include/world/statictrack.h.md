# Matching notes: include/world/statictrack.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The three per-owner lock / buffer slots (placeholder names; 0x3FA5F4 is g_statusTable.m_rec924.busy+0x10). Typed as the
16-byte CLock they are read as (size at +8): as `int` each was a 4-byte object in the whole-program
link and g_statusTable.m_rec174 + 8 landed on g_statusTable.m_rec934 (esc694: 0x19AE10's address map).
