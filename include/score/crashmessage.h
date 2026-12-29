// The texts of what happens to a player's car in a crash (rolls, skids, what it hits), which the HUD shows in one line
// (hud/crashcombo.cpp).
// The crash recorder makes the records (CFxRecord, fx/fxtypes.h) and this file's CCrashMessage is the same record; the functions are
// in src/fx/crashrecorder.cpp. Most users of this header only want the two formatting functions FormatInt and FormatIntUnit
// at its end.
#ifndef SCORE_CRASHMESSAGE_H
#define SCORE_CRASHMESSAGE_H

#include "cg1/unicode.h"                // UTF16

struct CCarEntity;

// One row of g_scoreMessageTypes (16 bytes), by CRASHREC_ (fx/fxtypes.h): ids[0] is the text id, ids[1] the SCOREMSG_* flags,
// ids[2]/ids[3] the text ids used for a count of 2 and 3 with SCOREMSG_COUNT alone.
struct CScoreMessageType
{
    int ids[4];
};
extern const CScoreMessageType g_scoreMessageTypes[];   // 0x003A2F70

enum EScoreMessageFlags
{
    SCOREMSG_COUNT    = 1,              // formats `count` (with SCOREMSG_DEGREES: count x 180)
    SCOREMSG_DEGREES  = 2,
    SCOREMSG_DISTANCE = 4,              // `amount` in metres, shown in feet for languages 0 and 1
    SCOREMSG_DECIMAL  = 8,              // `amount` in seconds, with one decimal
};

// A message to be put into words by GetScoreMessageText: which one, and the car, count or amount in it.
struct CCrashMessage
{
    const CCarEntity *car;              // +0x00
    int               type;             // +0x04 CRASHREC_; with CRASHREC_INTO_VEHICLE the text is CarNameText(car)
    int               count;            // +0x08
    float             amount;           // +0x0C
};

// 0x0017A720 (msg=ESI, dst on the stack, caller-pop): the message's text.
void GetScoreMessageText(const CCrashMessage *msg, UTF16 *dst);

int CarNameText(const CCarEntity *car); // 0x0017A6B0 (car=ECX) the text id for the car hit: the same for all racers, by model for traffic

// Wrappers of WStrFormat: dst = fmt with the number or text, and the unit, put in. The first two are in src/hud/hudscore.cpp, the third in src/fx/crashrecorder.cpp.
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit);    // 0x00058A40 (value=EAX)
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt);                            // 0x000589E0 (value=EAX)
void FormatStrUnit(const UTF16 *str, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit);    // 0x0017C0A0 (unit=EAX, str=ECX)

#endif
