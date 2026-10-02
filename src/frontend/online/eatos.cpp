// EA account terms and date-of-birth screens (config/tu_split.csv tu 245, 0x8DC60-0x90FC0,
// .CRT$XCU segment 234: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_eatos.h"

// FUNCTION: 0x0008dc60 ?Init@SEaEntry@@
void SEaEntry::Init(int textId, char flag, int v)
{
    text = g_textBank->strings[textId];
    m_0e = flag;
    m_08 = 0;
    m_0c = 0;
    kind = 6;
    value = v;
    m_04 = 0;
}

// FUNCTION: 0x00090a80 ?Slot1@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::Slot1()
{
    if (g_fe_57C1C4) {
        g_onlineFree(g_fe_57C1C4);
        g_fe_57C1C4 = 0;
    }
    if (g_fe_57C1B8) {
        ProtoHttpDestroy(g_fe_57C1B8);
        g_fe_57C1B8 = 0;
    }
    if (m_text)
        g_onlineFree(m_text);
}

// FUNCTION: 0x00090ad0 ?ClampDay@COnlineScreen3ABF3C@@
// Wraps the entered day into the shown month (a leap February has one day more).
void COnlineScreen3ABF3C::ClampDay()
{
    SEaDate *date = m_date;
    int year = date->year;
    if (year % 400 == 0 || (year % 100 != 0 && year % 4 == 0)) {
        if (date->month == 2) {
            if (date->day < m_minDay) {
                date->day = m_maxDay + 1;
                return;
            }
            if (date->day > (unsigned)(m_maxDay + 1))
                date->day = m_minDay;
            return;
        }
    }
    if (date->day < m_minDay) {
        date->day = m_maxDay;
        return;
    }
    if (g_eaMonthDays[m_date->month].days < m_date->day)
        date->day = m_minDay;
}

// FUNCTION: 0x00090b80 ?ClampMonth@COnlineScreen3ABF3C@@
// Wraps the entered month into 1-12 and loads the month's length.
void COnlineScreen3ABF3C::ClampMonth()
{
    if (m_date->month < 1)
        m_date->month = 12;
    if (m_date->month > 12)
        m_date->month = 1;
    m_maxDay = g_eaMonthDays[m_date->month].days;
}
