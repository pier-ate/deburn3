// Harness driver for src/hud/hud_002.cpp (countdown widget).
#include "hud/countdownwidget.h"

// Stand-ins for globals owned by other TUs.
CRaceObj       g_race;                  // 0x004A71A0 (current, sub)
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
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

// Refresh (0x4FA10, this=EBX) is not decompiled: a stand-in that keeps `this` in EBX
// (used twice after an opaque call).
static void (*volatile g_refreshClobber)();
static volatile int g_refreshN, g_refreshM, g_refreshSink;
void CCountdownWidget::Refresh()
{
    for (int i = 0; i < g_refreshN; i++)
        for (int j = 0; j < g_refreshM; j++) {
            g_refreshClobber();
            g_refreshSink = i + j;
        }
    m_text[0] = (wchar_t)m_slot;
    m_text[1] = (wchar_t)m_racer;
}

CCountdownWidget g_countdownWidget;     // 0x003FDF70
CHudWidget *g_widget = &g_countdownWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 1)
        g_countdownWidget.Init(0, 0, 3, false);     // 0x53488: push 0; eax=3; ecx=0; edi=0
    else if (i == 2)
        g_countdownWidget.Init(0, 0, 3, true);      // 0x534BC
    g_widget->Update(g_dt);
}
