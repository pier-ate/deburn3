// Screen-layout header constants: block H5 of docs/research/xcu-segmentation.md.
//
// Every including TU gets its own dynamically initialised copy of each value, in this definition
// order (entries 1583-1593 of seg 94), and code loads the TU's copy from memory instead of
// folding it: `mov edx,[0x54F884]; push edx` at 0x51708 pushes kSafeMarginY. A `const float`
// with a literal initialiser is folded by the front end (`push 0x41D80000`), so these are written
// as non-const `static float`s. That also explains the literal-copy initialisers
// (`movss xmm0,[27.0]; movss [g],xmm0`) and the copy-of-a-copy ones (kHudTextHeight).
// Names are placeholders except the obvious ones.
//
// MERGE ITEM: this header is shared by ~411 TUs (not only the HUD); it should move to a common
// include/ location. Blocks H1-H4 (1/2^32; 98.4985/123.7237; 22.352; 5.0/0.001) are included
// before it by the HUD TUs and are not defined here yet.
#ifndef HUD_SCREENLAYOUT_H
#define HUD_SCREENLAYOUT_H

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
