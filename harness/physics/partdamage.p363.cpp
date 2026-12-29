// Stand-ins for the callees of 0x12A210 (SCarPartFx::SolvePairBend), batch p363_phys.
#include "../../src/net/acosdeg.cpp"            // 0xFEFD0 ACosDeg (matching)
#include "common/conv.h"
#include "audio/trackaudio.h"

// 0x14EAC0 (this=ESI, pos=EDI, t on the stack, ret 4): the real body, as in src/audio/trackaudio.cpp.
void CTrackAudio::PlayBodyDeform(const CVec4 *pos, float t)
{
    if (m_bank) {
        if (t > m_glassFrontMin)
            PlayGlassFront(pos, t, 0);
        PlayLargePartDeform(pos, t);
    }
}
