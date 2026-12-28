// A filter effect on the console's sound DSP (src/audio/dspfilter.cpp). Two live at manager+0xB8 and +0x12C (0x1526A0); the
// vehicle audio code at 0x159250/0x159304 updates them (manager = 0x411C20 + player offset).
// Parameters are 24-bit DSP fixed point: (int)(min(x, 1) * 8388607).
#ifndef AUDIO_DSPFILTER_H
#define AUDIO_DSPFILTER_H

// The smaller of two floats. Must stay inline assembly: both operands go through the stack, as at 0x152B00.
inline float MinSS(float a, float b)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm minss xmm0, b
    __asm movss r, xmm0
    return r;
#else
    return a < b ? a : b;
#endif
}

// Float to int, cutting off the fraction. Must stay inline assembly that converts from memory (0x152B00). Result left in EAX.
#if defined(_M_IX86) && _MSC_VER < 1400     // other compilers take the cast (the same instruction)
#pragma warning(push)
#pragma warning(disable : 4035)
inline int TruncSS(float f)
{
    __asm cvttss2si eax, f
}
#pragma warning(pop)
#else
inline int TruncSS(float f) { return (int)f; }
#endif

// The filter with the parameters it hands to the DSP.
struct CDspFilter
{
    enum { LIVE = 1 };                  // m_mode: the parameters can be changed and are sent; the only one in use
    enum { FREQUENCY = 1, Q = 2, ANGLE = 3, DAMPING = 4 };  // the parameters: ANGLE and DAMPING follow the first two

    int      m_mode;                    // +0x00
    int      m_param[13];               // +0x04 fixed-point parameters; only the first five are sent
    float    m_mix;                     // +0x38 how much of the filter is heard (UpdateEngineDsp)
    int      m_gainA;                   // +0x3C
    int      m_gainB;                   // +0x40
    int      m_driveFixed;              // +0x44
    int      m_mixFixed;                // +0x48 m_mix in fixed point
    int      m_4C;                      // +0x4C 0x100, no reader found
    unsigned m_sampleRate;              // +0x50 (48000)

    // 0x00152B00 (ret 4). Must stay an inline member, although it does not use `this`.
    inline int ToFixed(float x);

    void SetGains(float a, float b);    // 0x00152B50 (this=ECX, a=XMM0, b on the stack)
    void SetParam(int id, float value); // 0x00152BE0 (this=ESI, id=EAX, value on the stack)
    void Commit();                      // 0x00152CC0 (this=ESI): pushes the parameters (0x20A1B0)
};

inline int CDspFilter::ToFixed(float x)
{
    return TruncSS(MinSS(x, 1.0f) * 8388607.0f);
}


// 0x0020A1B0 (RenderWare Audio, cdecl): applies one parameter record to a DSP handle.
struct SDspParam
{
    int   mode;                         // 1 or 2 (CDspFilter +0x54)
    int   id;                           // parameter id (0x1C, 0x20, ...)
    void *data;                         // points at the value
    int   size;                         // 4
};
void RwDspPushParam(int handle, SDspParam *param);

struct CRandom;
extern int      g_dspJitterBase;        // 0x003EC430 (0xF)
extern unsigned g_dspJitterRange;       // 0x003EC434 (0xA)
extern CRandom  g_dspJitterRandom;           // 0x0047A078

#endif
