// The AI driver's route/manoeuvre planner, embedded at CAIDriver+0x1A00 (ai_016's methods take it
// in EAX: `lea eax,[esi+0x1a00]`). Names are placeholders.
#ifndef AI_AIPLANNER_H
#define AI_AIPLANNER_H

#include "debug/entitymgr.h"

#include "core/vec4.h"

// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).

struct CAIDriverState
{
    char  m_pad0000[0x1BF1];
    bool  m_1bf1;                       // +0x1BF1
};

struct __declspec(align(16)) CAIPlanner
{
    char            m_pad000[0x170];
    int             m_170;              // +0x170
    char            m_pad174[0x190 - 0x174];
    bool            m_190;              // +0x190
    bool            m_191;              // +0x191
    bool            m_192;              // +0x192
    char            m_pad193[0x19C - 0x193];
    float           m_19c;              // +0x19C (-1 = unset)
    float           m_startTime;        // +0x1A0 (g_worldTime when reset)
    char            m_pad1A4[0x1A8 - 0x1A4];
    float           m_1a8;              // +0x1A8
    float           m_1ac;              // +0x1AC
    bool            m_1b0;              // +0x1B0
    bool            m_1b1;              // +0x1B1
    bool            m_1b2;              // +0x1B2
    char            m_pad1B3[0x1B4 - 0x1B3];
    CAIDriverState *m_state;            // +0x1B4
    int             m_1b8;              // +0x1B8
    char            m_pad1BC[0x1D8 - 0x1BC];
    short           m_node;             // +0x1D8 (-1 = none)
    char            m_pad1DA[0x1F3 - 0x1DA];
    char            m_1f3;              // +0x1F3
    int             m_1f4;              // +0x1F4
    int             m_1f8;              // +0x1F8
    int             m_1fc;              // +0x1FC
    char            m_pad200[0x210 - 0x200];
    short           m_node210;          // +0x210
    short           m_212;
    short           m_214;              // +0x214
    short           m_216;              // +0x216
    short           m_node218;          // +0x218
    char            m_pad21A[0x220 - 0x21A];
    CVec4           m_220;              // +0x220
    CVec4           m_230;              // +0x230
    CVec4           m_240;              // +0x240
    CVec4           m_250;              // +0x250
    signed char     m_260[3];           // +0x260
    char            m_pad263;
    short           m_264[3];           // +0x264
    char            m_pad26A[2];
    int             m_26c[3];           // +0x26C
    char            m_pad278[0x296 - 0x278];
    bool            m_296;              // +0x296
    char            m_pad297[0x2A4 - 0x297];
    short           m_2a4;              // +0x2A4
    short           m_2a6;              // +0x2A6
    char            m_pad2A8[0x2B0 - 0x2A8];

    void ResetLanes();                  // 0x176090 (ai_016; this=EAX, preserved)
    void Reset();                       // 0x179760 (ai_017; this=EAX)
};

#endif
