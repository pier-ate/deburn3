// DSP effect parameters (provisional; config/tu_split.csv tu 414, 0x1526A0-0x152E00).
// Attempted: 0x152B00, 0x152B50, 0x152BE0. Not yet attempted: 0x1526A0 and 0x152800 (effect
// creation through the RW-side DSP calls 0x20A1B0, 0x20B450, 0x20BC40/60, 0x20BCB0, 0x1F5A10...),
// 0x152720 (positions via 0x20BC00) and 0x152CC0 (pushes the parameters with 0x20A1B0).
#include "core/defs.h"
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/vec4.h"
#include "core/random.h"
#include "cg1/audioengine.h"

// FUNCTION: 0x001526a0
void CEngineDsp::Init(void *effects)
{
    *(void **)((char *)this + 0x1A0) = effects;
    g_soundEngineTable2[0] = 0xE;
    g_soundEngineTable2[1] = m_filters[0].Create(1, effects, 0x11, 0x11);
    g_soundEngineTable2[2] = 0xF;
    g_soundEngineTable2[3] = m_filters[1].Create(2, effects, 0x12, 0x12);
    *(int *)&m_filters[0] = 0;
    *(int *)&m_filters[1] = 0;
    *(char *)this = 0;
}

// RenderWare-side DSP calls with no header yet (cdecl, outside LTCG).
extern "C" void Rw20BC60(int handle, float value);     // 0x0020BC60
extern "C" void Rw20BC40(int handle, float value);     // 0x0020BC40

// esc469: built in every configuration (was B3_MVP || B3_FINAL_DRAFTS: "a real body moves `effects` from EBX
// to the stack and so changes CEngineDsp::Init 0x1526A0"; re-checked: Init and the TU's other MATCHes stay MATCH).
// Creates the effect (filter slot) `index` on the effects object: default parameters (everything
// at full scale but the drive), the parameter records pushed to the DSP, then the DSP voice and its
// reverb-style send. Returns the voice handle. Fields past +0x50 are reached through a local view
// (CDspFilter is padded to 0x54 in SDspFilterSlot).
// esc669 (67 -> MATCH): the pushed value is an int local of its own, not a member of one struct with the
// SDspParam record: the game keeps it at esp+4, below the ToFixed temporaries, and the record at esp+0x18
// (`struct { int value; SDspParam p; } b` put both above the temporaries: 48 stack-slot rows; the same struct
// or the two locals inside a block: 78 / 85; the declaration order and place of value/p change nothing).
// p.data is stored before p.mode and desc[2] last (the game's store order). The harness also needed distinct
// sinks for the Rw20BC60/Rw20BC40 stand-ins (ICF folded them with RwDspSetValueF).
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
// esc83: the conversion is TruncSS (inline-asm cvttss2si on a memory operand, include/audio/dspfilter.h).
HEADER_INLINE(int CDspFilter::ToFixed(float x))

// FUNCTION: 0x00152b50
// f8b: `extern inline` (a COMDAT, esc514/esc516): its caller 0x159240 moves `settings` out of ECX to EDI as if
// this call clobbered every scratch register, although the body never writes EDX.
extern inline __declspec(noinline) void CDspFilter::SetGains(float a, float b)
{
    m_gainA = ToFixed(a);
    m_gainB = ToFixed(b);
}

// FUNCTION: 0x00152be0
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

// FUNCTION: 0x00152720
// Moves the position of both filter handles of this player to the slot car's position.
void CEngineDsp::Func_152720()
{
    char *self = (char *)this;
    struct SCarMatrix { char pad[0x30]; CVec4 trans; };
    struct SCar { char pad[0x204]; SCarMatrix *matrix; };
    SCar *car = (SCar *)g_slotCars[*(int *)(self + 0x1A4)].car;
    CVec4 pos = car->matrix->trans;
    // g17: each 3-float copy lives in its own block. RwDspSetPosition is RenderWare code, so the copies escape,
    // and the game still gives both one slot (frame 0x20): only a scope end allows that. At function scope the
    // whole-program link kept two slots (frame 0x30, 21); the harness stand-in keeps no pointer and hid it.
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(*(int *)(self + 0x11C), &p);
    }
    RwDspSetValue(*(int *)(self + 0x11C), *(int *)(self + 0xF0));
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(*(int *)(self + 0x190), &p);
    }
    RwDspSetValue(*(int *)(self + 0x190), *(int *)(self + 0x164));
}

static __forceinline void Push(int handle, SDspParam *p, int *slot, int id, int value)
{
    *slot = value;
    p->id = id;
    RwDspPushParam(handle, p);
}

// FUNCTION: 0x00152cc0 (MATCH l1a 4 -> 0: in the pushes of 0x20 and 0x2C the game loads the value before the handle, in the other
// four the handle first. MATCH_VOLATILE reads of both values, and of the handle in 0x2C, are the only form found in about 2,800
// (push helpers by value / reference, getters, value and handle locals, id first, groups of three); the two values alone fix 0x20 only.
// h4h 63 -> 4: the remainder in an `unsigned` local before the test, and the param block set up in the order data, mode, size with the
// kind re-read from the member.)
// Pushes the filter parameters to the DSP every m_5c-th call (this=ESI). Fields past +0x50 are
// reached through a local view (CDspFilter is padded to 0x54 in SDspFilterSlot).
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
        b.value = *(MATCH_VOLATILE int *)&m_param[4];   // MATCH_VOLATILE: value read before the handle, see above
        b.p.id = 0x20;
        RwDspPushParam(v->handle, &b.p);
        b.value = m_gainA;
        b.p.id = 0x24;
        RwDspPushParam(v->handle, &b.p);
        b.value = m_gainB;
        b.p.id = 0x28;
        RwDspPushParam(v->handle, &b.p);
        b.value = *(MATCH_VOLATILE int *)&m_param[0];   // MATCH_VOLATILE: value, then handle, as in the game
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_dspJitterBase = 15;                                // 0x003EC430
int g_soundEngineTable2[5];                              // 0x0047A064
CRandom g_rand47A078;                                    // 0x0047A078
// ==== end of data ====
