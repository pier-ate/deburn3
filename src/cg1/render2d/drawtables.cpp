// 2D/UI rendering library: the draw-callback tables of the text and rectangle set-up functions (.rdata).
// Data only, no function of its own, and no harness: the per-TU harness drivers define stand-in tables.
//
// esc692: these tables are what takes the address of the callbacks in the game. Without them in the
// whole-program link nothing referenced Draw2DTextShadowA/B or DrawFeTwoToneRect/B except through the tables'
// undefined stand-ins, so LTCG gave the four a register convention (sprite in EAX, ctx in ESI / ECX) where the
// game has plain cdecl callbacks.
#include "frontend/feicons.h"           // PFN_FeSpriteDraw, g_2dTextDraw, g_2dTextDrawB
#include "frontend/fesprite.h"          // Draw2DText*

struct CHudSprite;
struct CFeTextBoxCtx;
void Draw2DTextBoxA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);         // 0x1C2BC0 (render2d_005.cpp)
void Draw2DTextBoxShadowA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);   // 0x1C2D90
void Draw2DTextBoxOutlineA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);  // 0x1C3020
void HudDrawFontText(CHudSprite *spr, void *ctx);           // 0x1C5330 (render2d_005.cpp)
void DrawFeTwoToneRect(CFeSpriteDef *spr, void *ctx);       // 0x1C6020 (render2d_006.cpp)
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx);      // 0x1C61A0 (render2d_006.cpp)
extern PFN_FeSpriteDraw g_2dRectDraw[];                     // declared non-const in render2d_006.cpp

// 0x003A7ADC: text draw callbacks by style (plain, shadow, outline); SetupText 0x1C1BF0 picks one.
extern PFN_FeSpriteDraw const g_2dTextDraw[] = {
    (PFN_FeSpriteDraw)Draw2DTextA,              // 0x1C2080
    (PFN_FeSpriteDraw)Draw2DTextShadowA,        // 0x1C2110
    (PFN_FeSpriteDraw)Draw2DTextOutlineA,       // 0x1C2210
};

// 0x003A7B18: text-box draw callbacks by style (SetupTextBox).
extern PFN_FeSpriteDraw const g_2dTextBoxDraw[] = {
    (PFN_FeSpriteDraw)Draw2DTextBoxA,           // 0x1C2BC0
    (PFN_FeSpriteDraw)Draw2DTextBoxShadowA,     // 0x1C2D90
    (PFN_FeSpriteDraw)Draw2DTextBoxOutlineA,    // 0x1C3020
};

// 0x003A7B80: the second set (the font-text set-up). Slot 2 is also read alone as g_hudFontTextDraw 0x3A7B88.
extern PFN_FeSpriteDraw const g_2dTextDrawB[] = {
    (PFN_FeSpriteDraw)Draw2DTextB,              // 0x1C51A0
    (PFN_FeSpriteDraw)Draw2DTextShadowB,        // 0x1C5230
    (PFN_FeSpriteDraw)HudDrawFontText,          // 0x1C5330
};

// 0x003A7BCC: two-tone rectangle callbacks by style (SetupScaledRect).
PFN_FeSpriteDraw g_2dRectDraw[] = {
    DrawFeTwoToneRect,                          // 0x1C6020
    DrawFeTwoToneRectB,                         // 0x1C61A0
};
