// Frame-counted race clock (0x1B5A80-0x1B5BB2): time advances with the global frame counter,
// optionally slowed by an integer rate (slow motion: one tick every m_rate frames). Instances in
// the race object at +0x7040 (Update from 0x165F0 and 30-odd other sites) and at the start of the
// ghost car (Init from 0x1AA100). this=ECX throughout.
#ifndef CG1_RACECLOCK_H
#define CG1_RACECLOCK_H

extern int   g_frameCount;              // 0x4A1EB4, incremented once per game frame
extern float g_frameStep;               // 0x49C120, seconds per frame

// It counts the game's steps, not real time, so a slow picture does not cost a racer time. Whoever owns one starts and stops it.
class CRaceClock
{
public:
    bool Init();                        // 0x1B5A80 (always true; the callers ignore it, but the
                                        // return value must stay)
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

// Six-word calendar date, filled from a seconds count by the online stats code (0xD2020).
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

// XGetLanguage() mapped to the game's language index; English is 1 in the North American
// region and 0 elsewhere (0x1B5C60).
int GetGameLanguage();

#endif
