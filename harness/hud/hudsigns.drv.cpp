// Harness driver for src/hud/hudsigns.cpp (sign textures, CB3HUDComponent base methods).
#include "hud/hudwidget.h"
#include "common/pin.h"

static CVec4 *volatile g_aligned4;

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;
CTextBank     *g_textBank;
CFont         *g_hudFont;
CRaceState     g_raceState;
CPlayerCar     g_playerCars[2];
int            g_numPlayers;
float          g_hudGridRight, g_hudGridLeft;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9], g_hudSlideDirs[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CTexDict      *g_hudTextures;
void *volatile harness_escape_hudTextures = &g_hudTextures;   // written elsewhere in the game (the HUD set-up loads it)
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

int g_signA[20], g_signTex[32], g_signTail[7], g_signMem[41], g_strikePipLayers[17];
CTexture *g_signFlare, *g_signHealth, *g_signCore, *g_signHud, *g_signBits, *g_signElement, *g_signStars;
extern const char *const g_signNames[17];
const char *const g_signNames[17] = { "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "a8", "a9", "a10", "a11", "a12", "a13", "a14", "a15", "a16" };
static void (*volatile g_fp4dd)();
const void *volatile g_esc4dd[2];
// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_esc4dd[0] = buf;
    g_esc4dd[1] = fmt;
    g_fp4dd();
    buf[0] = 0;
    return 0;
}
PIN_FUNC(sprintf);
extern void HudResetSigns();
bool HudLoadSignTextures();
// 0x4DA90 is called from 0x526C0, an `and esp,-16` frame.
static __declspec(noinline) void CallResetSigns() { CVec4 al_v; al_v.x = 1.0f; al_v.y = 2.0f; al_v.z = 3.0f; al_v.w = 4.0f; g_aligned4 = &al_v; HudResetSigns(); }

// A widget like the game's (the base methods are reached from 19 Init call sites, the vtable and
// three SetVisible / AdjustScalingForSplitScreen callers).
class CTestWidget : public CB3HUDComponent
{
public:
    virtual void Update(float dt);
    bool Init(int player, int anchor, int flags);
    void Fade(float t, bool in);
    int  m_pad[8];
};
void CTestWidget::Update(float dt) { m_pad[0]++; }
// 0x51650-style Init: CB3HUDComponent::Init(1, player, 4, 1, anchor, flags), this in ESI.
bool CTestWidget::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(1, player, 4, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    return true;
}
// 0x4EF50-style fade override: calls SetVisible with this in EDI and the flag in EBX.
void CTestWidget::Fade(float t, bool in)
{
    if (t == 0.0f)
        SetVisible(in);
    m_pad[1] = in;
    m_root->colour.w = t;
}

CTestWidget g_testWidgets[3];
CB3HUDComponent *g_widgets[3] = { &g_testWidgets[0], &g_testWidgets[1], &g_testWidgets[2] };
float g_t, g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    switch (i) {
    case 99: CallResetSigns(); break;   // 0x52A91
    case 98: HudLoadSignTextures(); break;      // 0x6362A
    case 0: g_testWidgets[0].Init(0, 7, 1); break;
    case 1: g_testWidgets[1].Init(1, 5, 2); break;
    case 2: g_testWidgets[2].Fade(g_t, i == 2); break;
    }
    g_widgets[i % 3]->UpdateTransition(g_t, i != 0, 0, 1);       // 0x4D897: through the vtable
    g_widgets[i % 3]->Slot2(true, 2, 3);
    g_widgets[i % 3]->Update(g_dt);
}
