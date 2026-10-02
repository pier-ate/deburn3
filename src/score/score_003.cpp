// Takedown/score messages (config/tu_split.csv tu 478, 0x17A6B0-0x17A8B0). Placeholder names.
// CarNameText and CScoreMessage::GetText (score/scoremessage.h).
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"
#include "score/scoremessage.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include <stdio.h>

extern int g_language;                  // 0x0045B9BC

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A). TODO(merge): CCarEntity field.
extern CgsID g_trafficCarIds[];         // 0x00647B70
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

// FUNCTION: 0x0017a720  (NONMATCHING: WStrCpy (0x1B2DF0) gets dst/src in ECX/EAX, the game EAX/ECX (cg1/wstring.h's void WStrCpy; string_001 has the same problem); the register arguments of Utf8ToUnicode and FormatStrUnit are set up in the reverse order. Tried a strings local, unpinning FindTrafficIndex, dropping g_textBank's escape (that fixed the rest))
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
        Utf8ToUnicode(wbuf, buf, 16);
        const UTF16 *unit = g_textBank->strings[TEXT_UNIT_7C6];
        FormatStrUnit(&unit, wbuf, dst, text);
    } else if (flags & SCOREMSG_COUNT) {
        if (flags & SCOREMSG_DEGREES) {
            int degrees = msg->count * 180;
            FormatInt(&degrees, dst, text);
        } else if (msg->count >= 2 && msg->count <= 3) {
            WStrCpy(dst, g_textBank->strings[g_scoreMessageTypes[msg->type].ids[msg->count]]);
        } else {
            FormatInt(&msg->count, dst, text);
        }
    } else {
        WStrCpy(dst, text);
    }
}
