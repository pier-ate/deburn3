// Stand-ins for CB3Score::Prepare 0x192EA0 (src/score/score.cpp, p497_mix): the key-frame callees and CBoostBar::Reset.
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "camera/cameratuning.h"
#include "score/boostbar.h"
#include "world/worldenv.h"

static volatile int g_sinkKeys, g_sinkKeys2;
static void (*volatile g_fpKeys)();

int g_pickupState[10];                  // 0x0073A164

// 0x174cf0: four stack args, caller-pop.
void KeyFind(CKeyHandle **out, unsigned short *idx, unsigned char *flag, CKeyCtx *ctx)
{
    CONV_STACK(out); CONV_STACK(idx); CONV_STACK(flag); CONV_STACK(ctx);   // esc356: game all four on the stack
    *out = (CKeyHandle *)ctx;
    *idx = (unsigned short)(int)flag;
    g_sinkKeys = (int)ctx;
    g_fpKeys();
}

// 0x175570: ECX unused, id in EDX, idx and ctx on the stack, ret 8 (a plain __fastcall: pinned).
CKeyHandle * __fastcall KeyLookup(unsigned short idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    *idx = (unsigned short)id;
    g_sinkKeys = (int)ctx;
    g_fpKeys();
    return (CKeyHandle *)ctx;
}
PIN_FUNC(KeyLookup);

// 0x173790: this=ECX, idx=EAX, ctx pushed (ret 4); 8-aligned EBP frame.
float CKeyHandle::Score(unsigned short idx, CKeyCtx *ctx)
{
    CONV_STACK(ctx);
    ALIGN_NEED();
    g_sinkKeys = idx + (int)this;
    g_fpKeys();
    return 1.0f;
}

// 0x17A3C0: this=ESI.
bool CBoostBar::Reset()
{
    g_sinkKeys2 = (int)this;
    g_fpKeys();
    g_sinkKeys2 += *(int *)this;
    g_fpKeys();
    return ((int *)this)[1] != 0;
}
