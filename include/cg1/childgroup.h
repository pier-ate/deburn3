// A small component that starts, stops and notifies a list of (child, data) pairs, vtable 0x3A9AEC,
// 0x50 bytes; src/cg1/render2d/refcounted_3a9aec.cpp (config/tu_split.csv tu 550). Instances are
// embedded in g_raceObj (0x4A71A0 + 0x2D2C0) and 0x54FF30 + 0x60E0. Placeholder names.
#ifndef CG1_CHILDGROUP_H
#define CG1_CHILDGROUP_H

#include "core/matrix.h"

// CQuatPos from a matrix (rotation part to a quaternion, translation copied). Probably a CQuatPos
// member in the original (core/matrix.h); kept here until that header gains it.
inline void QuatPosFromMatrix(CQuatPos &qp, const CMatrix &m)
{
    m.GetQuat(qp.rot);
    qp.pos.v = m.row[3].v;
}

class IGroupChild
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual bool Start(void *data);                 // slot 2
    virtual void Stop(void *data);                  // slot 3
    virtual void Notify(class CChildGroup *group, int arg);   // slot 4
};

struct SGroupChild
{
    IGroupChild *m_child;
    void        *m_data;
};

class CChildGroup
{
public:
    virtual void Init();                            // 0x1C8720
    virtual void Deactivate();                      // 0x1C8730
    virtual bool Activate();                        // 0x1C8770
    virtual void Stop();                            // 0x1C8810
    virtual void Notify(int arg);                   // 0x1C8740
    virtual void SetChildren(SGroupChild *children, int count);     // 0x1C8850

public:
    CVec4        m_10;
    CQuatPos     m_placement;           // +0x20
    int          m_40;
    SGroupChild *m_children;            // +0x44
    int          m_numChildren;         // +0x48
    bool         m_active;              // +0x4C
};

// Unit axes and origin (declared with the skinning code in assets/skin.h too).
extern const CVec4 g_vecX;              // 0x003F8110
extern const CVec4 g_vecY;              // 0x003F8120
extern const CVec4 g_vecZ;              // 0x003F8130
extern CVec4 g_vecOrigin;               // 0x004A1F70

#endif
