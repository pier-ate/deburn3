// The AI behaviour's checks on gaps, attacking and overtaking (src/ai/aibehaviour.cpp).
#ifndef AI_AIGAPS_H
#define AI_AIGAPS_H

#include "ai/aibehaviour.h"
#include "ai/cargap.h"
#include "game/racers.h"

// 0x1716D0 (ai/b3aicar; a in EAX, b in ECX, result XMM0): how far the two are apart sideways, as a sees it; CarGapAhead (cargap.h)
// is the distance along the road.
float CarGapOther(const CRacer *a, const CRacer *b);

// ai/aibehaviour helpers. 0x16A310 this=EAX; 0x16A360 behaviour in EDX;
// 0x16A3E0 this=EAX; 0x169D70 and 0x16A620 this=ESI.
void AIBehaviour_End(CAIBehaviour *b);              // 0x16A310
bool __fastcall AIBehaviour_CanAimAtTarget(int unused, CAIBehaviour *b);      // 0x16A360
bool AIBehaviour_SimilarProgress(CAIBehaviour *b);  // 0x16A3E0
bool IsLinedUp(CAIBehaviour *b);      // 0x169D70
bool CanMatchSpeed(CAIBehaviour *b);      // 0x16A620
bool AIBehaviour_AimAtTarget(CAIBehaviour *b);      // 0x16A4E0 (this=ESI)
bool AIBehaviour_PickTarget(CAIBehaviour *b);       // 0x169BD0 (this=EDI)
void AIBehaviour_Steer(CAIBehaviour *b);            // 0x169E80 (this=ESI)
bool AIBehaviour_StartPass(CAIBehaviour *b);        // 0x16A0A0 (this=ESI)

#endif
