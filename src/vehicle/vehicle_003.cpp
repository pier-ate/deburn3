// Out-of-line copy of CCarEntity::GetPosition (config/tu_split.csv tu 370, 0x106600-0x106630).
//
// GetPosition is a header inline: vehicle_002 (0x106500, 0x106590) inlines it, and the copy here
// is called by 0x13FD0B and 0x17699D. A header inline's copy sits at the start of the first module
// that uses it, so this "TU" is probably the head of the module whose own code starts at 0x106630.
#include "core/defs.h"
#include "vehicle/carentity.h"

// FUNCTION: 0x00106600 ?GetPosition@CCarEntity@@
// this in ECX, return slot in EAX. The union copy of CVec4 gives four integer moves.
HEADER_INLINE(CVec4 CCarEntity::GetPosition() const)
