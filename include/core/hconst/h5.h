// Header block H5 (411 TUs): screen layout, 640x480 with title-safe margins and 1/8 letterbox
// bands. Every including TU gets its own copy of each value, in this definition order (entries
// 1583-1593 of segment 94 for hud_007); kHudTextHeight is the copy-of-a-copy initialiser.
// Moved here from include/hud/screenlayout.h (the HUD pilot). See include/core/hconst.h.
#ifndef CORE_HCONST_H5_H
#define CORE_HCONST_H5_H

static float kScreenWidth       = 640.0f;
static float kScreenHeight      = 480.0f;
static float kScreenRight       = kScreenWidth - 30.0f;             // 610
static float kScreenBottom      = kScreenHeight - 22.0f;            // 458
static float kSafeMarginX       = 36.0f;                            // 5.625% of 640
static float kSafeMarginY       = 27.0f;                            // 5.625% of 480
static float kHudTextHeight     = kSafeMarginY;
static float kHudTop            = 36.0f;
static float kLetterboxTop      = kScreenHeight * 0.125f;           // 60
static float kLetterboxBottom   = kScreenHeight * 0.875f;           // 420
static float kLetterboxHeight   = kScreenHeight - kLetterboxBottom; // 60

#endif
