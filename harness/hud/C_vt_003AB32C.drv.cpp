// Harness driver for src/hud/C_vt_003AB32C.cpp (pop-up bar widget pieces).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"

CRaceObj       g_race;
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CVec4          g_hudBarColour, g_hudColourHi, g_hudWhite, g_hudColourLo, g_hudColourMid;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime, g_frameTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

CVec2          g_2dCorners[508], g_2dUVs[508];
void *volatile harness_escape_pop[] = { &g_hudFont, g_2dCorners, g_2dUVs };

CHudWidget3AB32C g_widget;
CHudWidget *g_widgets[1] = { &g_widget };
float g_dt;
CHudSprite g_sprite;
CVec2 g_ext, g_scale, g_origin;
wchar_t g_buf[64];
CScoreMessage g_msg;
void *g_ctx;
int g_idx;

// Called the way 0x4EDC0 does: three CVec2 locals, the context pointer loaded from a field.
static __declspec(noinline) void CallSetBar(CHudSprite *spr, float a, float b, float c, void *ctx)
{
    CVec2 ext(0.0f, a);
    CVec2 scale(b, 0.0f);
    CVec2 origin(c, a);
    spr->SetPopupBar(&origin, &ext, &scale, ctx);
}

static __declspec(noinline) void CallLayout(const UTF16 *text, const CHudSprite *spr, float a, float b)
{
    CVec2 scale(a, b);
    CVec2 offset(b, a);
    g_idx = LayoutSlantedText(&scale, &offset, text, spr);      // 0x4E7E0, from the aligned 0x4E450
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    CallLayout(g_buf, &g_sprite, g_dt, g_dt + 1.0f);
    switch (i) {
    case 0: CallSetBar(&g_sprite, g_dt, g_dt + 1.0f, g_dt * 2.0f, g_ctx); break;    // 0x4EEC2
    case 2: g_widget.Init(0, 8, 2); break;                                          // 0x53345
    case 1: FormatScoreLine(g_idx, g_buf, 0x40, &g_msg); break;                     // 0x4E774
    }
    g_widgets[0]->Update(g_dt);
    g_widgets[0]->SetFade(g_dt, g_idx != 0, g_idx, g_idx + 1);      // vtable slot 1
}
