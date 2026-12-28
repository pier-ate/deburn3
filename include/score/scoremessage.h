// Score/takedown message text (src/fx/crashrecorder.cpp). A message names a car
// (type 1) or a message type from the table at 0x003A2F70, with an optional count or amount.
#ifndef SCORE_SCOREMESSAGE_H
#define SCORE_SCOREMESSAGE_H

#include "cg1/unicode.h"                // UTF16

struct CCarEntity;

// One row of g_scoreMessageTypes (16 bytes): ids[0] is the text id, ids[1] the SCOREMSG_* flags,
// ids[2]/ids[3] the text ids used for a count of 2 and 3.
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
    SCOREMSG_DECIMAL  = 8,              // `amount` with one decimal ("%.1f")
};

// A message to be put into words by GetScoreMessageText: which one, and the car, count or amount in it.
struct CScoreMessage
{
    const CCarEntity *car;              // +0x00
    int               type;             // +0x04 (1: the car's name)
    int               count;            // +0x08
    float             amount;           // +0x0C
};

// 0x0017A720 (msg=ESI, dst on the stack, caller-pop): the message's text.
void GetScoreMessageText(const CScoreMessage *msg, UTF16 *dst);

int CarNameText(const CCarEntity *car); // 0x0017A6B0 (car=ECX)

// Wrappers of WStrFormat. The first two are in src/hud/hudscore.cpp, the third in src/fx/crashrecorder.cpp.
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit);    // 0x00058A40 (value=EAX)
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt);                            // 0x000589E0 (value=EAX)
void FormatStrUnit(const UTF16 *str, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit);    // 0x0017C0A0 (unit=EAX, str=ECX)

#endif
