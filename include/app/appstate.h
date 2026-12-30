// The application object at 0x004A4B90: the run and display flags, and the debug display. b3game.h's g_gameRunning is its first
// byte; assets/hulldebug.h passes the same address as the font of the debug text, which nothing uses, so it need not be one.
#ifndef APP_APPSTATE_H
#define APP_APPSTATE_H

#include "vehicle/debugdisplay.h"       // CDebugDisplay

// The one object is g_app. The game's own state is not here but in g_game (game/b3game.h), which follows it in memory.
struct CAppState
{
    bool  running;                       // 0x00 true while the game runs, false while it is held
    bool  camerasRun;                    // 0x01 true while the cameras move
    bool  pauseLatched;                 // 0x02 the game is held until g_reqPauseOff; "World Time" is shown
    bool  showLatched;                  // 0x03 the cameras are held too, until g_reqPauseOff or g_reqShow
    char  pad004[0x710 - 4];
    CDebugDisplay debug;                // 0x710 which debug pictures are drawn, and two switches that the collisions of loose parts read
    bool  showNearTrafficBounds;
    bool  showRoadDebug;
    bool  m_25f2;                       // written, never read
    bool  m_25f3;                       // written, never read
    bool  m_trafficEnabled;                       // 0x25F4 while clear, CB3Game::Update keeps g_trafficActive at 0
    char  pad25f5[0x25FC - 0x25F5];
    int   m_25fc;                       // 0x25FC written, never read
    float m_textX;                      // 0x2600 the cursor of the debug readout (0x14470)
    float m_textY;                      // 0x2604
    bool  m_showRatioBars;                       // 0x2608 the readout adds a row of stars to each line
    bool  m_2609;                       // 0x2609 only written (CB3Game::LoadStep)
    int   m_260c;                       // 0x260C only written (CB3Game::LoadStep)

    void Init();                        // 0x00013EB0 (this=ESI)
    void DrawDebug();                   // 0x00013FB0 (this=EDI): the per-frame debug overlays
};
typedef char CheckSize_CAppState[sizeof(CAppState) == 0x2610 ? 1 : -1];     // g_game 0x4A71A0 follows

// The instance (b3game.h's g_gameRunning is its first byte). The race stages run the game mode's Update only while `running` is set and its UpdateCameras only while `camerasRun` is set.
extern CAppState g_app;                 // 0x004A4B90

// Requests for the flags above, consumed once per frame by ApplyPauseRequests (0x13F10): g_reqPauseOn holds the game and the cameras,
// g_reqPause only the game, g_reqStepFrame lets a held game run for one frame, g_reqPauseOff releases both and g_reqShow only the
// cameras. g_heldFrameRuns is no request but ApplyPauseRequests's own note that a held game runs in this frame. They are
// developers' controls: nothing in the retail game sets one, so `running` and `camerasRun` stay true.
extern bool g_reqPauseOn;               // 0x004A1C74
extern bool g_reqPause;                 // 0x004A1C75
extern bool g_reqStepFrame;             // 0x004A1C76
extern bool g_heldFrameRuns;            // 0x004A1C77
extern bool g_reqPauseOff;              // 0x004A1C78
extern bool g_reqShow;                  // 0x004A1C79
void ApplyPauseRequests(CAppState *app);    // 0x00013F10 (app=EAX)

extern int  _gnDebugNumPoints;                   // 0x00420C60
extern int  _gnDebugMaxNumPoints;                   // 0x00420C5C
// Debug text callback (0x14470): text, then three floats printed in a row, then a flag (red when set).
typedef void (*AppCallback)(const char *text, float a, float b, float c, bool flag);
extern AppCallback g_appCallback;       // 0x00499E4C
void DebugReadout(const char *text, float a, float b, float c, bool flag);   // 0x00014470 (app/appstate)

#endif
