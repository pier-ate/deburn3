// The gap between two cars.
#ifndef AI_AICAR_H
#define AI_AICAR_H

#include "vehicle/carentity.h"

// 0x1716D0 (ai/aiavoidance) and 0x1717B0 (ai/aigaps): a in EAX, b in ECX, result in XMM0.
float CarGapAhead(const CRacer *a, const CRacer *b);

#endif
