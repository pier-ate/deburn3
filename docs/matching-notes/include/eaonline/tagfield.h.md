# Matching notes: include/eaonline/tagfield.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

ea4a: "%d.%d.%d %d:%02d:%02d" UTC date fields (uTime 0 = now); -1 when the time cannot be broken down

ea6c: not decompiled yet; signatures from their callers in lobbysession / lobbytracker (ea3b)

`int TagFieldSetToken(char *pRecord, int iLength, const char *pName, int iToken);`
0x2138E0 (ea9a)

`int TagFieldSetMulti(char *pRecord, int iLength, const char *pFields);`
0x213D40 (ea9a)

ea12b

`int TagFieldGetStruct(const char *pData, void *pOut, int iSize, const char *pFormat);`
0x2142B0 (ea15a)
