// Non-LTCG stand-in for RwDspPushParam 0x20A1B0 (RenderWare DSP, cdecl, not /GL).
#include "audio/dspfilter.h"
static void (*volatile g_rwdspFp)();
const void *volatile g_rwdspPtr;
volatile int g_rwdspSink;
void RwDspPushParam(int handle, SDspParam *param)
{
    g_rwdspSink = handle;
    g_rwdspPtr = param;
    g_rwdspPtr = param->data;
    g_rwdspFp();
}
