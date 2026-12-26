// The application object at 0x004A4B90 as seen by app_002 (placeholder names). Its first bytes are
// the pause/display flags (raceobj.h's g_paused is byte 0; assets/skeldebug.h names the same
// address g_debugFont, so the object's real type is still open: MERGE ITEM).
#ifndef APP_APPSTATE_H
#define APP_APPSTATE_H

#include "vehicle/debugdisplay.h"       // CDebugDisplay

struct CAppState
{
    bool  paused;                       // 0x00
    bool  showA;                        // 0x01
    bool  pauseLatched;                 // 0x02
    bool  showLatched;                  // 0x03
    char  pad004[0x710 - 4];
    CDebugDisplay debug;                // 0x710 (p8x: typed; b12 switches the box / triangle contacts on, b13 the car / car boxes)
    bool  m_25f0;
    bool  m_25f1;
    bool  m_25f2;
    bool  m_25f3;
    bool  m_25f4;                       // 0x25F4 while clear, CB3Game::Update keeps g_taskFlag649B9B at 0
    char  pad25f5[0x25FC - 0x25F5];
    int   m_25fc;                       // 0x25FC
    float m_textX;                      // 0x2600 the cursor of the debug readout (0x14470)
    float m_textY;                      // 0x2604
    bool  m_2608;                       // 0x2608
    bool  m_2609;                       // 0x2609 only written (0x15F10)
    int   m_260c;                       // 0x260C only written (0x15F10)

    void Init();                        // 0x00013EB0 (this=ESI)
    void DrawDebug();                   // 0x00013FB0 (this=EDI): the per-frame debug overlays
};
typedef char CheckSize_CAppState[sizeof(CAppState) == 0x2610 ? 1 : -1];     // g_game 0x4A71A0 follows

// The instance (raceobj.h's g_paused is its first byte). The race tasks run the game mode's
// Update only while `paused` is set and its Render while `showA` is set, so the first two flags
// are really "run" flags (placeholder names kept).
extern CAppState g_app;                 // 0x004A4B90

// Requests set elsewhere and consumed once per frame by ApplyPauseRequests (0x13F10).
extern bool g_reqPauseOn;               // 0x004A1C74
extern bool g_reqPause;                 // 0x004A1C75
extern bool g_reqPauseHold;             // 0x004A1C76
extern bool g_reqPauseState;            // 0x004A1C77
extern bool g_reqPauseOff;              // 0x004A1C78
extern bool g_reqShow;                  // 0x004A1C79
void ApplyPauseRequests(CAppState *app);    // 0x00013F10 (app=EAX)

extern int  g_420C60;                   // 0x00420C60
extern int  g_420C5C;                   // 0x00420C5C
// Debug text callback (0x14470): text, then three floats printed in a row, then a flag (red when set).
typedef void (*AppCallback)(const char *text, float a, float b, float c, bool flag);
extern AppCallback g_appCallback;       // 0x00499E4C
void AppCallback14470(const char *text, float a, float b, float c, bool flag);   // 0x00014470 (app_002)

#endif
