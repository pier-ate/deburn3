// The terms-of-service text screen CB3OnlineNewsMenuPageStorage (g_screenMgr+0x9518, src/frontend/online/
// newsandterms.cpp, 0xA66A0-0xA6EE0): downloads the text with the lobby client's web transfer
// and shows it in a scrolling text box.
#ifndef FRONTEND_ONLINE_NEWSANDTERMS_H
#define FRONTEND_ONLINE_NEWSANDTERMS_H

#include "frontend/online/onlinescreens.h"

class CB3OnlineNewsMenuPage : public CScreen
{
public:
    void Update();                       // 0xA6820
    void Release();                       // 0xA6DF0 (release the downloaded text and the transfer)
    bool Activate();                    // 0xA66A0 (this on the stack)

    CMenuItem  m_items[2];              // +0x04
    CFeListPos m_list;                  // +0x14
    CFeListPos m_view;                  // +0x18 first visible line, rows of text (the scroll bar's list)
    char      *m_text;                  // +0x1C the downloaded text (the lobby client's buffer)
    unsigned short *m_wide;             // +0x20 its UTF-16 copy
    int        m_pad24;
    int        m_state;                 // +0x28 0: reading, 1: text cursor, 2: downloading, 3: accepted
    char       m_pad2c[0x38 - 0x2c];    // (up to the next screen of g_screenMgr)
};

void StartTextDownload();               // 0xA6E50
void StartEaTosDownload();              // 0x90BC0 (src/frontend/online/eatos.cpp)

#endif
