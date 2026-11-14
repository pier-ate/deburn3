// Widget CB3PostEventComponent (g_widgetMgr+0x6620, size 0x208): a row of up to eight items (each a
// bundle of sprites) with per-item types, laid out by the functions of 0xE3AF0-0xE9D20.
// Only the fields the decompiled functions use are named. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB500_H
#define FRONTEND_C_VT_003AB500_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/C_vt_003AB5D8.h"       // CFeUVRect

class CB3PostEventComponent;

// 0xE3AF0 / 0xE3B30 (this=EDI): the per-frame string pool is reached as g_feFade + 0x19F8
// (CFeStringPool::m_next of g_feStrings, 0x557A78 + 0x1800); these two are CFeStringPool::AddTime
// (0x64180) and its money twin, compiled with the pool base 0x557880 as `this`.
struct CFeFrontEnd
{
    unsigned short *AddTime(float seconds);     // 0xE3AF0 (this=EDI, seconds=XMM0)
    unsigned short *AddMoney(int value);        // 0xE3B30 (this=EDI, value=EDX)

    char            m_00[0x19F8];
    unsigned short *m_next;                     // +0x19F8
};

// One entry of the row (stride 0x24).
struct CFeRowItem
{
    CFeSpriteDef *m_00;
    CFeSpriteDef *m_04;
    int           m_08;
    CFeSpriteDef *m_0C;                 // (a sprite array runs m_0C..m_20 from here)
    CFeSpriteDef *m_10[5];

    void Func_E8A70(float value, int flag);     // 0xE8A70 (this=EBX, ret 8) not decompiled yet
};

class CB3PostEventComponent : public CFeWidget
{
public:
    void Slot0(int arg);
    void Release();

    void SetCameraTarget();                     // 0xE7E40 (this on the stack, ret 4)
    void CentreItemY(int index, float y);       // 0xE83C0 (this=ECX, index=EAX, y=XMM0)
    void SetItemsOfType(int type, float value, int flag);   // 0xE8B70 (this=EDI, ret 0xC)
    void Func_E47B0(const CFeUVRect *uv, int index, int slot);  // 0xE47B0 (this=EDX, index=ECX, uv=EAX, slot on the stack, ret 4; p122_fe)
    void Func_E4840(int index);                 // 0xE4840 (this=EDX, index=ECX; p122_fe)
    void Func_E7DB0(float alpha, float scale);  // 0xE7DB0 (this=ESI, alpha=XMM0, scale on the stack, ret 4; p122_fe)
    void Func_E6CB0(int a, int b, int index, int type, int textIndex);  // 0xE6CB0 (this=EDI, a=EAX, b=ECX, index=EDX, type/textIndex on the stack, ret 8; p122_fe)
    void Func_E7A70(float t, int index);        // 0xE7A70 (this=EAX, t=XMM0, index on the stack, ret 4; p122_fe)
    void Func_E44D0(int index, int a, int b);   // 0xE44D0 (this=ECX, index=EAX, ret 8; p122_fe)
    void Func_E46D0(int index, float v, int a, int b);  // 0xE46D0 (this=ECX, index=EAX, v=XMM2, ret 8; p122_fe)
    void Init();                                // 0xE3E90 (this=EAX; p122_fe)
    bool Func_E54F0();                          // 0xE54F0 (this=EDI; p122_fe)
    void Func_E53E0(int row, int racer, int slot);  // 0xE53E0 (this=EAX, slot=ESI, ret 8; p122_fe)
    bool Func_E5390();                          // 0xE5390 (this=EAX)
    void Func_E5B10(int a, int index, int textIndex, CFeSpriteDef *spr, CFeSpriteDef *spr2);   // 0xE5B10 (this=ECX, a=EAX, index=ESI, ret 0xC)
    void Func_E6C40(int type, int index, CFeSpriteDef *spr, int textIndex); // 0xE6C40 (this=ECX, ret 4)

