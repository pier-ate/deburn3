// Stand-ins for the callees of 0x12A210 (CPartFx::Func_12A210), batch p363_phys.
#include "../../src/net/acosdeg.cpp"            // 0xFEFD0 ACosDeg (matching)
#include "common/conv.h"
#include "audio/trackaudio.h"

// 0x14EAC0 (this=ESI, pos=EDI, t on the stack, ret 4): the real body, as in src/audio/trackaudio.cpp.
void CTrackAudio::Func_14EAC0(const CVec4 *pos, float t)
{
    if (m_bank) {
        if (t > At<float>(0x598))
            Func_14D5F0(pos, t, 0);
        Func_14EB00(pos, t);
    }
}
