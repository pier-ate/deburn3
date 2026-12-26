// Stand-ins for 0xEB5E0 (dds2, from ddc's harness): the CRT _stricmp (0x244C51, non-LTCG, cdecl), Draw2DTextB
// (0x1C51A0, only its address is taken) and the g_graphicsManager.m_fontSmall escape (the game loads it after stores through pointers).
#include "frontend/fesprite.h"
#include "render/graphicsmgr.h"

// _stricmp: widgets_007.stricmp.nogl.cpp (esc359); Draw2DTextB: widgets_007.r2d5.cpp (j1x)

struct CFont;
void *volatile g_fontSmallEscape[] = { &g_graphicsManager.m_fontSmall };
