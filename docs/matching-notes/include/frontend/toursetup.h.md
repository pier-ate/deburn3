# Matching notes: include/frontend/toursetup.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The tour flow's view of the event request (g_eventRequest 0x463AF0, game/eventrequest.h) from +0x20 on: cars = m_numCars,
rounds = NumEvents(), index = m_30, tracks = m_events. esc49: one object: 0x6B380 reloads cars/rounds after every store into
cls[]/tracks[] (a store through a separate global array would not force the reload, and the cls fill becomes rep stosd).
