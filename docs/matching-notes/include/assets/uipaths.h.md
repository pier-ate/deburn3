# Matching notes: include/assets/uipaths.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The paths the marker of the satellite navigation screen follows (q7x): one per vehicle (g_fe_419B90, assets/vehiclelist.cpp) and one per
event (g_fe_41A360, assets/events.cpp). The arrays themselves are in assets/events.cpp (core/uipaths*.inc). The structs are the ones of
frontend/satnav.h under the same names, for the files that define the tables; do not include both headers.
