// Harness driver for src/hud/letterbox.cpp (letterbox widget).
#include "hud/letterboxwidget.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9], g_hudSlideDirs[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

// esc441: escaped: the game re-reads it after the (leaf, this-writing) SetImage call in Rebuild 0x50A70.
void *volatile g_escFeTexture464658 = &g_backdropTexture;
void *volatile g_escHudFont = &g_graphicsManager.m_font;               // h16d: written by another TU (0x50A70 reads it again)
float g_titleRectFar = 1.0f;
extern const CTexRect kTitleRect(0.0f, 0.0f, g_titleRectFar, g_titleRectFar);    // 0x0056FD98 (q15x: background.cpp's)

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