    // Not decompiled yet. Arguments in the registers LTCG chose.
    void SetRowType(int index, int a, int b);   // 0xE3F20 (this=EDI, index=EDX, ret 8)
    // SetRowText (0xE41A0) is the free function FeRowSetText (index=ECX, this=EDX, scale=XMM2, ret 0xC)
    // in the .cpp; the member is gone.
   // 0xE41A0 (this=EDX, index=ECX, scale=XMM2, ret 0xC)
    // SetRowSprite (0xE4340) is the free function FeRowSetLabel below (spr is really the string).
    bool Func_E78B0(int mode);                  // 0xE78B0 (this=ECX, mode=EAX; p23_fe: added)
    void Func_E8260(int index, bool up);        // 0xE8260 (this=ECX, index=EAX, up=DL; p211_fe)
    void Func_E81C0(int count);                 // 0xE81C0 (this=ESI, count=ECX; p126_fe)
    void Func_E7EA0(float dt);                 // 0xE7EA0 (this=EDI, ret 4; not decompiled; p126_fe)
    void Func_E84E0(float dt);                  // 0xE84E0 (this=EDI, ret 4; p486_fe)
    void Func_E8BC0(int arg);                   // 0xE8BC0 (this=EAX, ret 4; not decompiled; p126_fe)
    void Func_E48E0(int index, int icon, int slot, float x);   // 0xE48E0 (this=EDX, index=ECX, icon=EAX, ret 8; p126_fe)
    void Func_E4990(int a, int index, int textIndex, CFeSpriteDef *spr1, CFeSpriteDef *spr2, bool flag1, bool flag2);  // 0xE4990 (a=EAX, this=ECX, index=ESI, ret 0x14; p126_fe)
    void Func_E6F60(int mode);                  // 0xE6F60 (this=ECX, mode=EAX; p129_hot)
    void Func_E7640(int mode);                  // 0xE7640 (this=ESI, mode=ECX; p129_hot)
    void Func_E68F0(int n, float b, float a);   // 0xE68F0 (this=ESI, n=EDI, floats on the stack, ret 8; not decompiled)
    void Func_E7C40(float *pos, float *outA, float *outB);  // 0xE7C40 (this=EAX, pos=ESI, outA/outB on the stack, ret 8; p232_fe)
    void Func_E4A30();                          // 0xE4A30 (this=ESI)
    void Func_E6200();                          // 0xE6200 (this=EAX)
    void Func_E5270();                          // 0xE5270 (this=EAX)
    void Func_E4CF0(int begin, int end, float x, float spacing, float z);  // 0xE4CF0 (end=EAX, begin=EDI, this and z on the stack, ret 8; Func_E4BD0, then shifts the end sprites out by half a text scale)
    void Func_E4BD0(int begin, int end, float x, float spacing, float z);  // 0xE4BD0 (end=EAX, begin=EDX, this and z on the stack, ret 8)
    void SwapRows(int a, int b);               // 0xE8420 (this=EAX, a=EDX, b=EBX; caller-pop)
    void Func_E66B0();                          // 0xE66B0 (this=ESI; p159_fe: adds the tally rows with a non-zero count)
    void Func_E6320(int index, int textA, int textB, int count);  // 0xE6320 (this=EAX, index=EDX, three on the stack, ret 0xC; not decompiled; p159_fe)

    CFeRowItem    m_items[8];           // +0x0C
    CFeSpriteDef *m_12c;                // +0x12C
    int           m_130;
    int           m_134;                // +0x134 (0 = idle)
    int           m_138;                // +0x138 number of items in use
    int           m_13c;
    CFeSpriteDef *m_140[34];            // +0x140 per-item sprite
    signed char   m_1c8[0x208 - 0x1c8]; // +0x1C8 per-item type
};

typedef char CheckSize_C_vt_003AB500[sizeof(CB3PostEventComponent) == 0x208 ? 1 : -1];

void __fastcall FeRowSetText(CB3PostEventComponent *w, int index, int slot, const unsigned short *text, float scale, float y);   // 0xE41A0 (index=ECX, w=EDX, scale=XMM2, ret 0xC)

// 0xE80D0 (index=EAX, text=EDX, scale=XMM0, w and slot on the stack, ret 8; p159_fe): frees the item's text sprite when text is null, else re-lays it out.
void __stdcall FeRowUpdateText(int index, const unsigned short *text, float scale, CB3PostEventComponent *w, int slot);

void __fastcall FeRowSetCaption(CB3PostEventComponent *w, int index, int slot, int textId);   // 0xE4270 (w=EDX, index=ECX, ret 8)
// spr third (esc195, R9): every game call site sets EBX (spr) after the two stack pushes and before ECX/EDX.
void __fastcall FeRowSetLabel(CB3PostEventComponent *w, int index, CFeSpriteDef *spr, int slot, float scale, float offset);   // 0xE4340 (w=EDX, index=ECX, spr=EBX, scale=XMM2, ret 8)

void FeRowSetNames(CB3PostEventComponent *w, int a, int index);   // 0xE79A0 (a=EAX, w=ECX, index=EBX; caller-pop; esc202: w first = the game's set-up order, R9)

bool Func_E6B70(CB3PostEventComponent *w);   // 0xE6B70 (w=EAX; also declared in screens_026.h)

void FeRowRefreshItem(int index, CB3PostEventComponent *w);   // 0xE6D40 (index=EAX, w=ECX; caller-pop; not decompiled; p173_fe)


// w before index (esc196, R9): the game's callers set ECX (index) before EBX (w).
void __stdcall FeAddPromptSprite(bool flag, CB3PostEventComponent *w, int index, int dst, int src);  // 0xE4410 (flag=AL, index=ECX, w=EBX, ret 8; p126_fe)
int FeTextIdForType(int type);          // 0xE4BA0 (type=EAX)
int FeTextIdForBit(unsigned bit);            // 0xE6160 (bit=EAX)
// 0xE4E10 (three stack args, ret 0xC; not decompiled): looks up the sprite string of row flag `flag`
// (mode 0 or 1) and reports in *found whether it is enabled; null when the flag has none.
CFeSpriteDef * __stdcall FeFindRowSource(int flag, int mode, bool *found);
// 0xE5B90 (index=EAX, w/bit/mode on the stack, ret 0xC; not decompiled): the sprite string of row bit
// `bit` (mode 0 or 1), null when it has none.
CFeSpriteDef * __stdcall FeFindRowSprite(int index, CB3PostEventComponent *w, unsigned bit, int mode);
int FeTextIdForFlag(int flag);          // 0xE51F0 (flag=EAX)
// 0xE5570 (four stack args, ret 0x10; not decompiled; p221_fe): sets up the row item `row` for racer `index` (result slot `slot`).
void __stdcall Func_E5570(CB3PostEventComponent *w, int row, int slot, int racer);   // esc656: names as the definition's

extern float g_fe_57198C;                 // 0x0057198C
extern float g_fe_5719D4;                 // 0x005719D4
extern float g_fe_571A54;                 // 0x00571A54

#endif
