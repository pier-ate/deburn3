// Front-end widget C_vt_003AB500 (config/tu_split.csv tu 322, 0xE3AF0-0xE9DA0, .CRT$XCU segment
// 304: headers H1 H2 H3 H4 H5 H6). A row of up to eight items. Only part of the TU is decompiled.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fetext.h"
#include "core/conv.h"
#include "core/textbank.h"

static inline int WLen(const UTF16 *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

// FUNCTION: 0x000e3af0
// CFeStringPool::AddTime (0x64180) with the pool reached from the front-end object at 0x557880.
unsigned short *CFeFrontEnd::AddTime(float seconds)
{
    unsigned short *s = m_next;
    FormatTime(s, seconds);
    m_next += WLen(s) + 1;
    return s;
}

// FUNCTION: 0x000e3b30
unsigned short *CFeFrontEnd::AddMoney(int value)
{
    unsigned short *s = m_next;
    FormatMoney(s, value);
    m_next += WLen(s) + 1;
    return s;
}

// FUNCTION: 0x000e4ba0
// The text id of a row type.
int FeTextIdForType(int type)
{
    switch (type) {
    case 6:
        return 0x9ca;
    case 5:
        return 0x9c9;
    case 4:
        return 0x9cb;
    }
    return 0x9cc;
}

// FUNCTION: 0x000e51f0
int FeTextIdForFlag(int flag)
{
    switch (flag) {
    case 2:
        return 0x35d;
    case 4:
        return 0x28e;
    case 8:
        return 0x28d;
    case 0x10:
        return 0x9c5;
    case 0x20:
        return 0x9c6;
    case 1:
        return 0x360;
    }
    return 0x360;
}

// FUNCTION: 0x000e5390
bool C_vt_003AB500::Func_E5390()
{
    Func_E4A30();
    m_134 = 0;
    Func_E5270();
    Func_E4BD0(m_138, 0, 294.0f, 60.0f, g_fe_57198C);
    return true;
}

// FUNCTION: 0x000e8b70 ?SetItemsOfType@C_vt_003AB500@@QAEXHMH@Z (NONMATCHING body equivalent; the harness stand-in for 0xE8A70 can't be given this=EBX (it takes this on the stack) and the game's frame has a 4-byte pad (push ecx / pop ecx); tried: do-while, pointer walk, local copy of value, CONV_STACK, aligned CVec4/CVec2 stand-in frames)
// Applies a value to every item of a type.
void C_vt_003AB500::SetItemsOfType(int type, float value, int flag)
{
    for (int i = 0; i < m_138; i++) {
        if (m_1c8[i] == type)
            m_items[i].Func_E8A70(value, flag);
    }
}

// FUNCTION: 0x000e7e40
void C_vt_003AB500::SetCameraTarget()
{
    CVec4 c = *(const CVec4 *)g_feCameraTarget;
    c.w = g_fe_557A60;
    m_12c->colour = c;
}

// FUNCTION: 0x000e83c0
// Centres the sprites of an item vertically on y.
void C_vt_003AB500::CentreItemY(int index, float y)
{
    CFeRowItem *item = &m_items[index];
    CFeSpriteDef *spr = item->m_00;
    CFeSpriteDef **next = &item->m_0C;
    for (int i = 6; i != 0; i--) {
        if (spr) {
            CVec2 p = spr->pos;
            p.y = y - spr->size.y * 0.5f;
            spr->pos = p;
        }
        spr = *++next;
    }
}

// FUNCTION: 0x000e6c40 ?Func_E6C40@C_vt_003AB500@@QAEXHHPAUCFeSpriteDef@@H@Z (NONMATCHING body and switch shape match; the stand-ins for 0xE3F20/0xE41A0/0xE4340 can't reproduce this=EDX/index=ECX/spr=EBX, so the call set-up and the 4-byte pad differ)
void C_vt_003AB500::Func_E6C40(int type, int index, CFeSpriteDef *spr, int textIndex)
{
    int a;
    switch (type) {
    case 9:
        a = 0;
        break;
    case 10:
    case 11:
        a = 4;
        break;
    default:
        a = 2;
        break;
    }
    SetRowType(index, type, a);
    SetRowText(index, 0, g_textBank->strings[textIndex], 0.0f, 30.0f);
    SetRowSprite(index, spr, 1, 1.0f, g_fe_571A54);
}

// FUNCTION: 0x000e5b10 ?Func_E5B10@C_vt_003AB500@@QAEXHHHPAUCFeSpriteDef@@0@Z (NONMATCHING as 0xE6C40: callee stand-in conventions (spr in EBX) not reproducible)
void C_vt_003AB500::Func_E5B10(int a, int index, int textIndex, CFeSpriteDef *spr, CFeSpriteDef *spr2)
{
    SetRowType(index, 1, a);
    SetRowText(index, 0, g_textBank->strings[textIndex], 0.0f, 30.0f);
    SetRowSprite(index, spr, 1, 1.0f, g_fe_571A54);
    if (spr2)
        SetRowSprite(index, spr2, 2, 1.0f, -190.0f);
}

// FUNCTION: 0x000e9d20
void C_vt_003AB520::Init()
{
    Register(2);
    Raw<int>(0x60) = 0;
    Raw<int>(0xcc) = 0;
    Raw<int>(0xd0) = 0;
    Raw<int>(0xd4) = 0;
    Raw<int>(0xd8) = 0;
    Raw<int>(0xec) = 0;
    Raw<int>(0xdc) = 0;
    Raw<int>(0xf0) = 0;
    Raw<int>(0xe0) = 0;
    Raw<int>(0xf4) = 0;
    Raw<int>(0xe4) = 0;
    Raw<int>(0xf8) = 0;
    Raw<int>(0xe8) = 0;
    Raw<int>(0xfc) = 0;
    Raw<int>(0x58) = 0;
}
