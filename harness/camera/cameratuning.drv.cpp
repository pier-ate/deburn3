// Harness driver for src/camera/cameratuning.cpp.
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_sink, g_sink2, g_sink3;
volatile float g_fsink;

int g_replayCameraBase;                 // 0x0047A134
int g_pickupState[10];                  // 0x0073A164
CRacerSlotRec g_slotCars[8];            // 0x0064B380

void C_vt_003A975C::V00() { g_sink = m_racer; }
void C_vt_003A975C::V01() { g_sink = m_slot; }
void C_vt_003A975C::V03() { g_sink = m_carId; }
void C_vt_003A975C::V04() { g_sink = 4; }
C_vt_003A975C g_shot;

void InitSlot(CReplaySlot *s) { g_sink = (int)s; g_fp(); }
void ClearSlot(CReplaySlot *s) { g_sink = (int)s; g_fp(); }

void PlaceAt(CCamPath *p, const CVec4 *pos, int a, int b) { g_fp(); g_fsink = pos->x; g_sink = a + b + (int)p; }
void Emit(CCamCtl *ctl, const CVec4 *pos, CShotSubject *s)
{
    CONV_STACK(pos);
    CONV_STACK(s);
    g_sink = *(int *)ctl;
    g_fp();
    g_fsink = pos->x;
    g_sink = (int)s;
    g_sink2 = *(int *)ctl;
}

CKeyHandle * __fastcall KeyLookup(unsigned idxHint, unsigned id, unsigned *idx, CKeyCtx *ctx)
{
    *idx = id;
    g_sink = (int)ctx;
    g_fp();
    return (CKeyHandle *)ctx;
}
float CKeyHandle::Score(unsigned short idx, CKeyCtx *ctx)
{
    CONV_STACK(ctx);
    g_sink = idx + (int)this;
    g_fp();
    return 1.0f;
}
void KeyApply(CKeyHandle *h, unsigned arg, CKeyCtx *ctx, unsigned idx, float f)
{
    g_fsink = f;
    g_sink = (int)h + idx + (int)ctx + arg;
    g_fp();
}

PIN_FUNC(ShotAllowed);

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003A975C *v, CShotParams *sp, unsigned __int64 id,
                                                   CCamPath *path, CCamCtl *ctl, CShotSubject *sub,
                                                   CKeyObj *ko, CKeyCtx *kc, CKey *keys,
                                                   CKeyIndex *ki, float t, int n)
{
    v->Prepare(sp);
    g_sink = (int)AcquireSlot(id);
    ReleaseSlot(id);
    Place(path, n, t, n + 1);
    ctl->Select(sub);
    g_sink = KeyUpdate(ko, n, kc);
    CVec4 c = BlendKeys((unsigned short)n, ki, 1, t);
    g_fsink = c.x;
    CVec4 d = keys->Tangent(0);
    g_fsink = d.x;
}
