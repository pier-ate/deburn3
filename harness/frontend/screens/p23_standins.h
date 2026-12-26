// Shared stand-ins for the p23_fe screen harnesses (include after screen_standins.h and the p23_fe.h
// header). Select the pieces with P23_* before including.
//   P23_TABLES    the static .data tables 0xCB470's callers pass by address
//   P23_ICONSETUP 0xCB470 C_vt_003AB5B0::Setup (this and 7 stack args, count=EAX, colours=EDX, ret 0x1C)
//   P23_FADERUPD  0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI)
//   P23_HELPTEXT  0xCAD00 CB3HelpBarComponent::SetText (this=EDI, three stack args, width=XMM0, ret 0xC)
//   P23_C9F50     0xC9F50 CB3HelpBarComponent::Func_C9F50 (this=ECX)
//   P23_D5DD0     0xD5DD0 C_vt_003AB598::Func_D5DD0 (this=EBX)
#ifndef HARNESS_P23_STANDINS_H
#define HARNESS_P23_STANDINS_H

#include "frontend/p23_fe.h"

#ifdef P23_TABLES
float g_fe_404670[8], g_fe_404678[8], g_fe_404680[8], g_fe_4A2E10[8], g_fe_4046A0[8], g_fe_404690[8];
float g_fe_403D70[8], g_fe_403D78[8], g_fe_403D80[8], g_fe_4A2D20[8], g_fe_403DA0[8], g_fe_403D90[8];
void *volatile g_p23TableEsc[] = { g_fe_404670, g_fe_404678, g_fe_404680, g_fe_4A2E10, g_fe_4046A0, g_fe_404690,
                                   g_fe_403D70, g_fe_403D78, g_fe_403D80, g_fe_4A2D20, g_fe_403DA0, g_fe_403D90 };
#endif

#ifdef P23_ICONSETUP
static void __fastcall P23SinkFast(int a, int b) { g_ssSink[8] = a + b; g_ssClob2(); }
PIN_FUNC(P23SinkFast);
bool C_vt_003AB5B0::Setup(const float *colours, int count, const int *ids, const float *a, const float *b,
                          const float *c, const float *d, const float *e)
{
    CONV_STACK_THIS();
    CONV_STACK(ids);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    CONV_STACK(e);
    SS_NEED();
    g_ssSink[7] = count;
    P23SinkFast(0, (int)colours);
    g_ssSink[9] = (int)ids + (int)a + (int)b + (int)c + (int)d + (int)e + (int)this;
    return true;
}
#endif

#ifdef P23_FADERUPD
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    SS_NEED();
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::Update()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
#endif

#ifdef P23_HELPTEXT
void CB3HelpBarComponent::SetText(const unsigned short *text, bool a, bool b, float width)
{
    CONV_STACK(text);
    CONV_STACK(a);
    CONV_STACK(b);
    SS_NEED();
    char *p = (char *)this;
    g_ssF[0] = width;
    g_ssClob();
    for (int i = 0; i < 4; i++) {
        g_ssClob();
        g_ssSink[30] += p[i];
    }
    g_ssSink[31] = p[0x6d];
    g_ssSink[0] = (int)text + a + b;
}
#endif

#ifdef P23_C9F50
bool CB3HelpBarComponent::Func_C9F50()
{
    SS_NEED();
    g_ssSink[10] <<= (int)this;
    g_ssClob();
    return true;
}
#endif

#ifdef P23_D5DD0
bool C_vt_003AB598::Func_D5DD0()
{
#ifdef P23_D5DD0_EBX
    // esc328: two locals live across calls (more uses than `this`) take ESI/EDI, so `this` (never written)
    // arrives directly in EBX as in the game (the moviegains Func_BFCB0 recipe).
    m_active = true;
    int a = g_ssSink[40];
    int b = g_ssSink[41];
    g_ssClob();
    g_ssSink[24] = (int)this + a;
    g_ssClob();
    g_ssSink[25] = a * b;
    g_ssClob();
    g_ssSink[42] = a - b + (int)this;
    g_ssSink[43] = a ^ b;
    g_ssClob();
    g_ssSink[44] = a | b;
    return true;
#endif
#ifdef P23_D5DD0_SHAPE
    // esc304: the game's body shape (this=EBX kept across calls, member stores, an escaped CVec2).
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    int root = g_feFade.m_texDict.m_textureId;
    int top = layer + 1;
    if (g_ssSink[21]) {
        m_barA = g_feFade.m_texDict.Alloc(root, layer);
        m_barB = g_feFade.m_texDict.Alloc(root, layer);
    }
    m_iconA = g_feFade.m_texDict.Alloc(root, top);
    CVec2 pos(30.0f, 22.0f);
    g_ssSink[18] = (int)&pos;
    g_ssClob();
    m_iconB = (CFeSpriteDef *)g_ssSink[20];
    g_ssClob();
    return true;
#endif
    SS_NEED();
    g_ssSink[18] = (int)this;
    int x = g_ssSink[19] + 1;
    int y = g_ssSink[19] + 2;
    g_ssClob();
    g_ssSink[20] = x;
    g_ssSink[21] = y;
    g_ssClob();
    g_ssSink[22] = x + y + (int)this;
    g_ssSink[23] = (int)this + x;
    g_ssSink[24] = (int)this + y;
    return true;
}
#endif

#ifdef P23_OPEN
// 0xB9620 CB3BackgroundComponent::Open: this and mode on the stack, ret 8 (the original holds an aligned local).
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    SS_NEED();
    g_ssClob();
    m_style = (char)mode;
    return true;
}
#endif

#ifdef P23_EF170
#include "frontend/C_vt_003AB4C8.h"
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    SS_NEED();
    g_ssSink[3] = (int)header;
    g_ssSink[11] = header->columns;
    g_ssF[1] = centreX;
    XmmBusy1();
    g_ssF[2] = centreX;
    g_ssSink[4] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[5] = (int)this;
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC (`on` is a full int).
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    SS_NEED();
    g_ssF[3] = scale;
    XmmBusy5();
    g_ssF[4] = scale;
    g_ssSink[6] = item + on;
    g_ssClob();
}
#endif

#ifdef P23_F141400
// 0x141400 CSfxPlayer::Func_141400: this=EAX; calls out.
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
#endif

#endif
