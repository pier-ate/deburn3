// The two sound filters of the player's engine sounds (CEngineDsp): creation, and their position in the world. Then the filter itself, which
// the sound chip's signal processor puts over a sound (SDspFilterSlot, CDspFilter): its parameters in fixed point, and sending them.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/defs.h"
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/vec4.h"
#include "core/random.h"
#include "cg1/audioengine.h"

// The file's own constants, in the game's order.
const float krDspGain  = 1.0f;                                          // no reader found
const float krDspLevel = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants408(float r) { return r * krDspGain + r * krDspLevel + r * krTwoPi; }

// RenderWare-side DSP calls with no header yet.
extern "C" void RwaVoiceSetMaxDistance(int handle, float value);     // 0x0020BC60
extern "C" void RwaVoiceSetMinDistance(int handle, float value);     // 0x0020BC40
extern int g_dspJitterBase;                              // 0x003EC430
extern unsigned int g_dspJitterRange;                    // 0x003EC434

// Makes the two filters. g_soundFilterOutputs gets two pairs: the output of RenderWare Audio that leads into a filter (0xE, 0xF),
// and the filter's voice. 0x11 and 0x12 are the mix bins that a filter reads and writes. Nothing here writes the fifth entry.
// FUNCTION: 0x001526a0
void CEngineDsp::Init(void *effects)
{
    m_effects = effects;
    g_soundFilterOutputs[0] = 0xE;
    g_soundFilterOutputs[1] = m_filters[0].Create(1, effects, 0x11, 0x11);
    g_soundFilterOutputs[2] = 0xF;
    g_soundFilterOutputs[3] = m_filters[1].Create(2, effects, 0x12, 0x12);
    m_filters[0].m_filter.m_mode = 0;
    m_filters[1].m_filter.m_mode = 0;
    m_active = false;
}

// FUNCTION: 0x00152720
// Moves the voices of both filters to the slot car's position and sets how much of the filter is heard.
void CEngineDsp::Update()
{
    struct SCarMatrix { char pad[0x30]; CVec4 trans; };
    struct SCar { char pad[0x204]; SCarMatrix *matrix; };
    SCar *car = (SCar *)g_slotCars[m_carSlot].car;
    CVec4 pos = car->matrix->trans;
    // Each copy of the position must live in a block of its own, so that both share one place on the stack.
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(m_filters[0].m_voice, &p);
    }
    // The value is a float, although RwDspSetValue is declared with an int.
    RwDspSetValue(m_filters[0].m_voice, *(int *)&m_filters[0].m_filter.m_mix);
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(m_filters[1].m_voice, &p);
    }
    RwDspSetValue(m_filters[1].m_voice, *(int *)&m_filters[1].m_filter.m_mix);
}

