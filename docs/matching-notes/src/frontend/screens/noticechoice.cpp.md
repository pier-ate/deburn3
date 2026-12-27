# Matching notes: src/frontend/screens/noticechoice.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00085440 C_vt_003ABFE4::Activate

FUNCTION: 0x00085440
esc141: count stored through its own pointer (keeps it after pos), width copied as int bits (a float
local was also stored to the realigned frame slot), help text read into a local before the pos store.
Called (this in EAX) by C_vt_003AC158::OnMessage (0x69B35).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
