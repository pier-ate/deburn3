// A small component that starts, stops and notifies a list of (child, data) pairs, vtable 0x3A9AEC,
// 0x50 bytes; src/cg1/render2d/refcounted_3a9aec.cpp (config/tu_split.csv tu 550). Instances are
// embedded in g_game (0x4A71A0 + 0x2D2C0) and 0x54FF30 + 0x60E0. Placeholder names.
// (p5x) This header pulls in nothing: every widget file includes it (frontend/component.h), and core/matrix.h behind it turned the ties of 0x5F0A0,
// 0x5FD30 and 0xBA6A0. The children and the placement's type are in cg1/groupchild.h.
#ifndef CG1_CHILDGROUP_H
#define CG1_CHILDGROUP_H

class CChildGroup
{
public:
    virtual void Init();                            // 0x1C8720
    virtual void Deactivate();                      // 0x1C8730
    virtual bool Activate();                        // 0x1C8770
    virtual void Stop();                            // 0x1C8810
    virtual void Notify(float dt);                  // 0x1C8740
    virtual void SetChildren(struct SGroupChild *children, int count);     // 0x1C8850

public:
    char         m_pad04[0x20 - 0x04];
    char         m_placement[0x20];     // +0x20 a CQuatPos (core/matrix.h)
    int          m_40;
    struct SGroupChild *m_children;     // +0x44
    int          m_numChildren;         // +0x48
    bool         m_active;              // +0x4C
};

#endif
