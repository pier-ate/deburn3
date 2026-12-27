// The filters that the sound chip's signal processor puts over the engine sounds (SDspFilterSlot, CDspFilter):
// creation, parameters in fixed point, and sending them to the processor.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/defs.h"
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/vec4.h"
#include "core/random.h"
#include "cg1/audioengine.h"

// The file's own constants, in the game's order.
const float krStreamFront  = 1.0f;                                      // the levels of a music stream (0x155720); no reader found in this file
const float krStreamRear   = 0.83f;
const float krStreamCentre = 0.0f;
const float krStreamSub    = 0.14f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants409(float r) { return r * krStreamFront + r * krStreamRear + r * krStreamCentre + r * krStreamSub; }

// RenderWare-side DSP calls with no header yet.
extern "C" void Rw20BC60(int handle, float value);     // 0x0020BC60
extern "C" void Rw20BC40(int handle, float value);     // 0x0020BC40
extern int g_dspJitterBase;                              // 0x003EC430
extern unsigned int g_dspJitterRange;                    // 0x003EC434


// Creates the effect (filter slot) `index` on the effects object: default parameters (everything
// at full scale but the drive), the parameter records pushed to the DSP, then the DSP voice and its
// reverb-style send. Returns the voice handle. Fields past +0x50 are reached through a local view
// (CDspFilter is padded to 0x54 in SDspFilterSlot). The pushed value must stay a local of its own, not a member of
// a struct with `p`.
// FUNCTION: 0x00152800 ?Create@SDspFilterSlot@@
int SDspFilterSlot::Create(int index, void *effects, int id, int idArg)
{
    struct SView {
        char     pad[0x4C];
        int      m_4c;                  // +0x4C 0x100
        unsigned m_sampleRate;          // +0x50 48000
        int      kind;                  // +0x54 the slot's index (1 or 2)
        unsigned count;                 // +0x58
        unsigned period;                // +0x5C
        int      handle;                // +0x60 the effects object
        int      voice;                 // +0x64
        int      m_68;                  // +0x68
        int      m_6c;                  // +0x6C
        int      m_70;                  // +0x70
    };
    SView *v = (SView *)this;
    int dsp = (int)effects;
    v->kind = index;
    v->handle = dsp;
    v->m_4c = 0x100;
    v->m_sampleRate = 48000;
    m_driveFixed = m_filter.ToFixed(0.125f);
    m_filter.m_gainA = m_filter.ToFixed(1.0f);
    m_filter.m_gainB = m_filter.ToFixed(1.0f);
    m_mix = 1.0f;
    m_mixFixed = m_filter.ToFixed(1.0f);
    for (int i = 0; i < 13; i++)
        m_filter.m_param[i] = m_filter.ToFixed(1.0f);
    int value;
    SDspParam p;
    p.data = &value;
    p.mode = v->kind;
    p.size = 4;
    value = (idArg + 0x60) << 5;
    p.id = 0x14;
    RwDspPushParam(v->handle, &p);
    value = (id + 0x60) << 5;
    p.id = 0x18;
    RwDspPushParam(v->handle, &p);
    value = m_filter.ToFixed(1.0f);
    p.id = 0x3C;
    RwDspPushParam(v->handle, &p);
    m_filter.Commit();
    int desc[5];
    desc[0] = 0x1420007;
    desc[1] = 0;
    desc[3] = 0;
    ((float *)desc)[4] = 0.5f;
    desc[2] = id;
    v->voice = Rw20B450(dsp, desc, 4, 0, 0);
    Rw20BC60(v->voice, 50.0f);
    Rw20BC40(v->voice, 10.0f);
    RwDspSetValueF(v->voice, 1.0f);
    v->m_68 = Rw1F6370(1, 1);
    v->m_70 = Rw1F63B0(v->m_68, 0, 0x15);
    v->m_6c = Rw1F5AA0(v->m_68);
    Rw20C2D0((void *)v->voice, v->m_6c);
    RwVoiceSetChannelLevel((void *)v->m_6c, v->m_70, 1.0f);
    v->period = g_dspJitterBase;
    v->count = 0;
    g_rand47A078.b = 0x2B9D6F8;
    g_rand47A078.a = 0xFD462907;
    return v->voice;
}

