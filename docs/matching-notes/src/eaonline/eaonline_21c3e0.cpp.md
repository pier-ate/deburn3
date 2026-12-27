# Matching notes: src/eaonline/eaonline_21c3e0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0021C440 NetMd5Digest

FUNCTION: 0x0021C440 _NetMd5Digest (k4s 9 -> MATCH: the parameter walks, the copy pStart keeps the text)
MD5 of pText (iLen bytes, < 0 = strlen), of every memory range its "start:end," hex pairs name inside the window
[g_uNetMd5Lo, g_uNetMd5Hi), and of pText again; the digest goes to pOut (CryptMd5Final)
