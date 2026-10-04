// Screen helpers filed in screens_016 (config/tu_split.csv tu 213, 0x7CD40-0x7CF30). (p62_new)
#ifndef FRONTEND_SCREENS_016_H
#define FRONTEND_SCREENS_016_H

#include "frontend/screenmgr.h"

// 0x7CD40 (screen=ESI; called with g_screenMgr.m_s1810 from 0x68620): makes the profile screen
// current and opens its widgets, in state 1 (normal) or 0x11 (g_race+0x2D09C set: profile reset).
bool FeProfileScreenStart(C_vt_003ABEF4 *screen);

// Field view of C_vt_003ABEF4 (whose base class only exposes an opaque m_data).
struct SProfileScreenView
{
    void           *vtable;             // +0x00
    int             state;              // +0x04
    int             m_08;               // +0x08 (-1 on start)
    unsigned short *text;               // +0x0C text buffer (0x100 characters)
    unsigned short *rows[3];            // +0x10 row buffers (0x12 characters each)
    int             m_1c;               // +0x1C
    float           m_20;               // +0x20
};

#endif
