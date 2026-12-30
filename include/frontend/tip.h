// Widget CB3TipComponent (g_widgetMgr+0x4AA0, size 0x30): the hint on the loading screen, a title and two lines
// of text with bars behind them.
#ifndef FRONTEND_TIP_H
#define FRONTEND_TIP_H

#include "frontend/feheap.h"

// Two sprites that belong together: the two lines of the hint, or a bar and its end.
struct CFeBlockPair
{
    void *first;
    void *second;
};

class CB3TipComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xEE490

    void        *m_title;                  // +0x0C layer + 1
    void        *m_bar;                  // +0x10 layer
    void        *m_cap;                  // +0x14 layer
    CFeBlockPair m_lines;                  // +0x18 layer + 1
    CFeBlockPair m_pairs[2];            // +0x20 layer
};

// ShowHintPanel's kind.
enum
{
    TIP_PLAYED     = 0,                 // one of 14 hints at random, "have you played .."
    TIP_TRIED      = 1,                 // one of 10 others, "have you tried .."
    TIP_TITLE_ONLY = 2,                 // only the text `textId`
    TIP_TEXT       = 3                  // the hint that begins with the text `textId`
};

// 0xEDDC0 (src/frontend/widgets/tip.cpp; ret 0xC, `this` on the stack): builds the loading
// hint panel from (kind, text id); returns true.
bool __stdcall ShowHintPanel(CB3TipComponent *w, int kind, int textId);

#endif
