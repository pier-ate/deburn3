// C_vt_003A9AEC: small reusable component (0x50 bytes, 6 virtuals, methods 0x1C8720-0x1C8850).
// Embedded in g_raceObj (+0x2D2C0), the per-player objects and g_widgetMgr (+0x60E0).
// Looks like a list driver: an item array at +0x44, a count at +0x48 and a flag at +0x4C.
// MERGE ITEM: shared beyond the front end; belongs in include/core/ once someone owns it.
#ifndef FRONTEND_COMPONENT_H
#define FRONTEND_COMPONENT_H

class C_vt_003A9AEC
{
public:
    virtual void Reset();                       // 0x1C8720: count = 0, flag = 0, +0x40 = 0
    virtual void ClearFlag();                   // 0x1C8730: flag = 0
    virtual void Slot2();                       // 0x1C8770
    virtual void Slot3();                       // 0x1C8810
    virtual void Slot4(float dt);               // 0x1C8740 (this=ECX, dt on the stack, ret 4)
    virtual void SetItems(void *items, int count);  // 0x1C8850

private:
    char   m_data04[0x3c];
    int    m_40;                                // +0x40
    void  *m_items;                             // +0x44
    int    m_count;                             // +0x48
    bool   m_flag;                              // +0x4C
};

#endif
