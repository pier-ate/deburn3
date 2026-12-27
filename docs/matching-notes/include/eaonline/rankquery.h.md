# Matching notes: include/eaonline/rankquery.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`int  RankQueryOpen(RankQueryT *pQuery, const char *pProduct, RankNotifyT pfNotify, void *pUser);`
0x21A5D0 (ea13a)

`void RankQueryListDone(struct LobbyApiT *pApi, struct LobbyApiEventT *pEvent, void *pUser);`
0x219F10 (ea16a)

`RankNotifyT pfNotify, void *pUser);`
0x21A8B0 (ea16a)

`int  RankQuerySetRange(RankQueryT *pQuery, int iGroup, int iSub, int iEntry);`
0x21A770 (ea13a)

`char *RankQueryGetField(RankQueryT *pQuery, int iField, int iRow, char *pOut, int iSize);`
0x21ACA0 (ea13a)
