// 2D UI draw-list update (src/cg1/render2d/render2d_004.cpp, 0x1C0790). Placeholder names.
#ifndef CG1_UILIST_H
#define CG1_UILIST_H

#include "cg1/raceclock.h"

struct SUiItem { char m_pad[0x28]; };           // 0x28 bytes each

struct SUiItemList
{
    SUiItem *m_items;                   // +0x00
    int      m_count;                   // +0x04
    int      m_08;                      // +0x08
    int      m_0c;                      // +0x0C
};

struct SUiState
{
    char m_pad[0x10];
    char m_10[1];                       // +0x10 sub-object handed to the item draw
};

struct SUiView
{
    char         m_pad[8];
    int          m_08;                  // +0x08
    SUiItemList *m_list;                // +0x0C
};

extern CRaceClock g_uiClock;            // 0x0049FA98

// 0x1C07F0 (cdecl, recursive: keeps the declared convention; not decompiled)
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, int a, void *sub, int c, int d);
// 0x1C0790 (cdecl, reached through a pointer)
void UpdateUiList(SUiState *state, SUiView *view);

#endif
