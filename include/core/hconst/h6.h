// Header block H6 (216 TUs, always after H4): the HUD/front-end layout on a 16-pixel grid
// (40x30 cells, 64x32 elements). It has its own 640x480 copy. Decoded from segment 231
// (screens_031, entries 7208-7233): the `/ 16.0f` divisions are compiled as `* 0.0625`, and
// `(w / 16) / 64` as two multiplies (VC 7.1 float reassociation, pilot-hud.md rule 10).
// Names are placeholders. See include/core/hconst.h.
#ifndef CORE_HCONST_H6_H
#define CORE_HCONST_H6_H

static float kLayoutWidth       = 640.0f;
static float kLayoutHeight      = 480.0f;
static float kLayoutCentreX     = 320.0f;
static float kLayoutCentreY     = 240.0f;
static float kLayoutRight       = kLayoutWidth - 30.0f;             // 610
static float kLayoutBottom      = kLayoutHeight - 22.0f;            // 458
static float kLayoutRightInner  = kLayoutRight - 30.0f;             // 580
static float kLayoutH6_2_5a     = 2.5f;
static float kLayoutH6_2_5b     = 2.5f;
static float kGridSpanX         = kLayoutWidth + 16.0f;             // 656
static float kGridSpanY         = kLayoutHeight + 16.0f;            // 496
static float kGridCellsSpanX    = kGridSpanX / 16.0f;               // 41
static float kGridCellsSpanY    = kGridSpanY / 16.0f;               // 31
static float kGridInvCell       = 1.0f / 16.0f;
static float kGridElemsX        = kLayoutWidth / 16.0f / 64.0f;     // 0.625
static float kGridElemsY        = kLayoutHeight / 16.0f / 32.0f;    // 0.9375
static float kGridCellsX        = kLayoutWidth / 16.0f;             // 40
static float kGridCellsY        = kLayoutHeight / 16.0f;            // 30
static float kElemWidth         = 64.0f;
static float kElemHeight        = 32.0f;
static float kElemWidthCopy     = kElemWidth;
static float kElemTop           = kLayoutHeight - kElemWidth;       // 416
static float kElemTop2          = kElemTop - kElemHeight;           // 384
static float kGridRowLast       = kGridCellsY - 4.0f;               // 26
static float kGridFour          = 4.0f;
static float kGridRowLast2      = kGridRowLast - 2.0f;              // 24

#endif
