# Matching notes: include/frontend/carpictures.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc71: the lobby's cursor 0x55609E, busy flag 0x556094 and per-slot pairs 0x556000 are fields of
g_widgetMgr.m_w60C0 (CB3CarViewComponent at 0x555FF0: m_slotB +0xAE, m_a4 +0xA4, m_phys +0x10); the code reads
them as members (frontend/widgetmgr.h). mvploop11 found the standalone cursor was a second copy that stayed 0
while the widget's own field was -1 (FeLobbyCursorHasVariants faulted).
