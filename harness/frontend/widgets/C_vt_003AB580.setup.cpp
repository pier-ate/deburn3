// Stand-ins for src/frontend/widgets/C_vt_003AB580.cpp's Setup (p343_fron; 0xCD350).
#include "frontend/C_vt_003AB580.h"
#include "frontend/fetally.h"
#include "frontend/fecommon.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include "common/conv.h"

static void (*volatile g_stClob)();
static volatile int g_stSink[8];
static volatile float g_stSinkF;

unsigned short  *g_feTextHeap;
float            g_hudGridRight;
float            g_hudGridLeft;
char             g_feCameraTarget[16];
CTextBank       *g_textBank;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_hudGridRight, g_hudGridLeft
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// h6w: &g_textBank escaped again, as in the whole-program link (0xCD350 8 -> MATCH; esc567 had dropped it for 74 -> 68
// while the source was still wrong).
void *volatile g_stEscape[] = { &g_feTexDict.m_textureId, g_feCameraTarget, &g_feTextHeap, &g_textBank };

void DrawSplitBar(CHudSprite *spr, void *ctx) { g_stSink[2] = (int)spr; }

// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4).
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    g_stSink[3] = layer;
    g_stSink[4] = (int)m_layers;
    g_stSink[5] = parent;
    return (CFeSpriteDef *)g_stSink[6];
}

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_stSink[0] = *(int *)font;
    g_stSink[0] += *text;
    g_stClob();
    g_stSinkF = *(float *)font;
    g_stSinkF = *(float *)font + 1.0f;
    g_stSinkF = *(float *)font + 2.0f;
    g_stSinkF = *(float *)font + 3.0f;
    g_stSinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_stSink[0]; i++)
        g_stClob();
}
