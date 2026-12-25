// Front-end screen g_screenMgr.m_s0D28 (C_vt_003ABE3C, 0x55A0B8, size 0x50) and its helpers
// (config/tu_split.csv tu 235, src/frontend/screens/screens_026.cpp, 0x87600-0x89950). The class in
// screenmgr.h only knows the vptr, so the fields these functions touch are laid out here as a
// non-polymorphic view; the methods below are reached with a cast of the screen pointer.
#ifndef FRONTEND_SCREENS_026_H
#define FRONTEND_SCREENS_026_H

#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"

struct CMaskScreenView
{
    void          *m_vptr;              // +0x00
    char           m_pad04[2];
    unsigned short m_06;                // +0x06 (button count? > 1 adds the second button)
    char           m_pad08[0x28 - 0x08];
    int            m_28;                // +0x28 (copied to the arrow widget when the help hides)
    char           m_pad2c[0x30 - 0x2c];
    union {
        unsigned __int64 m_mask;        // +0x30 (the 64-bit status mask ScreenSetMask stores)
        struct { unsigned int m_maskLo, m_maskHi; };
    };
    int            m_38;                // +0x38 prompt kind
    float          m_3c;                // +0x3C
    char           m_pad40[4];
    int            m_44;                // +0x44
    bool           m_48;                // +0x48
    bool           m_49;                // +0x49 (mask & 0x419E9003)
    bool           m_4a;                // +0x4A
    bool           m_4b;                // +0x4B
    bool           m_4c;                // +0x4C
    bool           m_4d;                // +0x4D
    char           m_pad4e[2];

    void RefreshButtons();              // 0x87860 (this=EAX)
    // 0x87900 (this=EBX, a=AL, list=ECX, id on the stack, ret 4): not decompiled.
    void Init(bool a, const unsigned short *list, int id);
    // 0x87600 (this=EDI, one stack argument, ret 4): not decompiled.
    void Func_87600(bool flag);
    // 0x87AD0 / 0x87B40 / 0x87BA0 / 0x87C30 / 0x87CB0 (this=EAX).
    bool Func_87AD0(const unsigned short *list, bool a);    // list=ECX, a on the stack, ret 4
    bool Func_87B40(const unsigned short *list, bool a);    // list=ECX, a on the stack, ret 4
    bool Func_87BA0(bool a, const unsigned short *list);    // both on the stack, ret 8
    bool PromptConfirm();               // 0x87C30
    bool PromptSelect();                // 0x87CB0
    void PromptCountdown();             // 0x88380 (this=EAX): counts the prompt down; ends it when everyone finished
    void Func_887C0();                  // 0x887C0 (this=ESI): the countdown (115 s) ends the screen
    void Func_87F40(struct COnlinePlayerInput *player);   // 0x87F40 (this=EDI, player on the stack, ret 4; not decompiled)
    void Func_88490(struct COnlinePlayerInput *player);   // 0x88490 (this=ESI, player on the stack, ret 4)
    bool Func_87D30();                  // 0x87D30 (this=EAX; p49_hot: not decompiled)
};

#include <stddef.h>
typedef char CheckOff_Mask_28[offsetof(CMaskScreenView, m_28) == 0x28 ? 1 : -1];
typedef char CheckOff_Mask_30[offsetof(CMaskScreenView, m_mask) == 0x30 ? 1 : -1];

inline CMaskScreenView *View(C_vt_003ABE3C *s) { return reinterpret_cast<CMaskScreenView *>(s); }

// 0x87830 (no arguments): reset of the widgets of the screen.
void Func_87830();

// Other TUs' functions called from here, shaped as LTCG chose (the callers are all visible).
class CB3PostEventComponent;
void __stdcall Func_E9C50(CB3PostEventComponent *w);            // 0xE9C50 (this on the stack, ret 4)
bool Func_E6780(CB3PostEventComponent *w);                      // 0xE6780 (this=EAX)
bool Func_E6B70(CB3PostEventComponent *w);                      // 0xE6B70 (this=EAX; returns true, result unused by the caller)
// 0xE54F0 is the member CB3PostEventComponent::Func_E54F0 (this=EDI; esc54 removed the free view).
bool Func_E59A0(CB3PostEventComponent *w);                      // 0xE59A0 (this=EAX)
void Func_61F20(char *table);                           // 0x61F20 (table=EBX; src/frontend/loadscreen.cpp)
void Func_C8A60(int value, CB3HeadingComponent *w);   // 0xC8A60 (value=EBX, this=ESI)

// Placeholders: the menu-state block at 0x463C78 (see modes007.h g_463C78).
extern struct CFrontEndRequest g_frontEndRequest;  // 0x00463C78
#define g_463C78 IN_OBJECT(g_frontEndRequest, 0, char (*)[])  // 0x00463C78
// m18w: 0x463C88 / 0x463C8C are g_frontEndRequest.m_10 / m_14 (frontend/loadscreen.h)
#define g_fe_463D49 IN_OBJECT(g_frontEndRequest, 0xd1, bool *)  // 0x00463D49
extern bool g_fe_463D4A;                // 0x00463D4A
extern bool g_fe_463D4D;                // 0x00463D4D
extern bool g_fe_463D4E;                // 0x00463D4E
extern bool g_fe_463D4F;                // 0x00463D4F
extern bool g_fe_463D51;                // 0x00463D51
extern signed char g_fe_463D57;         // 0x00463D57

// 0x892F0: sort comparator of two list records (a flag byte at +0x00, a float key at +0x08).
struct SSortRecord
{
    bool  m_valid;
    char  m_pad01[7];
    float m_key;
};
int __cdecl CompareSortRecords(const SSortRecord *a, const SSortRecord *b);

// 0x88170 (this on the stack, ret 4): the prompt poll of the mask screen.
void __stdcall Func_88170(CMaskScreenView *view);

// 0x88230 (the view on the stack, ret 4; the argument is unused). The view travels in a one-member struct by
// value: the whole-program link drops an unread scalar parameter (or an unused `this`) together with the caller's
// push, an unread aggregate stays (esc688 / esc692).
struct SMaskViewArg
{
    CMaskScreenView *view;
};
static __forceinline SMaskViewArg MaskViewArg(CMaskScreenView *view)
{
    SMaskViewArg arg;
    arg.view = view;
    return arg;
}
void __stdcall Func_88230(SMaskViewArg view);

// 0x88720: leaves the screen (phase 3), sound once.
void Func_88720();

#endif
