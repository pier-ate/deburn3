// Stand-in for CTrackAudio::Func_1516C0 (0x1516C0: this and pos on the stack, ret 8), the callee at the end of
// SFxCarRows::Func18A170 (0x18A170). Not defined in the world/vehiclefire TU.
#include "core/vec4.h"
#include "core/conv.h"
#include "audio/trackaudio.h"

static void (*volatile g_audioFp)();
static volatile int g_audioSink;

void CTrackAudio::Func_1516C0(const CVec4 *pos)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    g_audioSink = (int)pos;
    g_audioFp();
}
