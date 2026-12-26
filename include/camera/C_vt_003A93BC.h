// A camera that follows a path (config/tu_split.csv tu 441, 0x159750-0x159C00, vtable 0x3A93BC).
// Placeholder names; only what the decompiled functions touch is named.
#ifndef CAMERA_C_VT_003A93BC_H
#define CAMERA_C_VT_003A93BC_H

#include "camera/C_vt_003A93D0.h"       // CCamOut

struct CFlowRecord;
int FlowScanEntries(CFlowRecord *rec, float t0, float dt);          // 0x1653A0 (src/race/race_001.cpp; rec=EDI, t0=XMM0, dt=XMM1)

// The path the camera rides: only its length is touched here.
struct CCamPathObj
{
    char  pad00[0x960];
    float m_960;                // +0x960 length
    int   m_964;                // +0x964 number of keys (the CKey array, 0x30 each, starts at +0)
    void BuildTangents();       // 0x163870 (this=EAX; cameratuning.cpp)
    CVec4 PosAt(float t);       // 0x163C90 (this=EDX, return slot=EAX, t on the stack, ret 4; cameratuning.cpp, not decompiled)
};

// 0x1637C0: path=EAX, p=EDX, caller-pop.
void AddPoint(CCamPathObj *path, const CVec4 *p);

// 0x0BFBE0 (carstats.cpp, not decompiled): aim matrix at `from` row 3 (EAX) looking at *to (ECX), with
// the given up vector; the matrix is returned through a hidden slot on the stack (caller-pop).
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up);
// 0x0BFB50 LookBasis (carstats.cpp; dir=EAX, up=ECX, return slot in EBX): call it as LookBasisCall (core/basis.h).
#include "core/basis.h"

extern float g_camScanSpeed0;           // 0x3F7104 (30.0)
extern float g_camScanSpeedMid;         // 0x3F7108 (12.0)
extern float g_camScanSpeedHigh;        // 0x3F710C (7.5)
#include "core/vec4init.h"
extern CVec4F g_camUp;                  // 0x414AE0 (0, 1, 0, 0) (race/race_r446.cpp by its address)

// C_vt_003A93BC (vtable 0x3A93BC; slot 2 0x159750, slot 3 0x159C00, slot 4 0x159A80).
class C_vt_003A93BC
{
public:
    virtual void V00() {}                               // 0x20CD0 (NullFunction)
    virtual void V01() {}                               // 0x20CD0 (NullFunction)
    virtual bool V02(CCamOut *out);                     // 0x159750 (callee-pop 4; builds the path, places the first pose)
    virtual void V03(int unused);                       // 0x159C00 (callee-pop 4; clears m_fixed)
    virtual void Update(CCamOut *out, float dt);        // slot 4, 0x159A80 (callee-pop 8)

    char         m_pad04[4];
    CCamPathObj *m_path;        // +0x08
    char         m_pad0C[0x20 - 0x0C];
    float        m_targetRaw[4];// +0x20 a CVec4 (kept raw: a 16-aligned member would pad the vptr to 16)
    CFlowRecord *m_scan;        // +0x30
    float        m_t;           // +0x34 position along the path, 0..1
    float        m_speed;       // +0x38
    char         m_pad3C[0x44 - 0x3C];
    float        m_limit;       // +0x44
    bool         m_reached;     // +0x48
    bool         m_fixed;       // +0x49

    CVec4 &Target() { return *(CVec4 *)m_targetRaw; }
};

#endif
