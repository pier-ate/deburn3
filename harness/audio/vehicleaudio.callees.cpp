// Stand-ins for the callees of CVehicleAudio::UpdateEngine (0x136610) and UpdateLayerGroup (0x13DE10).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/soundparams.h"
#include "audio/trackaudio.h"
#include "cg1/audioengine.h"

static void (*volatile g_vaFp)();
volatile int g_vaSink;

CTrackAudio g_trackAudio;
void *volatile harness_escape_trackaudio = &g_trackAudio;

// 0x1512C0: this on the stack, ret 4; reads only its argument.
void CTrackAudio::Func_1512C0()
{
    CONV_STACK_THIS();
    g_vaSink = (int)this;
    g_vaFp();
}

// 0x1CC910: voice and params on the stack, ret 8.
void __stdcall StartVoice(CVoice *voice, const CSoundParams *params)
{
    CONV_STACK(voice);
    CONV_STACK(params);
    g_vaSink = (int)voice + (int)params;
    g_vaFp();
}
