// Harness driver for src/hud/C_vt_003AB374.cpp (letterbox widget).
#include "hud/letterboxwidget.h"
#include "common/align.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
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
CPlayerInput **g_playerInputs;
float          g_padTime, g_worldTime;
bool           g_hudShowIcon;
CTexture      *g_2dTexture, *g_2dBoundTexture, *g_boostTexture;
unsigned int   g_2dBatchCount;

CTexture      *g_feArrowTexture[32];    // 0x00464654 (g_feTexture464658 = its element 1)
// esc441: escaped: the game re-reads it after the (leaf, this-writing) SetImage call in Rebuild 0x50A70.
void *volatile g_escFeTexture464658 = &g_feTexture464658;
void *volatile g_escHudFont = &g_hudFont;               // h16d: written by another TU (0x50A70 reads it again)
CVec2          g_uvTopLeft;             // 0x0056FD98
CVec2          g_uvBottomRight;         // 0x0056FDA0

CLetterboxWidget g_letterbox;           // 0x003FF2C8 (owned by the HUD manager TU)
CB3HUDComponent *g_widget = &g_letterbox;
float g_t;
bool g_in;
int g_a, g_b;

// 0x53300 (HudInitLayoutWidgetsA) is aligned and pads for Init (alignscan): call it from a provider so
// Init gets an aligned entry instead of realigning itself.
static __declspec(noinline) void InitLetterbox()
{
    ALIGN_PROVIDER();
    g_letterbox.Init(0, 0, 6);          // 0x5332F: push 0; eax=6; ecx=0; esi=this
}
// The game's second site, 0x53372 in the same caller, passes the same constants (esc156).
static __declspec(noinline) void InitLetterboxAgain()
{
    ALIGN_PROVIDER();
    g_letterbox.Init(0, 0, 6);          // 0x53372: push 0; eax=6; ecx=0; esi=this
    g_a = 1;                            // keeps /OPT:ICF from folding this helper into InitLetterbox
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i)
        InitLetterbox();
    else
        InitLetterboxAgain();
    g_widget->UpdateTransition(g_t, g_in, g_a, g_b);     // the vtable's slot 1
}
