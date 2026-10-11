// Race clock, date conversion and language, config/tu_split.csv tu 530.
#include <xtl.h>
#include "cg1/raceclock.h"

// FUNCTION: 0x001b5a80
// Returns true (ignored by the only caller): LTCG keeps the return value, and its EAX preference is what
// puts the constant 1 in EAX and the zero in EDX (esc17).
bool CRaceClock::Init()
{
    m_startFrame = g_frameCount;
    m_tickTime = g_frameStep;
    m_lastFrame = 0;
    m_lastElapsed = 0;
    m_stoppedFrames = 0;
    m_ticks = 0;
    m_subTicks = 0;
    m_rate = 1;
    m_newRate = 1;
    m_running = false;
    m_time = 0.0f;
    return true;
}

// FUNCTION: 0x001b5ac0
void CRaceClock::Update()
{
    int frame = g_frameCount;
    if (m_lastFrame != frame) {
        if (m_rate != m_newRate)
            ApplyRate();
        int elapsed = frame - m_startFrame;
        m_lastFrame = frame;
        int delta = elapsed - m_lastElapsed;
        if (delta > 0) {
            if (m_running) {
                int rate = m_rate;
                if (rate != 1) {
                    int ticks = delta / rate;
                    m_subTicks += delta % rate;
                    if (m_subTicks > rate) {
                        m_ticks += m_subTicks / rate;
                        m_subTicks = m_subTicks % rate;
                    }
                    m_ticks += ticks;
                } else {
                    m_ticks += delta;
                }
            } else {
                m_stoppedFrames += delta;
            }
            m_lastElapsed = elapsed;
        }
    }
    float tickTime = g_frameStep / m_rate;
    m_time = tickTime * m_subTicks + m_ticks * g_frameStep;
}

// FUNCTION: 0x001b5b60
// Rescales the partial tick to the new rate (rounding up); back at full speed it rounds to the
// nearest whole tick.
void CRaceClock::ApplyRate()
{
    int rate = m_newRate;
    if (rate != 1) {
        m_subTicks = (m_subTicks * rate + m_rate - 1) / m_rate;
    } else {
        if (m_subTicks > m_rate / 2)
            m_ticks++;
        m_subTicks = 0;
    }
    m_rate = rate;
    m_tickTime = g_frameStep / rate;
}

enum
{
    SECONDS_PER_MINUTE = 60,
    SECONDS_PER_HOUR   = 60 * SECONDS_PER_MINUTE,
    SECONDS_PER_DAY    = 24 * SECONDS_PER_HOUR,
    SECONDS_PER_MONTH  = 31 * SECONDS_PER_DAY,      // a coarse calendar: 31-day months
    SECONDS_PER_YEAR   = 12 * SECONDS_PER_MONTH,
};

// FUNCTION: 0x001b5bc0  (NONMATCHING: the year and second remainders are imul+sub in the game, imul by the negated constant + add here; the rest matches; M38: `seconds -= m_minute * K`, `seconds = seconds - years * K` (no unsigned cast), m_year as the year temp: no change / worse)
// Seconds since 2000 in the coarse calendar the stats server uses.
void CDateTime::FromSeconds(unsigned seconds)
{
    { const void *secondsAddr = &seconds; (void)secondsAddr; }   // keeps seconds on the stack, as in the game
    unsigned short years = (unsigned short)(seconds / SECONDS_PER_YEAR);
    seconds -= years * (unsigned)SECONDS_PER_YEAR;
    m_year = years + 2000;
    m_month = (unsigned short)(seconds / SECONDS_PER_MONTH);
    seconds -= m_month * SECONDS_PER_MONTH;
    m_day = (unsigned short)(seconds / SECONDS_PER_DAY);
    seconds -= m_day * SECONDS_PER_DAY;
    m_hour = (unsigned short)(seconds / SECONDS_PER_HOUR);
    seconds -= m_hour * SECONDS_PER_HOUR;
    m_minute = (unsigned short)(seconds / SECONDS_PER_MINUTE);
    seconds -= (seconds / SECONDS_PER_MINUTE) * SECONDS_PER_MINUTE;
    m_day++;
    m_month++;
    m_second = (unsigned short)seconds;
}

// FUNCTION: 0x001b5c60
int GetGameLanguage()
{
    switch (XGetLanguage()) {
    case XC_LANGUAGE_ENGLISH:
        return XGetGameRegion() == XC_GAME_REGION_NA;
    case XC_LANGUAGE_JAPANESE:   return 2;
    case XC_LANGUAGE_GERMAN:     return 3;
    case XC_LANGUAGE_FRENCH:     return 4;
    case XC_LANGUAGE_SPANISH:    return 5;
    case XC_LANGUAGE_ITALIAN:    return 6;
    case XC_LANGUAGE_KOREAN:     return 7;
    case XC_LANGUAGE_TCHINESE:   return 8;
    case XC_LANGUAGE_PORTUGUESE: return 9;
    }
    return 0;
}

// FUNCTION: 0x001b5ce0
void CDateTime::ToLocalTime()
{
    SYSTEMTIME st;
    FILETIME utc, local;
    st.wYear = m_year;
    st.wMonth = m_month;
    st.wDayOfWeek = 0;
    st.wDay = m_day;
    st.wHour = m_hour;
    st.wMinute = m_minute;
    st.wSecond = m_second;
    st.wMilliseconds = 0;
    SystemTimeToFileTime(&st, &utc);
    FileTimeToLocalFileTime(&utc, &local);
    FileTimeToSystemTime(&local, &st);
    m_year = st.wYear;
    m_month = st.wMonth;
    m_day = st.wDay;
    m_hour = st.wHour;
    m_minute = st.wMinute;
    m_second = st.wSecond;
}