// FUNCTION: 0x00152b00 ?ToFixed@CDspFilter@@
HEADER_INLINE(int CDspFilter::ToFixed(float x))

// FUNCTION: 0x00152b50
// Must be `extern inline`: its caller 0x159240 depends on it.
extern inline __declspec(noinline) void CDspFilter::SetGains(float a, float b)
{
    m_gainA = ToFixed(a);
    m_gainB = ToFixed(b);
}

// FUNCTION: 0x00152be0
// Sets one parameter of the filter in fixed point; in mode 1 the ones derived from it (3 and 4) follow, so they and
// the ids up to 6 cannot be set by hand.
void CDspFilter::SetParam(int id, float value)
{
    if (m_mode == 1 && (id == 3 || id == 4 || id == 5 || id == 6))
        return;
    switch (m_mode) {
    case 1:
        switch (id) {
        case 0:
            m_param[0] = ToFixed(value * 0.125f);
            break;
        case 1:
            value = value / (float)m_sampleRate;
            m_param[1] = ToFixed(value);
            m_param[3] = ToFixed(value * 6.2831855f);
            break;
        case 2:
            m_param[2] = ToFixed(value);
            value = 1.0f / value;           // separate statement: one expression folds to 0.25/value
            m_param[4] = ToFixed(value * 0.25f);
            break;
        }
        break;
    }
}

static __forceinline void Push(int handle, SDspParam *p, int *slot, int id, int value)
{
    *slot = value;
    p->id = id;
    RwDspPushParam(handle, p);
}

// FUNCTION: 0x00152cc0
// Pushes the filter parameters to the DSP every m_5c-th call. Fields past +0x50 are
// reached through a local view (CDspFilter is padded to 0x54 in SDspFilterSlot).
// ONLY-MATCHING form: the volatile reads of two values and one handle, where the game loads the value first.
void CDspFilter::Commit()
{
    struct SView {
        char     pad[0x54];
        int      kind;
        unsigned count;
        unsigned period;
        int      handle;
    };
    SView *v = (SView *)this;
    if (m_mode != 1)
        return;
    if (v->kind != 1 && v->kind != 2)
        return;
    struct { int value; SDspParam p; } b;
    b.p.data = &b.value;
    b.p.mode = v->kind;
    b.p.size = 4;
    unsigned phase = v->count % v->period;
    if (phase == 0) {
        b.value = *(MATCH_VOLATILE int *)&m_param[4];   // MATCH_VOLATILE: see above
        b.p.id = 0x20;
        RwDspPushParam(v->handle, &b.p);
        b.value = m_gainA;
        b.p.id = 0x24;
        RwDspPushParam(v->handle, &b.p);
        b.value = m_gainB;
        b.p.id = 0x28;
        RwDspPushParam(v->handle, &b.p);
        b.value = *(MATCH_VOLATILE int *)&m_param[0];   // MATCH_VOLATILE: see above
        b.p.id = 0x2C;
        RwDspPushParam(*(MATCH_VOLATILE int *)&v->handle, &b.p);
        b.value = *(int *)((char *)this + 0x44);
        b.p.id = 0x34;
        RwDspPushParam(v->handle, &b.p);
        b.value = m_param[3];
        b.p.id = 0x1C;
        RwDspPushParam(v->handle, &b.p);
        v->period = g_dspJitterBase;
        v->period += g_rand47A078.Int() % g_dspJitterRange;
    }
    v->count++;
}

// ==== data this file owns (values and order from the XBE) ====
int g_dspJitterBase = 15;                                // 0x003EC430
unsigned int g_dspJitterRange = 10;                      // 0x003EC434
CRandom g_rand47A078;                                    // 0x0047A078
// ==== end of data ====
