// EA online SDK: RankQuery, leaderboard queries (.text 0x219F10-0x21AE50, config/tu_split_eaonline.csv ea7).
// Non-/GL C (tools/srcsets.py). A query owns a small table of result slots, each fetched through the lobby api.
#ifndef EAONLINE_RANKQUERY_H
#define EAONLINE_RANKQUERY_H

#ifdef __cplusplus
extern "C" {
#endif

struct RankQueryT;

typedef struct RankSlotT
{
    struct RankQueryT *pQuery;  // +0x00 owner
    char aUnk04[0x24 - 0x04];
    void *pData;                // +0x24 result buffer (DirtyMemAlloc)
    void *pList;                // +0x28 lobby api list handle (LobbyApiCloseList slot + 6)
    char aUnk2C[0x9E - 0x2C];
    unsigned short uKey0;       // +0x9E request key words, 0xFFFF = free
    unsigned short uPad0;       // +0xA0 (aUnkA0 below overlays the int hash)
    char aUnkA2[0xA4 - 0xA2];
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
    int iUnk10;                 // +0x10
    int iUnk14;                 // +0x14
    int iUnk18;                 // +0x18
    int iUnk1C;                 // +0x1C
    int iUnk20;                 // +0x20
    RankSlotT *pSlots;          // +0x24
    int iSlots;                 // +0x28 slot count (4)
    int iUnk2C;                 // +0x2C
    int iKey0;                  // +0x30
    int iKey1;                  // +0x34
    int iKey2;                  // +0x38
    int iKey3;                  // +0x3C
    int iUnk40;                 // +0x40
    char aUnk44[0x50 - 0x44];
    RankSlotT aSlot[4];         // +0x50
} RankQueryT;

int  RankQuerySelect(RankQueryT *pQuery, int iCur, int iCmd, int iCount);       // 0x21A2B0 (-100 cur, -99 first, -98 last, -97 next, -95 wrap next, -94 wrap prev)
void RankQueryFreeSlot(RankQueryT *pQuery, unsigned int uId);                   // 0x21A330
RankQueryT *RankQueryCreate(void *pApi);                                        // 0x21A500

#ifdef __cplusplus
}
#endif

#endif
