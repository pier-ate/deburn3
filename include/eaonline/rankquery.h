// EA online SDK: RankQuery, leaderboard queries (0x219B40-0x21AE50).
// First the product's view is opened: it says which leaderboards there are, in groups and subgroups. Then one board is
// selected (RankQuerySelectBoard) and part of it asked for (RankQueryRequest). A query keeps the answers for up to four boards
// in slots; the rows stand in the lobby's lists 6 to 9.
// Results of the functions: 0 = well, -1 / -2 / -3 no such group / subgroup / board, -4 no such view, -5 under way,
// -6 nothing selected or not ready, -7 failed, -8 timed out, -9 no memory or room, -10 not sent, -11 already opening,
// -13 no such row
#ifndef EAONLINE_RANKQUERY_H
#define EAONLINE_RANKQUERY_H

#ifdef __cplusplus
extern "C" {
#endif

struct RankQueryT;
typedef void (*RankNotifyT)(struct RankQueryT *pQuery, int *pEvent, void *pUser);

// RankQueryT::iState, the request under way
enum
{
    RANKSTATE_NONE = 0,
    RANKSTATE_VIEW = 1,         // the view ('cate', RankQueryOpen)
    RANKSTATE_ROWS = 2          // a board's rows ('snap', RankQueryRequest)
};

typedef struct RankSlotT
{
    struct RankQueryT *pQuery;  // +0x00 owner
    char aDesc[0x20];           // +0x04 the reply's DESC
    void *pData;                // +0x24 the columns (RankColT, uCols of them)
    void *pList;                // +0x28 the rows (LobbyApiRankT): the lobby's list number slot + 6
    int iState;                 // +0x2C > 0 = SEQN of the request that is running, -1 = all rows are here
    char aUnk30[0x98 - 0x30];
    unsigned short uCols;      // +0x98 number of columns
    unsigned short uRows;        // +0x9A number of rows that this answer has
    unsigned short uMax;        // +0x9C the reply's FC, probably the rows of the whole board
    unsigned short uGroup;       // +0x9E what the slot holds: group, 0xFFFF = free
    unsigned int uHash;         // +0xA0 hash of the request's names (RankHashStr)
    unsigned short uSub;       // +0xA4 subgroup
    unsigned short uEntry;       // +0xA6 board
    unsigned short uBoard;       // +0xA8 the board's number (RankLeafT::iValue)
    short sFirst;              // +0xAA first row, -1 = unset
    short sCount;              // +0xAC number of rows asked for
    short sNames;              // +0xAE number of names asked for
} RankSlotT;

typedef struct RankQueryT
{
    void *pApi;                 // +0x00 lobby api
    char aProduct[11];          // +0x04 always empty: nothing stores the product that was opened
    char aPad0F[1];
    RankNotifyT pfNotify;       // +0x10 callback(pQuery, event, pUser)
    void *pUser;                // +0x14
    unsigned int uFlags;        // +0x18 1 = the view is here (pBuf), 2 = a board is selected
    int iState;                 // +0x1C request under way, RANKSTATE_..
    void *pBuf;                 // +0x20 the view: groups, subgroups, boards (RankNodeT, RankLeafT)
    RankSlotT *pSlots;          // +0x24 aSlot
    int iSlots;                 // +0x28 slot count (4)
    int iGroups;                 // +0x2C number of groups in the view
    int iGroup;                  // +0x30 the selected board: its group,
    int iSub;                  // +0x34 subgroup,
    int iEntry;                  // +0x38 its index there,
    int iBoard;                  // +0x3C and its number; modulo iSlots it says which slot
    int iSeq;                 // +0x40 SEQN of the last request
    void *pRequestId;           // +0x44 the id of the running request, 0 = none
    int iStatus;                // +0x48 0, or why the last request failed (the list above)
    char aUnk4C[0x50 - 0x4C];
    RankSlotT aSlot[4];         // +0x50
} RankQueryT;

int  RankQueryStepIndex(RankQueryT *pQuery, int iCur, int iCmd, int iCount);       // 0x21A2B0
void RankQueryFreeSlot(RankQueryT *pQuery, unsigned int uId);                   // 0x21A330
RankQueryT *RankQueryCreate(void *pApi);                                        // 0x21A500
void RankQueryNotify(int iUnused0, int iUnused1, RankSlotT *pSlot);             // 0x219EB0
int  RankQueryMatch(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iCount, const char **apNames, int iNames); // 0x21A3C0
void RankQuerySet(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iCount, const char **apNames, int iNames);   // 0x21A460
int  RankQueryStatus(RankQueryT *pQuery, int iTag);                             // 0x21A6E0
void RankQueryReset(RankQueryT *pQuery, int iAll);                              // 0x21A860
int  RankQueryGetFlags(RankQueryT *pQuery, int iRow, unsigned int *pFlags);     // 0x21ABF0
int  RankQueryCount(RankQueryT *pQuery);                                        // 0x21AC60
int  RankQueryGetSize(RankQueryT *pQuery, int iArg, int iSel);              // 0x21AD80
void RankQueryDestroy(RankQueryT *pQuery);                                      // 0x21ADF0
int  RankQueryOpen(RankQueryT *pQuery, const char *pProduct, RankNotifyT pfNotify, void *pUser);   // 0x21A5D0
struct LobbyApiT;
struct LobbyApiEventT;
void RankQueryListDone(struct LobbyApiT *pApi, struct LobbyApiEventT *pEvent, void *pUser);     // 0x219F10
int  RankQueryRequest(RankQueryT *pQuery, int iUnused, int iFirst, int iCount, const char **apNames, int iNames,
                      RankNotifyT pfNotify, void *pUser);                      // 0x21A8B0
int  RankQuerySelectBoard(RankQueryT *pQuery, int iGroup, int iSub, int iEntry);   // 0x21A770
char *RankQueryGetField(RankQueryT *pQuery, int iField, int iRow, char *pOut, int iSize);   // 0x21ACA0

#ifdef __cplusplus
}
#endif

#endif
