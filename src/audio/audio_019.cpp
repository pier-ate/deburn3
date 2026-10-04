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

// FUNCTION: 0x00152b00 ?ToFixed@CDspFilter@@ (NONMATCHING: product converted from XMM0, not from its stack slot)
HEADER_INLINE(int CDspFilter::ToFixed(float x))

// FUNCTION: 0x00152b50 (NONMATCHING: inlined ToFixed, same difference)
void CDspFilter::SetGains(float a, float b)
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
    CVec3f p0;
    p0.x = pos.x;
    p0.y = pos.y;
    p0.z = pos.z;
    RwDspSetPosition(*(int *)(self + 0x11C), &p0);
    RwDspSetValue(*(int *)(self + 0x11C), *(int *)(self + 0xF0));
    CVec3f p1;
    p1.x = pos.x;
    p1.y = pos.y;
    p1.z = pos.z;
    RwDspSetPosition(*(int *)(self + 0x190), &p1);
    RwDspSetValue(*(int *)(self + 0x190), *(int *)(self + 0x164));
}
