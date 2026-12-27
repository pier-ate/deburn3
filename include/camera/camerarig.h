// What all cameras share: their base class (CCameraBase) and what they fill in each frame (CCamOut). Also the camera rig, a camera
// placed relative to a car, which it looks at, follows or chases (CCamRig), and the camera class that uses it.
#ifndef CAMERA_CAMERARIG_H
#define CAMERA_CAMERARIG_H

#include "core/matrix.h"

struct CRigOwner;
struct CCamTarget
{
    char  pad00[0x74];
    float m_74;                 // +0x74
};

// Output record filled by CCamRig::Export (0x15B100).
struct __declspec(align(16)) CCamOut
{
    char        pad00[0x10];
    float       m_10;           // +0x10
    float       m_14;           // +0x14
    char        pad18[0x20 - 0x18];
    CVec4       quat;           // +0x20
    CVec4       pos;            // +0x30
    CCamTarget *m_40;           // +0x40
    int         m_44;           // +0x44
    int         m_48;           // +0x48
    bool        m_4c;           // +0x4C

    // quat and pos as one CQuatPos. The pose must be written through this, with CQuatPos::FromMatrix (0x15DA10).
    CQuatPos &Pose() { return *(CQuatPos *)&quat; }
};
typedef char CheckSize_CCamOut[sizeof(CCamOut) == 0x50 ? 1 : -1];

// The rig.
struct __declspec(align(16)) CCamRig
{
    CMatrix m_look;             // +0x00
    CMatrix m_mat;              // +0x40
    CVec4   m_80;               // +0x80
    CVec4   m_90;               // +0x90
    CVec4   m_a0;               // +0xa0
    float   m_b0;               // +0xb0
    float   m_b4;               // +0xb4
    float   m_b8;               // +0xb8
    char    padBC[0xcc - 0xbc];
    int     m_mode;             // +0xcc

    void Refresh();                                                 // 0x15A790
    void Prepare(float f);                                          // 0x15A970

    // 0x159D60: this on the stack, mode=EAX, owner=ECX, pos=EDX, the rest on the stack, ret 0x18.
    void Start(int mode, CRigOwner *owner, const CVec4 *pos, int a, float f, int b, int c, bool flag);
    void Resume(float dt);                                          // 0x15A030 (this=EDI, ret 4; the caller pushes the raw dword)
    void UpdateLookPoint();                                         // 0x15A710
    void Export(CCamOut *out);                                      // 0x15B100
};

// The base class of the cameras (vtables 0x3A9384, 0x3A93D0, 0x3A94FC, 0x3A975C, 0x3A9C28 and 0x3AA0C4 share its slots 0 and 1).
// In each of them slot 2 starts the camera and gives its first pose, slot 3 takes one argument and does nothing except in 0x3A93BC
// (0x249B0), and slot 4 gives the pose of a frame.
class CCameraBase
{
public:
    virtual void Construct();                         // 0x15B160 (camerarig.cpp): clears the byte at +4
    virtual void Destruct() {}                       // 0x20CD0 (NullFunction)
};

// The camera that uses the rig; it can also glide from one placement to the next. (CCamRig above is a separate view of the same
// family with another layout.)
class CB3BehaviourCluster : public CCameraBase
{
public:
    virtual bool Prepare(CCamOut *out);            // slot 2, 0x15B270 (callee-pop 4)
    virtual void Release(int) {}                    // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x15B540 (callee-pop 8)

    char    m_pad04[0x40 - 4];
    CVec4   m_target;           // +0x40
    CMatrix m_mat;             // +0x50 (rows: right, up, at, pos)
    char    m_pad90[0xAC - 0x90];
    float   m_ac;               // +0xAC (x of the smoothed pose CamReseed damps; y/z/w are m_c0/m_c4/m_c8)
    char    m_padB0[0xC0 - 0xB0];
    float   m_c0;               // +0xC0
    float   m_c4;               // +0xC4
    float   m_c8;               // +0xC8
    char    m_padCC[0xD4 - 0xCC];
    int     m_d4;               // +0xD4
    char    m_padD8[0xDC - 0xD8];
    int     m_dc;               // +0xDC
    char    m_padE0[0x18C - 0xE0];
    float   m_18c;              // +0x18C (goal for m_ac)
    char    m_pad190[0x1A0 - 0x190];
    float   m_1a0;              // +0x1A0 (goal for m_c0, an angle in degrees)
    float   m_1a4;              // +0x1A4
    float   m_1a8;              // +0x1A8
    char    m_pad1AC[0x1D0 - 0x1AC];
    CVec4   m_1d0;              // +0x1D0 (velocity of the damped pose)
    bool    m_1e0;              // +0x1E0
    bool    m_1e1;              // +0x1E1
};

// 0x15B320: the camera in EAX, dt in XMM5 (caller-pop); re-seeds the rig's pose.
void CamReseed(CB3BehaviourCluster *cam, float dt);
extern float g_camDampTime;                                           // 0x3F713C (1.0): CamReseed's damping time

extern float g_camSlopeMin;                                           // 0x003F7128 (25.0)
extern float g_camSlopeMax;                                           // 0x003F712C (90.0)
extern float g_camLimitA;                                             // 0x3F7110 (0.3) Resume/Prepare: yaw step scale, modes 1, 3
extern float g_camStepA;                                              // 0x3F7114 (0.1) Resume/Prepare: pitch step scale, modes 1, 3
extern float g_camScanSpeedA;                                         // 0x3F7118 (15.0)
extern float g_camLimitB;                                             // 0x3F711C (0.1) mode 2
extern float g_camStepB;                                              // 0x3F7120 (0.1) mode 2
extern float g_camScanSpeedB;                                         // 0x3F7124 (40.0)
extern float g_camSlopeBlend;                                         // 0x3F7130 (0.2)
// 0x159C90: basis=EAX, dir=ECX, f=XMM1, out/g on the stack, caller-pop. Transforms
// (sin(f), g, cos(f)) * dir->w by the basis rows 0-2 with dir as the origin row, into *out.
// Must keep the order of the parameters, for the caller 0x15A970.
void Solve(CVec4 *out, const CVec4 *dir, const CMatrix *basis, float f, float g);
float __stdcall SlopeAngle(float rise, float run);                            // 0x159C10

#endif
