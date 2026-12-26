// The per-player flow's 5-slot blend objects (interface I04, 0x20 bytes; CPlayerFlow+0x500 and
// +0x520 hold C_vt_003AA118 ones). Placeholder names.
#ifndef CAMERA_FLOWBLEND_H
#define CAMERA_FLOWBLEND_H
#include "core/matrix.h"

// The CPlayerFlow fields these objects touch (race/playerflow.h pads them).
// MERGE ITEM: m_250, m_2DC and m_C44 belong in CPlayerFlow.
class CFlowSink
{
public:
    virtual void V00();
    virtual void V01();
    virtual void Notify(void *what);    // slot 2
};
struct SFlowView
{
    char             pad000[0x250];
    char             m_250[0x2DC - 0x250];
    CFlowSink       *m_2DC;             // +0x2DC
    char             pad2E0[0xC20 - 0x2E0];
    unsigned __int64 m_flags;           // +0xC20
    char             padC28[0xC44 - 0xC28];
    bool             m_C44;             // +0xC44
};

class CFlowBlend
{
public:
    virtual void Reset() = 0;           // slot 0
    virtual void V01() {}               // slot 1 (NullFunction 0x20CD0)
    virtual bool Begin(float t) = 0;    // slot 2
    virtual void V03(float) {}          // slot 3 (0x249B0)
    virtual void Update(struct CFlowPoseObj *obj, float dt) = 0;    // slot 4

    bool       m_04;                    // +0x04
    SFlowView *m_owner;                 // +0x08
    float      m_0C;                    // +0x0C
    float      m_from;                  // +0x10
    float      m_to;                    // +0x14
    int        m_mode;                  // +0x18
    int        m_1C;                    // +0x1C
};

// C_vt_003AA118 (0x15B670-0x15BD10).
class C_vt_003AA118 : public CFlowBlend
{
public:
    virtual void Reset();               // 0x15B670
    virtual bool Begin(float t);        // 0x15B6D0
    virtual void Update(struct CFlowPoseObj *obj, float dt);// 0x15B750

    void Start(int mode, int a);        // 0x15B690 (this=EAX, mode=ECX, a=EDX)
};

// A decaying sine wave (six floats; static instances at 0x003F7140, 0x003F7158 and 0x004A1DDC).
struct CBlendWave
{
    float m_start;                      // +0x00 time it starts
    float m_duration;                   // +0x04 decay time (0: no decay)
    float m_amplitude;                  // +0x08
    float m_freq;                       // +0x0C half-cycles per second
    float m_freq2;                      // +0x10 modulating frequency (0: none)
    float m_decayPower;                 // +0x14
};

// The object C_vt_003AA118::Update turns (placeholder): a float at +0x10 and a pose at +0x20.
struct CFlowPoseObj
{
    char     pad00[0x10];
    float    m_10;                      // +0x10 (advanced by the blend)
    char     pad14[0x20 - 0x14];
    CQuatPos m_pose;                    // +0x20
};

// Wave tables Update reads (stride 0x18): 0x003F7140 holds eight, 0x004A1DDC three.
extern CBlendWave g_blendWaves[8];      // 0x003F7140
extern CBlendWave g_blendWavesB[3];     // 0x004A1DDC

// 0x0015BC50 (wave=ESI, t on the stack, caller-pop, returns XMM0).
float BlendWaveValue(const CBlendWave *wave, float t);

extern float g_blendFrom0;              // 0x003F7200
extern float g_blendFrom1;              // 0x003F7174
extern float g_blendFrom3;              // 0x003F71D4

#endif
