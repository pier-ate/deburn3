// The derived status table g_statusTable (0x3F9CC0, vtable 0x3AAE48; src/gamemodes/C_vt_003AAE48.cpp).
// Included by the .cpp files that take a buffer from the table or read its mode, not by other headers (p534b: classes with
// virtual functions stay out of widely-included headers). game/gameobj.cpp calls V00 (0x22F60) and Update (0x23800) directly.
#ifndef GAMEMODES_STATUSTABLE_AAE48_H
#define GAMEMODES_STATUSTABLE_AAE48_H

#include "game/statustable.h"
#include "game/locks.h"

// It adds six locks (types 4 and 0x1D-0x20) and three physical buffers to CStatusTable.
struct C_vt_003AAE48 : CStatusTable
{
    virtual void V00();                         // slot 0, 0x22F60: allocates the buffers, lays out the table
    virtual void V01();                         // slot 1, 0x237D0: frees the buffers
    virtual void Update();                      // slot 2, 0x23800
    virtual int  TryLock(int type, int index);  // slot 3, 0x23870
    virtual void SetDone(int type, int index);  // slot 4, 0x239E0
    virtual int  GetValue(int type);            // slot 6, 0x23B00
    // slot 5, 0x23AB0 (the base declares `void V05()`; the real signature is (type, index)).
    // Kept non-virtual here: a differing override would add a slot.
    int GetOwnerValue(int type, int index);

    CLock m_lock1D;                             // +0x98C type 0x1D
    CLock m_lock4[2];                           // +0x99C type 4, modes 1 and 2 (mode 0: r920)
    CLock m_lock1E;                             // +0x9BC
    CLock m_lock1F;                             // +0x9CC
    CLock m_lock20;                             // +0x9DC
    void *m_buffers[3];                         // +0x9EC XPhysicalAlloc'd by slot 0 (0x22F60)
};
typedef char C_vt_003AAE48_size_check[sizeof(C_vt_003AAE48) == 0x9F8 ? 1 : -1];

extern C_vt_003AAE48 g_statusTable;             // 0x003F9CC0 (p8x: one object for its 44 parts; defined in core/objdata.cpp)

#endif
