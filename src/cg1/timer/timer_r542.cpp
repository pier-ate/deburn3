// timer_r542: the game's source file of row 542 of config/xcu/header_profiles.csv. Part of timer_001.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include <xtl.h>
#include "cg1/raceclock.h"

enum
{
    SECONDS_PER_MINUTE = 60,
    SECONDS_PER_HOUR   = 60 * SECONDS_PER_MINUTE,
    SECONDS_PER_DAY    = 24 * SECONDS_PER_HOUR,
    SECONDS_PER_MONTH  = 31 * SECONDS_PER_DAY,      // a coarse calendar: 31-day months
    SECONDS_PER_YEAR   = 12 * SECONDS_PER_MONTH,
};

// FUNCTION: 0x001b5bc0
// Seconds since 2000 in the coarse calendar the stats server uses. esc86: `x - q*K` gives imul +K /
// sub only where it is an initialiser or a plain value (rem = seconds - ..., m_second = rem - ...);
// `x -= q*K` gives imul -K / add (the three middle fields).
void CDateTime::FromSeconds(unsigned seconds)
{
    { const void *secondsAddr = &seconds; (void)secondsAddr; }   // keeps seconds on the stack, as in the game
    unsigned short years = (unsigned short)(seconds / SECONDS_PER_YEAR);
    unsigned rem = seconds - years * SECONDS_PER_YEAR;
    m_year = years + 2000;
    m_month = (unsigned short)(rem / SECONDS_PER_MONTH);
    rem -= m_month * SECONDS_PER_MONTH;
    m_day = (unsigned short)(rem / SECONDS_PER_DAY);
    rem -= m_day * SECONDS_PER_DAY;
    m_hour = (unsigned short)(rem / SECONDS_PER_HOUR);
    rem -= m_hour * SECONDS_PER_HOUR;
    m_minute = (unsigned short)(rem / SECONDS_PER_MINUTE);
    m_second = (unsigned short)(rem - (rem / SECONDS_PER_MINUTE) * SECONDS_PER_MINUTE);
    m_day++;
    m_month++;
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
