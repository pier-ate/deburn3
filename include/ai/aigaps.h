// Extra views used by src/ai/ai_003.cpp (AI behaviour gap/overtake checks). New header: the
// owner/racer fields below are not yet in ai/aibehaviour.h or game/racers.h (TODO(merge)).
// Names are placeholders.
#ifndef AI_AIGAPS_H
#define AI_AIGAPS_H

#include "ai/aibehaviour.h"
#include "ai/aicar.h"
#include "game/racers.h"

struct CAISegRec { char m_pad0[2]; unsigned char m_2; char m_pad3[7]; };      // 10 bytes
struct CAISegArray { char m_pad0[8]; CAISegRec *m_recs; };                    // +0x08
struct CAISegHolder { char m_pad0[4]; CAISegArray *m_array; };                // +0x04

// Racer fields reached through the behaviour's owner and target (a CRacer; CRacer+0x10D0 =
// progress, +0x1198 = progress.racer back pointer).
struct CAIRacerBack                     // what +0x1198 points at
{
    char  m_pad0000[0x10DC];
    float m_time;                       // +0x10DC
    char  m_pad10E0[0x1598 - 0x10E0];
    float m_1598;                       // +0x1598
};

struct CAIRacerView
{
    char          m_pad0000[0x1198];
    CAIRacerBack *m_1198;               // +0x1198
    char          m_pad119C[0x18C4 - 0x119C];
    CAISegHolder *m_18c4;               // +0x18C4
    unsigned short m_18c8;              // +0x18C8
    char          m_pad18CA[0x19BC - 0x18CA];
    signed char   m_slot;               // +0x19BC
    char          m_pad19BD[0x1BF1 - 0x19BD];
    char          m_1bf1;               // +0x1BF1 cleared when a behaviour ends
    char          m_pad1BF2[0x1C12 - 0x1BF2];
    bool          m_1c12;               // +0x1C12
    char          m_pad1C13[0x23E0 - 0x1C13];
    float         m_23e0;               // +0x23E0
    char          m_pad23E4[0x2431 - 0x23E4];
    bool          m_2431;               // +0x2431
    char          m_pad2432[0x2440 - 0x2432];
    CCarEntity   *m_car;                // +0x2440
    char          m_pad2444[0x2448 - 0x2444];
    float         m_2448;               // +0x2448
    char          m_pad244C[0x2450 - 0x244C];
    int           m_2450;               // +0x2450
};

// 0x1716D0 (ai_014; a in EAX, b in ECX, result XMM0): sibling of CarGapAhead (aicar.h).
float CarGapOther(const CCarEntity *a, const CCarEntity *b);

// ai_003 helpers (placeholder names). 0x16A310 this=EAX; 0x16A360 behaviour in EDX;
// 0x16A3E0 this=EAX; 0x169D70 and 0x16A620 this=ESI.
void AIBehaviour_End(CAIBehaviour *b);              // 0x16A310
bool __fastcall AIBehaviour_CanOvertake(int unused, CAIBehaviour *b);      // 0x16A360
bool AIBehaviour_SimilarProgress(CAIBehaviour *b);  // 0x16A3E0
bool AIBehaviour_Check169D70(CAIBehaviour *b);      // 0x169D70
bool AIBehaviour_Check16A620(CAIBehaviour *b);      // 0x16A620
bool AIBehaviour_AimAtTarget(CAIBehaviour *b);      // 0x16A4E0 (this=ESI)

#endif
