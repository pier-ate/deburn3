// Frame-counted race clock (0x1B5A80-0x1B5BB2): time advances with the global frame counter,
// optionally slowed by an integer rate (slow motion: one tick every m_rate frames). A "frame" is here one step of the game, 1/60 s;
// a picture on the screen can stand for several of them (cg1/frametimer.h says for how many). There are three clocks:
// - CB3Game::clock (g_game+0x7040), the time of the menus, the pads and the memory card; always at full speed, also in a pause;
// - g_raceClock, the start of g_world (0x60EA00), the time of the race and of its cameras; it stops in a pause. The takedown
//   pictures and the crashes set its m_newRate to 3, 4, 5 or 6 (gamemodes/takedownslots.cpp, roadrage.cpp and crashmode.cpp,
//   vehicle/localplayercar.cpp) and later back to 1;
// - g_uiClock (cg1/render2d/uilist.cpp), which moves the texture of a panel.
// The game object's frame steps update the first two. this=ECX throughout.
#ifndef CG1_RACECLOCK_H
#define CG1_RACECLOCK_H

extern int   g_frameCount;              // 0x4A1EB4, incremented once per step of the game, not once per picture
extern float g_frameStep;               // 0x49C120, seconds per step: 1/60, or 1/50 for a PAL console

// It counts the game's steps, not real time, so a slow picture does not cost a racer time. Whoever owns one starts and stops it.
class CRaceClock
{
public:
    bool Init();                        // 0x1B5A80 (always true; its one caller, PrepareWorld 0x1AA100, ignores
                                        // it, but the return value must stay)
    void Update();                      // 0x1B5AC0
    void ApplyRate();                   // 0x1B5B60

    int   m_lastFrame;                  // +0x00 frame counter at the last Update
    int   m_lastElapsed;                // +0x04 frames since m_startFrame at the last Update
    int   m_stoppedFrames;              // +0x08 frames that passed while stopped
    int   m_ticks;                      // +0x0C whole ticks
    int   m_subTicks;                   // +0x10 frames into the current tick (of m_rate)
    int   m_startFrame;                 // +0x14
    int   m_rate;                       // +0x18 frames per tick
    float m_tickTime;                   // +0x1C g_frameStep / m_rate
    float m_time;                       // +0x20 seconds
    int   m_newRate;                    // +0x24 applied at the next Update
    bool  m_running;                    // +0x28
};

// A calendar date, made from the time stamp of a profile for the statistics of a save slot (frontend/widgets/profilemessagebox.cpp).
struct CDateTime
{
    void FromSeconds(unsigned seconds); // 0x1B5BC0 (this=ESI, ret 4)
    void ToLocalTime();                 // 0x1B5CE0 (this=ESI)

    unsigned short m_year;              // +0x00
    unsigned short m_month;             // +0x02 1-12
    unsigned short m_day;               // +0x04 1-31
    unsigned short m_hour;              // +0x06
    unsigned short m_minute;            // +0x08
    unsigned short m_second;            // +0x0A
};

// XGetLanguage() mapped to the game's language index (LANGUAGE_, frontend/flow.h); English is 1 in the North American
// region and 0 elsewhere (0x1B5C60).
int GetGameLanguage();

#endif
