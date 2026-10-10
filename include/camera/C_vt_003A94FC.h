// A chase camera that orbits a car (vtable 0x3A94FC, installed by 0x15900 at +0x2F0 of the player flow;
// config/tu_split.csv tu 447). Placeholder names; only the fields Update touches are named.
#ifndef CAMERA_C_VT_003A94FC_H
#define CAMERA_C_VT_003A94FC_H

#include "camera/C_vt_003A93D0.h"       // CCamOut, CMatrix

// The followed car, seen through g_slotCars[].car (fields at their game offsets).
struct CFollowLive
{
    char  pad00[0x30];
    CVec4 m_pos;                // +0x30
};
struct CFollowCar
{
    char         pad00[0x1CC];
    float        m_radius;      // +0x1CC
    char         pad1D0[0x204 - 0x1D0];
    CFollowLive *m_live;        // +0x204
    char         pad208[0x13F4 - 0x208];
    struct CFollowDrv *m_drv;   // +0x13F4 (the racer's driver block)
};
// The lane the car is on, as 0x15F0A0 reads it from the driver block.
struct CAILaneView;
struct CFollowDrv
{
    char           pad00[0x18C4];
    CAILaneView   *m_view;      // +0x18C4
    unsigned short m_node;      // +0x18C8
};

// Slots: 0 0x15B160, 1 0x20CD0, 2 0x15F0A0 (ret 4), 3 0x249B0 (ret 4), 4 0x15F270 (ret 8).
class C_vt_003A94FC
{
public:
    virtual void V00();
    virtual void V01();
    virtual bool V02(CCamOut *out);                     // 0x15F0A0 Enter: initial pose behind the car on its lane
    virtual void V03(int a);                            // 0x249B0
    virtual void Update(CCamOut *out, float dt);        // slot 4, 0x15F270

    char    m_pad04[0x10 - 0x04];
    float   m_matRaw[16];       // +0x10 a CMatrix (row 3 = the followed point); raw: an aligned member would pad the vptr to 16
    float   m_50;               // +0x50 orbit angle (degrees)
    float   m_54;               // +0x54 starting orbit angle (copied to m_50 on entry)
    float   m_58;               // +0x58 side sign
    float   m_5c;               // +0x5C angular speed
    float   m_60;               // +0x60 height offset
    float   m_64;               // +0x64 orbit radius
    float   m_68;               // +0x68 look-at height
    int     m_slot;             // +0x6C racer slot
    int     m_stream;           // +0x70 world stream for the ground snap

    CMatrix &Mat() { return *(CMatrix *)m_matRaw; }
};

#endif
