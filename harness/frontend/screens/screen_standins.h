// Shared stand-ins for the front-end screen harnesses (wave 4, W4B): the widget calls every
// screen makes, shaped to the original conventions (convprobe xbe, docs/research/ltcg-conventions.md).
// Include from ONE file per harness case after selecting the pieces:
//   SS_GLOBALS    g_screenMgr / g_widgetMgr as raw storage, the front-end globals, g_race, g_textBank
//   SS_FADE       0x63670 CFeFade::Reset (this=EAX, calls out)
//   SS_PLAY       0x141010 CSfxPlayer::Play (channel=EAX, the rest on the stack, ret 0x18)
//   SS_OPEN       0xB9620 C_vt_003AB4F0::Open (this and mode on the stack, ret 8)
//   SS_SETTEXT    0xC9240 C_vt_003AB490::SetText (this=ECX, style=EAX, text on the stack, ret 4)
//   SS_REFRESH    0xD3AF0 C_vt_003AB4A0::Refresh (this=EDI)
//   SS_D4700      0xD4700 C_vt_003AB5D0::Func_D4700 (this, a, b on the stack, c=EDX, ret 0xC)
//   SS_D5AD0      0xD5AD0 C_vt_003AB5D0::Release (virtual slot 1, called directly: this=ECX)
//   SS_SETPROMPT  0xCBDE0 C_vt_003AB5A0::SetPrompt (this on the stack, prompt=ESI, ret 0x10)
//   SS_PROMPTTEXTS 0xCBE40 C_vt_003AB5A0::SetPromptTexts (this=ECX, flag=AL, 5 stack, ret 0x14)
//   SS_POLL       0xCD2A0 C_vt_003AB5A0::Poll (this=EDI, player/accept on the stack, ret 8)
//   SS_ALLOC      0x1C6850 CFeTexDict::Alloc (this=ECX, layer=EAX, parent on the stack, ret 4)
//   SS_SETUPRECT  0x1C18A0 CFeSpriteDef::SetupRect (this on the stack, size=ECX, pivot=EDX,
//                 anchor=ESI, colour on the stack, ret 8)
#ifndef HARNESS_SCREEN_STANDINS_H
#define HARNESS_SCREEN_STANDINS_H

#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_ssClob)();
static void (*volatile g_ssClob2)();
static volatile int g_ssSink[32];

#ifdef SS_GLOBALS
extern "C" char g_screenMgrStorage[0xDD70];
extern "C" char g_widgetMgrStorage[0x7640];
char g_screenMgrStorage[0xDD70];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
CFeFade    g_feFade;
void      *g_feCurrentScreen;
float      g_feScreenTimer;
int        g_feScreenPhase;
bool       g_feFlag_55927D;
bool       g_feFlag_55927E;
bool       g_feFlag_55927F;
CRaceObj   g_race;
CTextBank *g_textBank;
int        g_fe_557A68;
int        g_fe_557A6C;
float      g_fe_557838;
CSfxPlayer g_sfx;
int        g_feTextureId;
CFeHeapLayer *g_feHeapLayers;
CFeTexDict g_feTexDict;
// These globals sit inside objects whose addresses escape in the game, so LTCG may not reorder
// accesses to them (wave1-world-modes-fe.md rule 6).
void *volatile g_ssEscape[] = { &g_sfx, &g_fe_557A6C, &g_fe_557A68, &g_race, &g_feHeapLayers };
#endif

#ifdef SS_FADE
void CFeFade::Reset() { char *data = (char *)this; data[0] = 0; data[1] = 0; g_ssClob(); }
#endif

#ifdef SS_PLAY
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_ssSink[0] = channel;
    g_ssClob2();
    g_ssSink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
#endif

#ifdef SS_OPEN
bool C_vt_003AB4F0::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
#endif

#ifdef SS_SETTEXT
void C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_ssSink[3] = style;
    g_ssSink[4] = (int)this;
    g_ssClob();
    g_ssSink[5] = (int)text;
}
#endif

#ifdef SS_REFRESH
void C_vt_003AB4A0::Refresh()
{
    volatile int *p = &g_ssSink[g_ssSink[6]];
    g_ssClob();
    p[0] = (int)m_0c;
    g_ssClob();
    p[1] = (int)m_10;
}
#endif

#ifdef SS_D4700
// c=EDX: its first use is the second argument of a pinned __fastcall.
static void __fastcall SsSinkFast(int a, int b) { g_ssSink[8] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkFast);
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    SsSinkFast(0, c);
    g_ssSink[9] = a + b + (int)this;
}
#endif

#ifdef SS_D5AD0
void C_vt_003AB5D0::Release() { g_ssClob(); m_active = false; }
#endif

#ifdef SS_SETPROMPT
void C_vt_003AB5A0::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(text);
    CONV_STACK(style);
    CONV_STACK(flag);
    g_ssClob();
    g_ssSink[10] = prompt;
    g_ssSink[11] = prompt + (int)text + style + flag;
}
#endif

#ifdef SS_PROMPTTEXTS
void C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                                   const unsigned short *button2, int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    g_ssSink[12] = flag;
    g_ssSink[13] = (int)this;
    g_ssClob();
    g_ssSink[14] = prompt + (int)text + (int)button1 + (int)button2 + style;
}
#endif

#ifdef SS_POLL
int C_vt_003AB5A0::Poll(char player, bool accept)
{
    // A local live across the calls takes ESI, leaving EDI to `this` (ltcg-conventions R3).
    CONV_STACK(player);
    CONV_STACK(accept);
    volatile int *p = &g_ssSink[g_ssSink[17]];
    g_ssClob();
    p[0] = (int)this + player + accept;
    g_ssClob();
    p[1] = (int)this;
    return p[2];
}
#endif

#ifdef SS_ALLOC
CFeSpriteDef *CFeTexDict::Alloc(int layer, int parent)
{
    CONV_STACK(parent);
    g_ssSink[18] = layer;
    g_ssSink[19] = (int)m_layers;
    g_ssSink[20] = parent;
    return (CFeSpriteDef *)g_ssSink[21];
}
#endif

#ifdef SS_SETUPRECT
// size=ECX and pivot=EDX through a pinned __fastcall; anchor used twice after the call (ESI).
static void __fastcall SsSinkPair(const CVec2 *a, const CVec2 *b) { g_ssSink[22] = (int)a + (int)b; g_ssClob(); }
PIN_FUNC(SsSinkPair);
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    CONV_STACK_THIS();
    CONV_STACK(colour);
    SsSinkPair(size, pivot);
    g_ssSink[23] = *(const int *)&anchor->x;
    g_ssClob();
    g_ssSink[24] = *(const int *)&anchor->y + (int)colour + (int)this;
}
#endif

#endif
