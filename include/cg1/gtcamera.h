// A camera: it prepares, updates and releases a list of behaviours, each with its data. Vtable 0x3A9AEC,
// 0x50 bytes; src/cg1/render2d/gtcamera.cpp. Instances are embedded in g_game (0x4A71A0 + 0x2D2C0), in the car viewer
// (0x54FF30 + 0x60E0) and in the CB3PlayerCameraManager of each player.
// Must not include other headers: every widget file includes this one, and core/matrix.h would change the code of 0x5F0A0, 0x5FD30
// and 0xBA6A0. The behaviours and the placement's type are in cg1/gtcamerabehaviour.h.
#ifndef CG1_GTCAMERA_H
#define CG1_GTCAMERA_H

// It has no movement of its own: each frame the behaviours change m_placement one after the other. The cameras of the menus and of
// the car viewer work like this. In a race CB3PlayerCameraManager (race/playerflow.h) uses this class only for the placement: it calls
// the behaviour that is active itself and gives the camera no list.
class CGtCamera
{
public:
    virtual void Construct();                       // 0x1C8720
    virtual void Destruct();                        // 0x1C8730
    virtual bool Prepare();                         // 0x1C8770
    virtual void Release();                         // 0x1C8810
    virtual void Update(float dt);                  // 0x1C8740
    virtual void SetBehaviours(struct CGtCameraBehaviourDef *behaviours, int count);     // 0x1C8850

public:
    char         m_pad04[0x20 - 0x04];
    char         m_placement[0x20];     // +0x20 a CQuatPos (core/matrix.h)
    int          m_viewCamera;          // +0x40 the CViewCamera that shows this one
    struct CGtCameraBehaviourDef *m_behaviours;     // +0x44
    int          m_numBehaviours;       // +0x48
    bool         m_active;              // +0x4C
};

#endif
