// The camera that flies along a path over the wrecks after a crash event and looks at a point a little further along it
// (vtable 0x3A93BC). The points come from Data\After.kfs.
#ifndef CAMERA_PATHCAMERA_H
#define CAMERA_PATHCAMERA_H

#include "camera/camerarig.h"           // CCamOut

struct CB3CrashAnalyser;
int FlowScanEntries(CB3CrashAnalyser *rec, float t0, float dt);          // 0x1653A0 (src/race/crashcamera.cpp; rec=EDI, t0=XMM0, dt=XMM1)

// The path the camera rides: only its length is touched here.
struct CCamPathObj
{
    char  pad00[0x960];
    float m_length;                // +0x960 length
    int   m_numKeys;                // +0x964 number of keys (the CKey array, 0x30 each, starts at +0)
    void BuildTangents();       // 0x163870 (this=EAX; cameratuning.cpp)
    CVec4 PosAt(float t);       // 0x163C90 (this=EDX, return slot=EAX, t on the stack, ret 4; cameratuning.cpp)
};

// 0x1637C0: path=EAX, p=EDX, caller-pop.
void AddPoint(CCamPathObj *path, const CVec4 *p);

// 0x0BFBE0 (carstats.cpp): aim matrix at `from` row 3 (EAX) looking at *to (ECX), with
// the given up vector; the matrix is returned through a hidden slot on the stack (caller-pop).
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up);
// 0x0BFB50 LookBasis (carstats.cpp; dir=EAX, up=ECX, return slot in EBX): call it as LookBasisCall (core/basis.h).
#include "core/basis.h"

extern float g_camScanSpeed0;           // 0x3F7104 (30.0)
extern float g_camScanSpeedMid;         // 0x3F7108 (12.0)
extern float g_camScanSpeedHigh;        // 0x3F710C (7.5)
#include "core/vec4init.h"
extern CVec4F g_camUp;                  // 0x414AE0 (0, 1, 0, 0) (race/movetreeleaf.cpp by its address)

// The flight over the wrecks when a crash event is over. It goes slower where there are more cars to see, and looks 40 m ahead.
// CB3BehaviourAftermath (vtable 0x3A93BC; slot 2 0x159750, slot 3 0x159C00, slot 4 0x159A80).
class CB3BehaviourAftermath
{
public:
    virtual void Construct() {}                               // 0x20CD0 (NullFunction)
    virtual void Destruct() {}                               // 0x20CD0 (NullFunction)
    virtual bool Prepare(CCamOut *out);                     // 0x159750 (callee-pop 4; builds the path, places the first pose)
    virtual void Release(int unused);                       // 0x159C00 (callee-pop 4; clears m_fixed)
    virtual void Update(CCamOut *out, float dt);        // slot 4, 0x159A80 (callee-pop 8)

    char         m_pad04[4];
    CCamPathObj *m_path;        // +0x08
    char         m_pad0C[0x20 - 0x0C];  // +0x10 is in use: a CVec4 that only Prepare sets, to 0
    float        m_targetRaw[4];// +0x20 a CVec4 (must stay an array: an aligned member would move the fields)
    CB3CrashAnalyser *m_scan;        // +0x30
    float        m_t;           // +0x34 position along the path, 0..1
    float        m_speed;       // +0x38
    char         m_pad3C[0x44 - 0x3C];  // two floats: where on the path (metres) the stretch with cars to see begins and ends
    float        m_limit;       // +0x44
    bool         m_reached;     // +0x48 the end of the stretch is in view: the results may begin (AftermathReached, race/playerflow.cpp)
    bool         m_fixed;       // +0x49 fly the whole path at 25 m/s; set for CAMTRACK_AFTERMATH (CFlowCamera::Start), which no
                                //       track that the game starts seems to have

    CVec4 &Target() { return *(CVec4 *)m_targetRaw; }
};

#endif
