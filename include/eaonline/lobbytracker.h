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

typedef struct LobbyTrackerT
{
    int iUnk00;
    unsigned int uFlags;        // +0x04 bit 0 = no rows, bit 1 = row count in uRows
    int iUnk08;                 // +0x08 cleared by LobbyTrackerReset
    int iRowSize;               // +0x0C row count / size when neither flag is set
    void *pNames;               // +0x10 allocation freed with the view
    LobbyTrackerColT *pCols;    // +0x14
    char aUnk18[0x24 - 0x18];
    unsigned short uRows;       // +0x24
    unsigned short uCols;       // +0x26
} LobbyTrackerT;

void  LobbyTrackerReset(LobbyTrackerT *pView);                                                       // 0x21BC20
void  LobbyTrackerFree(LobbyTrackerT *pView);                                                        // 0x21BC30
int   LobbyTrackerGetRowSize(LobbyTrackerT *pView, unsigned int uCol);                               // 0x21BE10 (-5 bad column)
char *LobbyTrackerGetCell(LobbyTrackerT *pView, unsigned int uCol, unsigned int uRow, void *pDst, int iSize);   // 0x21BE40
int   LobbyTrackerGetRows(LobbyTrackerT *pView);                                                     // 0x21BEA0

#ifdef __cplusplus
}
#endif

#endif
