// Takedown/score messages (config/tu_split.csv tu 478, 0x17A6B0-0x17A8B0). Placeholder names.
// CarNameText and CScoreMessage::GetText (score/scoremessage.h).
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"
#include "score/scoremessage.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include <stdio.h>

extern int g_language;                  // 0x0045B9BC

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A). TODO(merge): CCarEntity field.
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70
extern const int g_trafficNameText[];   // 0x003A08D0 text ids of the traffic models

enum { TEXT_RACER_CAR = 0x8C5, TEXT_UNKNOWN_CAR = 0x797 };

// FUNCTION: 0x0017a6b0
// Caller 0x17A738. The text id naming a car: racers' cars share one, traffic by model.
int CarNameText(const CCarEntity *car)
{
    if (car) {
        switch (car->m_control) {
        case 1:
        case 2:
        case 3:
            return TEXT_RACER_CAR;
        case 4:
        case 5: {
            int i = FindTrafficIndex(g_trafficCarIds[*((const unsigned char *)car + 0x242A)]);
            if (i > -1)
                return g_trafficNameText[i];
            break;
        }
        }
    }
    return TEXT_UNKNOWN_CAR;
}

enum
{
    TEXT_UNIT_METRES = 0x7C4,
    TEXT_UNIT_FEET   = 0x7C5,
    TEXT_UNIT_7C6    = 0x7C6,           // the unit after a decimal amount
};

// FUNCTION: 0x0017a720
// Caller 0x4ED79 (dst pushed, msg in ESI).
void GetScoreMessageText(const CScoreMessage *msg, UTF16 *dst)
{
    const UTF16 *text;
    if (msg->type == 1)
        text = g_textBank->strings[CarNameText(msg->car)];
    else
        text = g_textBank->strings[g_scoreMessageTypes[msg->type].ids[0]];
    int flags = g_scoreMessageTypes[msg->type].ids[1];
    if (flags & SCOREMSG_DISTANCE) {
        const UTF16 *unit;
        float scale;
        if (g_language == 0 || g_language == 1) {
            unit = g_textBank->strings[TEXT_UNIT_FEET];
            scale = 3.28084f;
        } else {
            unit = g_textBank->strings[TEXT_UNIT_METRES];
            scale = 1.0f;
        }
        int value = (int)(msg->amount * scale);
        FormatIntUnit(&value, dst, text, &unit);
    } else if (flags & SCOREMSG_DECIMAL) {
        char buf[16];
        UTF16 wbuf[16];
        sprintf(buf, "%.1f", msg->amount);
        Utf8ToUnicode(buf, wbuf, 16);
        const UTF16 *unit = g_textBank->strings[TEXT_UNIT_7C6];
        FormatStrUnit(wbuf, dst, text, &unit);
    } else if (flags & SCOREMSG_COUNT) {
        if (flags & SCOREMSG_DEGREES) {
            int degrees = msg->count * 180;
            FormatInt(&degrees, dst, text);
        } else if (msg->count >= 2 && msg->count <= 3) {
            WStrCopy(dst, g_textBank->strings[g_scoreMessageTypes[msg->type].ids[msg->count]]);
        } else {
            FormatInt(&msg->count, dst, text);
        }
    } else {
        WStrCopy(dst, text);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_trafficNameText[40] = {               // 0x003A08D0
    1943, 1944, 1945, 1946, 1947, 1948, 1949, 1950, 1951, 1952, 1953, 1954, 1955, 1956, 1957, 1958, 1959, 1960, 1961,
    1962, 1963, 1964, 1965, 1966, 1967, 1968, 1969, 1970, 1971, 1972, 1973, 1974, 1975, 1976, 1977, 1977, 1977, 1977,
    1977, 1977,
};
extern const CScoreMessageType g_scoreMessageTypes[30] = { // 0x003A2F70
    { { 1833, 0 } }, { { 1834, 0 } }, { { 1835, 0 } }, { { 1836, 0 } }, { { 1837, 0 } }, { { 1838, 1, 2246, 2249 } },
    { { 1839, 1, 2247, 2250 } }, { { 1840, 1, 2248, 2251 } }, { { 1841, 3, 0 } }, { { 1842, 3, 0 } }, { { 1843, 3, 0 } },
    { { 1844, 3, 0 } }, { { 1845, 3, 0 } }, { { 1846, 3, 0 } }, { { 1847, 4, 0 } }, { { 1848, 4, 0 } }, { { 1849, 4, 0 } },
    { { 1850, 4, 0 } }, { { 1851, 4, 0 } }, { { 1852, 0 } }, { { 1853, 0 } }, { { 1854, 0 } }, { { 1855, 0 } }, { { 1856, 0 } },
    { { 1857, 0 } }, { { 1858, 8, 0 } }, { { 1859, 0 } }, { { 1860, 0 } }, { { 1861, 0 } }, { { 1862, 0 } },
};
// ==== end of data ====
