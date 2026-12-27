// What the AI behaviour's checks on gaps and overtaking (src/ai/aibehaviour.cpp) read: views of game/racers.h's CRacer with
// fields that struct does not name.
#ifndef AI_AIGAPS_H
#define AI_AIGAPS_H

#include "ai/aibehaviour.h"
#include "ai/aicar.h"
#include "game/racers.h"

// A road segment, its track and its nodes (ai/airoad.h's CRoadSeg, CRoadTrack, CRoadNode).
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
    float m_lastHitTime;                       // +0x1598
};

// The racer itself.
struct CAIRacerView
{
    char          m_pad0000[0x10];
    CVec4         m_right;              // +0x10 the car's matrix
    CVec4         m_up;                 // +0x20
    CVec4         m_forward;            // +0x30
    CVec4         m_pos;                // +0x40
    char          m_pad0050[0x1198 - 0x50];
    CAIRacerBack *m_self;               // +0x1198
    char          m_pad119C[0x18A4 - 0x119C];
    float         m_gaps[6];            // +0x18A4 per racer slot (indexed by m_slot; ai/aibehaviour 0x169BD0)
    char          m_pad18BC[0x18C4 - 0x18BC];
    CAISegHolder *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char          m_pad18CA[0x18E0 - 0x18CA];
    CVec4         m_roadDir;            // +0x18E0 direction of the road
    char          m_pad18F0[0x18FA - 0x18F0];
    bool          m_crashing;               // +0x18FA
    char          m_pad18FB[0x1920 - 0x18FB];
    int           m_kind;               // +0x1920
    char          m_pad1924[0x19BC - 0x1924];
    signed char   m_slot;               // +0x19BC
    char          m_pad19BD[0x1BF1 - 0x19BD];
    char          m_kind4Allowed;               // +0x1BF1 cleared when a behaviour ends
    char          m_pad1BF2[0x1C12 - 0x1BF2];
    bool          m_driftCorner;               // +0x1C12
    char          m_pad1C13[0x23E0 - 0x1C13];
    float         m_aggression;               // +0x23E0
    char          m_pad23E4[0x2431 - 0x23E4];
    bool          m_catchupOver;               // +0x2431
    char          m_pad2432[0x2440 - 0x2432];
    CCarEntity   *m_car;                // +0x2440
    float         m_carWidth;               // +0x2444
    float         m_carLength;               // +0x2448
    char          m_pad244C[0x2450 - 0x244C];
    int           m_attackMode;               // +0x2450
    char          m_pad2454[0x27D8 - 0x2454];
    bool          m_aiControlled;               // +0x27D8
};

// 0x1716D0 (ai/aiavoidance; a in EAX, b in ECX, result XMM0): sibling of CarGapAhead (aicar.h).
float CarGapOther(const CCarEntity *a, const CCarEntity *b);

// ai/aibehaviour helpers. 0x16A310 this=EAX; 0x16A360 behaviour in EDX;
// 0x16A3E0 this=EAX; 0x169D70 and 0x16A620 this=ESI.
void AIBehaviour_End(CAIBehaviour *b);              // 0x16A310
bool __fastcall AIBehaviour_CanOvertake(int unused, CAIBehaviour *b);      // 0x16A360
bool AIBehaviour_SimilarProgress(CAIBehaviour *b);  // 0x16A3E0
bool IsLinedUp(CAIBehaviour *b);      // 0x169D70
bool CanMatchSpeed(CAIBehaviour *b);      // 0x16A620
bool AIBehaviour_AimAtTarget(CAIBehaviour *b);      // 0x16A4E0 (this=ESI)
bool AIBehaviour_PickTarget(CAIBehaviour *b);       // 0x169BD0 (this=EDI)
void AIBehaviour_Steer(CAIBehaviour *b);            // 0x169E80 (this=ESI)
bool AIBehaviour_StartPass(CAIBehaviour *b);        // 0x16A0A0 (this=ESI)

#endif
