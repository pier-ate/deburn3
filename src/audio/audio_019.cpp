// DSP effect parameters (provisional; config/tu_split.csv tu 414, 0x1526A0-0x152E00).
// Attempted: 0x152B00, 0x152B50, 0x152BE0. Not yet attempted: 0x1526A0 and 0x152800 (effect
// creation through the RW-side DSP calls 0x20A1B0, 0x20B450, 0x20BC40/60, 0x20BCB0, 0x1F5A10...),
// 0x152720 (positions via 0x20BC00) and 0x152CC0 (pushes the parameters with 0x20A1B0).
#include "core/defs.h"
#include "audio/dspfilter.h"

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
