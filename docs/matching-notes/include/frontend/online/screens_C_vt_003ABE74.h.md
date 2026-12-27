# Matching notes: include/frontend/online/screens_C_vt_003ABE74.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`char              m_pad1943[0x1950 - 0x1943];`
(p5x: up to the next screen of g_screenMgr)

i5o: the callback's real parameter list (CLobbyClient::ListCallback, as ListGames 0x1BB370 calls it): fifteen
scalars. `kind`: low byte = video format (0x24 NTSC / 0x14 PAL), top byte = group; `cls`: low byte = distance
class 1..3, second byte stored at entry +0x48; flags bits 1, 2, 4 reject the session.