// Sets up the filter, the effect `index` of the DSP's program: every value at full scale but the drive. It tells the DSP three
// things: from which mix bin the filter reads (`inputBin`) and to which it writes (`outputBin`), both as addresses in the DSP's memory, where
// the bin n has its 32 samples at (n + 0x60) * 32; and the value at 0x3C, probably the mix, 1. Commit sends nothing yet, as m_mode is
// 0 until CVehicleSoundBank::Start. Then it creates the voice through which the bin `outputBin` is heard. Its one mix level goes to output
// 0x15 of RenderWare Audio, the mix bin 24, which CSoundMgr::LoadEffects names for the low frequencies. Returns the voice.
// The pushed value must stay a local of its own, not a member of a struct with `p`.
// FUNCTION: 0x00152800 ?Create@SDspFilterSlot@@
int SDspFilterSlot::Create(int index, void *effects, int outputBin, int inputBin)
{
    int dsp = (int)effects;
    m_index = index;
    m_effects = dsp;
    m_filter.m_4C = 0x100;
    m_filter.m_sampleRate = 48000;
    m_filter.m_driveFixed = m_filter.ToFixed(0.125f);
    m_filter.m_gainA = m_filter.ToFixed(1.0f);
    m_filter.m_gainB = m_filter.ToFixed(1.0f);
    m_filter.m_mix = 1.0f;
    m_filter.m_mixFixed = m_filter.ToFixed(1.0f);
    for (int i = 0; i < 13; i++)
        m_filter.m_param[i] = m_filter.ToFixed(1.0f);
    int value;
    SDspParam p;
    p.data = &value;
    p.effect = m_index;
    p.size = 4;
    value = (inputBin + 0x60) << 5;
    p.offset = 0x14;
    RwDspPushParam(m_effects, &p);
    value = (outputBin + 0x60) << 5;
    p.offset = 0x18;
    RwDspPushParam(m_effects, &p);
    value = m_filter.ToFixed(1.0f);
    p.offset = 0x3C;
    RwDspPushParam(m_effects, &p);
    m_filter.Commit();
    int desc[5];                        // RwaVoiceParams (renderware/audio/rwavoice.h): flags, output voice, input bin, mix bins, headroom
    desc[0] = 0x1420007;
    desc[1] = 0;
    desc[3] = 0;
    ((float *)desc)[4] = 0.5f;
    desc[2] = outputBin;
    m_voice = RwaVoiceCreate(dsp, desc, 4, 0, 0);
    RwaVoiceSetMaxDistance(m_voice, 50.0f);
    RwaVoiceSetMinDistance(m_voice, 10.0f);
    RwDspSetValueF(m_voice, 1.0f);
    m_mixer = RwaMixDescCreate(1, 1);
    m_channel = RwaMixDescAddEntry(m_mixer, 0, 0x15);
    m_levels = RwaMixLevelsCreate(m_mixer);
    RwaVoiceSetMixLevels((void *)m_voice, m_levels);
    RwMixLevelsSet((void *)m_levels, m_channel, 1.0f);
    m_period = g_dspJitterBase;
    m_count = 0;
    g_dspJitterRandom.b = 0x2B9D6F8;
    g_dspJitterRandom.a = 0xFD462907;
    return m_voice;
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
// Sets one parameter of the filter in fixed point. The ones derived from it (ANGLE, DAMPING) follow, so they and the ids up
// to 6 cannot be set by hand.
void CDspFilter::SetParam(int id, float value)
{
    if (m_mode == LIVE && (id == ANGLE || id == DAMPING || id == 5 || id == 6))
        return;
    switch (m_mode) {
    case LIVE:
        switch (id) {
        case 0:
            m_param[0] = ToFixed(value * 0.125f);
            break;
        case FREQUENCY:
            value = value / (float)m_sampleRate;
            m_param[FREQUENCY] = ToFixed(value);
            m_param[ANGLE] = ToFixed(value * 6.2831855f);
            break;
        case Q:
            m_param[Q] = ToFixed(value);
            value = 1.0f / value;           // separate statement: one expression folds to 0.25/value
            m_param[DAMPING] = ToFixed(value * 0.25f);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00152cc0
// Sends the filter's values to the DSP, not in every call but after 15 to 24 of them, a new random number each time. The filter is
// the first member of a SDspFilterSlot. 0x1C to 0x34 are offsets in the effect's memory (SDspParam).
// ONLY-MATCHING form: the volatile reads of two values and one handle, where the game loads the value first.
void CDspFilter::Commit()
{
    SDspFilterSlot *v = (SDspFilterSlot *)this;
    if (m_mode != LIVE)
        return;
    if (v->m_index != 1 && v->m_index != 2)
        return;
    struct { int value; SDspParam p; } b;
    b.p.data = &b.value;
    b.p.effect = v->m_index;
    b.p.size = 4;
    unsigned sinceSend = v->m_count % v->m_period;      // calls since the last one that sent
    if (sinceSend == 0) {
        b.value = *(MATCH_VOLATILE int *)&m_param[4];   // MATCH_VOLATILE: see above
        b.p.offset = 0x20;
        RwDspPushParam(v->m_effects, &b.p);
        b.value = m_gainA;
        b.p.offset = 0x24;
        RwDspPushParam(v->m_effects, &b.p);
        b.value = m_gainB;
        b.p.offset = 0x28;
        RwDspPushParam(v->m_effects, &b.p);
        b.value = *(MATCH_VOLATILE int *)&m_param[0];   // MATCH_VOLATILE: see above
        b.p.offset = 0x2C;
        RwDspPushParam(*(MATCH_VOLATILE int *)&v->m_effects, &b.p);
        b.value = m_driveFixed;
        b.p.offset = 0x34;
        RwDspPushParam(v->m_effects, &b.p);
        b.value = m_param[3];
        b.p.offset = 0x1C;
        RwDspPushParam(v->m_effects, &b.p);
        v->m_period = g_dspJitterBase;
        v->m_period += g_dspJitterRandom.Int() % g_dspJitterRange;
    }
    v->m_count++;
}

int g_soundFilterOutputs[5];                              // 0x0047A064
// ==== data this file owns (values and order from the XBE) ====
int g_dspJitterBase = 15;                                // 0x003EC430
unsigned int g_dspJitterRange = 10;                      // 0x003EC434
CRandom g_dspJitterRandom;                                    // 0x0047A078
// ==== end of data ====
