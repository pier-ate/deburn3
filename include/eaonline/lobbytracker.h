// EA online SDK: LobbyTracker, a table of statistics from the lobby server (0x21B830-0x21BEC0): the rows are the
// statistics of the named view, each column is one player.
#ifndef EAONLINE_LOBBYTRACKER_H
#define EAONLINE_LOBBYTRACKER_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LobbyTrackerColT
{
    char *pData;                // +0 the player's texts, 32 bytes per row
    int iWidth;                 // +4 no width: 1 = the texts have arrived
} LobbyTrackerColT;

// one row of the view (0x68 bytes, allocated together with the cells when the 'sviw' reply comes)
typedef struct LobbyTrackerNameT
{
    int iParam;                 // +0x00 from the PARAMS list
    int iWidth;                 // +0x04 from the WIDTHS list, probably how wide to draw it
    char aName[0x30];           // +0x08 from NAMES
    char aDesc[0x30];           // +0x38 from DESCS
} LobbyTrackerNameT;

// reply message of a lobby api request: LobbyApiEventT under another name
typedef struct LobbyTrackerMsgT
{
    char aUnk00[0x0C];
    int iCode;                  // +0x0C 0 = ok, 4cc error ('over', 'time', 'uviw' no such view, 'iper' no such player)
    const char *pText;          // +0x10 reply record
} LobbyTrackerMsgT;

typedef struct LobbyTrackerT
{
    void *pApi;                 // +0x00 lobby api the requests go through
    unsigned int uFlags;        // +0x04 bit 1 = the view's rows are here; bit 0 (no rows) is never set
    int iUnk08;                 // +0x08 running request (1 = the view, 2 = a column); cleared by LobbyTrackerReset
    int iRowSize;               // +0x0C no size: how the last request went. 0 = well or still running, -1 failed, -2 no such
                                //       view, -3 no such player, -7 timed out; the functions also return -4 no view loaded,
                                //       -5 no such column, -6 busy
    LobbyTrackerNameT *pNames;  // +0x10 the rows, and behind them the cells
    LobbyTrackerColT *pCols;    // +0x14
    char aView[0x24 - 0x18];    // +0x18 name of the loaded view
    unsigned short uRows;       // +0x24
    unsigned short uCols;       // +0x26 players it can hold
    unsigned short uCol;        // +0x28 column being fetched
} LobbyTrackerT;

void  LobbyTrackerReset(LobbyTrackerT *pView);                                                       // 0x21BC20
void  LobbyTrackerFree(LobbyTrackerT *pView);                                                        // 0x21BC30
int   LobbyTrackerGetRowSize(LobbyTrackerT *pView, unsigned int uCol);                               // 0x21BE10 (has the column arrived)
char *LobbyTrackerGetCell(LobbyTrackerT *pView, unsigned int uCol, unsigned int uRow, void *pDst, int iSize);   // 0x21BE40
int   LobbyTrackerGetRows(LobbyTrackerT *pView);                                                     // 0x21BEA0
LobbyTrackerT *LobbyTrackerCreate(void *pApi, unsigned int uCols);                                   // 0x21BBA0 (cols 0 or > 0x400: 10)
int   LobbyTrackerSetView(LobbyTrackerT *pView, const char *pName);                                  // 0x21BC50
int   LobbyTrackerSetColumn(LobbyTrackerT *pView, unsigned int uCol, const char *pName);             // 0x21BD40
void  LobbyTrackerOnView(void *pApi, LobbyTrackerMsgT *pMsg, LobbyTrackerT *pView);                  // 0x21B860 (reply to the view request)

#ifdef __cplusplus
}
#endif

#endif
