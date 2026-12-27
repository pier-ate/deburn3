# Matching notes: include/eaonline/xluserxbox.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`typedef OnlineMessageT XlUserEntryT;`
(q27x) the "users" given to XlUserCreate are the sign-in messages; XlUserFn_210C40 = the number of one

`void XlUserLaunch(XlUserRefT *pRef, const unsigned int *pArg);`
0x210CC0 (ea9a: XLaunchNewImage with a reason code; the game's SessionHelper_210CC0)

`int  XlUserGetName(char *pOut, unsigned int uSize);`
0x210D80 (ea9a)

the helper 0x210710 (config in EDI, ref in ESI) is `static` in src/eaonline/xluserxbox.cpp: plain /O2 gives a
TU-local function a register convention of its own (ltcg-matching.md "ea3e: static helpers in non-/GL code")
