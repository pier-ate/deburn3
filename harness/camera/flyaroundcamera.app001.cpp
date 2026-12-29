// CQuatPos::ToMatrix (0x13E50) of app/mathcopies (core/matrix.h).
// esc515: in the game it calls the COMDAT copy of CQuat::ToMatrix (0x13D10), which LTCG treats as opaque, so its
// callers reload memory after the call (Retarget 0x15BEF0 re-reads m_68 after storing it). The real body here let
// LTCG see that it writes only the return slot, and Retarget forwarded the stored slot across the call. The quat
// product as a noinline helper with an asm marker restores the opaque call (esc517: now the shared header).
#include "common/quatpos_opaque.h"
