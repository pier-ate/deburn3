// EA online SDK: RankQuery, leaderboard queries (.text 0x219F10-0x21AE50, config/tu_split_eaonline.csv ea7).
// Non-/GL C (tools/srcsets.py). A query owns a small table of result slots, each fetched through the lobby api.
#ifndef EAONLINE_RANKQUERY_H
#define EAONLINE_RANKQUERY_H

#ifdef __cplusplus
extern "C" {
#endif

struct RankQueryT;
typedef void (*RankNotifyT)(struct RankQueryT *pQuery, int *pEvent, void *pUser);

typedef struct RankSlotT
{
    struct RankQueryT *pQuery;  // +0x00 owner
    char aUnk04[0x24 - 0x04];
    void *pData;                // +0x24 result buffer (DirtyMemAlloc)
    void *pList;                // +0x28 lobby api list handle (LobbyApiCloseList slot + 6)
    int iState;                 // +0x2C > 0 = a request is pending
    char aUnk30[0x98 - 0x30];
    unsigned short uCount;      // +0x98 result counts (RankQueryFunc_21AD80)
    unsigned short uSeq;        // +0x9A compared with the list handle's getter (0x1B35F0)
    unsigned short uMax;        // +0x9C
    unsigned short uKey0;       // +0x9E request key words, 0xFFFF = free
    unsigned int uHash;         // +0xA0 hash of the request's names (RankHashStr)
    unsigned short uKey1;       // +0xA4
    unsigned short uKey2;       // +0xA6
    unsigned short uKey3;       // +0xA8
    short sRange0;              // +0xAA -1 = unset
    short sRange1;              // +0xAC
    short sRange2;              // +0xAE
} RankSlotT;

typedef struct RankQueryT
{
    void *pApi;                 // +0x00 lobby api
    char aProduct[11];          // +0x04
    char aPad0F[1];
    RankNotifyT pfNotify;       // +0x10 callback(pQuery, event, pUser)
    void *pUser;                // +0x14
    unsigned int uFlags;        // +0x18 1 = busy, 2 = open (slots allocated)
    int iState;                 // +0x1C 1 = idle, 2 = open
    void *pBuf;                 // +0x20 result buffer (DirtyMemAlloc), owned when uFlags & 1
    RankSlotT *pSlots;          // +0x24
    int iSlots;                 // +0x28 slot count (4)
    int iUnk2C;                 // +0x2C
    int iKey0;                  // +0x30
    int iKey1;                  // +0x34
    int iKey2;                  // +0x38
    int iKey3;                  // +0x3C
    int iUnk40;                 // +0x40
    void *pPending;             // +0x44 handed to LobbyApi at destroy
    int iStatus;                // +0x48
    char aUnk4C[0x50 - 0x4C];
    RankSlotT aSlot[4];         // +0x50
} RankQueryT;

int  RankQuerySelect(RankQueryT *pQuery, int iCur, int iCmd, int iCount);       // 0x21A2B0 (-100 cur, -99 first, -98 last, -97 next, -95 wrap next, -94 wrap prev)
void RankQueryFreeSlot(RankQueryT *pQuery, unsigned int uId);                   // 0x21A330
RankQueryT *RankQueryCreate(void *pApi);                                        // 0x21A500
void RankQueryNotify(int iUnused0, int iUnused1, RankSlotT *pSlot);             // 0x219EB0
int  RankQueryMatch(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iLast, const char **apNames, int iNames); // 0x21A3C0
void RankQuerySet(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iLast, const char **apNames, int iNames);   // 0x21A460
int  RankQueryStatus(RankQueryT *pQuery, int iTag);                             // 0x21A6E0
void RankQueryReset(RankQueryT *pQuery, int iAll);                              // 0x21A860
int  RankQueryGetFlags(RankQueryT *pQuery, int iUnused, unsigned int *pFlags);  // 0x21ABF0
int  RankQueryCount(RankQueryT *pQuery);                                        // 0x21AC60
int  RankQueryFunc_21AD80(RankQueryT *pQuery, int iArg, int iSel);              // 0x21AD80
void RankQueryDestroy(RankQueryT *pQuery);                                      // 0x21ADF0
int  RankQueryOpen(RankQueryT *pQuery, const char *pProduct, RankNotifyT pfNotify, void *pUser);   // 0x21A5D0 (ea13a)
struct LobbyApiT;
struct LobbyApiEventT;
void RankQueryListDone(struct LobbyApiT *pApi, struct LobbyApiEventT *pEvent, void *pUser);     // 0x219F10 (ea16a)
int  RankQueryRequest(RankQueryT *pQuery, int iUnused, int iFirst, int iLast, const char **apNames, int iNames,
                      RankNotifyT pfNotify, void *pUser);                      // 0x21A8B0 (ea16a)
int  RankQuerySetRange(RankQueryT *pQuery, int iGroup, int iSub, int iEntry);   // 0x21A770 (ea13a)
char *RankQueryGetField(RankQueryT *pQuery, int iUnused, int iField, char *pOut, int iSize);   // 0x21ACA0 (ea13a)

#ifdef __cplusplus
}
#endif

#endif
