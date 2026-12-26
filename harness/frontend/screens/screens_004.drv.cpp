// Harness driver for src/frontend/screens/screens_004.cpp (0x72600 CScreenView0D78::Show).
#define SS_GLOBALS
#define SS_FADE
#define SS_R7B
#define SS_REFRESH
#define SS_ALLOC
#define SS_D4700
#define SS_PROMPTTEXTS
#include "screen_standins.h"
#include "frontend/p17_fe.h"
#include "frontend/fetitle.h"
#include "core/textbank.h"

CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
float g_fe_5707B0, g_fe_5707EC;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5707B0, g_fe_5707EC
// esc312: re-escaped g_feFade.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_s004Esc[] = { /* esc284: g_promptButtons unescaped (game W0 A0) */ &g_feFade.m_startFlag,
                               &g_feFade.m_timer, &g_feFade.m_phase, &g_feFade.m_texDict.m_textureId, &g_feFade.m_screen };
static CVec4 *volatile g_s004V16;

static CVec4 *volatile g_s004Align16;
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned local.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v16; g_s004Align16 = &v16;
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
// 0xC7F10: this=EAX, pivot=ECX, anchor=EDX (caller-pop), realigns.
// esc431 tried C_vt_003ABF14.drv.cpp's esc421 leaf form (conv SAME there; this opaque-call form comes out
// this=EAX, pivot=ESI, anchor=EDI): 0x72600 27 -> 27, reverted. esc601: leaf form kept (conv SAME) with the
// caller passing anchor=&box.z, pivot=&box.x (the game's EDX/ECX): 27 -> 25.
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    SS_NEED();
    CVec2 size(g_ssF[0], g_ssF[1]);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    pos = *anchor - *pivot * size;
    this->size = size;
    draw = 0;
}

extern "C" __declspec(dllexport) bool HarnessEntry(int a, int b)
{
    return Screen0D78().Show(a, b);
}
