// Widget C_vt_003AB488 (g_widgetMgr+0x6468, size 0xe0): a pair of animated tally rows (a sub-widget
// at +0x10 and two rows of five sprites whose animation clock runs on the frame time). (W4D)
#ifndef FRONTEND_C_VT_003AB488_H
#define FRONTEND_C_VT_003AB488_H

#include "frontend/feheap.h"
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite

// The sub-widget at +0x10 (widgets_002, 0xB7E60 is its per-frame update).
struct CFeTally
{
    char m_data[0x6c];
    void Update(float dt);              // 0xB7E60 (this=EAX, dt on the stack, ret 4)
};

class C_vt_003AB488 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xB5A40 (the arg is a float frame time)
    void Release();
    bool Open();                        // 0xB5770 (this=EDI; p371_fron)
    void ResetTally();                  // 0xB69A0 (this=EAX; p13_fe)
    void FreeRows();                    // 0xB69E0 (this=EAX; p243_fe)
    int  GetCount(int mode);            // 0xB6DC0 (mode=EAX, this=ECX)
    int  AddPoints(int mode, int idx);  // 0xB6E70 (idx=EAX, this=ECX, mode=EDX; mode declared first, esc101)
    void AddTallyRow(bool first, int count, int points);   // 0xB6D00 (first=AL, this=ECX, ret 8; p125_fe)

    char          m_0c[4];
    CFeTally      m_tally;              // +0x10
    CFeSprite    *m_rows[2][5];         // +0x7C
    char          m_a4[0xe0 - 0xa4];
};

typedef char CheckSize_C_vt_003AB488[sizeof(C_vt_003AB488) == 0xe0 ? 1 : -1];

// 0xB5D80 (widgets_002): starts a tally row of type `type` on w. Game: type=EAX, arg=ECX, w=EDX, extra
// on the stack (ret 4); one call site (0x73042 in C_vt_003AC0A4, edx = &g_widgetMgr.m_w6468).
// Declared (type, w, arg, extra): LTCG gives the two copied register parameters ECX/EDX in reverse
// declaration order, so this order gives the game's arg=ECX, w=EDX (esc255; was declared twice with
// two different orders, an unresolved symbol in the final link).
void __stdcall TallyStartRow(int type, C_vt_003AB488 *w, int arg, int extra);

#endif
