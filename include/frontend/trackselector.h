// Widget CB3HSelectComponent (g_widgetMgr+0x6EF0 = 0x556E20, size 0x690): a "< name >" selector that
// cycles through the tracks of a region (mode 0) or its crash junctions (modes 1 and 2),
// drawn as two "CarArrow" sprites around a text sprite. Code in
// src/frontend/widgets/trackselector.cpp (0xCAE70-0xCB37F). Used by CB3MyBurnoutRecordsPage (screens/records.cpp).
#ifndef FRONTEND_TRACKSELECTOR_H
#define FRONTEND_TRACKSELECTOR_H

#include "core/defs.h"                  // CgsID
#include "frontend/feheap.h"            // CFeWidget
#include "frontend/scrollbar.h"         // CFeSprite

class CB3HSelectComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCAEF0

    enum { kMaxTracks = 36, kMaxCrashEvents = 100 };
    // 0xCAE70: this=EDX, mode=EAX, region=ECX, index on the stack (ret 4).
    bool  Init(int mode, int region, int index);
    // 0xCB010 (this EAX): the next entry, wrapping round.
    CgsID Next();       // returns Refresh()'s id
    // 0xCB040 (this EBX): lays the arrows and the name out; returns the shown id (EDX:EAX).
    CgsID Refresh();
    // 0xCB1F0 (this on the stack, ret 4): fills the lists for the mode and region; returns
    // the number of entries.
    int   BuildList();

    int    m_mode;                      // +0x0C CB3RecordsSelectPage::KIND_ (screenmgr.h): tracks, or crash junctions for the other two
    int    m_region;                    // +0x10
    int    m_count;                     // +0x14
    int    m_index;                     // +0x18
    int    m_pad1C;
    CgsID  m_tracks[kMaxTracks];        // +0x020
    int    m_trackText[kMaxTracks];     // +0x140 text ids of the names
    CgsID  m_crashEvents[kMaxCrashEvents];    // +0x1D0
    int    m_crashEventText[kMaxCrashEvents]; // +0x4F0
    CFeSprite *m_left;                  // +0x680 left arrow (layer + 1)
    CFeSprite *m_right;                 // +0x684 right arrow
    CFeSprite *m_name;                  // +0x688 text
    int    m_pad68C;
};
typedef char CheckSize_CB3HSelectComponent[sizeof(CB3HSelectComponent) == 0x690 ? 1 : -1];

#endif
