// The shaking of a player's camera: objects that turn and shift the pose of the current camera (0x20 bytes;
// CB3PlayerCameraManager+0x500 and +0x520 hold CB3BehaviourEffect ones). Their virtual functions are those of a camera.
#ifndef CAMERA_FLOWBLEND_H
#define CAMERA_FLOWBLEND_H
#include "core/matrix.h"

struct CB3PlayerCameraManager;           // race/playerflow.h

enum ECameraShake                       // CFlowBlend::m_mode: which waves it adds up
{
    SHAKE_CRASHBREAKER = 0,             // the player blows his wreck up
    SHAKE_PICTURE      = 1,             // a picture of a signature takedown is taken
    SHAKE_TREMBLE      = 2,             // a fine, fast tremble without an end; set at the start, nothing starts it
    SHAKE_BOOST        = 3              // the boost comes on
};
enum { SHAKECLOCK_GAME = 0, SHAKECLOCK_REAL = 1 };      // CFlowBlend::m_clockKind: with or without the slow motion

// What the camera manager calls: Begin starts a shake, and Update adds it to the pose after the current camera has worked it out.
// To the manager it is one more sub-state (CFlowState, race/playerflow.h): Begin and Release are Enter and Leave there. What Begin
// gets is not a time but the address of the pose; it does not use it.
class CFlowBlend
{
public:
    virtual void Reset() = 0;           // slot 0
    virtual void Destruct() {}               // slot 1 (NullFunction 0x20CD0)
    virtual bool Begin(float t) = 0;    // slot 2
    virtual void Release(float) {}          // slot 3 (0x249B0)
    virtual void Update(struct CFlowPoseObj *obj, float dt) = 0;    // slot 4

    bool       m_posed;                    // +0x04 CFlowState::m_posed; no reader found
    CB3PlayerCameraManager *m_owner;    // +0x08
    float      m_time;                    // +0x0C
    float      m_duration;                  // +0x10 how long it lasts, seconds
    float      m_strength;                    // +0x14 its strength, 0 to 1
    int        m_mode;                  // +0x18 ECameraShake
    int        m_clockKind;                    // +0x1C SHAKECLOCK_
};

// The camera shake (vtable 0x3AA118): each mode adds up some sine waves.
class CB3BehaviourEffect : public CFlowBlend
{
public:
    virtual void Reset();               // 0x15B670
    virtual bool Begin(float t);        // 0x15B6D0
    virtual void Update(struct CFlowPoseObj *obj, float dt);// 0x15B750

    void Start(int mode, int clock);    // 0x15B690 (this=EAX, mode=ECX, clock=EDX)
};

// A sine wave that can die away (BlendWaveValue has the formula).
struct CBlendWave
{
    float m_start;                      // +0x00 time it starts
    float m_duration;                   // +0x04 decay time (0: no decay)
    float m_amplitude;                  // +0x08 degrees for a turn or the field of view, metres for a shift
    float m_freq;                       // +0x0C half-cycles per second
    float m_freq2;                      // +0x10 the same of a second sine that multiplies the first (0: none)
    float m_decayPower;                 // +0x14 1: it dies away evenly, more: faster at first, 0: not at all
};

// The object CB3BehaviourEffect::Update turns (the current camera's pose, CCamOut): a float at +0x10 and a pose at +0x20.
struct CFlowPoseObj
{
    char     pad00[0x10];
    float    m_fov;                      // +0x10 the field of view, which a shake can change too
    char     pad14[0x20 - 0x14];
    CQuatPos m_pose;                    // +0x20
};

// The waves Update reads: a table of eight and three single ones.
extern CBlendWave g_blendWaves[8];      // 0x003F7140
extern CBlendWave g_crashbreakerShiftXWave, g_crashbreakerShiftYWave, g_crashbreakerFovWave;   // 0x004A1DDC, 0x004A1DF4, 0x004A1E0C

// 0x0015BC50 (wave=ESI, t on the stack, caller-pop, returns XMM0).
float BlendWaveValue(const CBlendWave *wave, float t);

extern float g_crashbreakerShakeTime;              // 0x003F7200 (0.5) how long SHAKE_CRASHBREAKER lasts, seconds

#endif
