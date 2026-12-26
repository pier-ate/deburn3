// Screen layout, 640x480 with title-safe margins and letterbox bars of 1/8 (block H5, 417 files).
#ifndef CORE_CONSTS_SCREEN_H
#define CORE_CONSTS_SCREEN_H

const int   knScreenWidth  = 640;
const int   knScreenHeight = 480;

const float krRightMargin      = 30.0f;
const float krBottomMargin     = 22.0f;
const float krPromptMargin     = 30.0f;     // optional: segments 95, 100, 284
const float krHudShadowOffset  = 1.2f;      // optional: segment 85 (hudsigns.cpp)
const float krSafeMarginHeight = 27.0f;
const float krSafeMarginWidth  = 36.0f;
const float krHudIconHeight    = 56.0f;     // the next nine are optional: 7 HUD files, segments 87-105
const float krHudIconWidth     = 40.0f;
const float krHudScaleA        = 1.5f;
const float krHudScaleB        = 1.5f;
const float krHudScaleC        = 1.5f;
const float krHudGap           = 5.0f;
const float krHudPanelHeight   = 47.0f;
const float krHudTextScale     = 1.25f;
const float krHudShade         = 0.1f;
const float krTopBarShare      = 0.125f;
const float krBottomBarShare   = 0.875f;
const float krHudPanelWidth    = 174.0f;    // optional: segment 105
const float krHudPanelGap      = 27.0f;     // optional: 10 files

const float krScreenWidth              = (float)knScreenWidth;                              // 640
const float krGameScreenHeightInLines  = (float)knScreenHeight;                             // 480
const float krScreenRight              = krScreenWidth - krRightMargin;                     // 610
const float krScreenBottomY            = krGameScreenHeightInLines - krBottomMargin;        // 458
const float krSafeBorderX              = krSafeMarginWidth;                                 // 36
const float krOverscanMarginY          = krSafeMarginHeight;                                // 27
const float krSubtitleRowHeight        = krOverscanMarginY;                                 // 27
const float krHudTextTop               = krSafeMarginWidth;                                 // 36
const float krLetterboxTopBarHeight    = krGameScreenHeightInLines * krTopBarShare;         // 60
const float krLetterboxBottomBarTop    = krGameScreenHeightInLines * krBottomBarShare;      // 420
const float krLetterboxBottomBarHeight = krGameScreenHeightInLines - krLetterboxBottomBarTop;   // 60

#endif
