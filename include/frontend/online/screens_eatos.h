// The EA account terms / date-of-birth screens (src/frontend/online/eatos.cpp, 0x8DC60-0x90FC0):
// C_vt_003ABF3C (slot 0 0x8F580, slot 1 0x90A80) enters the player's date of birth, C_vt_003AC02C
// (slot 0 0x8E0C0) is a second terms screen. Layouts from the member offsets of the TU's functions.
#ifndef FRONTEND_ONLINE_SCREENS_EATOS_H
#define FRONTEND_ONLINE_SCREENS_EATOS_H

#include "frontend/online/onlinescreens.h"
#include "cg1/lobbyclient.h"

extern void          *g_fe_57C1C4;      // 0x0057C1C4 a buffer from the online library's allocator (g_onlineFree)
extern ProtoHttpRefT *g_fe_57C1B8;      // 0x0057C1B8 the terms download

// The date being entered (the screen's +0xBC points at it).
struct SEaDate
{
    unsigned month;                     // +0x00 1-12
    unsigned day;                       // +0x04
    int      year;                      // +0x08
};

// Days per month, 4 bytes each (0x00392CF4; entry 0 is not a month).
struct SEaMonthDays { unsigned short days; unsigned short m_02; };
extern const SEaMonthDays g_eaMonthDays[13];    // 0x00392CF4

// An entry of the screen's input list (0x14 bytes).
struct SEaEntry
{
    const unsigned short *text;         // +0x00
    int            m_04;
    int            m_08;
    char           m_0c;
    char           kind;                // +0x0D (6)
    char           m_0e;
    char           m_0f;
    int            value;               // +0x10
    void Init(int textId, char flag, int v);    // 0x8DC60 (this EAX, three stack arguments, ret 0xC)
};

class COnlineScreen3ABF3C : public CScreen
{
public:
    void Slot0();                       // 0x8F580
    void Slot1();                       // 0x90A80: frees the download's buffers
    void ClampMonth();                  // 0x90B80 (this ECX)
    void ClampDay();                    // 0x90AD0 (this EAX)

    char      m_pad04[0xbc - 0x04];
    SEaDate  *m_date;                   // +0xBC
    unsigned short m_minDay;            // +0xC0
    unsigned short m_maxDay;            // +0xC2 days in the shown month
    char      m_pad0c4[0xd4 - 0xc4];
    void     *m_text;                   // +0xD4 the downloaded terms text
};

#endif
