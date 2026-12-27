// render2d_r563: the game's source file of row 563 of config/xcu/header_profiles.csv, so far only its constants and the table of its text callbacks (q37x). Its
// functions 0x1C4750-0x1C4F40 still stand in render2d_005.cpp (config/xcu/row_functions.csv).
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"           // PFN_FeSpriteDraw
struct CHudSprite;
void HudDrawFontText(CHudSprite *spr, void *ctx);                   // 0x1C5330 (include/hud/awardswidget.h, which clashes with feicons.h)

extern PFN_FeSpriteDraw const g_2dTextDrawB[] = {       // 0x003A7B80: the second set (the font-text set-up); slot 2 is also read alone as g_hudFontTextDraw 0x3A7B88
    (PFN_FeSpriteDraw)Draw2DTextB,              // 0x1C51A0
    (PFN_FeSpriteDraw)Draw2DTextShadowB,        // 0x1C5230
    (PFN_FeSpriteDraw)HudDrawFontText,
};
const float krStyledTextValueB0 = 0.0f;         // no reader known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants563(float r) { return r * krStyledTextValueB0; }
