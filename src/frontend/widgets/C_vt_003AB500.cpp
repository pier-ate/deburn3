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
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "frontend/C_vt_003AB5D8.h"
#include "game/raceobj.h"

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

// FUNCTION: 0x000e3e90
void C_vt_003AB500::Init()
{
    Register(5);
    m_12c = 0;
    m_130 = 0;
    m_134 = 0;
    for (int i = 0; i < 8; i++) {
        CFeRowItem *item = &m_items[i];
        item->m_00 = 0;
        item->m_04 = 0;
        item->m_08 = 0;
        item->m_0C = 0;
        m_1c8[i] = 0xc;
        m_1c8[8 + i] = 5;
        for (int j = 0; j < 5; j++)
            item->m_10[j] = 0;
    }
}

extern struct CTexture *g_feTexture464634;      // 0x00464634
extern struct CTexture *g_feTexture464650;      // 0x00464650

// FUNCTION: 0x000e47b0 (NONMATCHING: uv stays a stack param (ret 8, game: uv=EAX copied to EDI, ret 4) and the frame is 0x18 not 0x1c; this=EDX/index=ECX do match; tried: layer-first, hoisted uv0/uv1 pointers, local copy of uv, param order (index, uv, slot))
// Gives item `index` a 64x64 image sprite (uv rectangle `uv`) under its first sprite, as slot `slot`.
void C_vt_003AB500::Func_E47B0(const CFeUVRect *uv, int index, int slot)
{
    int layer = m_layer;
    CFeRowItem *item = &m_items[index];
    float x = item->m_00->pos.x;
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(layer + 2, item->m_08);
    item->m_10[slot] = (CFeSpriteDef *)spr;
    CVec2 size(64.0f, 64.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, (const CVec4 *)g_feCameraTarget, g_feTexture464634, &uv->uv0,
                  &uv->uv1, 0);
}

// FUNCTION: 0x000e4840
// Gives item `index` its 128x128 icon sprite (the first icon uv rectangle) and plays the intro cue.
void C_vt_003AB500::Func_E4840(int index)
{
    int layer = m_layer;
    CFeRowItem *item = &m_items[index];
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(layer, item->m_08);
    item->m_04 = (CFeSpriteDef *)spr;
    CVec2 size(128.0f, 128.0f);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(30.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, (const CVec4 *)g_feCameraTarget, g_feTexture464650,
                  &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, 0);
    g_sfx.PlayIntro();
}

extern CVec4 g_fe_4A3490;               // 0x004A3490

// FUNCTION: 0x000e6cb0 (NONMATCHING: index (EDX in the game, copied to ESI) is left on the stack by LTCG here (ret 0xc, game ret 8); rest of the body matches in shape; tried: plain body, local copy of index, int-array stores)
// Sets item `index` of the row up: a/b stored per item, then type and text; a type-0xB item gets
// two extra sprites and its two sprites 3 and 4 coloured.
void C_vt_003AB500::Func_E6CB0(int a, int b, int index, int type, int textIndex)
{
    m_140[index + 0x10] = (CFeSpriteDef *)a;       // +0x180
    m_140[index + 0x18] = (CFeSpriteDef *)b;       // +0x1A0
    Func_E7A70(0.0f, index);
    Func_E6C40(type, index, m_140[index], textIndex);
    if (type == 0xb) {
        Func_E44D0(index, 3, 1);
        Func_E46D0(index, 0.0f, 4, 0xbf5);
        m_items[index].m_10[3]->colour = g_fe_4A3490;
        m_items[index].m_10[4]->colour = g_fe_4A3490;
    }
}

// FUNCTION: 0x000e7db0
// Colours (camera target colour, alpha `alpha`) and scales the two end sprites of every type-0 item.
void C_vt_003AB500::Func_E7DB0(float alpha, float scale)
{
    CVec4 c = *(const CVec4 *)g_feCameraTarget;
    c.w = alpha;
    for (int i = 0; i < m_138; i++) {
        if (m_1c8[i] == 0) {
            CFeSpriteDef *s = m_items[i].m_10[2];
            if (s) {
                s->m_2C = scale;
                s->colour = c;
            }
            s = m_items[i].m_10[4];
            if (s) {
                s->m_2C = scale;
                s->colour = c;
            }
        }
    }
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

// FUNCTION: 0x000e54f0
// Fills the row with one item per racer.
bool C_vt_003AB500::Func_E54F0()
{
    Func_E4A30();
    int count = g_raceState.numRacers;
    m_134 = 1;
    m_1c8[0x35] = 1;
    for (int i = 0; i < count; i++) {
        Func_E53E0(m_138, *((signed char *)&g_race + 0x2e0ba + i), i);
        m_138++;
    }
    Func_E4BD0(m_138, 0, 240.0f, 44.0f, 0.0f);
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

// FUNCTION: 0x000e6c40 ?Func_E6C40@C_vt_003AB500@@QAEXHHPAUCFeSpriteDef@@H@Z (NONMATCHING body and switch shape match; callee stand-ins wrong. esc15: the game's conventions are 0xE3F20 this=EDI/index=EDX, 0xE41A0 this=EDX/index=ECX/scale=XMM2, 0xE4340 this=EDX/index=ECX/spr=EBX/scale=XMM2, and this function takes this=ECX, type=EAX, index=ESI, spr=EBX; the harness stand-ins are currently inlined into it (they need __declspec(noinline)), and with noinline plus a first-use g_stubFast(index,this) they went to the stack: still open)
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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_fe_571A54;                                       // 0x00571a54
float g_fe_57198C;                                       // 0x0057198c
// ==== end datadefs ====
