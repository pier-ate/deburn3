// A DSP effect instance driven through the RenderWare-audio-side DSP calls (provisional;
// src/audio/audio_019.cpp). Two live at manager+0xB8 and +0x12C (0x1526A0); the vehicle audio
// code at 0x159250/0x159304 updates them (manager = 0x411C20 + player offset).
// Parameters are 24-bit DSP fixed point: (int)(min(x, 1) * 8388607).
#ifndef AUDIO_DSPFILTER_H
#define AUDIO_DSPFILTER_H

// minss in inline asm: both operands go through stack slots, as at 0x152B00.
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

// cvttss2si in inline asm (esc83): the operand is a memory variable, so the product is stored and
// converted from its slot (`movss [x],xmm0; cvttss2si eax,[x]`, 0x152B00). Result left in EAX.
#if defined(_M_IX86) && _MSC_VER < 1400     // g6: other compilers take the cast (the same instruction)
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

struct CDspFilter
{
    int      m_mode;                    // +0x00 (1 = filter parameters are live)
    int      m_param[5];                // +0x04..+0x14 fixed-point parameters
    char     pad18[0x3C - 0x18];
    int      m_gainA;                   // +0x3C
    int      m_gainB;                   // +0x40
    char     pad44[0x50 - 0x44];
    unsigned m_sampleRate;              // +0x50 (48000)

    // 0x00152B00: a member that doesn't use `this` (no this set-up, ret 4). Inlined in most places.
    inline int ToFixed(float x);

    void SetGains(float a, float b);    // 0x00152B50 (this=ECX, a=XMM0, b on the stack)
    void SetParam(int id, float value); // 0x00152BE0 (this=ESI, id=EAX, value on the stack)
    void Commit();                      // 0x00152CC0 (this=ESI): pushes the parameters (0x20A1B0); added by W4F
};

// The game stores the product back to the argument's stack slot and converts from memory
// (`movss [x],xmm0; cvttss2si eax,[x]`): the conversion is inline asm too (TruncSS; esc83 MATCH
// 0x152B00, 0x152B50).
inline int CDspFilter::ToFixed(float x)
{
    return TruncSS(MinSS(x, 1.0f) * 8388607.0f);
}


// 0x0020A1B0 (RenderWare-side DSP, outside LTCG, cdecl): applies one parameter record to a DSP handle.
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
extern CRandom  g_rand47A078;           // 0x0047A078

#endif
