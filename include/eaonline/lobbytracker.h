// EA online SDK: LobbyTracker, the lobby's stats/tracker table views (.text 0x21B830-0x21BEC0,
// config/tu_split_eaonline.csv ea10). Non-/GL C (tools/srcsets.py).
#ifndef EAONLINE_LOBBYTRACKER_H
#define EAONLINE_LOBBYTRACKER_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LobbyTrackerColT
{
    char *pData;                // +0 column cells, 32 bytes per row
    int iWidth;                 // +4 cell width (0 = column not loaded)
} LobbyTrackerColT;

// one named column of a view (0x68 bytes, allocated together with the cells by the 'N' reply)
typedef struct LobbyTrackerNameT
{
    int iParam;                 // +0x00 from the PARAMS list
    int iWidth;                 // +0x04 from the WIDTHS list
    char aName[0x30];           // +0x08 from NAMES
    char aDesc[0x30];           // +0x38 from DESCS
} LobbyTrackerNameT;

// reply message of a lobby api request
typedef struct LobbyTrackerMsgT
{
    char aUnk00[0x0C];
    int iCode;                  // +0x0C 0 = ok, 4cc error ('over', 'time', 'uviw')
    const char *pText;          // +0x10 reply record
} LobbyTrackerMsgT;

typedef struct LobbyTrackerT
{
    void *pApi;                 // +0x00 lobby api the requests go through
    unsigned int uFlags;        // +0x04 bit 0 = no rows, bit 1 = row count in uRows
    int iUnk08;                 // +0x08 request state (1 = view request, 2 = column request); cleared by LobbyTrackerReset
    int iRowSize;               // +0x0C row count / size when neither flag is set; reply result (< 0 error)
    LobbyTrackerNameT *pNames;  // +0x10 allocation freed with the view
    LobbyTrackerColT *pCols;    // +0x14
    char aView[0x24 - 0x18];    // +0x18 name of the loaded view
    unsigned short uRows;       // +0x24
    unsigned short uCols;       // +0x26
    unsigned short uCol;        // +0x28 column being fetched
} LobbyTrackerT;

void  LobbyTrackerReset(LobbyTrackerT *pView);                                                       // 0x21BC20
void  LobbyTrackerFree(LobbyTrackerT *pView);                                                        // 0x21BC30
int   LobbyTrackerGetRowSize(LobbyTrackerT *pView, unsigned int uCol);                               // 0x21BE10 (-5 bad column)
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
