// render2d_r559: the game's source file of row 559 of config/xcu/header_profiles.csv, so far only its constants and the table of its text callbacks (q37x). Its
// functions 0x1C17A0-0x1C1BF0 still stand in render2d_005.cpp (config/xcu/row_functions.csv).
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"           // PFN_FeSpriteDraw

// The file's own constants, in the game's order (0x3A7AD8). No reader of the numbers is known.
const float krStyledTextValueA0 = 0.6f;
extern PFN_FeSpriteDraw const g_2dTextDraw[] = {        // 0x003A7ADC: text by style (plain, shadow, outline); SetupText 0x1C1BF0 picks one
    (PFN_FeSpriteDraw)Draw2DTextA,              // 0x1C2080
    (PFN_FeSpriteDraw)Draw2DTextShadowA,        // 0x1C2110
    (PFN_FeSpriteDraw)Draw2DTextOutlineA,       // 0x1C2210
};
const float krStyledTextValueA1 = 0.0f;
const float krStyledTextLowA    = -3.0f;
const float krStyledTextHighA   = 3.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants559(float r) { return r * krStyledTextValueA0 + r * krStyledTextValueA1 + r * krStyledTextLowA + r * krStyledTextHighA; }
