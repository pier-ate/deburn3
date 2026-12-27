# Matching notes: src/frontend/flow/C_vt_003AC1EC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00068D00 C_vt_003AC1EC::OnMessage

b3x: 0x68DC4 `mov esi, 0x55AB74` = the name-entry page at +0x17E4; ours passed +0x17D8 (0x55AB68), the save-delete
page of state 0x3AC200, so creating a profile opened and drove the wrong menu page.
