// Widget CB3ProgressComponent (g_widgetMgr+0x6548, size 0xd8): the panel MEDALS AWARDED of the PROGRESS
// screen. For each of the three regions: a pile of medals, the medals won and the events (counted from 0x44D170).
#ifndef FRONTEND_MEDALPROGRESS_H
#define FRONTEND_MEDALPROGRESS_H

#include "frontend/feheap.h"
#include "frontend/scrollbar.h"         // CFeSprite

class CB3ProgressComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);
    void Release();                     // 0xD3A80

    void SetValue(int current);         // 0xD3AD0 (this=EAX, current on the stack, ret 4)
    bool Open(int currentEntry);        // 0xD3590 (currentEntry=EAX, this on the stack, ret 4)
    void BuildPanel();                  // 0xD2C40 (this=ESI)
    void FreeSprites();                 // 0xD3860 (this=EBX)
    void Layout();                      // 0xD3060 (this on the stack, ret 4)
    void LayoutMeters();                // 0xD2D50 (this on the stack, ret 4)

    enum { MEDALS_ALL = 0, MEDALS_RACE = 1, MEDALS_CRASH = 2 };     // m_current, SetValue: which events are counted

    CFeSprite *m_panel;              // +0x0C (layer)
    CFeSprite *m_darkFields[3];               // +0x10 (layer + 1)
    CFeSprite *m_topLines[3];               // +0x1C (layer + 1)
    CFeSprite *m_bottomLines[3];               // +0x28 (layer + 1)
    CFeSprite *m_medalPiles[3];               // +0x34 (layer + 2)
    CFeSprite *m_e[3];               // +0x40 no user known
    CFeSprite *m_medalsTexts[3];               // +0x4C (layer + 2)
    CFeSprite *m_eventsTexts[3];               // +0x58 (layer + 2)
    const unsigned short *m_medalsStrings[9];   // +0x64 the medals won, [region * 3 + MEDALS_]
    const unsigned short *m_eventsStrings[9];   // +0x88 "/" and the number of events, the same way
    CFeSprite *m_title;              // +0xAC (layer + 2)
    char          m_padB0[0xD4 - 0xB0];
    int           m_current;            // +0xD4
};

typedef char CheckSize_CB3ProgressComponent[sizeof(CB3ProgressComponent) == 0xd8 ? 1 : -1];

#endif
