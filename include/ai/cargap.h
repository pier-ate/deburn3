// The gap between two cars.
#ifndef AI_CARGAP_H
#define AI_CARGAP_H

#include "vehicle/carentity.h"

// 0x1717B0 (ai/aigaps): how many metres b is ahead of a; a in EAX, b in ECX, result in XMM0. The gap sideways is CarGapOther (aigaps.h).
float CarGapAhead(const CRacer *a, const CRacer *b);

#endif
