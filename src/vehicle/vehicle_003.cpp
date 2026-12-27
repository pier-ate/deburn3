// The copy of CCarEntity::GetPosition (0x106600) that is called instead of expanded, at 0x13FD0B and 0x17699D. The function
// is defined in the header; vehicle_002.cpp (0x106500, 0x106590) expands it. Probably the start of the original's file
// whose own code begins at 0x106630.
#include "core/defs.h"
#include "vehicle/carentity.h"

// FUNCTION: 0x00106600 ?GetPosition@CCarEntity@@
HEADER_INLINE(CVec4 CCarEntity::GetPosition() const)
