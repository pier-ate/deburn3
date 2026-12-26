// Event / vehicle picker CB3SatNavComponent (g_widgetMgr+0x70) and its flash sprites
// (config/tu_split.csv tu 316, 0xD6600-0xE21D0, .CRT$XCU segment 301: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"

const float krSixTenths = 0.6f;         // stands in front of layout.h in five files (rows 297, 304, 309, 315, 327): a header's, use unknown

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"       // Draw2DTextB
#include "frontend/C_vt_003AB5D8.h"
#include "game/savegame.h"
#include "core/maths.h"
#include "frontend/feicons.h"
#include "frontend/feview.h"
#include "core/conv.h"
#include "core/vec4init.h"
#include "core/assign.h"            // AssignRef (Func_DC3E0)
#include "net/fesprites.h"
#include "net/netsession_min.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "game/raceobj.h"
#include "camera/screenlayout.h"     // GetLayoutPoint
#include "camera/tracktables.h"       // GetTrackPoint
#include "camera/trackpointslot.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"          // g_audioTime
#include "cg1/uilist.h"
#include "game/eventrequest.h"
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "assets/trackregion.h"      // EventTrackRegion (Func_D6D20)
#include "frontend/randomunlock.h"   // IsLocked
#include "cg1/fenode.h"              // CFeNode (Release)
#include "hud/hudwidget.h"           // CHudSprite::SetPromptText (Func_DA0B0)

// The file's own constants, in the game's order (row 315 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krZoomStart        = 0.5f;
const float krZoomMiddle       = 0.5f;
const float krZoomFull         = 1.0f;
const float krZoomLineWidth    = 0.2f;
const float krPickerSpare0     = 60.0f;
const float krMarkerOffsetX    = 35.0f;
const float krMarkerOffsetY    = -15.0f;
const float krMapPieceWidth    = 512.0f;
const float krMapPieceHeight   = 512.0f;
const float krMapWidth         = 640.0f;
const float krMapHeight        = 416.0f;
const float krMapStripWidth    = 400.0f;
const float krSlideOvershoot   = 2.0f;
const float krListMargin       = 16.0f;
const float krListSpare        = 0.0f;
const float krListLeft         = -48.0f;
const float krBarTileWidth     = 64.0f;
const float krFirstEntryY      = 144.0f;
const float krEntryIconPixels  = 26.0f;
const float krEntryIconGap     = 5.0f;
const float krEntrySpare0      = 19.0f;
const float krEntryInset       = 21.0f;
const float krEntryRowGap      = 3.0f;
const float krEntrySweep       = 0.9f;
const float krMoveStart        = 0.0f;
const float krMoveInTime       = 0.3f;
const float krBoxGrowTime      = 0.4f;
const float krBoxHoldTime      = 0.2f;
const float krBoxShrinkTime    = 0.8f;
const float krBoxFadeTime      = 0.4f;
const float krPanelInTime      = 0.3f;
const float krPanelOutTime     = 0.3f;
const float krPanelFadeTime    = 0.4f;
const float krPanelSpeedPixels = 80.0f;
const float krPanelLeftMargin  = 32.0f;
const float krIntroStepA       = 0.1f;
const float krIntroStepB       = 0.1f;
const float krIntroStepC       = 0.0f;
const float krIntroStepD       = 0.3f;
const float krIntroStepE       = 0.025f;
const float krIntroStepF       = 0.0f;
const float krIntroStepG       = 0.0f;
const float krIntroStepH       = 0.4f;
const float krIntroStepI       = 0.0f;
const float krIntroStepJ       = 0.5f;
const float krIntroStepK       = 0.5f;
const float krIntroStepL       = 0.3f;
const float krCursorSpare      = 40.0f;
const float krCursorSpareB     = 4.0f;
const float krCursorBarWidth   = 12.0f;
const float krCursorBarHeight  = 6.0f;
const float krCursorFlashTime  = 0.4f;
const float krFadedAlpha       = 0.35f;
const float krFadedLow         = 0.15f;
const float krEntryWidth       = 40.0f;
const float krEntryHeight      = 40.0f;
const float krEntryBorderX     = 17.0f;
const float krEntryBorderY     = 17.0f;
const float krSlotOutY         = 50.0f;
const float krSlotTextY        = 28.0f;
const float krSlotTextRowY     = 47.0f;
const float krSlotSpareA       = 0.2f;
const float krSlotHalf         = 0.5f;
const float krSlotFull         = 1.0f;
const float krBlinkTime        = 0.8f;
const float krBlinkFull        = 1.0f;
const float krBlinkHigh        = 1.3f;
const float krPulseShare       = 0.9f;
const float krSlotScale        = 3.0f;
const float krSlideShare       = 0.3f;
const float krSlideSpareA      = 0.2f;
const float krSlideSpareB      = 1.8f;
const float krSlotRows         = 5.0f;
const float krSlotRowPixels    = 18.0f;
const float krFollowerOffset   = 10.0f;
const float krFollowerGap      = 6.0f;
const float krFollowerCount    = 2.0f;
const float krFollowerSpare    = 8.0f;
const float krFadeStep         = 0.3f;
const float krPickWait         = 0.4f;
const float krPickSlide        = 0.8f;
const float krPickNone         = 0.0f;
const float krPickFadeTime     = 0.4f;
const float krPickDouble       = 2.0f;
const float krPickOrigin       = 0.0f;
const float krTurnA            = 90.0f;
const float krTurnB            = 90.0f;
const float krTurnHalf         = 180.0f;
const float krTurnStep         = 30.0f;
const float krPageArrowSpare   = 17.0f;
const float krPageArrowIndent  = 60.0f;

inline CVec4 DividedBy(const CVec4 &v, float s) { float t = s; CVec4 r; r.v = _mm_div_ps(v.v, _mm_load1_ps(&t)); return r; }
const CVec2 kEntryLineScale(0.2f, 0.0015f);                             // 0x004080D0 an entry squeezed to a line
const CVec2 kEntryBarScale(1.0f, 0.0075f);                              // 0x004080D8
const float krZoomOutLineEnd = krAboveHalf;                       // 0x005715DC 0.6
const float krZoomOutHoldEnd = krZoomOutLineEnd + 0.05f;       // 0x005715D0 0.65
const float krZoomOutGrowEnd = krZoomOutHoldEnd + 0.1f;           // 0x00571688 0.75
const float krZoomOutTime = krZoomOutGrowEnd;                    // 0x00571664 0.75
const float krZoomInLineEnd = krAboveHalf;                          // 0x005715C0 0.6
const float krZoomInHoldEnd = krZoomInLineEnd + 0.05f;            // 0x005715EC 0.65
const float krZoomInTime = krZoomInHoldEnd + 0.1f;                 // 0x005715A4 0.75
const CVec2 kZoomOutLineScale = kEntryBarScale;                      // 0x00571780 1 0.0075
const CVec2 kZoomInLineScale = kEntryBarScale;                             // 0x00571640 1 0.0075
const CVec2 kZoomHoldScale = kZoomInLineScale;                            // 0x005715C8 1 0.0075
const CVec2 kEntryFullScale(1.0f, 1.0f);                                // 0x004080E0
const CVec2 kEntryDoubleScale(2.0f, 2.0f);                              // 0x004080E8
const float krCrossHairWidth = krMapPieceWidth * 3.0f;       // 0x005716C4 1536
const float krCrossHairHeight = krMapPieceHeight * 2.0f;                // 0x005715F4 1024
const float krLayoutViewWidth = krMapHeight;                             // 0x005716DC 416
const float krListColumnWidth = krMenuCentreY;                                // 0x005716E0 240
const float krListColumnHeight = krMapHeight;                                   // 0x005715D8 416
const float krListEdgeLineHeight = krListColumnHeight;                                // 0x005715A0 416
const float krListEdgeShadeHeight = krListColumnHeight;                        // 0x0057162C 416
const float krListPictureLeftU = krMapStripWidth / 1024.0f;                     // 0x00571654 0.390625
const float krListPictureRightU = krMapWidth / 1024.0f;                   // 0x00571788 0.625
const float krListPictureBottomV = (krListColumnHeight / krTilePixels) / krHelpBarPixels; // 0x00571720 0.8125
const float krListTileColumns = krListColumnWidth / krTilePixels;                   // 0x005716D0 15
const float krListTileRows = krListColumnHeight / krTilePixels;                   // 0x00571684 26
const float krSelectBarRightX = krListColumnWidth + krListMargin;                // 0x00571704 256
const float krSelectBarHiddenX = krListLeft - krListMargin;             // 0x0057166C -64
const float krSelectBarShownX = krMapStripWidth + krListLeft;             // 0x005717A4 352
const float krSelectBarTravel = (krSelectBarShownX - krSelectBarHiddenX) * krSlideOvershoot; // 0x005715E8 832
const float krEntryIconRowHeight = krEntryIconPixels;                        // 0x005715AC 26
const float krEntryTextInsetX = krEntryInset;                                      // 0x00571714 21
const float krEntryLabelX = krEntryTextInsetX + (krEntryIconPixels + krEntryIconGap); // 0x005716AC 52
const float krEntrySlideWidth = krListColumnWidth - krEntryTextInsetX;                       // 0x00571604 219
const float krEntryRowPitch = (krBarTileWidth + krEntryRowGap) * krZoomStart; // 0x005715E0 33.5
const float krEntryHalfInset = krEntryInset * krZoomStart;                  // 0x00571638 10.5
const float krPanelHiddenX = krMapWidth + krListMargin;                    // 0x00571610 656
const float krPanelShownX = krMapStripWidth;                             // 0x00571778 400
const float krSelectBarOverhang = krZoomFull * 8.67f;                                    // 0x00571650 8.67
const float krEntryStaggerTime = krZoomFull - krEntrySweep;            // 0x00571658 0.1
const float krInvEntryStaggerTime = 1.0f / krEntryStaggerTime;      // 0x005716B4 10
const float krEntryIconX = krEntryTextInsetX;                                 // 0x00571614 21
const float krEntryIconWidth = krEntryIconPixels;                       // 0x0057165C 26 (q28x: the width is the first, 0xD6D20 reads x here)
const float krEntryIconHeight = krEntryIconWidth;                       // 0x005717B4 26
const float krInvMoveInTime = 1.0f / krMoveInTime;                  // 0x00571630 3.33333
const float krInvBoxGrowTime = 1.0f / krBoxGrowTime;                     // 0x00571620 2.5
const float krInvBoxHoldTime = 1.0f / krBoxHoldTime;              // 0x00571794 5
const float krInvBoxShrinkTime = 1.0f / krBoxShrinkTime;            // 0x00571748 1.25
const float krInvBoxFadeTime = 1.0f / krBoxFadeTime;              // 0x005717B8 2.5
const float krMoveInEnd = krMoveInTime;                            // 0x005715FC 0.3
const float krBoxGrowEnd = krMoveInEnd + krBoxGrowTime;               // 0x0057176C 0.7
const float krBoxHoldEnd = krBoxGrowEnd + krBoxHoldTime;               // 0x005717C4 0.9
const float krBoxShrinkEnd = krBoxHoldEnd + krBoxShrinkTime;         // 0x00571798 1.7
const float krBoxFadeEnd = krBoxShrinkEnd + krBoxFadeTime;      // 0x005717C0 2.1
const float krBoxTotalTime = krBoxFadeEnd;                   // 0x00571668 2.1
const float krInvPanelInTime = 1.0f / krPanelInTime;         // 0x005716A8 3.33333
const float krInvPanelOutTime = 1.0f / krPanelOutTime;       // 0x005716B0 3.33333
const float krPanelBothTime = krPanelInTime + krPanelOutTime;           // 0x00571758 0.6
const float krInvPanelFadeTime = 1.0f / krPanelFadeTime;         // 0x00571770 2.5
const float krInvPanelSpeedPixels = 1.0f / krPanelSpeedPixels;   // 0x0057179C 0.0125
const float krPanelRightX = krMapWidth;                                 // 0x00571678 640
const float krPanelLeftX = -krPanelLeftMargin;                    // 0x00571734 -32
const float krPanelTravel = krPanelLeftX - krPanelRightX; // 0x005716BC -672
const float krIntroPhase1 = krIntroStepA;                             // 0x00571560 0.1
const float krIntroPhase2 = krIntroPhase1 + krIntroStepB;        // 0x00571690 0.2
const float krIntroPhase3 = krIntroPhase2 + krIntroStepC;       // 0x00571564 0.2
const float krIntroPhase4 = krIntroPhase3 + krIntroStepD;        // 0x005717D0 0.5
const float krIntroPhase5 = krIntroPhase4 + krIntroStepE;     // 0x005715B8 0.525
const float krIntroPhase6 = krIntroPhase5 + krIntroStepF; // 0x0057178C 0.525
const float krIntroPhase7 = krIntroPhase6 + krIntroStepG; // 0x005716D4 0.525
const float krIntroPhase8 = krIntroPhase7 + krIntroStepH;      // 0x0057161C 0.925
const float krIntroPhase9 = krIntroPhase8 + krIntroStepI;        // 0x005717AC 0.925
const float krIntroPhase10 = krIntroPhase9 + krIntroStepJ;     // 0x005716B8 1.425
const float krIntroPhase11 = krIntroPhase10 + krIntroStepK;    // 0x005715BC 1.925
const float krIntroPhase12 = krIntroPhase11 + krIntroStepL;        // 0x0057156C 2.225
const float krIntroMapTime = krIntroStepA + krIntroStepB + krIntroStepD + krIntroStepE; // 0x00571590 0.525
const float krIntroTextTime = krIntroStepH + krIntroStepE;         // 0x005716CC 0.425
const CVec2 kMarkerOffset(krMarkerOffsetX, krMarkerOffsetY);            // 0x004080F0 no reader known
const CVec4F kFadedColour(1.0f, 1.0f, 1.0f, krFadedAlpha);              // 0x00408100
const CVec4F kGreyColour(0.3f, 0.3f, 0.3f, 1.0f);                       // 0x00408110 no reader known
const CVec2 kMapHalfSize = CVec2(krMapWidth, krMapHeight) * 0.5f;       // 0x00571698 ? ?
const float krCursorHalfWidth = krCursorBarWidth * krZoomStart; // 0x00571760 6
const float krCursorHalfHeight = krCursorBarHeight * krZoomStart;    // 0x0057168C 3
const float krCursorStartX = -krCursorBarWidth;                      // 0x0057164C -12
const float krCursorStartY = -krCursorBarHeight;             // 0x0057177C -6
const float krCursorEndX = krCrossHairWidth + krCursorBarWidth; // 0x00571598 1548
const float krCursorEndY = krCrossHairHeight + krCursorBarHeight; // 0x005716F4 1030
const float krInvCursorFlashTime = 1.0f / krCursorFlashTime;         // 0x0057173C 2.5
const CVec2 kEntryBorder(krEntryBorderX, krEntryBorderY);               // 0x00408120 no reader known
const CVec2 kEntrySize(krEntryWidth, krEntryHeight);                    // 0x00408128
const CVec2 kSelectedEntrySize = kEntrySize * 1.5f;                    // 0x005716E8 ? ?
const float krInvBlinkTime = 1.0f / krBlinkTime;                        // 0x005715B0 1.25
extern const float krInvFadeStep = 1.0f / krFadeStep;                // 0x00571718 3.33333
const float krPulseTime = krPulseShare;                               // 0x00571730 0.9
const float krInvPulseTime = 1.0f / krPulseTime;                  // 0x005717CC 1.11111
const float krFollowerHalfGap = krFollowerHalfGap * krSlotHalf;               // 0x00571608 0 the game's own slip: it reads itself, so it is 0
const float krFollowerNearY = krFollowerHalfGap + krFollowerGap; // 0x005717BC 6
const float krFollowerFarY = krFollowerNearY + 20.0f;     // 0x00571588 26
const float krSlotHiddenY = krSlotOutY;                                // 0x005717A8 50
const float krSlotShownY = krFollowerOffset * krSlotScale;                 // 0x00571570 30
const float krSlideRestShare = 1.0f - krSlideShare;                  // 0x0057158C 0.7
const float krInvSlideShare = 1.0f / krSlideShare;       // 0x005715F8 3.33333
const float krInvSlideRestShare = 1.0f / krSlideRestShare;    // 0x005716D8 1.42857
const float krInvPickSlide = 1.0f / krPickSlide;                 // 0x00571710 1.25
const float krPickTotalTime = krPickWait + krPickSlide;             // 0x005715A8 1.2
const float krPickStartTime = krPickWait;                                   // 0x00571724 0.4
const float krPickEndTime = krPickStartTime + krPickSlide;               // 0x00571700 1.2
const float krInvPickFadeTime = 1.0f / krPickFadeTime;           // 0x005715F0 2.5
const CVec2 kFollowerOffsetA(krFollowerOffset, krFollowerNearY); // 0x00408130 6
const CVec2 kFollowerOffsetB(krFollowerOffset, krFollowerFarY);       // 0x00408138 26
const CVec2 kFollowerOffsetC(krFollowerOffset, krFollowerNearY); // 0x00408140 6
const CVec2 kFollowerOffsetD(krFollowerOffset, krFollowerNearY); // 0x00408148 6
const CVec4F kCursorColour(1.0f, 1.0f, 1.0f, 0.3f);                     // 0x00408150
const CVec4F kEdgeShade(0.0f, 0.0f, 0.0f, 0.4f);                        // 0x00408160
const CVec2 kPageArrowPivot(0.5f, 0.5f);                                // 0x00408170
const CVec4 kTitleCream = DividedBy(CVec4F(243.0f, 230.0f, 187.0f, 255.0f), 255.0f); // 0x00571550 ?
const CVec2 kUpArrowPosition(krEntryLabelX + krPageArrowIndent, 123.0f); // 0x00408178 112
const CVec2 kDownArrowPosition(kUpArrowPosition.x, (krEntryHalfInset + krEntryInset) * krFollowerGap + krFirstEntryY); // 0x00571728 112 333
const CVec2 kPageArrowSize(24.0f, 12.0f);                               // 0x00408180
const CVec2 kDownArrowUV1(0.3125f, 0.0f);                               // 0x00408188
const CVec2 kDownArrowUV0(0.0f, 0.34375f);                              // 0x00408190
const CVec2 kUpArrowUV1(0.3125f, 0.34375f);                             // 0x00408198
const CVec2 kUpArrowUV0(0.0f, 0.0f);                                    // 0x004A3450
extern const CVec4F kFullColour(1.0f, 1.0f, 1.0f, 1.0f);                       // 0x004081A0
extern const CVec4F kDimColour(1.0f, 1.0f, 1.0f, 0.3f);                        // 0x004081B0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants315(float r) { return r * krSixTenths + r * krZoomMiddle + r * krZoomLineWidth + r * krPickerSpare0 + r * krListSpare + r * krEntrySpare0 + r * krMoveStart + r * krCursorSpare + r * krCursorSpareB + r * krFadedLow + r * krSlotTextY + r * krSlotTextRowY + r * krSlotSpareA + r * krSlotFull + r * krBlinkFull + r * krBlinkHigh + r * krSlideSpareA + r * krSlideSpareB + r * krSlotRows + r * krSlotRowPixels + r * krFollowerCount + r * krFollowerSpare + r * krPickNone + r * krPickDouble + r * krPickOrigin + r * krTurnA + r * krTurnB + r * krTurnHalf + r * krTurnStep + r * krPageArrowSpare + r * krPopupWidth; }

// esc66 (esc44 wrapper): called straight from the aligned bodies of Slot0 0xD9730, Func_DAED0 and Func_DB4E0,
// CB3FrontEnd::StreamReady 0x151D0's callee CMovieFrame::Create 0x1C9200 lost EBX in the final link
// (tools/ebxhunt.py).
static __forceinline void WidgetStreamPoll()
{
    g_frontEnd.StreamReady();
}
#include "hud/timerwidget.h"         // FormatTitleText (Func_DA0B0)
#include <float.h>                   // FLT_MAX
#include "app/feloadtask.h"          // SFeLoaderData (Release)
#include "cg1/audioengine.h"         // GetOnlineMemHooks (Release)
#include <string.h>
#include "render/matrix2d.h"         // TransformPoints (FeDrawFlash)
#include "cg1/twod.h"               // g_2dCorners, Set2DTexture, Draw2DTexturedStrip
#include "cg1/wstring.h"            // IntToWStr, g_minusSign
#include "hud/awardswidget.h"       // g_hudFontTextDraw
#include "cg1/unicode.h"            // Utf8ToUnicodeChecked (Func_DF960)
#include "score/scoremessage.h"     // FormatInt (Func_DF960)
#include <stdio.h>                  // sprintf (Func_DF960)
#include "cg1/cgsid.h"

int GetCourseStatus(int region, int course, SProfileRecord *profile);   // 0x00157B40 (profile EBX)
void FeDrawFlash(CFeFlashSprite *spr, void *ctx);                 // 0x000D77A0

// The per-region entry counts: how many entries the region lists (9 / 12 / 7) and how many of
// them are courses (6 / 8 / 4).
static __forceinline int RegionEntryCount(int region)
{
    switch (region) {
    case 0: return 9;
    case 1: return 12;
    case 2: return 7;
    }
    return 0;
}

static __forceinline int RegionFullCount(int region)
{
    switch (region) {
    case 0: return 6;
    case 1: return 8;
    case 2: return 4;
    }
    return 0;
}

// Both counts at once.
static __forceinline void RegionCounts(int region, int &count, int &full)
{
    switch (region) {
    case 0: count = 9; break;
    case 1: count = 12; break;
    case 2: count = 7; break;
    default: count = 0; break;
    }
    switch (region) {
    case 0: full = 6; break;
    case 1: full = 8; break;
    case 2: full = 4; break;
    default: full = 0; break;
    }
}

#include "frontend/freeroot.h"         // FreeRootInline (0xD9860)
#include "core/vec2init.h"

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"

// FUNCTION: 0x000d6600
// Fades the two sprites of a pair: 0.35 and 0.15 of the given alpha over the base colour.
void FeSetPairAlpha(CFeSpritePair *pair, float alpha)
{
    CVec4 c = kFadedColour;
    c.w = alpha * g_k39B2B0;
    pair->a->colour = c;
    c.w = alpha * g_k384A80;
    pair->b->colour = c;
}

void FeSlotSlideTo(CPickSlot *slot, const CVec2 *p, float u);           // 0xD6670 (p ECX, slot EDI, u XMM0; slot first: callers set ECX before EDI, R9 esc263)
void __stdcall FeSlotSlideFrom(const CVec2 *p, CPickSlot *slot, float u, bool flag);   // 0xD6980 (p ECX, slot EDI, u XMM0, flag on the stack, ret 4)


// The picker's slide slot (stride 0x40) as the slide helpers use it: up to four sprites and a
// direction byte (-1 = pick it from the side of the screen).
struct SSlideSlot
{
    CFeSpriteDef *spr[4];               // +0x00 (bar, text, label, caption)
    char          pad10[0x22 - 0x10];
    signed char   dir;                  // +0x22
};

// The slide-out slot (CPickSlot): the text sprite, a follower, an optional second follower and the
// direction byte (-1 = pick it from the side of the screen).
struct SSlideToSlot
{
    CFeSpriteDef *spr[3];               // +0x00
    signed char   dir;                  // +0x0C
};
extern const float g_k396EB0 = 320.0f;                   // 0x00396EB0

// FUNCTION: 0x000d6670 ?FeSlotSlideTo@@YAXPAUCPickSlot@@PBUCVec2@@M@Z
// Slides the picker's text sprite out (u 0..1 = how far): beside the layout point p (a fraction of
// the reference sprite), its width grows from the widest follower, both followers sit on it and
// everything fades with the unit alpha. The mirror of FeSlotSlideFrom.
void FeSlotSlideTo(CPickSlot *slot, const CVec2 *p, float u)
{
    SSlideToSlot *s = (SSlideToSlot *)slot;
    if (!s->spr[0])
        return;
    float a, b;
    if (0.3f > u) {
        a = krInvSlideShare * u;
        b = 0.0f;
    } else {
        a = 1.0f;
        b = (u - 0.3f) * krInvSlideRestShare;
    }
    CFeSpriteDef *ref = *(CFeSpriteDef **)((char *)&g_widgetMgr.m_w0070 + 0x228);
    CVec2 q = ref->pos + ref->size * *p;
    float dir = 1.0f;
    if (s->dir < 0) {
        if (!(q.x > g_k396EB0))
            dir = 0.0f;
    } else {
        dir = (float)s->dir;
    }
    CVec2 anchor;
    if (dir > 0.0f)
        anchor = CVec2(q.x - 5.0f, q.y + 5.0f);
    else
        anchor = CVec2(q.x + 5.0f, q.y + 5.0f);
    float w, o;
    if (s->spr[2]) {
        w = MaxF(s->spr[1]->size.x, s->spr[2]->size.x);
        o = krSlotHiddenY;
    } else {
        w = s->spr[1]->size.x;
        o = krSlotShownY;
    }
    CVec2 from(w + g_k3A7950, 2.0f);
    CVec2 to(w + g_k3A7950, o);
    CVec2 size = from + (to - from) * a;
    CVec2 pivot(dir, 0.0f);
    s->spr[0]->SetupText(&anchor, &pivot, &size, 0x31, 8.0f);
    s->spr[1]->pos = CVec2(s->spr[0]->pos.x + kFollowerOffsetA.x, s->spr[0]->pos.y + kFollowerOffsetA.y);
    CVec4 c = g_feFade.m_selected;
    c.w = b;
    s->spr[1]->colour = c;
    if (s->spr[2]) {
        s->spr[2]->pos = CVec2(s->spr[0]->pos.x + kFollowerOffsetB.x, s->spr[0]->pos.y + kFollowerOffsetB.y);
        s->spr[2]->colour = c;
    }
}

// FUNCTION: 0x000d6980 ?FeSlotSlideFrom@@YGXPBUCVec2@@PAUCPickSlot@@M_N@Z (MATCH, also in the link; i8a 11 -> 0: the dead test at the last sum; older notes: h18w 20 -> 11: the picker's root read at each use; h16w 49 -> 20: the bar offset is halved in its own step after the colour, which also gives the XMM6 / XMM7 homes; left: x of `q` (the game loads pos.x, ours the product) and the last sum's x / y store order; h13w 138 -> 49: the caption block through a sprite and a width local with the offset as one CVec2, `25 - ..` in two steps, the far corner's height as a ternary argument, the 7.0 step after the colour; left: 1.0 / dir in XMM6 / XMM7 (ours exchanged) and dx / dy likewise; member-wise y-first forms of the last block score 34, not kept; older: h10w 145 -> 138: the bar's offset as a CVec2 added to the text's position; a climb found 132 by also swapping the a / b declarations and naming the 50.0, not kept. h1i 219 -> 145: written as its matched mirror FeSlotSlideTo 0xD6670: the direction as a ternary, the anchor written back into `q`, the size lerped `from + (to - from) * a`. Left: XMM numbers (game b=XMM5, 1.0=XMM6, dir=XMM7; ours 6, 7, 5) and the spr[2] block, where the game loads that sprite's width first and keeps it in XMM4 (a width local gives 167); tried on top: shared or CVec2 offsets, the inner size read into q / size / no local, b before a (145-215), permuter 400 s: 117 only by reusing `a` for the offsets, not kept. Before h1i: w57d 219 (no change): the game loads 5.0 inside each x arm (`movss xmm2,[5.0]; subss/addss xmm0,xmm2`, four loads: 0xD6A4F, 0xD6A63, 0xD6B01 and the dir>=0 arm) and the join's `q.y + 5.0` reuses that register, then loads the anchor into [esp+8]/[esp+0xC] before the flag test; ours hoists 5.0 into XMM2 before the q stores (gap local 219, literal 5.0f in each place 221, per-arm `anchor = CVec2(q.x -/+ 5.0f, q.y + 5.0f)` 276); esc236 264 -> 261: __stdcall, the game's callers do not pop the flag (callee-pop ret 4; a free function built caller-pop at E0250/E0080/DF960);structure, branch layout, convention (p=ECX, slot=EDI, u=XMM0, flag stack, ret 4) and the call to SetupText match; differs in XMM numbering (game: 1.0 in XMM6, unit alpha XMM5, direction XMM7; ours 1.0 XMM5, alpha XMM6, constant 5.0 hoisted) and in how the q = ref->pos + size * p temporaries are spilled; tried: per-field scaled vector, operator form, per-arm dir/x vs unified dir then x, caching g_fe_5717A8 in a local (worse))
// Slides the picker's text sprites in (u 0..1 = how far): the text is placed beside the layout
// point p (a fraction of the reference sprite), its two labels follow it, and the bar behind it
// is centred on it; everything fades in with the unit alpha.
void __stdcall FeSlotSlideFrom(const CVec2 *p, CPickSlot *slot, float u, bool flag)
{
    SSlideSlot *s = (SSlideSlot *)slot;
    if (!s->spr[1])
        return;
    float a, b;
    if (0.3f > u) {
        a = krInvSlideShare * u;
        b = 0.0f;
    } else {
        a = 1.0f;
        b = (u - 0.3f) * krInvSlideRestShare;
    }
    // h18w: the picker's root read at each use (20 -> 11)
    CVec2 q = g_widgetMgr.m_w0070.Raw<CFeSpriteDef *>(0x228)->pos + g_widgetMgr.m_w0070.Raw<CFeSpriteDef *>(0x228)->size * *p;
    float dir;
    if (s->dir < 0)
        dir = q.x > g_k396EB0 ? 1.0f : 0.0f;
    else
        dir = (float)s->dir;
    if (dir > 0.0f)
        q = CVec2(q.x - 5.0f, q.y + 5.0f);
    else
        q = CVec2(q.x + 5.0f, q.y + 5.0f);
    CVec2 from(50.0f, 2.0f);
    CVec2 to(50.0f, flag ? krSlotShownY : krSlotHiddenY);
    CVec2 size = from + (to - from) * a;
    CVec2 pivot(dir, 0.0f);
    s->spr[1]->SetupText(&q, &pivot, &size, 0x31, 8.0f);
    if (s->spr[2]) {
        CFeSpriteDef *label = s->spr[2];
        float width = label->size.x;
        float left = 25.0f;
        left -= (width + s->spr[3]->size.x) * 0.5f;
        float top = krSlotHiddenY * 0.5f - label->size.y * 0.25f;
        CVec2 offset(left, top);
        label->pos = s->spr[1]->pos + offset;
        s->spr[3]->pos = s->spr[1]->pos + CVec2(left + width, top + 13.0f);
        CVec4 c = g_feFade.m_selected;
        c.w = b;
        s->spr[2]->colour = c;
        s->spr[3]->colour = c;
    }
    if (s->spr[0]) {
        CVec2 sz1 = s->spr[1]->size;
        CVec2 d(sz1.x - s->spr[0]->size.x, sz1.y - s->spr[0]->size.y);
        CVec4 col;
        col.x = 1.0f;
        col.y = 1.0f;
        col.z = 1.0f;
        col.w = b;
        d.x *= 0.5f;                    // h16w: halved after the colour is built (49 -> 20)
        d.y *= 0.5f;
        if (s->spr[2])
            d.y -= 7.0f;
        // i8a: a dead test (same pointer, no instruction left) puts the sum's x / y stores in the game's order (11 -> 0)
        (s->spr[0] ? s->spr[0] : 0)->pos = s->spr[1]->pos + d;
        s->spr[0]->colour = col;
    }
}

// FindTrackIndex (0x158640) and GetTrackRegion (0x1586A0) are expanded here: TrackVariantRegion
// (assets/trackregion.h; esc167 replaced this TU's private copies).
bool IsOnCourse(int region, int entry, int course);   // 0x1579A0 (assets_010: region=EAX, entry=ECX, course on the stack)

// File-local layout constants (dynamic initialisers in the game: .bss copies 0x5715E0.. set up
// by the .CRT$XCU functions 0x2AEC60..0x2AEF60; names are placeholders).

void __stdcall Func_D6D20(void *entry, float alpha, bool selected);   // 0xD6D20 (same TU)

// FeFree (CFeTexDict::FreeInline) and CFeTexDict::Alloc (0x1C6850) expanded in Rebuild.
static __forceinline void FreeEntryBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}
// esc410: the block pop is its own inline returning 0 when the free list is empty (the game's
// `xor eax,eax; jmp` null arm before `add eax,8`), with the list head kept in a local (no re-read
// after the block->next store).
static __forceinline CFeBlock *TakeEntryBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *block = heap->freeList;
    if (!block)
        return 0;
    heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        block->next = 0;
    } else {
        block->next = used;
        used->prev = block;
    }
    list->used = block;
    return block;
}

static __forceinline CFeSpriteDef *AllocEntryBlock(int layer, int parent)
{
    CFeBlock *block = TakeEntryBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

// FeFree through g_feHeapLayers (0x557A4C), expanded in Release and Func_DD9C0.
static __forceinline void FreeLayerBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// w49am: the same free with the layer given as a byte offset into the layer table (see FreeSpriteAtOffset in
// C_vt_003AB5D0.cpp): a caller that computes `layer * sizeof(CFeHeapLayer)` once shares the shift and the +4
// (offsetof blocks) folds into each lea, as the game's loops do.
static __forceinline void FreeLayerBlockAtOffset(void *mem, int off)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = (CFeBlockList *)((char *)g_feFade.m_texDict.m_layers + off + offsetof(CFeHeapLayer, blocks));
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0
extern bool  g_fe4A1D54;                // 0x004A1D54 (declared again below)

// The picker widget (g_widgetMgr+0x70), reached by absolute address in the game.
template <class T> static __forceinline T &PickerRaw(int offset)
{
    return *(T *)((char *)&g_widgetMgr.m_w0070 + offset);
}

// Whether any vehicle of the database has this event's id. m50x: the class count is a variable of the caller (NextEvent below).
static __forceinline bool VehicleInDb(CgsID id, int &count)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *grp = &g_vehicleDb->groups[g];
        int c = 0;                          // m50x: set before the count is read (the order of their two stores)
        count = grp->numClasses;
        for (; c < count; c++) {
            CVehicleClass *cls = &grp->classes[c];
            // h14w: the guarded do-while reads the count twice, so the walked pointer is based at it (165 -> 158)
            int v = 0;
            if (cls->numVehicles > 0) {
                do {
                    if (cls->vehicles[v].info->id == id)
                        return true;
                } while (++v < cls->numVehicles);
            }
        }
    }
    return false;
}

// The id of event `n` in g_events: an event group's id is its first member's.
static __forceinline CgsID EventMemberId(int n)
{
    CgsID id = g_events[n];
    return id < kNumEventGroups ? *g_eventGroups[id] : id;
}

static __forceinline bool IsSpecialEventIndex(int n)
{
    CgsID id = EventMemberId(n);
    for (int s = 0; s < NUM_SPECIAL_EVENTS; s++) {
        if (id == g_specialEvents[s])
            return true;
    }
    return false;
}

static __forceinline bool IsEntryLocked(int index, bool isVehicle)
{
    if (index == -1)
        return false;
    if (!isVehicle)
        return g_calculatedData.m_eventUnlocked[index] == 0;
    return g_calculatedData.m_crashUnlocked[index] == 0;
}

// A sprite clipped to its whole size: 1 / size at +0x30, no clip start.
static __forceinline void ShowWhole(CFeSpriteDef *spr)
{
    float *f = (float *)spr;
    *(CVec2 *)&f[0x30 / 4] = CVec2(1.0f / f[2], 1.0f / f[3]);
    f[0x2C / 4] = -1.0f;
}

// Frees the sprite of one slot of a list entry (label, icon or badge).
static __forceinline void ReleaseEntrySlot(int &slot, int layer)
{
    if (slot) {
        FreeLayerBlock((void *)slot, layer);
        slot = 0;
    }
}

// The next event of the picker's region and course that has a vehicle in the database.
// m50x: `count` belongs to the search of the database and stands here, in front of n, because its first appearance numbers it: the two are
// read back side by side behind the vehicle loop, the one numbered LATER first (tools/reloadorder.py), and the game reads n first.
static __forceinline bool NextEvent(CB3SatNavComponent &w, int &event)
{
    int count = 0;
    for (int n = w.Field700(); n < kNumEvents; n++) {
        CgsID id = EventMemberId(n);
        if (VehicleInDb(id, count)) {
            // Region of the event's track: the first letter of its variant name (A, E or U).
            if (w.m_region == EventTrackRegion(EventMemberId(n)) && IsEventOnCourse(n, w.m_region, w.m_id)) {
                event = n;
                return true;
            }
        }
    }
    return false;
}
extern bool  g_fe4A1D54;                        // 0x004A1D54

struct CTexture;
extern bool  g_fe4A1D54;                // 0x004A1D54 (placeholder name: flag next to the texture-heap blocks)
struct CTexture;
extern const float g_k397EE0 = 144.0f;                   // 0x00397EE0   // q6x: until rdataconst.h read krFirstEntryY
bool g_fe4A1D54;                                         // 0x004A1D54

// FUNCTION: 0x000d6d20 (MATCH m50x 2 -> 0, 17 builds, plain C++: the search is NextEvent, and the class count is a variable that NextEvent sees in front of its event counter n, which turns the two reloads behind the vehicle loop; c is set before the count is read. The rest is history. m35x 2 unchanged, 4 builds: dead reads of n, numGroups or a constant in front of the function or of n's first store. m22w 2 unchanged, 13 builds: never-run copies of its inlined helpers in front, all 2. m18w 2 unchanged, 6 builds: a named count with a volatile re-read 8-179. m15w 2 unchanged, 8 builds: a dead assignment, own counter, c first, n by reference: same. m9w 2 unchanged, 9 forms of VehicleInDb's class loop: do / while / reference the same, a count local 8, swapped compares 6, a BLOCK_BORDER after the vehicle loop 231. k2x 8 -> 2: the label pointer read after its position vector; left: the order of two reloads (n, numClasses) after the
// class loop; j1x 111 -> 8: the known-entry event arm sets `show`, then clears it for a zero text,
// and stands in front of the vehicle arm. Left: two reloads one row early / late (profile, entryPtr). h18w 152 -> 111: the known-entry vehicle arm in front of the event arm; h14w 180 -> 158: VehicleInDb's inner loop as a guarded do-while (165), the entry index as an unsigned address difference; left: the colour's slot (game 0x60, ours 0x70), entryPtr reloaded after the arms, a register copy of the +0x8DC counter, the id / numClasses reload order; no change from the entry pointer's spelling, inlined status / icon helpers, the counter's forms and a 172-build climb; colour scopes 228-261; older: h12w 1182 -> 180: (1) the work is nested in `if (show) {...; return;}` with the
// frees after it, `show` set in each successful arm: that alone puts the frees' first part after the event loop and the
// rest at the end (1091 -> 454 -> 340); (2) the driver uses the real assets_011.cpp (IsEventOnCourse / GetEventType:
// numGroups is hoisted over the event loop, 258 -> 188); (3) one free helper per slot with entryPtr re-read; (4) the page
// id compared as a CgsID, EventMemberId for the group ids. Left: the colour's stack slot (0x60, game 0x70), VehicleInDb's
// walked vehicle pointer (+0x10, game +0x14), id / region load order, a kept copy of the 0x8DC counter, where e is
// reloaded after the arms, the 0x3E / 0x38 lock test's first arm. Older: w49p 1182 (unchanged; conv lines all SAME): the layout is not decided by where `done:` sits in the source (the `if (n < kNumEvents) goto foundEvent; done: release; return; foundEvent:` order gives the identical 0x8C0-byte function and score 1182), nor by the found chunk inside the loop body with `break` and a `textId == 0` test after it (1186); the game's loop exit falls into done while the break jumps straight to the found chunk with no `n >= kNumEvents` re-test (ours re-tests after the break: jne +found; found: jge done); neighbour declaration orders of layerA/layerB/isVehicle: identical; older: w43c 1316 -> 1182 (insns 650 game / 645 ours, mnemonic-skeleton diff 324 -> 281): (a) the entry index is unsigned arithmetic, `((unsigned)entry - (unsigned)w.EntryRaw(0)) >> 4` (the game's one `sub esi,0x550044; shr esi,4`, ours was two subs and a sar); (b) the event-in-database search is a `static __forceinline VehicleInDb(id)` with `return true` (no `exists` flag; the loops then match the game's walked pointers) that reads g_vehicleDb->numGroups in its loop bound (1316 -> 1161); (c) the event loop breaks on a match and the found chunk follows it (`if (n >= kNumEvents) goto done`), 1184 -> 1175; (d) the badge colour is `CVec4 colour = g_feFade.m_white; colour.w = 0.0f;` (declare+assign gave a movaps copy, the init form gives the game's four dword moves + the w store: skeleton 291 -> 281, insns 639 -> 645, score 1161 -> 1182 = register shifts); the free blocks are the TU-local forceinline ReleaseEntry at one `done:`. LEFT (layout, the dominant 250 rows): the game puts `done` (the three frees) RIGHT AFTER the event loop's exit (the loop's `jl` falls into it; entry `cmp ebx,0x49; jge done` and the vehicle arm / the 0x8E7 arm jump back to it), then the found chunk (GetEventType, special-event search, texts), then the vehicle arm, then the status icon block, with the 0x8E7 arm after it; ours has done at the end. Tried: ReleaseEntry called at each of the three places instead of `goto done` (no tail merge: 916 insns, 2037), NextEvent as a forceinline helper with return true/false (layout worse, skeleton 659), numGroups hoisted into a local before the loop (loaded before the entry compare, 1184), `bool locked` / EntryLocked() helper for the 0x3E/0x38 icon (identical code: ours emits neg/sbb/and/add, the game sete/test/je), found flag instead of break. Also left: the game hoists `numGroups` (loaded once after the entry jge, kept at [esp+0x34]) but reloads g_vehicleDb->groups per event; the id pair is stored to [esp+0x50] after the select; esc165: EventTrackRegion instead of the hand-scheduled name rewrite 1468 -> 1328)
// Builds the sprites of one list entry (the 0x10-byte record at `entryPtr`; its index is its offset
// from the picker): finds the next event (or vehicle) to show, its status icon and label, sets the
// icon, label and "locked" badge sprites; when nothing is left it frees the entry's sprites.
void __stdcall Func_D6D20(void *entryPtr, float alpha, bool selected)
{
    CB3SatNavComponent &w = g_widgetMgr.m_w0070;
    int *e = (int *)entryPtr;                       // [0] label, [1] icon, [2] badge, [3] event / vehicle index
    int idx = (int)(((unsigned)entryPtr - (unsigned)&PickerRaw<char>(0xA4)) >> 4);
    SProfileRecord *profile = g_profile;
    float y = (float)idx * krEntryRowPitch + krFirstEntryY;
    CVec2 pivot(0.0f, 0.5f);
    int sel;
    float labelH;
    if (selected) {
        sel = 1;
        labelH = 21.0f;
        PickerRaw<float>(0x70C) = 0.0f;
    } else {
        sel = 0;
        labelH = 19.0f;
    }
    int layerA = w.m_layer + 0x13;
    int layerB = w.m_layer + 0x14;
    bool show = false;                              // whether this entry has something to show
    int textId = 0;
    int n;
    if (g_menuFlow.m_current) {
        CgsID page = *(CgsID *)((char *)g_menuFlow.m_current + 8);
        if (page == 0x94413FC15F5A6380ui64 || page == 0x9441407F0FDC9797ui64) {
            if (!w.m_isVehicle)
                return;
        }
    }
    if (!PickerRaw<char>(0x8E7)) {
        if (!w.m_isVehicle) {
            if (!NextEvent(w, n))           // t6x, m50x: the search in a function of its own
                goto end;
            show = true;
            int kind = GetEventType(n);
            if (IsSpecialEventIndex(n))
                PickerRaw<int>(0x6CC + idx * 4) = 0x9A9;
            else
                PickerRaw<int>(0x6CC + idx * 4) = *(int *)((char *)g_eventTexts + n * 12 + 8);
            textId = PickerRaw<int>(0x6CC + idx * 4);
            e[3] = n;
            n++;
            w.Field700() = n;
            if (PickerRaw<char>(0x8E4) == 5)
                PickerRaw<int>(0x544 + kind * 4)++;
        } else {
            // Next vehicle that is in the picker's region and on its course.
            int v = w.ScrollFocus();
            if (v < kNumVehicleIds) {
                int id = w.m_id;
                int region = w.m_region;
                do {
                    if (IsInRegion(v, region) && IsOnCourse(region, v, id))
                        goto foundVehicle;
                    v++;
                } while (v < kNumVehicleIds);
            }
            goto end;
        foundVehicle:
            show = true;
            textId = (v >= 0) ? v + 0x549 : 0x47B;
            e[3] = v;
            if (PickerRaw<char>(0x8E4) == 5) {
                PickerRaw<int>(0x8DC)++;
                if (!g_fe4A1D54) {
                    (&w.ScrollMax())[PickerRaw<int>(0x8DC)] = v;
                    w.ScrollMax() = PickerRaw<int>(0x8DC);
                }
            }
            v++;
            w.Field700() = v;
            w.ScrollFocus() = v;
        }
    } else if (!w.m_isVehicle) {
        // `show` set first and cleared again (j1x): both exits of the test then leave the arm as in the game
        // (0xD7202); `if (textId != 0) show = true` sends the found case the wrong way round (152).
        GetEventType(e[3]);
        textId = PickerRaw<int>(0x6CC + idx * 4);
        show = true;
        if (textId == 0)
            show = false;
    } else {
        show = true;
        textId = (e[3] >= 0) ? e[3] + 0x549 : 0x47B;
    }
end:
    if (show) {
        // Status icon: from the profile (locked / new / played / ...), else from the unlock flag.
        int index = e[3];
        int status;
        if (index == -1)
            status = 3;
        else if (!w.m_isVehicle)
            status = *((signed char *)profile + 0x386 + index);
        else
            status = *((signed char *)profile + 0x3CF + index);
        int icon;
        switch (status) {
        case 1: icon = 0x39; break;
        case 2: icon = 0x3A; break;
        case 3: icon = 0x3B; break;
        default:
            if (IsEntryLocked(index, w.m_isVehicle))
                icon = 0x3E;
            else
                icon = 0x38;
            break;
        }

        if (!e[1])
            e[1] = (int)g_feFade.m_texDict.Alloc(w.Active(), layerA);
        {
            // esc632: a literal 26.0f (game movss [0x397540] .rdata at 0xD72B5); only the badge below
            // reads the kEntryIconW/H statics (0xD7460 / 0xD7478). Same value, so no behaviour change.
            CVec2 size(26.0f, 26.0f);
            CVec2 pos(krEntryTextInsetX + alpha, y);
            ((CFeSprite *)e[1])->SetImage(&pos, &pivot, &size, &g_feFade.m_white,
                                          (CTexture *)g_feIconTextures[icon], &g_iconRects[0].uv0,
                                          &g_iconRects[0].uv1, 0);   // esc309: game 0x5576B0 / 0x5576B8
        }
        if (!e[0])
            e[0] = (int)g_feFade.m_texDict.Alloc(w.Active(), layerA);
        CFeSpriteDef *label;
        {
            CVec2 pos(krEntryLabelX + alpha, y);
            label = (CFeSpriteDef *)e[0];       // k2x: read after the position (8 -> 2)
            label->SetupFontText(labelH, g_graphicsManager.m_font, &pos, &pivot, (const CVec4 *)&(&g_feFade.colour)[sel], (const unsigned short *)g_textBank->strings[textId], DrawFeMenuText);
        }
        ShowWhole(label);

        int *ev = (int *)FindEventVehicle(e[3]);
        if (!w.m_isVehicle && ev && icon != 0x3E &&
            (*(CgsID *)&ev[0x10 / 4] != 0 && icon != 0x3B || ev[0x30 / 4] == 2 && icon == 0x38)) {
            CVec4 colour = g_feFade.m_white;
            colour.w = 0.0f;
            if (!e[2])
                e[2] = (int)g_feFade.m_texDict.Alloc(w.Active(), layerB);
            CVec2 size(krEntryIconWidth, krEntryIconHeight);
            CVec2 pos(krEntryIconX + alpha, y);
            ((CFeSprite *)e[2])->SetImage(&pos, &pivot, &size, &colour, (CTexture *)g_feIconTextures[0x3D],
                                          &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
            return;
        }
        if (e[2]) {
            FreeLayerBlock((void *)e[2], layerB);
            e[2] = 0;
        }
        return;
    }

    ReleaseEntrySlot(((int *)entryPtr)[0], layerA);
    ReleaseEntrySlot(((int *)entryPtr)[1], layerA);
    ReleaseEntrySlot(((int *)entryPtr)[2], layerB);
}

// FUNCTION: 0x000d7610
void CFeFlashSprite::Init(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *col,
                          float f30, int i20, unsigned char b34, unsigned char b35, signed char b36)
{
    p.m_34 = b34;
    p.m_35 = b35;
    p.m_36 = b36;
    p.m_30 = f30;
    p.m_20 = i20;
    p.m_28 = 0.0f;
    p.m_24 = 0.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = *col;
    draw = FeDrawFlash;
    p.m_2c = 1.0f;
}

// FUNCTION: 0x000d76d0 ?CopyFrom@CFeFlashSprite@@QAEXPBU1@@Z
void CFeFlashSprite::CopyFrom(const CFeFlashSprite *src)
{
    CFeFlashParams *d = &p;
    const CFeFlashParams *s = &src->p;
    *d = *s;
    pos = src->pos;
    size = src->size;
    colour = src->colour;
    draw = FeDrawFlash;
    p.m_2c = 1.0f;
}

// esc447: CFeFlashSprite::Init's body as a __forceinline copy: the game expands Init in Func_DA0B0 (both
// sites) and calls it out of line elsewhere (0xDB014, 0xDBDA0, 0xDC0B9).
static __forceinline void FlashSpriteInit(CFeFlashSprite *s, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec2 *size, const CVec4 *col, float f30, int i20,
                                          unsigned char b34, unsigned char b35, unsigned char b36)
{
    CFeFlashParams *p = &s->p;          // h13w: the game's store order (0xDB397..0xDB3B4), 0xDAED0 47 -> 15
    p->m_34 = b34;
    p->m_30 = f30;
    p->m_20 = i20;
    p->m_35 = b35;
    p->m_28 = 0.0f;
    p->m_24 = 0.0f;
    p->m_36 = b36;
    s->pos = *anchor - *pivot * *size;
    s->size = *size;
    s->colour = *col;
    s->draw = FeDrawFlash;
    p->m_2c = 1.0f;                     // i4w: through p, else the first position store lands one instruction late (0xDAED0)
}

// FUNCTION: 0x000d7730 ?SetPhase@CFeFlashSprite@@QAEXMM@Z
// Two triangle waves of the time t: m_24 goes 0 -> 1 -> -1 -> 0 over each unit (-1 before 0),
// m_28 ramps 0 -> 1 over the first half.
void CFeFlashSprite::SetPhase(float unused, float t)
{
    float f = t - (float)(int)t;
    if (t < 0.0f) {
        p.m_24 = -1.0f;
    } else if (f >= 0.5f) {
        p.m_24 = (f - 1.0f) * -2.0f;
    } else {
        p.m_24 = f * 2.0f;
    }
    if (0.5f <= t)
        p.m_28 = 1.0f;
    else
        p.m_28 = f * 2.0f;
}

// The flash's rotation, no translation (twin of 0xC7CF0's and 0xF9410's helpers): built field by field, returned by value.
static __forceinline CMatrix2D FlashRotation(float angle)
{
    float s = Sin(angle);
    float c = Cos(angle);
    CMatrix2D r;
    r.y.x = s;
    r.y.y = c;
    r.x.x = c;
    r.x.y = 0.0f - s;
    r.t.x = 0.0f;
    r.t.y = 0.0f;
    return r;
}

// The per-draw parameters of a flash sprite (what 0xD77A0 reads from its `ctx`).
struct SFlashDrawCtx
{
    int           m_00;
    float         m_04;                 // < 0: no growth
    float         m_08;                 // outline strength
    float         m_0c;                 // scale / alpha
    float         m_10;                 // angle in degrees
    unsigned char m_14;                 // icon texture index (main)
    unsigned char m_15;                 // icon texture index (outline, 0x8F = none)
    unsigned char m_16;                 // number to print, 0xFF = none
};

// esc602: IntToWStr through an inline candidate. FeDrawFlash is realign16 in both binaries; its direct call took
// IntToWStr 0x1B2EF0's dst out of EAX for the whole program (esc600 keep-ddmin round 8). Same rule as worldtime's
// RaceMsgDigits (esc598) and the esc600 wraps.
static __forceinline void FlashDigits(UTF16 *p, int n, int digits)
{
    IntToWStr(p, n, digits, 0);
}
// A signed number in `digits` digits (h13w: expanded in both arms of the caller, as in the game: 0xD7BA8, 0xD7BC4).
static __forceinline void FlashNumber(UTF16 *p, int n, int digits)
{
    if (n < 0) {
        n = -n;
        *p = g_minusSign;
        p++;
    }
    FlashDigits(p, n, digits);
}

// FUNCTION: 0x000d77a0 ?FeDrawFlash@@YAXPAUCFeFlashSprite@@PAX@Z (i7w 82 -> MATCH: the rotation by value from FlashRotation, assigned to a declared `rot`; `text` is 4 characters in the number's block; the alpha scaled through a reference; older: i6w 109 -> 82: one function-scope `h` and `text`, the rotation's origin named, the text scale stored in place; left: slots only; older: h13w 154 -> 109:the number through FlashNumber, one call per digit count, and `number` a signed char (`cmp al,9`), the number in its own block, the rotation through the three-axis constructor; left: slots and the rotation's temporaries; older: h11w 272 -> 154: colour copied first, the half extent as `half * CVec2(k, k)`, `scale * m_0c` for the icon; left: 62 stack-slot rows (the game overlaps `text` with the half pair) and the rotation's stores through temporaries; older: w51h, 319 unchanged: the 68 stack-slot rows are one slot permutation: game slots temp 0x18 / h 0x20 / half 0x28 / centre 0x10, ours temp 0x18 / half 0x20 / h 0x28 (one function-scope `CVec2 h` shared by both blocks puts h BELOW the temps: 330, in either declaration order; the order of centre / colour / half statements: 324); the head temp for size * 0.5 is at 0x20 in the game, 0x30 in ours; rest of the diff is the XMM register of that chain; frame 0xB4 and `and esp,-16` equal, logic follows the disassembly; differs in: spr/ctx homes (game spr=EBX, ctx=EDI; ours swapped), constants 0.5/1.0 hoisted into XMM5/XMM4 by the game, the rotation matrix is built once in the game and copied for the call; tried: CVec2 ctor vs operator forms for half/centre, per-field vs CVec2 stores for the uv corners)
// Draws a flash sprite: an optional outline pass (fading with m_08), the icon, and its number. The
// quad is spr's rectangle scaled about its centre, turned by the angle, as a textured strip.
void FeDrawFlash(CFeFlashSprite *spr, void *context)
{
    const SFlashDrawCtx *ctx = (const SFlashDrawCtx *)context;
    CVec4 colour = spr->colour;
    CVec2 h;                            // i6w: one scaled half extent for both passes
    CVec2 half = spr->size * 0.5f;
    CVec2 centre = spr->pos + half;
    g_2dCorners[4].x = 0.0f;
    g_2dCorners[4].y = 0.0f;
    g_2dCorners[5].x = 1.0f;
    g_2dCorners[5].y = 0.0f;
    g_2dCorners[6].x = 0.0f;
    g_2dCorners[6].y = 1.0f;
    g_2dCorners[7].x = 1.0f;
    g_2dCorners[7].y = 1.0f;
    float angle = (0.0f - ctx->m_10) * g_k3A1248;
    CMatrix2D rot;
    rot = FlashRotation(angle);
    if (ctx->m_15 != 0x8F && ctx->m_14 != 0x31 && ctx->m_14 != 0x34) {
        float scale;
        if (0.0f > ctx->m_04)
            scale = 0.5f;
        else
            scale = ctx->m_08 * 2.1f + g_k3A69C0;
        float k = ctx->m_0c * scale;
        h = half * k;
        float hy = h.y;
        g_2dCorners[0] = CVec2(-h.x, -hy);
        g_2dCorners[1].x = h.x;
        g_2dCorners[3] = h;
        g_2dCorners[1].y = 0.0f - h.y;
        g_2dCorners[2].x = 0.0f - h.x;
        g_2dCorners[2].y = h.y;
        colour.w = colour.w * (1.0f - ctx->m_08);
        TransformPoints(g_2dCorners, g_2dCorners, rot, 4);
        Set2DTextureOutOfLine(g_feIconTextures[(signed char)ctx->m_15]);
        Draw2DTexturedStrip(&colour, &centre, g_2dCorners, 4, &g_2dCorners[4]);
    }
    float scale;
    if (0.0f > ctx->m_04) {
        scale = 0.8f;
    } else {
        float t = ctx->m_04 * (1.0f - 1.3f);   // folded: 0xBE999998 at 0x3B1F98, not -0.3f (0xBE99999A)
        scale = t + 1.3f;
    }
    float k = scale * ctx->m_0c;
    h = half * CVec2(k, k);
    float hy = h.y;                     // h10w: read once into a local for the first corner (284 -> 272)
    g_2dCorners[0] = CVec2(-h.x, -hy);
    g_2dCorners[1].x = h.x;
    g_2dCorners[3] = h;
    g_2dCorners[1].y = 0.0f - h.y;
    g_2dCorners[2].x = 0.0f - h.x;
    g_2dCorners[2].y = h.y;
    TransformPoints(g_2dCorners, g_2dCorners, rot, 4);
    Set2DTexture(g_feIconTextures[(signed char)ctx->m_14]);
    Draw2DTexturedStrip(&spr->colour, &centre, g_2dCorners, 4, &g_2dCorners[4]);
    if (ctx->m_16 != 0xFF && ctx->m_14 != 0x35) {
        UTF16 text[4];                  // a sign, two digits and the terminator
        signed char number = ctx->m_16;
        if (number > 9)
            FlashNumber(text, number, 2);
        else
            FlashNumber(text, number, 1);
        float lo = 0.0f;
        float hi = 1.0f;
        CVec4 textColour = spr->colour;
        float alpha = ClampF((ctx->m_0c - 0.5f) * 2.0f, lo, hi);
        float &textAlpha = textColour.w;    // through a reference: the game loads the colour's alpha first
        textAlpha *= alpha;
        CVec2 pivot(0.5f, 0.5f);
        CFeSpriteDef digits;
        CFeSpriteDef &hs = digits;          // (its address stays in ESI from the set-up to the draw call)
        hs.SetupFontText(17.0f, g_graphicsManager.m_font, &spr->pos, &pivot, &textColour, text, (PFN_FeSpriteDraw)g_hudFontTextDraw);
        *(CVec2 *)&hs.textScale = CVec2(0.8f / hs.size.x, 0.8f / hs.size.y);
        CVec2 mid;
        mid = spr->pos + spr->size * 0.5f;
        CVec2 *hsSize = &hs.size;
        *hsSize = *hsSize * k;
        hs.pos = mid - hs.size * 0.5f;
        hs.draw(&hs, &hs.invSize);
    }
}
// FUNCTION: 0x000d7e00 ?FeSetPulseRect@@YAXPAUCFeFlashSprite@@PBUCVec2@@1M@Z
// A pulsing rectangle: scaled by 0.2 + 0.8 * t about its centre at `anchor`, coloured like the
// camera target with alpha t. esc198 MATCH: the colour copy is the first statement (game ESI copy before the
// size math), and DB4E0 calls it through FePulseRect so spr stays in EAX (R11).
void FeSetPulseRect(CFeFlashSprite *spr, const CVec2 *anchor, const CVec2 *size, float t)
{
    CVec4 c = g_feFade.m_white;
    float s = t * 0.8f + g_k3A69B4;
    CVec2 sz = *size * s;
    CVec2 half = sz * 0.5f;
    CVec2 p = *anchor - half;
    c.w = t;
    spr->colour = c;
    spr->pos = p;
    spr->size = sz;
}

// FUNCTION: 0x000d7f00 ?Init@CB3SatNavComponent@@QAEXXZ
// esc48_constsched: the +0x30 and +0x1F0 groups are loops too. A fully unrolled loop ends a scheduling region:
// the float zero (`xor edx,edx`) and the -1 (`or edx,-1`) are then loaded right after them, as in the game.
void CB3SatNavComponent::Init()
{
    Register(0x15);
    Raw<void *>(0x188) = 0;
    Raw<void *>(0x228) = 0;
    Raw<void *>(0x214) = 0;
    Raw<void *>(0x218) = 0;
    Raw<void *>(0x17C) = 0;
    Raw<void *>(0x180) = 0;
    Raw<void *>(0x164) = 0;
    Raw<void *>(0x168) = 0;
    Raw<void *>(0x16C) = 0;
    Raw<void *>(0x170) = 0;
    Raw<void *>(0x174) = 0;
    Raw<void *>(0x178) = 0;
    for (int i = 0; i < 4; i++)
        Raw<void *>(0x30 + i * 4) = 0;
    for (int i = 0x18C; i <= 0x1B8; i += 4)
        Raw<float>(i) = 0.0f;
    Raw<void *>(0x1BC) = 0;
    Raw<void *>(0x24C) = 0;
    Raw<void *>(0x230) = 0;
    Raw<void *>(0x234) = 0;
    Raw<void *>(0x238) = 0;
    Raw<void *>(0x23C) = 0;
    Raw<void *>(0x240) = 0;
    Raw<void *>(0x244) = 0;
    Raw<void *>(0x248) = 0;
    Raw<void *>(0x40) = 0;
    Raw<void *>(0x44) = 0;
    Raw<void *>(0x48) = 0;
    Raw<void *>(0x50) = 0;
    Raw<void *>(0x54) = 0;
    Raw<void *>(0x58) = 0;
    Raw<void *>(0x60) = 0;
    Raw<void *>(0x64) = 0;
    Raw<void *>(0x68) = 0;
    Raw<void *>(0x70) = 0;
    Raw<void *>(0x74) = 0;
    Raw<void *>(0x78) = 0;
    int *e = &Raw<int>(0xA4);
    for (int n = 12; n; n--, e += 4) {
        e[0] = 0;
        e[1] = 0;
    }
    for (int i = 0x1C0; i <= 0x1EC; i += 4)
        Raw<float>(i) = 0.0f;
    for (int i = 0; i < 5; i++)
        Raw<void *>(0x1F0 + i * 4) = 0;
    m_regionId[0] = -1;
    m_regionId[1] = -1;
    m_regionId[2] = -1;
    m_regionIsVehicle[0] = false;
    m_regionIsVehicle[1] = false;
    m_regionIsVehicle[2] = false;
    Raw<int>(0x300) = -1;
}
CVehicle *FindVehicle(int index);                       // 0x157760 (assets_008)

// A profile entry's state byte (3 = done); entry -1 counts as done (esc250, ddc's form).
static __forceinline int ProfileEntryState(const signed char *profile, int base, int entry)
{
    if (entry == -1)
        return 3;
    return profile[base + entry];
}

// FUNCTION: 0x000d80e0 ?Func_D80E0@CB3SatNavComponent@@QAEHHH@Z
// (esc250: decompdecomp's body (CONV_STACK(slot), events loop first, TrackIndexOf/TrackRegionAt, ProfileEntryState)
// and stand-ins (the real FindEventVehicle/FindEvent integer-only bodies; IsOnCourse/IsEventOnCourse read all args).)
// Fills the slot's list with the region's entries (events when the slot's course is one of the
// region's first courses, vehicles otherwise) that run on the slot's course, counting how many of
// them are unlocked, won (+0x7FC) and carry a reward (+0x86C). Returns the unlocked count.
int CB3SatNavComponent::Func_D80E0(int region, int slot)
{
    CONV_STACK(slot);
    int unlocked = 0;
    signed char *profile = (signed char *)g_profile;
    CgsID event;
    int s = slot;
    Raw<int>(0x71C + s * 4) = Raw<int>(0x7FC + s * 4) = 0;
    Raw<int>(0x86C + s * 4) = 0;
    Raw<int>(0x78C + s * 4) = 0;
    int course = m_ids[region][s];
    int courseCount;
    switch (region) {
    case 0: courseCount = 6; break;
    case 1: courseCount = 8; break;
    case 2: courseCount = 4; break;
    default: courseCount = 0; break;
    }
    int i = 0;
    if (course < courseCount) {
        for (; i < kNumEvents; i++) {
            event = g_events[i];
            if (event < kNumEventGroups)
                event = *g_eventGroups[event];
            CgsID track = GetEventTrack(event);
            int index = TrackIndexOf(track);
            if (region != TrackRegionAt(index))
                continue;
            if (!IsEventOnCourse(i, region, course))
                continue;
            Raw<int>(0x304 + (s * 12 + Raw<int>(0x78C + s * 4)) * 4) = i;
            Raw<int>(0x78C + s * 4)++;
            if (IsEventLocked(i))
                continue;
            unlocked++;
            Raw<int>(0x71C + s * 4) = unlocked;
            if (ProfileEntryState(profile, 0x386, i) == 3)
                Raw<int>(0x7FC + s * 4)++;
            char *vehicle = (char *)FindEventVehicle(i);
            if (!vehicle)
                continue;
            if (*(CgsID *)(vehicle + 0x10) != 0 && ProfileEntryState(profile, 0x386, i) != 3)
                Raw<int>(0x86C + s * 4)++;
            else if (*(int *)(vehicle + 0x30) == 2 && ProfileEntryState(profile, 0x386, i) < 1)
                Raw<int>(0x86C + s * 4)++;
        }
    } else {
        for (; i < kNumVehicleIds; i++) {
            char name[16];
            CgsIDToString(g_vehicleIds[i], name);
            switch (region) {
            case 0:
                if (name[6] != 'U')
                    continue;
                break;
            case 1:
                if (name[6] == 'E')
                    break;
                continue;
            case 2:
                if (name[6] == 'A')
                    break;
                continue;
            default:
                continue;
            }
            if (!IsOnCourse(region, i, course))
                continue;
            Raw<int>(0x304 + (s * 12 + Raw<int>(0x78C + s * 4)) * 4) = i;
            Raw<int>(0x78C + s * 4)++;
            if (IsLocked(i))
                continue;
            unlocked++;
            Raw<int>(0x71C + s * 4) = unlocked;
            if (ProfileEntryState(profile, 0x3CF, i) == 3)
                ++Raw<int>(0x7FC + s * 4);
            char *vehicle = (char *)FindVehicle(i);
            if (vehicle) {
                if (*(CgsID *)(vehicle + 0x10) != 0)
                    Raw<int>(0x86C + s * 4)++;
            }
        }
    }
    return unlocked;
}

// FUNCTION: 0x000d8400 ?RefreshStatus@CB3SatNavComponent@@QAEXXZ
// esc198 MATCH: its callers E0E80 (a CVec2 temporary in its own body) and D8530 (aligned body, direct call)
// moved GetCourseStatus's EBX profile param to the stack; PickStoreActive / PickRefreshStatus fix both.
void CB3SatNavComponent::RefreshStatus()
{
    CONV_STACK_THIS();
    SProfileRecord *profile = (SProfileRecord *)g_profile;
    int count, full;
    RegionCounts(m_region, count, full);
    for (int i = 0; i < count; i++) {
        int id = m_ids[m_region][i];
        if (id < full)
            Status(i) = GetRegionCourseStatus(m_region, id, profile);
        else
            Status(i) = GetCourseStatus(m_region, id, profile);
    }
}

// FUNCTION: 0x000d84d0 ?IndexOfId@CB3SatNavComponent@@QAEHH@Z
// A plain indexed for loop keeps the dead second switch skeleton of RegionCounts; a hand-walked
// do/while pointer loop lets the compiler delete it.
int CB3SatNavComponent::IndexOfId(int id)
{
    int count, full;
    RegionCounts(m_region, count, full);
    for (int i = 0; i < count; i++)
        if (m_ids[m_region][i] == id)
            return i;
    return -1;
}

// Takes a block from the list's heap free list and links it in front of the used blocks (null when none is free;
// the callers use block + 1 unchecked, as the game does).
static __forceinline CFeBlock *PickTakeBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = list->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    list->used = block;
    return block;
}
// CFeTexDict::Alloc (0x1C6850) expanded through g_feHeapLayers.
static __forceinline CFeSpriteDef *PickAlloc(int parent, int layer)
{
    CFeBlock *block = PickTakeBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}
// w49am: PickAlloc with the layer as a byte offset into the layer table (`layer * sizeof(CFeHeapLayer)` formed by
// the caller once per iteration: the shift is shared, the +4 of offsetof(blocks) folds into each lea).
static __forceinline CFeSpriteDef *PickAllocAtOffset(int parent, int off)
{
    CFeBlock *block = PickTakeBlock((CFeBlockList *)((char *)g_feFade.m_texDict.m_layers + off + offsetof(CFeHeapLayer, blocks)));
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

// 0x1C1530 CGt2dFrame::AddChild inlined (parent, position, size, colour).
static __forceinline CGt2dFrame *PickAddChild(CGt2dFrame *parent)
{
    CFeBlock *block = PickTakeBlock(&parent->kids);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    // parent and pos through n, then the block pointer advanced past the header and n re-formed from it for size and
    // colour (hud_009.cpp's HudAddChild form, esc291/esc612: the game's block-relative stores before `add eax,8`)
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// An image sprite of the picker: the CFeSprite rectangle, the uv rectangle at +0x20 and the texture at +0x30.
struct SPickImage
{
    CVec2 pos;                          // +0x00
    CVec2 size;                         // +0x08
    CVec4 colour;                       // +0x10
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    struct CTexture *tex;               // +0x30
    int   m_34;                         // +0x34
    char  m_38[4];
    PFN_FeSpriteFn draw;                // +0x3C
};

// The set-up of one image / text / panel sprite of the page. All arguments are formed before the first store, last one first.
static __forceinline void PickPlaceImage(SPickImage *img, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour,
                                         struct CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    img->tex = tex;
    img->m_34 = 0;
    img->uv0 = uv0;
    img->uv1 = uv1;
    ((CFeSprite *)img)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}

// The same for the picker's second panel image, where the game stores +0x34 after the two uv corners (0xDD073).
static __forceinline void PickPlaceImageUvFirst(SPickImage *img, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour,
                                                struct CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    img->tex = tex;
    img->uv0 = uv0;
    img->uv1 = uv1;
    AssignRef(img->m_34, 0);
    ((CFeSprite *)img)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}

// ---- Func_D8530 (0xD8530): opens the picker for a page ----
extern const unsigned char g_pickKindIdx[];     // 0x0039F990 per layout row: index into g_pickKindMode
extern const int g_pickKindMode[];              // 0x0039F978 (0x2F = the row lists career events)
extern const int g_pickBgIcons[];               // 0x0039F7E8 per region: two rows of three backdrop icon indices
#include "render/texrect.h"
extern const CTexRect kHelpRowArea, kBottomFadeArea;   // 0x0056FDB0 / 0x0056FE08 (C_vt_003AB4F0.cpp)
extern bool  g_fe4A1D6C;                        // 0x004A1D6C
extern float g_fe4A1D64;                        // 0x004A1D64
#define g_fe_4D4248 IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248
int GetCourse(int region, int entry);           // 0x00157A60 (assets_010: region=EAX, entry=ECX)
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event);    // 0x0001E1A0 (profile_001)
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x);       // 0x0001E2B0 (profile_001)
int  Func_1E050();                                                          // 0x0001E050 (profile_001)

static __forceinline int PickRegionBase(int region)
{
    switch (region) {
    case 0: return 0;
    case 1: return 9;
    case 2: return 0x15;
    }
    return 0;
}

// esc198: the aligned D8530 body must not call RefreshStatus directly, or LTCG moves GetCourseStatus's EBX
// profile param to the stack below it (R11/esc57); the game keeps it in EBX (0xD849C).
static __forceinline void PickRefreshStatus(CB3SatNavComponent *w)
{
    w->RefreshStatus();
}
extern float g_fe4A1D64;                // 0x004A1D64 (placeholder: float next to the texture-heap block 0x4A1D58)
extern bool  g_fe4A1D6C;                // 0x004A1D6C (placeholder: flag next to g_fe4A1D68)
#define g_fe_4D4248 IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_game+0x2D0A8)
extern const unsigned char g_pickKindIdx[];     // 0x0039F990 (per layout row: index into g_pickKindMode)
extern const int           g_pickKindMode[];    // 0x0039F978 (0x2F = the row lists career events)
float g_fe4A1D64;                                        // 0x004A1D64
bool g_fe4A1D6C;                                         // 0x004A1D6C

// FUNCTION: 0x000d8530?Func_D8530@CB3SatNavComponent@@QAE_NHHH@Z (MATCH m50x 41 -> 0, 10 builds on m38x's, m42x's and m45x's forms: three equal arms (region 31, the list's id 19, the count's test 9), the layer offsets named at the top (1), and three zeros read back from the fields cleared just before, which give m_region's address the number the last [this + region] sum needs. All of it is needed: each arm taken out alone costs 10 to 17 rows. The rest is history. m35x 47 -> 41, 40 builds: the loops' byte offsets formed in front of the loop with a second name inside give [layers + offset]; 31, not applied, with `region ? region : region` in the GetEventCourse call (one scratch register too many in front of it: tools/scratchorder.py). m26w 40 -> 37, 21 builds: `m_pos = 0` before RegionCounts gives `mov eax,esi`, but that store then stands in front of the switch (game: behind the join); the item list's index through helpers or `+=` 40-43. m20w 40 unchanged, 12 builds: a register compare in equal arms for `cur` 36 with the same dead load, seven forms of the item list's index no change. m15w 40 unchanged, 37 builds: `cur = region ? m_id : m_id` after the id == -1 arms gives the game's `mov eax,esi` (36) but leaves a dead load of m_region, not kept; no address form moves the [layers + offset] orders. m1x 169 -> 40, 1190 insns both: the six tiles' fields through one pointer to +0x20 (155), l6 / l14 turned into byte offsets in place after the mode store (150), one `parent` variable for the tile loop's three reads (86), the region named before GetEventCourse (76), the bars indexed instead of stepped (41), the row position named (40); left: `mov eax,esi` before the region switch (and a `mov edi,edi` pad), `[layers + offset]` base / index order at the two mode stores and the two loops, `[this + region]` at the last store, region in ECX before the item list: m_id read last there (`base + m_id`) fixes ECX but loads m_id too late (44); in-place offsets before the mode stores fix the order there but move the slots (208), l4 / l7 in place 259 / 343; i7w 205 -> 169: the tile pointers written on `this`, the sprite at +0x188 with +0x34 last, the two counts from two helpers with evNext between them; i6w 330 -> 205,1190 insns both: the bars' layer offset as `l7 << 4` (249), the list's fields stored on `this` from a byte offset (205); left: slots 8 apart in the tile / sprite pairs, `mov eax,esi` before the region switch, the tile loop's pointer (game &tile[1]; walked: 212); older: i5w 688 -> 330:(1) driver: the real CRaceClock::Update, so SUiPanel::Init leaves XMM6 / XMM7 alone and 0.0f stays in XMM7 (688 -> 561); (2) the tiles' index as one `t = i * 3 + k` (561 -> 368); (3) the bars' sizes built in place, no named w / h (364 -> 352); (4) tint before scale before origin (-> 344); (5) `e = m_id; e += base` (-> 334). Left: slots (region / profile / the two bools 4 apart), register rotation in the rows' arms. Older: w50e 795 -> 783 (the bar loop is the tile loop's form: the walked pointer starts at +0x34 (`bar[-1]`, `bar[0]`, as the game's `lea ecx,[ebx+0x34]` / `mov [ecx-4],eax`) and `off = l7 * sizeof(CFeHeapLayer)` goes to PickAllocAtOffset; w49al: the tile loop's `off = l4 * 16` 816 -> 795; the rest is the cascade of the frame 0x78 vs 0x58 (every [esp+N] differs, ESI/EDI pushed at entry), the loop-head pads (game `jmp; lea esp,[esp]; jmp`, ours one `lea esp,[esp]`) and EAX/EDX homes of parent/layers) older w49p 904 -> 816 (the layer-sum locals are declared l5, l14, l6, l4, l7 then profile (the game's lea order +5,+0xE,+6,+4,+7; l7 before l4 / profile in the middle: 904 -> 832) and `m_active = true; m_0B = false;` are the first statements, before the declarations (832 -> 816: the game's two stores precede its g_profile load); left: frame 0x78 vs 0x58 (every [esp+N] differs), ESI/EDI pushed at entry where the game pushes them after the sums and first stores, the tile loop's `add edx,eax` where the game keeps `lea edx,[edx+eax+4]` (the +4 of &layers[layer].blocks is hoisted: the Release / Rebuild issue), IV &tile[2] vs the game's &tile[1]; tried w49p: a walked pointer `t[-1] t[0] t[1]` for the tile loop (867, worse), CVec4 tint/black at function scope (identical), the five-declaration neighbours of the new order (all >= 832)) older: w41b 971 -> 911 (skeleton diff 187 -> 119; insns 1190 game / 1191 ours): (a) the icon quad's +0x30/+0x34 floats were also written as `quad->tex = 0` first (a dead double store, removed: 971 -> 963); (b) every Place call takes its anchor / pivot / size as CVec2 TEMPORARIES in the argument list instead of named locals (`Place(CVec2(0, g), CVec2(0, 0), CVec2(g, g), ..)`): VC folds const * const pivot products (12.0f * 0 -> 0 like the game, the named locals kept `mulss` on constants): 963 -> 911 (bar loop alone 963 -> 956, the 0x188 / 0x180 / quad sprites 956 -> 911; the bar loop's 12.0f/6.0f products are still not folded in the loop, the game's pre-loop block keeps only h*0 / w*0); (c) PickAddChild now stores parent, pos, then `block++; n = block` and size/colour (hud_009's HudAddChild form, esc291/esc612) so the first store group has the game's order; tried, neutral/worse: tile loop as `CFeSpriteDef *(*tile)[3]` (identical code; the game's IV is &tile[1] with [esi-4]/[esi]/[esi+4], ours &tile[2]), pivot hoisted out of the bar loop (identical), `Raw<SUiItemList>(0x294).m_items = ..` instead of the `list` pointer local (the stores then match but a spill appears: 911 -> 1049, ours keeps the Draw2DImage constant in ESI across the tile loop where the game stores the immediate each time); left: ESI/EDI pushed after the first stores in the game, the tile loop's `i` as a stack slot (`cvtsi2ss xmm0,[esp+0x10]`), XMM0 vs XMM7 zero home, frame 0x78 vs 0x58. (older w38 1264 -> 971 (mnemonic skeleton diff 321 -> 187; insns 1190 game / 1195 ours): (1) a MISSING store group: the game stores the node's pos/size/colour (8 floats) twice, inside the inlined AddChild and again through the node after `this+0x228 = node`; written as explicit stores through the local `node` the compiler deletes the first group as dead, read back through `CGt2dFrame *active = Raw<CGt2dFrame *>(0x228)` both survive (1264 -> 1158; same in Func_DC3E0); (2) the 0x10/0x14 pair is one `Raw<CVec2>(0x10) = CVec2(0.41666666f, 0.40625f)` (the game bounces both floats through a stack CVec2 and int-copies them); (3) the uv rectangles `img->uv0 = *(CVec2 *)&g_fe56FDB0[0]; img->uv1 = *(CVec2 *)&g_fe56FDB0[2]` (the game's int copies; same for g_fe56FE08; the extern stays float[4], the harness defines it so) and the 0x188 sprite's `uv0 = CVec2(a, a)`, `uv1 = CVec2(b - a, c - a)` (1158 -> 1065); (4) `if (b != 2) { picker search } else { m_id = ... }`: the game's `cmp b,2; je` puts the small arm after the big one (1065 -> 1023); (5) the tile loop indexed `tile[i * 3 + k]` over `for (i < 2)` instead of a walked pointer (1023 -> 971; the game's [esi-4]/[esi]/[esi+4] bases); the same index form for the bar loop is WORSE (1038); left: the game pushes ESI/EDI after the first block's stores (ours at entry), the Place inline's pivot/size CVec2 temporaries and int copies (movss [esp+N]; mov ecx,[esp+N]), register pressure; older: w9c 1401 -> 1248: the tail is the game's (`if (kind == 0) { DA0B0 ..; switch (b) } else { DAED0 ..; switch (b) with three separate arms }`, no store missing: every this-field store of the game is present); left: the game pushes ESI/EDI after the first block's stores (ours at entry), PickAlloc inline expansions and the tile/bar loops' pointer homes (`[ecx-4]` bases) and register pressure, anyVeh/anyEvent byte slots; this=EBX, ret 0xC; tried: driver helper without aligned local (fixed this=EBX), PickAlloc/PickAddChild expansions)
// Opens the picker for a page: resets the state, numbers the region's rows (events first from 0, vehicles
// from the region's first vehicle), picks the starting row (the page's remembered one, else the first row
// the profile allows), then builds the backdrop (black rect, six tiles, two panel images, crosshair bars),
// the track-record list panel and starts the first state. Returns true.
bool CB3SatNavComponent::Func_D8530(int kind, int sel, int b)
{
    CONV_STACK(kind);
    CONV_STACK(sel);
    CONV_STACK(b);
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    int l5 = m_layer + 5;
    int l14 = m_layer + 0xE;
    int l6 = m_layer + 6;
    int l4 = m_layer + 4;
    int l7 = m_layer + 7;
    SProfileRecord *profile = g_profile;
    int off = 0, o6 = 0, o14 = 0;               // m42x, m45x: byte offsets into the layers, named in front of the globals: [layers + offset]
    bool anyVeh = false;
    bool anyEvent = false;
    g_fe4A1D54 = false;
    Flag8E8() = true;
    // m50x: three zeros are read back from the fields just cleared (no code). Each one moves the number of m_region's address by one;
    // the store into m_regionIsVehicle below adds [this + region] in the game's order only when that number is a multiple of 4.
    Raw<char>(0x8E9) = m_0B;
    Clock() = 0.0f;
    Raw<float>(0x28C) = Clock();
    Raw<char>(0x290) = 0;
    Raw<char>(0x6FC) = Raw<char>(0x290);
    m_region = sel;
    Field700() = 0;
    Raw<char>(0x8E7) = 0;
    Raw<int>(0x8E0) = 0;
    Raw<int>(0x718) = 0;
    m_index = 0;
    m_260 = 0;
    Raw<int>(0x8EC) = 0;
    ScrollFocus() = 0;
    Scroll() = 0;
    ScrollMax() = 0;
    if (b != 2)
        m_isVehicle = false;
    memset((char *)this + 0x544, 0, 0x38);
    int count = RegionEntryCount(m_region);     // i7w: two helpers, the event number set between them (183 -> 169)
    int evNext = 0;
    int full = RegionFullCount(m_region);
    int vehNext = full;
    for (int i = 0; i < count; i++) {
        int row = PickRegionBase(m_region) + i;
        if (g_pickKindMode[g_pickKindIdx[row]] == 0x2F) {
            m_ids[m_region][i] = evNext;
            evNext++;
            anyEvent = true;
        } else {
            m_ids[m_region][i] = vehNext;
            vehNext++;
            anyVeh = true;
        }
        Func_D80E0(m_region, i);
    }
    PickRefreshStatus(this);
    if (b != 2) {
        m_last = -1;
        m_pos = -1;
        bool tryVeh = false;
        if (profile->m_49A || !anyVeh) {
            if (anyEvent) {
                int best = -1;
                for (int i = 0; i < kNumEvents; i++) {
                    if (g_calculatedData.m_eventUnlocked[i] && g_eventRank[i] > best)
                        best = g_eventRank[i];
                }
                for (int e = 0; e < kNumEvents; e++) {
                    CgsID track = GetEventTrack(EventFirstId(e));
                    if (m_region != TrackVariantRegion(track))
                        continue;
                    if (!Func_1E1A0(best, profile, e))
                        continue;
                    int region = m_region;
                    m_id = GetEventCourse(e, region ? region : region);     // m38x: equal arms (no code), only for the match: region is then no
                    int pos = IndexOfId(m_id);                              // scratch value, and EAX / ECX fall right in the calls below (10 rows)
                    m_isVehicle = false;
                    m_pos = pos;
                    m_index = e;
                    break;
                }
            } else {
                tryVeh = anyVeh;
            }
        } else {
            tryVeh = true;
        }
        if (tryVeh) {
            int best = Func_1E050();
            for (int v = 0; v < kNumVehicleIds; v++) {
                char name[16];
                CgsIDToString(g_vehicleIds[v], name);
                switch (m_region) {
                case 0:
                    if (name[6] != 'U')
                        continue;
                    break;
                case 1:
                    if (name[6] == 'E')
                        break;
                    continue;
                case 2:
                    if (name[6] == 'A')
                        break;
                    continue;
                default:
                    continue;
                }
                if (!Func_1E2B0(profile, v, best))
                    continue;
                m_id = GetCourse(m_region, v);
                int pos = IndexOfId(m_id);
                m_isVehicle = true;
                m_pos = pos;
                m_index = v;
                break;
            }
        }
        if (m_pos == -1) {
            int region = m_region;
            int id = m_regionId[region];
            m_id = id;
            if (id == -1) {
                int cnt, unusedFull;
                RegionCounts(region, cnt, unusedFull);
                m_pos = 0;
                // m38x: the test in two equal arms, only for the match (joined late, no code): region lives past the counts' switch, which
                // then works on a copy as in the game (`mov eax,esi`, 17 rows)
                if (region) { if (cnt <= 0) goto picked; } else { if (cnt <= 0) goto picked; }
                while (m_pos < cnt) {
                    if (Status(m_pos)) {
                        m_id = m_ids[m_region][m_pos];
                        int pos = m_pos;
                        m_isVehicle = g_pickKindMode[g_pickKindIdx[PickRegionBase(m_region) + pos]] != 0x2F;
                        break;
                    }
                    m_pos++;
                }
            picked:;
            } else {
                m_pos = IndexOfId(id);
                m_isVehicle = m_regionIsVehicle[region];
            }
            int cur = m_id;
            m_index = -1;
            if (m_isVehicle) {
                for (int i = 0; i < kNumVehicleIds; i++) {
                    if (IsOnCourse(m_region, i, cur)) {
                        m_index = i;
                        break;
                    }
                }
            } else {
                for (int i = 0; i < kNumEvents; i++) {
                    if (IsEventOnCourse(i, m_region, cur)) {
                        m_index = i;
                        break;
                    }
                }
            }
        }
        m_regionId[m_region] = m_id;
        m_regionIsVehicle[m_region] = m_isVehicle;
    } else {
        m_id = m_ids[m_region][m_pos];
    }
    Raw<float>(0x704) = 0.0f;
    Raw<float>(0x708) = 0.0f;
    m_710 = 0.0f;
    o6 = l6 * sizeof(CFeHeapLayer);         // m1x, m45x: byte offsets, used again by the allocations below
    ((CFeHeapLayer *)((char *)g_feFade.m_texDict.m_layers + o6))->mode = 0x10;
    o14 = l14 * sizeof(CFeHeapLayer);
    ((CFeHeapLayer *)((char *)g_feFade.m_texDict.m_layers + o14))->mode = 8;
    g_fe4A1D64 = 0.0f;
    CGt2dFrame *node = PickAddChild(root);
    Raw<CGt2dFrame *>(0x228) = node;
    {
        CGt2dFrame *active = Raw<CGt2dFrame *>(0x228);
        active->pos.x = 0.0f;
        active->pos.y = 0.0f;
        active->size.x = 1.0f;
        active->size.y = 1.0f;
        active->colour.x = 1.0f;
        active->colour.y = 1.0f;
        active->colour.z = 1.0f;
        active->colour.w = 1.0f;
    }
    Raw<CFeSpriteDef *>(0x214) = PickAlloc(Raw<int>(0x228), l7);
    Raw<CVec2>(0x10) = CVec2(0.41666666f, 0.40625f);
    int parent;                             // m1x: one variable for the three reads (150 -> 86: the stack slots)
    int off4 = l4 * sizeof(CFeHeapLayer);   // m35x: formed in front of the loop, a name of its own inside: [layers + off] as in the game (47 -> 41 with off7)
    for (int i = 0; i < 2; i++) {           // two rows of three tiles at +0x164 (i7w: on `this`, no row pointer)
        off = off4;
        parent = Raw<int>(0x228);
        Raw<CFeSpriteDef *>(0x164 + i * 12) = PickAllocAtOffset(parent, off);
        parent = Raw<int>(0x228);
        Raw<CFeSpriteDef *>(0x168 + i * 12) = PickAllocAtOffset(parent, off);
        parent = Raw<int>(0x228);
        Raw<CFeSpriteDef *>(0x16C + i * 12) = PickAllocAtOffset(parent, off);
    }
    Raw<CFeSpriteDef *>(0x17C) = PickAllocAtOffset((int)root, o14);
    Raw<CFeSpriteDef *>(0x180) = PickAllocAtOffset((int)root, o14);
    {
        CVec4 black;
        black.x = 0.0f;
        black.y = 0.0f;
        black.z = 0.0f;
        black.w = 0.0f;
        ((CFeSprite *)Raw<CFeSpriteDef *>(0x214))->Place(CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(640.0f, 480.0f), black, Draw2DSprite);
    }
    for (int i = 0; i < 2; i++) {
        for (int k = 0; k < 3; k++) {
            int t = i * 3 + k;
            SPickImage *img = (SPickImage *)Raw<CFeSpriteDef *>(0x164 + t * 4);
            CVec2 *uv = &img->uv0;                  // m1x: +0x20 .. +0x34 all through one pointer (169 -> 155)
            ((int *)uv)[4] = (int)g_feIconTextures[g_pickBgIcons[m_region * 6 + t]];    // tex
            ((int *)uv)[5] = 0;                     // m_34
            uv[0] = g_iconRects[0].uv0;             // esc309: the game reads 0x5576B0..0x5576BC (rect 0),
            uv[1] = g_iconRects[0].uv1;             // not the first float of rects 0..3
            ((CFeSprite *)img)->Place(CVec2((float)k * 512.0f, (float)i * 512.0f), CVec2(0.0f, 0.0f), CVec2(512.0f, 512.0f),
                                      g_feFade.m_white, (PFN_FeSpriteFn)Draw2DImage);
        }
    }
    PickPlaceImage((SPickImage *)Raw<CFeSpriteDef *>(0x180), CVec2(0.0f, krContentOuterHeight), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krTitleBarHeight),
                   g_feFade.m_white, g_feTexture464658, kHelpRowArea.uv0, kHelpRowArea.uv1);
    {
        SPickImage *quad = (SPickImage *)Raw<CFeSpriteDef *>(0x17C);
        ((float *)quad)[0xC] = 0.0f;                // the icon quad keeps two floats in +0x30 / +0x34 instead of a texture
        ((float *)quad)[0xD] = 1.0f;
        quad->uv0 = kBottomFadeArea.uv0;
        quad->uv1 = kBottomFadeArea.uv1;
        ((CFeSprite *)quad)->Place(CVec2(0.0f, krContentHeight), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krHelpBarRowHeight),
                                   g_feFade.m_white, (PFN_FeSpriteFn)DrawFeQuadIcon90);
    }
    Raw<CFeSpriteDef *>(0x188) = PickAllocAtOffset((int)root, o6);
    PickPlaceImageUvFirst((SPickImage *)Raw<CFeSpriteDef *>(0x188), CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krScrollPixelsX, krTileGridSizeY), g_feFade.m_colourF0,
                   g_fe464660, CVec2(krOneOverTilePixels, krOneOverTilePixels), CVec2(krBackdropColumns - krOneOverTilePixels, krTileMapCellsY - krOneOverTilePixels));
    {
        // i6w: the entry's byte offset, and the list's fields on `this` (the game's [ebx+0x294..0x2A0]): 249 -> 205
        // m38x: equal arms on e (no code), only for the match: one use more gives the entry EAX and the region ECX (14 rows)
        int e = m_id;
        int off = (PickRegionBase(m_region) + (e ? e : e)) * sizeof(g_fe_41A360[0]);
        Raw<SUiItemList>(0x294).m_items = ((SPickList2 *)((char *)g_fe_41A360 + off))->items;
        Raw<SUiItemList>(0x294).m_count = ((SPickList2 *)((char *)g_fe_41A360 + off))->count;
        Raw<SUiItemList>(0x294).m_0c = 1.0f;
        Raw<SUiItemList>(0x294).m_08 = 10.0f;
        Raw<SUiPanel *>(0x22C) = (SUiPanel *)PickAlloc(Raw<int>(0x228), l5);
        CVec4 tint;
        tint.x = 1.0f;
        tint.y = 1.0f;
        tint.z = 1.0f;
        tint.w = 1.0f;
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        Raw<SUiPanel *>(0x22C)->Init(&origin, &scale, &tint, -g_k3A69B4, *(int *)((char *)&g_carSlots + 0x5BC),
                                     &Raw<SUiItemList>(0x294));
    }
    {
        for (int n = 0; n < 2; n++) {
            CFeSpriteDef **bar = &Raw<CFeSpriteDef *>(0x34) + n * 2;    // m1x: indexed, not stepped (76 -> 41)
            off = l7 << 4;             // sizeof(CFeHeapLayer); i6w: a shift, else VC shares it with the first PickAlloc's index (330 -> 249)
            bar[-1] = PickAllocAtOffset(Raw<int>(0x228), off);
            bar[0] = PickAllocAtOffset(Raw<int>(0x228), off);
            ((CFeSprite *)bar[-1])->Place(CVec2(krCursorStartX, 0.0f), CVec2(0.0f, 0.0f), CVec2(12.0f, krCrossHairHeight), kFadedColour, Draw2DSprite);
            ((CFeSprite *)bar[0])->Place(CVec2(0.0f, krCursorStartY), CVec2(0.0f, 0.0f), CVec2(krCrossHairWidth, 6.0f), kFadedColour, Draw2DSprite);
        }
    }
    if (kind == 0) {
        Func_DA0B0();
        AssignRef(Raw<char>(0x8E4), 0);
        Raw<float>(0x18) = 1.0f;
        Raw<float>(0x1C) = 1.0f;
        Raw<float>(0x20) = 0.0f;
        Raw<float>(0x24) = 0.0f;
        Func_DDCF0();
        Raw<float>(0x28) = krCursorStartX;
        Raw<float>(0x2C) = krCursorStartY;
        *((char *)&g_game + 0x2D09A) = 0;
        switch (b) {
        case 0:
        case 2:
            Func_E12D0(0.0f, true);
            break;
        case 1:
            Func_E12D0(krBoxTotalTime, false);
            break;
        }
    } else {
        Func_DAED0();
        Func_E0CA0();
        Raw<char>(0x8E4) = 3;
        switch (b) {
        case 0:
            Func_E12D0(0.0f, true);
            break;
        case 1:
            Func_E12D0(krBoxTotalTime, false);
            break;
        case 2:
            Func_E12D0(krBoxTotalTime, false);
            break;
        }
    }
    Raw<float>(0x714) = 0.0f;
    Func_DA910(0.0f);
    Func_E1CA0(0.0f);
    Raw<char>(0x290) = 1;
    return true;
}
extern float g_fe4A1D68;                // 0x004A1D68 (placeholder: a float next to the texture-heap block 0x4A1D58)

// The loader's state words (g_fe_4D4244 = +0x23C and the flags at +0x240 / +0x232, all inside g_frontEnd).
template <class T> static inline T &FeLoaderRaw(int offset) { return *(T *)((char *)&g_frontEnd + offset); }
extern void *g_fe4A1D58;                // 0x004A1D58 (placeholder name: a block of the texture heap, layer + 8)
void *g_fe4A1D58;                                        // 0x004A1D58
float g_fe4A1D68;                                        // 0x004A1D68

// FUNCTION: 0x000d9730 ?Slot0@CB3SatNavComponent@@
// (esc169 MATCH: the loader wait is a done-flag loop `bool idle = false; while (!idle) { if (state == 0x17)
// idle = true; else Poll(); }`, which c2 leaves unrotated with 0x17 in a register (`mov edi,0x17; cmp [g],edi;
// je; call; jmp`); every `while (state != 0x17)`, explicit-peel, goto, for(;;) and esc164 do-while form scored
// 11-28. The colour reset goes through a `CGt2dFrame *node = m_228` local (`node->colour`), which keeps the node
// in EBX and adds +0x10 with a lea.)
// Per-frame update (virtual slot 0; the argument is the frame time, a float in an int slot). Idle
// until m_8e4; then by screen phase: 5 -> E1F10, 3/4 -> E0440 and, once, switches the background movie
// back to 0x1A (D:\tracks\_FEMain.xmv): closes the current one (Func_154A0), stops its soundtrack, sets
// the movie index and polls StreamReady until the loader reports the new movie open (state 0x17); then
// (also phase 2) the fade colour's alpha at the entry's node is reset.
void CB3SatNavComponent::Slot0(int arg)
{
    if (!m_8e4) {
        Func_DE220(*(float *)&arg);
        return;
    }
    switch (g_feFade.m_phase) {
    case 5:
        Func_E1F10(*(float *)&arg);
        return;
    case 3:
    case 4:
        Func_E0440(arg);
        if (FeLoaderRaw<int>(0x240) != 0x1A) {
            if (g_fe4A1D58) {
                g_feFade.m_texDict.Free(m_layer + 8, g_fe4A1D58);
                g_fe4A1D58 = 0;
            }
            g_frontEnd.Func_154A0();
            g_frontEnd.StopMovie();
            FeLoaderRaw<int>(0x240) = 0x1A;
            bool idle = false;          // esc169: a done-flag loop (see the note above)
            while (!idle) {
                if (FeLoaderRaw<int>(0x23C) == 0x17)
                    idle = true;
                else
                    WidgetStreamPoll();
            }
        }
        FeLoaderRaw<bool>(0x232) = false;
        // fall through
    case 2:
        {
            CGt2dFrame *node = *(CGt2dFrame **)((char *)this + 0x228);
            CVec4 c = node->colour;
            c.w = g_feFade.m_progress;
            node->colour = c;
        }
        break;
    }
}

extern void *g_fe4A1D50;             // 0x004A1D50 (a block of the texture heap, layer + 8)
extern void (*g_onlineFree)(void *mem);                // 0x007593D8
extern CFeStreamBuffer *g_memHookOwner;                // 0x004A1ED8

extern void *g_fe4A1D50;                // 0x004A1D50 (placeholder name: a block of the texture heap, layer + 8)
void *g_fe4A1D50;                                        // 0x004A1D50
CFeStreamBuffer *g_memHookOwner;                         // 0x004A1ED8

// FUNCTION: 0x000d9860 ?Release@CB3SatNavComponent@@UAEXXZ (i4w 4 -> MATCH: the null test in FreeRootInline's unlink. Older: w50e 24 -> 4, 718 insns both, the whole function is the game's except 4 EDX/ECX rows: the root sprite free's tail (FreeRootInline: `mov ecx,[esi]; mov ecx,[ecx+0x10]` in the game = heap in ECX, freeList in ECX, the second heap load in EDX; ours EDX, ECX, ECX; the same swap in 0xE99A0's FeFreeRootNode) -- tried: no n0 local, freeList through a named local (no change); w50e: (1) `Raw<char>(0xA) = 0` is the first statement, before the layer sums (the game's `xor ebx,ebx` / `mov [ebp+0xa],bl` slots: 24 -> 16); (2) `off7` declared before the `q` pair pointer (the game's `shl edi,4` before `lea ecx,[ebp+0x34]`: 16 -> 10); (3) `le` declared before `ld` (the spill of the +0xD sum lands after `lea esi,[ecx+0xE]` as in the game: 10 -> 4); w49al/w49am: the slot-pair loop is the byte-offset form (FreeLayerBlockAtOffset, off7 = l7 * sizeof(CFeHeapLayer), see FreeSpriteAtOffset in C_vt_003AB5D0.cpp): VC shares the shift and folds the +4 into each lea, 134 -> 24; older w19d: the pair loop hoisted `(l7<<4)+4` (`add edi,4`) where the game keeps edi = l7<<4 and puts the +4 in each `lea [edi+edx+4]`. Tried (w19d): a free helper reading block->next before the list lookup, `(char *)layers + (layer << 4) + 4` byte arithmetic, `&layers[layer]` then `.blocks`, g_feTexDict.FreeInline (all 134-141); earlier esc169: 154 -> 148, the final wait loop as Slot0's done-flag loop now matches (EDI = 0x17, no pad); esc167: 208 -> 154 with the esc164 do-while; ours also pads the pair loop's head (`jmp; lea esp,[esp]`, the game does not); prologue sums, the free blocks, the root-sprite free and the loader tail match in shape; the game's two-iteration pair loop at +0x30/+0x34 keeps edi = layer<<4 and adds the 4 in each lea, ours hoists the +4 into edi (add edi,4 before the loop), which shifts every later register/offset; also the root free swaps ecx/edx in its tail; tried: sums in declared order (fixed), cached next pointer, n0 local before the list (kept), index form for the pair loop (worse, 562 vs 518 diff lines); hk2_16: pair loop as do-while or while-post (same 148), inlined m_layer+7 in the pair loop (151), dropping the l9/l5 locals (229); suspect: the game keeps the pair loop's counter in [esp+0x18] and reads layer<<4 from it, so the local set/order of the l7 chain differs; best score 148)
// Virtual slot 1: frees every heap block of the picker (texture heap and sprite layers), then
// stops the loader's movie (CB3FrontEnd::Func_154A0 and CFeStreamBuffer::Release expanded) and waits
// for the loader to reach state 0x17.
void CB3SatNavComponent::Release()
{
    Raw<char>(0xA) = 0;
    int l9 = m_layer + 9;
    int l5 = m_layer + 5;
    int l4 = m_layer + 4;
    int l7 = m_layer + 7;
    int l8 = m_layer + 8;
    int le = m_layer + 0xE;
    int ld = m_layer + 0xD;
    if (Raw<void *>(0x188)) {
        g_feFade.m_texDict.Free(m_layer + 6, Raw<void *>(0x188));
        Raw<void *>(0x188) = 0;
    }
    if (Raw<void *>(0x17C)) {
        FreeLayerBlock(Raw<void *>(0x17C), le);
        Raw<void *>(0x17C) = 0;
    }
    if (Raw<void *>(0x180)) {
        FreeLayerBlock(Raw<void *>(0x180), le);
        Raw<void *>(0x180) = 0;
    }
    void **p = (void **)((char *)this + 0x164);
    for (int n = 6; n; n--, p++) {
        if (*p) {
            FreeLayerBlock(*p, l4);
            *p = 0;
        }
    }
    if (Raw<void *>(0x214)) {
        FreeLayerBlock(Raw<void *>(0x214), l7);
        Raw<void *>(0x214) = 0;
    }
    if (Raw<CFeSpriteDef *>(0x228)) {
        FreeRootInline(Raw<CFeSpriteDef *>(0x228));
        Raw<void *>(0x228) = 0;
    }
    int off7 = l7 * sizeof(CFeHeapLayer);
    void **q = (void **)((char *)this + 0x34);
    for (int n = 2; n; n--, q += 2) {
        FreeLayerBlockAtOffset(q[-1], off7);
        q[-1] = 0;
        FreeLayerBlockAtOffset(q[0], off7);
        q[0] = 0;
    }
    p = (void **)((char *)this + 0x18C);
    for (int n = 12; n; n--, p++) {
        if (*p) {
            FreeLayerBlock(*p, l8);
            *p = 0;
        }
    }
    if (Raw<void *>(0x1BC)) {
        FreeLayerBlock(Raw<void *>(0x1BC), ld);
        Raw<void *>(0x1BC) = 0;
    }
    if (Raw<int>(0x24C))
        Func_DD9C0();
    Func_E09F0();
    if (Raw<void *>(0x22C)) {
        FreeLayerBlock(Raw<void *>(0x22C), l5);
        Raw<void *>(0x22C) = 0;
    }
    p = (void **)((char *)this + 0x1C0);
    for (int n = 12; n; n--, p++) {
        if (*p) {
            FreeLayerBlock(*p, l9);
            *p = 0;
        }
    }
    if (g_fe4A1D50) {
        FreeLayerBlock(g_fe4A1D50, l8);
        g_fe4A1D50 = 0;
    }
    if (g_fe4A1D58) {
        FreeLayerBlock(g_fe4A1D58, l8);
        g_fe4A1D58 = 0;
    }
    if (Raw<void *>(0x1F0)) {
        FreeLayerBlock(Raw<void *>(0x1F0), l8);
        Raw<void *>(0x1F0) = 0;
    }
    if (Raw<void *>(0x1F4)) {
        FreeLayerBlock(Raw<void *>(0x1F4), l8);
        Raw<void *>(0x1F4) = 0;
    }
    if (Raw<void *>(0x1F8)) {
        FreeLayerBlock(Raw<void *>(0x1F8), l8);
        Raw<void *>(0x1F8) = 0;
    }
    if (Raw<void *>(0x1FC)) {
        FreeLayerBlock(Raw<void *>(0x1FC), l8);
        Raw<void *>(0x1FC) = 0;
    }
    if (Raw<void *>(0x200)) {
        FreeLayerBlock(Raw<void *>(0x200), l8);
        Raw<void *>(0x200) = 0;
    }
    SFeLoaderData *ld_ = (SFeLoaderData *)&g_frontEnd;
    if (ld_->m_240 != 0x1A) {
        if (ld_->m_state != 0x18) {
            XMVDecoder_TerminateImmediately(ld_->m_movie.m_decoder);
            ld_->m_movie.m_paused = true;
            while (!ld_->m_movieDone)
                ld_->m_movie.Update();
            ld_->m_movie.Close();
            CFeStreamBuffer *buf = &ld_->m_buffer;
            if (buf == g_memHookOwner) {
                *GetOnlineMemHooks() = g_defaultMemHooks;
                g_memHookOwner = 0;
            }
            void **data = (void **)((char *)buf + 4);
            if (*data) {
                g_onlineFree(*data);
                *data = 0;
            }
            ((int *)buf)[2] = 0;
            ((int *)buf)[3] = 0;
            ((int *)buf)[4] = 0;
            ((char *)buf)[0] = 0;
        }
        ld_->m_state = 0x18;
        g_frontEnd.StopMovie();
        ld_->m_240 = 0x1A;
        bool idle = false;
        while (!idle) {
            if (ld_->m_state == 0x17)
                idle = true;
            else
                WidgetStreamPoll();
        }
    }
    FeLoaderRaw<bool>(0x232) = false;
    Raw<bool>(0x8E7) = false;
}

// esc678: __forceinline. As `static inline` the three call sites (two in 0xE1AF0, one in 0xDF6E0) were expanded
// only while the harness had stand-ins for the 2D batch draws; with the real render2d_006.cpp bodies, as in the
// whole-program link, LTCG called an out-of-line copy the game does not have (0xE1AF0 249 there).
static __forceinline CVec2 LayoutPointOff(int layout, int index)
{
    int off = (LayoutBase(layout) + index) << 2;
    CVec2 r;
    r.x = (float)*(const short *)((const char *)&g_layoutPoints[0].x + off);
    r.y = (float)*(const short *)((const char *)&g_layoutPoints[0].y + off);
    return r;
}


// The "best time" caption beside a picker entry's flash sprite (Func_DA0B0 expands it in both arms).
static __forceinline void EntryCaption(CB3SatNavComponent *w, CFeSpriteDef **slot2, int layer, CVec2 &pt, float rev)
{
    if (!*slot2)
        *slot2 = g_feFade.m_texDict.Alloc(w->SprParent(), layer);
    if (rev > 0.0f) {                   // k3x: both components in each arm; the extra uses give `pt` the lower slot
        pt.x -= 35.0f;
        pt.y -= 15.0f;
    } else {
        pt.x += 35.0f;
        pt.y -= 15.0f;
    }
    wchar_t *text = (wchar_t *)((char *)w + 0x8F0);
    FormatTitleText(text, (const wchar_t *)g_textBank->strings[244], 0x20, false);
    CVec2 pivot(rev, 1.0f);
    ((CHudSprite *)*slot2)->SetPromptText(g_graphicsManager.m_font, &pt, &pivot, &g_feFade.m_white, 1, 2, 0, 60.0f, text, 0, FLT_MAX);
}

extern const unsigned char g_pickReverse[];     // 0x0039FA20 (per layout row: slot direction flag)

// FlashSpriteInit with the icon codes as ints and the game's store order in Func_DA0B0 (0xDA33F..0xDA39C).
static __forceinline void EntryFlashInit(CFeFlashSprite *s, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                         const CVec4 *col, float f30, int i20, int b34, int b35, int b36)
{
    CFeFlashParams *p = &s->p;
    p->m_34 = (unsigned char)b34;
    p->m_35 = (unsigned char)b35;
    p->m_20 = i20;
    p->m_30 = f30;
    p->m_28 = 0.0f;
    p->m_24 = 0.0f;
    p->m_36 = (unsigned char)b36;
    s->pos = *anchor - *pivot * *size;
    s->size = *size;
    s->colour = *col;
    s->draw = FeDrawFlash;
    s->p.m_2c = 1.0f;
}

// Func_DA0B0's two entry arms as TU-local helpers (the game keeps each arm's CVec2 / CVec4 locals in their own stack
// slots, so the two caption calls are not merged). Entries before `full` are the courses.
static __forceinline void EntryFlashCourse(CB3SatNavComponent *w, CFeSpriteDef **slot, CFeSpriteDef **slot2, int i,
                                           int id, int tag, int l8, int l9, CVec2 &pt, CVec2 &size)
{
    if (!*slot)
        *slot = g_feFade.m_texDict.Alloc(w->SprParent(), l8);
    pt = LayoutPointOff(w->m_region, i);
    float rev = (float)(signed char)g_pickReverse[LayoutBase(w->m_region) + i];
    int b34 = 0x2F, b35 = 0x30;
    CVec4 white;
    white.w = white.z = white.y = white.x = 1.0f;
    size = kEntrySize;
    switch (w->Status(i)) {
    case 4:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        b34 = 0x31;
        break;
    case 3:
        b34 = 0x35;
        b35 = 0x36;
        break;
    case 1:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        break;
    }
    EntryFlashInit((CFeFlashSprite *)*slot, &pt, &CVec2(0.5f, 0.5f), &size, &white, 0.0f, id, b34, b35, (unsigned char)(tag + id));
    int now = w->Status(i);
    if (now == 2 || now == 3)
        EntryCaption(w, slot2, l9, pt, rev);
}

static __forceinline void EntryFlashOther(CB3SatNavComponent *w, CFeSpriteDef **slot, CFeSpriteDef **slot2, int i,
                                          int id, int l8, int l9, CVec2 &pt, CVec2 &size)
{
    if (!*slot)
        *slot = g_feFade.m_texDict.Alloc(w->SprParent(), l8);
    pt = LayoutPointOff(w->m_region, i);
    float rev = (float)(signed char)g_pickReverse[LayoutBase(w->m_region) + i];
    int b34 = 0x32;
    CVec4 white;
    white.w = white.z = white.y = white.x = 1.0f;
    size = kEntrySize;
    switch (w->Status(i)) {
    case 4:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        b34 = 0x34;
        break;
    case 1:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        break;
    }
    EntryFlashInit((CFeFlashSprite *)*slot, &pt, &CVec2(0.5f, 0.5f), &size, &white, 0.0f, id, b34, 0x33, 0xFF);
    int now = w->Status(i);
    if (now == 2 || now == 3)
        EntryCaption(w, slot2, l9, pt, rev);
}

// The first course's icon number of a region. Func_DA0B0 uses it with RegionEntryCount and RegionFullCount above: three
// helpers that each read m_region again (RegionCounts sets both counts before the caller can store the first).
static __forceinline int RegionFirstTag(int region)
{
    return region == 1 ? 7 : (region == 2 ? 15 : 1);
}

// An entry without a status gives back both its sprites (flash and caption).
static __forceinline void ReleaseEntrySlots(CFeSpriteDef **slot, CFeSpriteDef **slot2, int l8, int l9)
{
    if (*slot) {
        g_feFade.m_texDict.Free(l8, *slot);
        *slot = 0;
    }
    if (*slot2) {
        g_feFade.m_texDict.Free(l9, *slot2);
        *slot2 = 0;
    }
}

extern const unsigned char g_pickReverse[];     // 0x0039FA20 (per layout row: slot direction flag)

// FUNCTION: 0x000da0b0 ?Func_DA0B0@CB3SatNavComponent@@QAEXXZ (k3x 81 -> MATCH: stack slots follow the number of uses in the
// source: the caption's `pt.y -= 15` written in both arms (pt below size, and the zero / 0.5 registers with it: 37), the icon
// bytes and the position in plain member order (21), one release arm in an if / else-if chain (l8 / l9 / i slots: 0).
// Older: i3w 112 -> 81. i1w 165 -> 112: three region helpers that each
// read m_region (the count is stored between the first two), the arms' icon numbers before `white` and `size`, the
// flash's pivot offset before its float stores; left: pt / size slots swapped, the zero in xmm0 (game xmm2);
// h16w 523 -> 165, insns 535 = the
// game's: the harness links the real SetPromptText (456, the link's score); 0x408128 is one CVec2, copied whole; the icon
// codes are ints; the status is read again at every test; plain for loops, the last one indexed; `size` declared before
// `pt`. Left: homes of 0.5 / zero / the product in the flash init (XMM1/2/0), slots of l8, l9, i. w60e 735 -> 630 (insns 519, game 535: the two arm helpers take one function-scope `CVec2 pt, size` by reference, as the game's one pair at [esp+0x18] / [esp+0x20] shared by both arms; with a helper-local pair each arm had its own (ours 0x18/0x28 and 0x38/0x40; the game's whites stay per arm, 0xB0 / 0xC0); left: frame 0xd4 vs 0xc4 (the game packs the caption pivot over the second arm's white at 0xC4 and has no extra temporary pair at 0xA0..0xAC: ours has the `pivot*size` / `anchor - ..` results of the inlined FlashSpriteInit in two more pairs; `CVec2 off = *pivot * *size` and a const-ref expression temporary for the caption pivot: no change); w47a 850 -> 735 (insns 539 game 535, frame 0xc4 = game at the time): the release code is a TU-local forceinline ReleaseEntrySlots in the else of `if (status)` in BOTH arms (no `goto release` / `next:`): VC cross-jumps the two copies to one block placed after arm 2 as in the game (je da7cd from both arms), and `if (status == 0) release else arm` lays the release inline (jne over it) = wrong layout, so the condition is `if (status) arm else release`; the status is read once into a local for the loop and handed to the arm helpers for their switch, the post-Init caption test re-reads `w->Status(i)` into a local (`int now`) (reading it through the accessor at the switch too merged the two SetPromptText calls again, 767; the caller's status local used for the late test: 749); left: this lives in EDI here and the game's EBX (the game clobbers EBX with the region index at +0x110 and reloads `mov ebx,[ebp+8]` at +0x35b / +0x755), id is EBX here and a stack slot (esp+0x2c) in the game, `i` stack slot [esp+0x28] vs [esp+0x10], the count store sits before the second switch in the game; tried: status/id declaration order (no change). Older: w33a 862 -> 850: the layout point through this TU's LayoutPointOff (`shl eax,2` byte-offset form, as 0xDA910/0xE1AF0), the two arms as TU-local forceinline helpers EntryFlashCourse / EntryFlashOther (same code as inline arms). The game has TWO SetPromptText calls (one per arm, own pt/pivot slots: arm 1 pivot [esp+0xc4], arm 2 [esp+0xcc]) and puts the release code (both Frees) after arm 2's caption; ours cross-jumps the two captions into one call and lays the Frees after arm 1 (9 calls vs 10). Tried (no change in the merge): separate pivot objects per arm at function scope, per-arm helpers with their own locals, pivot passed by reference. Older: frame (and esp,-16, sub 0xc4) and the call sequence follow the disassembly, but the register homes differ throughout: the game keeps this in EBX (reloaded from [ebp+8] after the A arm clobbers it), the slot pointer in ESI, region in ECX, and reloads g_fe408128/40812C at every use; ours homes this in ESI, count in EBX, hoists the constants into XMM registers and builds the layout index with [eax*4+table] instead of shl eax,2; tried: separate second-slot pointer vs slot+13 (no change), region local at the head (no change), escaping g_fe408128/g_fe40812C in the driver (no change))
// Rebuilds the entries' flash sprites (+0x18C) and caption sprites (+0x1C0) for the current region:
// each listed entry with a status gets a flash sprite at its layout point (the byte triple depends
// on the status and on whether the entry is a course), statuses 2 and 3 also get the caption;
// entries without a status free both. The unused slots up to 12 are freed.
void CB3SatNavComponent::Func_DA0B0()
{
    CONV_STACK_THIS();
    int l8 = m_layer + 8;
    int l9 = m_layer + 9;
    Raw<int>(0x8E0) = RegionEntryCount(m_region);
    int full = RegionFullCount(m_region);
    int tag = RegionFirstTag(m_region);
    CVec2 size, pt;     // both arms write the layout point and the flash size through one pair (the game's 0x18 / 0x20)
    for (int i = 0; i < Raw<int>(0x8E0); i++) {
        CFeSpriteDef **slot = (CFeSpriteDef **)((char *)this + 0x18C) + i;
        CFeSpriteDef **slot2 = slot + 13;
        int id = m_ids[m_region][i];
        // k3x: one release for both kinds (two copies count l8 / l9 twice and move them to lower stack slots)
        if (id < full && Status(i))
            EntryFlashCourse(this, slot, slot2, i, id, tag, l8, l9, pt, size);
        else if (id >= full && Status(i))
            EntryFlashOther(this, slot, slot2, i, id, l8, l9, pt, size);
        else
            ReleaseEntrySlots(slot, slot2, l8, l9);
    }
    for (int n = Raw<int>(0x8E0); n < 12; n++) {
        if ((&Raw<void *>(0x18C))[n]) {
            FreeLayerBlock((&Raw<void *>(0x18C))[n], l8);
            (&Raw<void *>(0x18C))[n] = 0;
        }
        if ((&Raw<void *>(0x1C0))[n]) {
            FreeLayerBlock((&Raw<void *>(0x1C0))[n], l9);
            (&Raw<void *>(0x1C0))[n] = 0;
        }
    }
}

// FUNCTION: 0x000da910 ?Func_DA910@CB3SatNavComponent@@QAEXM@Z
// f15a 13 -> MATCH: the layout point is this TU's LayoutPointOff (the byte-offset form `shl ecx,2; [ecx+0x39F860]`
// that 0xE1AF0 and 0xDF6E0 already use), not the header's GetLayoutPoint (`[ecx*4+..]` twice).
// History (formerly not matching; w27a 199 -> 13: (1) `float k = t * 0.5f; s = k + 0.5f;` like the m_last arm (one expression `t * 0.5f + 0.5f` is refactored to `(t + 1) * 0.5`): 186; (2) `CVec2 sz; sz = CVec2(..)`: the game builds the size in a temporary and COPIES it to the named local before the layout switch, then reads the copy from memory for `sz * 0.5f` (copy-initialisation is elided, which kept both halves in XMM1/XMM2 and renumbered every XMM register): 54; (3) `pt -= half; pos = pt;` (the game subtracts in pt's own slot): 13. Left: one instruction, GetLayoutPoint's table index: game `shl ecx,2; movsx ebx,[ecx+0x39F860]; movsx ecx,[ecx+0x39F862]`, ours `[ecx*4+..]` twice (header inline camera/screenlayout.h, not changed: 0xE1AF0 matches with it). Earlier note: frame, convention (this=ESI, t on the stack, ret 4), both count/limit switches, status switch with its jump table and the sprite stores have the game's shape; differs only in XMM allocation: the game hoists 0 (XMM5), 1.0 (XMM3) and t (XMM2) at entry and keeps 0.5/-0.5 in XMM1/XMM4 and col in XMM6, ours puts 0=XMM6, t=XMM5, 1.0=XMM4 and loads t from memory for the alpha test; tried: col copy as assignment vs copy-init, alpha as else-if vs 0-store then compare, p-pointer for the +0x24/+0x28 stores)
// Updates the region's entry sprites for blend t: releases the flash block of the last selection,
// then for each entry with a sprite picks its scale / colour index from its status (the selected
// entry grows with t, the previous one shrinks) and places it on its layout point, size 40 / box.
void CB3SatNavComponent::Func_DA910(float t)
{
    CVec4 col = g_feFade.m_white;
    Clock() = 0.0f;
    if (Flag8E8())
        col.w = t;
    else {
        col.w = 0.0f;
        if (!(0.0f >= t))
            col.w = 1.0f;
    }
    if (Flash()) {
        g_feFade.m_texDict.Free(m_layer + 0xD, Flash());
        Flash() = 0;
        Spr(m_last)->p.m_2c = 1.0f;
        Func_E09F0();
    }
    int count, limit;
    switch (m_region) {
    case 0: count = 9; break;
    case 1: count = 12; break;
    case 2: count = 7; break;
    default: count = 0; break;
    }
    switch (m_region) {
    case 0: limit = 6; break;
    case 1: limit = 8; break;
    case 2: limit = 4; break;
    default: limit = 0; break;
    }
    float s;
    for (int i = 0; i < count; i++) {
        bool unlocked = m_ids[m_region][i] >= limit;
        CFeFlashSprite *spr = Spr(i);
        if (!spr)
            continue;
        switch (Status(i)) {
        case 4:
            if (i == m_pos) {
                *(unsigned char *)&spr->p.m_34 = unlocked ? 0x32 : 0x2F;
                float k = t * 0.5f;
                s = k + 0.5f;
            } else if (i == m_last) {
                *(unsigned char *)&spr->p.m_34 = unlocked ? 0x34 : 0x31;
                float k = t * -0.5f;
                s = k + 1.0f;
            } else {
                *(unsigned char *)&spr->p.m_34 = unlocked ? 0x34 : 0x31;
                s = 0.5f;
            }
            break;
        case 1:
            if (i == m_pos) {
                float k = t * 0.5f;
                s = k + 0.5f;
            } else if (i == m_last) {
                float k = t * -0.5f;
                s = k + 1.0f;
            } else {
                s = 0.5f;
            }
            break;
        case 2:
        case 3:
            s = 1.0f;
            break;
        }
        CVec2 sz;
        sz = CVec2(kEntrySize.x / Raw<float>(0x10), kEntrySize.y / Raw<float>(0x14));
        CVec2 pt = LayoutPointOff(m_region, i);
        CVec2 half = sz * 0.5f;
        pt -= half;
        Spr(i)->pos = pt;
        Spr(i)->size = sz;
        CFeFlashParams *fp = &Spr(i)->p;
        fp->m_24 = 0.0f;
        fp->m_28 = 0.0f;
        Spr(i)->p.m_2c = s;
        Spr(i)->colour.v = col.v;
        if (Spr(i + 13))
            Spr(i + 13)->colour.v = col.v;
    }
}

// The game's 16-aligned frames of 0xDD250 and 0xDAC70 from a call-free forceinline helper: the dead CVec4
// written in the body made Func_DAC70 an __m128 holder on FindSound 0x1C9E50's path in the whole program
// (esc591/esc593).
static __forceinline void SatNavAlign16()
{
    CVec4 aligned;                      // a deleted 16-aligned temporary: the game's frame is `and esp,-16`
    (void)aligned;
}


// SetPhase (0xD7730), expanded in the game's copy of Func_DAC70: a helper of the +0x20 parameter
// block (the game adds 0x20 once and stores at +4/+8), in SetPhase's store-per-arm form.
static __forceinline void FlashWave(CFeFlashParams *pp, float t)
{
    float f = t - (float)(int)t;
    if (t < 0.0f) {
        pp->m_24 = -1.0f;
    } else if (f >= 0.5f) {
        pp->m_24 = (f - 1.0f) * -2.0f;
    } else {
        pp->m_24 = f * 2.0f;
    }
    if (0.5f <= t)
        pp->m_28 = 1.0f;
    else
        pp->m_28 = f * 2.0f;
}

// FUNCTION: 0x000dac70 ?Func_DAC70@CB3SatNavComponent@@QAEXXZ
// (esc400 139 -> MATCH: the expanded SetPhase works on `&spr->p` (the game's `add eax,0x20` then
// [eax+4]/[eax+8]) and stores m_24 in each arm as SetPhase's own source does; the sprite is a local
// `s` tested at the loop head and used for the else arm's m_24/m_28 stores.)
// Drives the blink of the region's entry sprites: the selected one gets the flash copy and the triangle
// waves of the clock, the others rest at 0 with a brighter value while their status is 2 or 3. Cues
// a sound once when the clock is in 0.6-0.8.
void CB3SatNavComponent::Func_DAC70()
{
    SatNavAlign16();
    Flag8E8() = false;
    int count;
    switch (m_region) {
    case 0: count = 9; break;
    case 1: count = 12; break;
    case 2: count = 7; break;
    default: count = 0; break;
    }
    float t;
    for (int i = 0; i < count; i++) {
        CFeFlashSprite *s = Spr(i);
        if (s) {
            t = Clock() * krInvBlinkTime;
            if (i == m_pos) {
                if (!Flash()) {
                    Flash() = (CFeFlashSprite *)g_feFade.m_texDict.Alloc(SprParent(), m_layer + 0xD);
                    Flash()->CopyFrom(Spr(m_pos));
                    if (m_last != -1)
                        Spr(m_pos)->p.m_2c = 0.0f;
                }
                FlashWave(&Flash()->p, t);
                Flash()->p.m_2c = 1.0f;
                FlashWave(&Spr(i)->p, t);
                Spr(i)->p.m_2c = 1.0f;
            } else {
                s->p.m_24 = 0.0f;
                s->p.m_28 = 0.0f;
                if (Status(i) == 3 || Status(i) == 2)
                    Spr(i)->p.m_2c = 1.0f;
                else
                    Spr(i)->p.m_2c = 0.5f;
            }
        }
    }
    *((char *)&g_game + 0x2D09A) = 1;
    if (t > 0.6f && t < 0.8f && g_sfx.m_busy == 0) {
        g_sfx.m_busy = 8;
        SfxPlayInline(g_sfx.m_channelB, 0x7C84FFF9FF6B8A00ui64, g_k3A69B4, 1.0f, false, 0.0f);
    }
}

extern CVec2 g_fe57173C_4, g_fe57173C_14;   // 0x00571740 / 0x00571750
extern float g_fe4A1D5C;                // 0x004A1D5C (placeholder: the audio clock when the picker panel opened)
extern SVec2Init g_fe4131C8Data[];  // 0x004131C8 per picker kind: (120, 180)-style panel offset
#define g_fe4131C8 ((CVec2 *)g_fe4131C8Data)

// esc504: forwarding inline for the panel backdrop set-up (esc500 case 2): written in the aligned 0xDAED0/0xDB4E0,
// the call re-homes FeCameraSetupScaled 0x1C58A0's pivot (game EBX) to the stack.
static __forceinline void SatNavSetupScaled(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    FeCameraSetupScaled((CFeSpriteDef *)g_fe4A1D58, anchor, &g_feFade.m_white, pivot, size,
                        &kEntryDoubleScale, &g_feCamera);
}

// Places and shows the vehicle's preview panel, still at size zero: the layout box's position plus the entry's offset over
// the widget's scale. m4x: `box` is the call's result itself (a const reference parameter), so the temporary lives through the
// whole helper and gets a slot of its own, which the panel's tint shares; the list panel needs its own helper for that.
static __forceinline void SatNavShowPreview(CB3SatNavComponent *w, SPickList5 *pl, const CVec2 &box, int l8)
{
    CVec2 anchor2;
    anchor2 = box;
    CVec2 quot;
    const CVec2 *unit = &g_fe4131C8[pl->m_04];
    quot = CVec2(unit->x / w->Raw<float>(0x18), unit->y / w->Raw<float>(0x1C));
    anchor2 += quot;
    // The game copies both pairs as CVec2s (integer moves).
    g_fe57173C_14 = anchor2;
    g_fe57173C_4 = pl->Position();
    if (!g_fe4A1D58)
        g_fe4A1D58 = g_feFade.m_texDict.Alloc(w->Raw<int>(0x228), l8);
    CVec2 zero(0.0f, 0.0f);
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&anchor2, &half, &zero);
}

// Starts the point list panel invisible (tint alpha 0) on the entry's list.
static __forceinline void SatNavInitList(CB3SatNavComponent *w, SUiItemList *list)
{
    CVec4 tint;
    tint.x = 1.0f;
    tint.y = 1.0f;
    tint.z = 1.0f;
    tint.w = 0.0f;
    CVec2 scale(0.0f, 0.0f);
    CVec2 origin(0.0f, 0.0f);
    w->Raw<SUiPanel *>(0x22C)->Init(&origin, &scale, &tint, -g_k3A69B4, *(int *)((char *)&g_carSlots + 0x5BC), list);
}
SVec2Init g_fe4131C8Data[4] = {                          // 0x004131C8 (b6x: one per picker kind; the files' unit vectors follow)
    SVec2Init(120.0f, 180.0f), SVec2Init(290.0f, 180.0f), SVec2Init(120.0f, 310.0f), SVec2Init(290.0f, 310.0f),
};
float g_fe4A1D5C;                                        // 0x004A1D5C

// FUNCTION: 0x000daed0?Func_DAED0@CB3SatNavComponent@@QAEXXZ (m4x 1 -> MATCH: SatNavShowPreview / SatNavInitList above.
// History: score 70 with the real SUiPanel::Init in the driver (9 with the old stand-in was false); 1 once
// Init in render2d_004.cpp takes the address of its `color` parameter (i4w merge item). Older: h15w 15 -> 9: GetTrackInfo takes (id, out); h13w 47 -> 15: FlashSpriteInit writes its fields through a pointer to the parameter block, in the order of the game's stores; h8w 51 -> 47: 0x571740 / 0x571750 declared as the CVec2s they are; f33a 84 -> 59, every slot but one is the game's: (1) the scaled panel's points (anchor2, quot, the two zero/half) in their own block up to SatNavSetupScaled, AND the tint declared outside the SUiPanel::Init block (scale/origin stay inside): either alone is worse (127 / 140), together 61; (2) ONE function-level `CVec2 pt` for the flash-sprite anchor and the event arm's unwritten position (the game reads the same slot [esp+0x30]; quot stays its own local: pt for quot as well 73): 59. Left 59: the second GetLayoutBoxPos result at [esp+0x48] (game 0x50, the tint's slot) with the copy's x store right after the load (the game: load x, load y, store y, x stored 12 rows later, before the sum), `push eax` one row late before GetTrackInfo, the expanded Init's m_35/m_28/m_24/m_36 stores after pos (before in the game: scheduling, the order of the stores in FlashSpriteInit does not move them and CFeFlashSprite::Init 0xD7610 only matches as 34,35,36,30,20,28,24). Tried on the 59 form, no gain: a reference / named box inside or outside the block with the copy after the quotient (105), early reference (70), `CVec2 anchor2 = ..` (191), x/y constructor copy (197), a forced-inline box helper (267), quot through operator/ (59), tint declared at the arm top (59), a `CTrackInfo *` local (64). Earlier: f32a 96 -> 84: the driver's SUiPanel::Init stand-in had this=EDI, list=ESI (the game: this=ESI, list=EDI; the conv line calls both SAME): fixed in the driver, the 10 ESI/EDI rows are gone (96 -> 86; 0xE1CA0 20 -> 12, 0xD8530 -7, 0xDB4E0 -5); both sums are CVec2::operator+= (`anchor += box`, `anchor2 += quot`: 86 -> 84, the AddInto helper is gone). Left: slots only in the vehicle arm (25 rows) + the second box copy's late x store, the inlined Init's byte-store position, `push eax` one row late. Slot map (true offsets): game 0x20 anchor2 | 0x30 anchor, quot AND the event arm's unwritten `base` | 0x38 every CVec2 constructor temporary + the first GetLayoutBoxPos result | 0x50 the second result + tint; ours 0x20 quot | 0x30 first temporary + anchor2 | 0x38 anchor + the other temporaries | 0x48 base | 0x50 both results. One function-scope `CVec2 pt` used as anchor, quot and base gives the game's slots for the whole first block and the event arm (pt 0x30, temporary 0x38) but anchor2 then shares 0x38 and the quotient temporary takes 0x20: 119, not kept; scope blocks, a named box, explicit x/y sums and const-reference results do not move the slots (docs/research/batches/f32a.md). f31a 241 -> 96, insns 341 of 341: (1) the blink-sprite arm is CFeFlashSprite::Init expanded (FlashSpriteInit with pivot (0.5,0.5) and size (0,0), b34 an int local: the game spills it as a dword), the row test reads `Raw<CVec2>(0x2D8 + i*8).x` directly (no CVec2 copy) and the two tail stores go through one `CFeFlashParams *` (`add eax,0x20`): 241 -> 200; (2) the point list is written through `this` with its address taken afterwards: 176; (3) tint/scale/origin and the SUiPanel::Init call in their own block (esc667 scope rule): the game's 0x54 frame, 104; (4) g_audioTime read into a local before the list stores: 96. Left: slot numbers of anchor / the CVec2 temporaries in the vehicle arm (22 rows), this/list in ESI/EDI swapped (10), the second box copy's store order and `quot.x + anchor2.x` operand order (ours loads anchor2.x first; q1-q7 forms in docs/research/batches/f31a.md all worse), the inlined Init's m_35/m_28/m_24/m_36 stores come after pos.x in ours (before in the game), `push eax` one row late. t9 266 -> 241: whole-CVec2 pos/size writes (now inside FlashSpriteInit); esc167: 568 -> 455: the movie choice was inverted (the game plays 0x80 for a locked entry: `if (!IsLocked(sel entry re-read)) m_08 else 0x80`, sete/test from IsLocked), the box position is fetched before the quotients (`CVec2 box = GetLayoutBoxPos(..)`), the two 0x571740/0x571750 pairs are stored as CVec2 copies; the wait loop (esc169: Slot0's done-flag loop, same score as the do-while; at this join head 0x17 stays an immediate in both) and its padded head match except the pad register (game `lea ebx,[ebx]`, ours `lea ecx,[ecx]`). Left: the game copies the box result and the quotient pair into temporaries with integer moves before adding (a by-value sum; CVec2 is align(8), so by-value parameters do not compile: C2719); frame 0x64 vs 0x54: the game overlaps the CVec2/CVec4 temporaries (pt/anchor/anchor2/tint) in fewer slots, so every later [esp+N] differs; prologue, l8/l5 order, call sequence, Init pushes (0x40,0x40,0xFF) and SetupScaled/SUiPanel::Init set-ups follow the game; tried: shared zero/half, operator+ chains instead of box locals, declaration scope of zero/half)
// f35a (59, no change; ~55 variants): the second box result stays at [esp+0x48] (zero's / scale's / track's slot) whatever is
// tried. Not levers: tint at function scope or in its own block, tint stores after scale/origin or w first, 1-4 extra references
// to tint (diagnostic: its count does not rank it against the result), tint from a MakeColour-style inline (frame moves by 8),
// a named or reference box with early / late copy (70 / 105: a bound temporary is read from its slot, the game reads through
// the returned pointer), zero/half or anchor2 outside the points block (138), quot in an inner block (59), the copy and the
// quotient in one comma expression or as two arguments of an inline (VC evaluates the quotient before the call: 125-139).
// Reading of the game's order (x and y loaded through EAX at once, y stored at once, x stored only when EDX is needed again):
// the copy sits AFTER the quotient in the game's IL and only the loads were pulled up to free EAX, as a by-value CVec2
// parameter pair would give (`f(CVec2 box, CVec2 offs)`: both int copies, then box += offs); align(8) makes that C2719 here.
// esc209: SetupScaled re-declared (out, anchor, colour, pivot, size, scale) and its stand-in given the real
// body (this=ESI, size=ECX, scale=EDI, pivot=EBX): 493 -> 454.
// esc504: the call through SatNavSetupScaled (esc500 case 2) gives SetupScaled the game's pivot=EBX (conv SAME):
// 456 -> 444, 0xDB4E0 1406 -> 1392.
// Opens the picker's hand-over: for a vehicle entry a flash sprite and a scaled point list panel, for an
// event entry the five track-record blink sprites at +0x1F0 (freed again when the record row is negative).
void CB3SatNavComponent::Func_DAED0()
{
    CONV_STACK_THIS();
    int l8 = m_layer + 8;
    int l5 = m_layer + 5;
    int region = m_region;
    int pos = m_pos;
    int id = m_ids[region][pos];
    // f33a: ONE function-level point: the vehicle arm's flash-sprite anchor and the event arm's sprite position
    // (never written on that path, in the game either: it reads the same stack slot, [esp+0x30])
    CVec2 pt;
    if (m_isVehicle) {
        int entry = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
        SPickList5 *pl = &g_fe_419B90[FindVehicleIndex(g_vehicleIds[entry])];
        {
            pt = pl->Position();
            pt += GetLayoutBoxPosAt(region, pos);
            if (!g_fe4A1D50)
                g_fe4A1D50 = g_feFade.m_texDict.Alloc(Raw<int>(0x228), l8);
            CVec2 zero(0.0f, 0.0f);
            CVec2 half(0.5f, 0.5f);
            ((CFeFlashSprite *)g_fe4A1D50)->Init(&pt, &half, &zero, &g_feFade.m_white, 0.0f, id,
                                                  0x40, 0x40, -1);
        }
        g_fe4A1D64 = 0.0f;
        g_fe4A1D6C = false;
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
        // A locked entry plays movie 0x80, any other its own (the game re-reads the selection here).
        if (!IsLocked(Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4)))
            g_fe_4D4248 = pl->m_08;
        else
            g_fe_4D4248 = 0x80;
        bool idle = false;              // esc169 done-flag loop (Slot0; the head is a join here, so 0x17 stays an immediate)
        while (!idle) {
            if (g_fe_4D4244 == 0x17)
                idle = true;
            else
                WidgetStreamPoll();
        }
        // m4x: the layout box's position goes straight into the helper's reference parameter
        SatNavShowPreview(this, pl, GetLayoutBoxPosAt(m_region, m_pos), l8);
        // The game writes the list through `this` (+0x298 / +0x29C / +0x2A0) and takes its address afterwards.
        float now = g_audioTime;            // read before the list stores in the game
        Raw<SUiItemList>(0x294).m_items = pl->items;
        Raw<SUiItemList>(0x294).m_count = pl->count;
        g_fe4A1D5C = now;
        Raw<SUiItemList>(0x294).m_0c = 1.0f;
        Raw<SUiItemList>(0x294).m_08 = 10.0f;
        SUiItemList *list = &Raw<SUiItemList>(0x294);
        if (!Raw<SUiPanel *>(0x22C))
            Raw<SUiPanel *>(0x22C) = (SUiPanel *)g_feFade.m_texDict.Alloc(Raw<int>(0x228), l5);
        SatNavInitList(this, list);
        return;
    }
    int ev = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
    Raw<int>(0x300) = ev;
    CgsID track = GetEventTrack(EventFirstId(ev));
    GetTrackInfo(track, (CTrackInfo *)&Raw<CVec2>(0x2D8));
    for (int i = 0; i < 5; i++) {
        if (Raw<CVec2>(0x2D8 + i * 8).x >= 0.0f) {
            CFeFlashSprite *&slot = Raw<CFeFlashSprite *>(0x1F0 + i * 4);
            if (!slot)
                slot = (CFeFlashSprite *)g_feFade.m_texDict.Alloc(Raw<int>(0x228), l8);
            float f30;
            int b34;
            if (i == 0) {
                b34 = 0x37;
                f30 = g_trackValues[FindTrackIndex(track)] + 90.0f;
            } else {
                b34 = 0x41;
                f30 = 0.0f;
            }
            // CFeFlashSprite::Init expanded (as in Func_DA0B0): a zero-size sprite at `pt` (unwritten here).
            CVec2 zero(0.0f, 0.0f);
            CVec2 half(0.5f, 0.5f);
            FlashSpriteInit(slot, &pt, &half, &zero, &g_feFade.m_white, f30, id, b34, 0x8F, 0xFF);
            CFeFlashParams *pp = &Raw<CFeFlashSprite *>(0x1F0)->p;
            pp->m_24 = 0.0f;
            pp->m_28 = 0.0f;
        } else if (Raw<CFeFlashSprite *>(0x1F0 + i * 4)) {
            g_feFade.m_texDict.Free(l8, Raw<CFeFlashSprite *>(0x1F0 + i * 4));
            Raw<CFeFlashSprite *>(0x1F0 + i * 4) = 0;
        }
    }
}

// esc198: DB4E0's aligned body calls FeSetPulseRect through this wrapper (no aligned object of its own), so the
// three pointer params stay in EAX/ECX/EDX (R11; esc195 wrapper form).
static __forceinline void FePulseRect(CFeFlashSprite *spr, const CVec2 *anchor, const CVec2 *size, float t)
{
    FeSetPulseRect(spr, anchor, size, t);
}

// FUNCTION: 0x000db480
// A ramp: the part of t inside [0.2 * step, 0.2 * step + 0.3], scaled.
float FeBlend(float t, int step)
{
    float lo = (float)step * g_k3A69B4;
    float hi = lo + 0.3f;
    float c = ClampF(t, lo, hi);
    return (c - lo) * krInvFadeStep;
}

// ---- Func_DB4E0 (0xDB4E0): the picker's opening animation (state 3) ----
extern float g_fe4A1D60;                // 0x004A1D60 (placeholder: audio clock at the moment the new entry was picked)
extern SVec2Init g_fe4131C0Data;  // 0x004131C0 (144, 108)
#define g_fe4131C0 ((CVec2 &)g_fe4131C0Data)
extern float g_fe41A4A8;                // 0x0041A4A8 (0.5: the cap of the entry-size fraction)
CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t);    // 0x000485F0 (a=ECX, b=EDX; include/render/hudbar.h)

// The last two steps of the two zooms: the panel at the size `sc`. The unused reference takes the whole choice of the size
// (one long expression that assigns sc), so the Lerp results live until the helper is done: in the game each has a stack
// slot of its own (m5x: 223 -> 99).
static __forceinline void SatNavOutRest(CB3SatNavComponent *w, const CVec2 &sc, const CVec2 &)
{
    CVec2 size = sc * g_fe4131C0 / w->Raw<CVec2>(0x18);
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&g_fe57173C_14, &half, &size);
}

static __forceinline void SatNavInRest(CB3SatNavComponent *w, const CVec2 &box, CVec2 &sc, const CVec2 &)
{
    sc = sc * g_fe4131C0;
    sc = sc / w->Raw<CVec2>(0x18);
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&box, &half, &sc);
}

// The panel has gone: stop the old movie, wait for the stream and clear the panel's colour.
static __forceinline void SatNavOutDone(int mode, CVec2 &sc)
{
    sc = CVec2(0.0f, 0.0f);
    if (g_fe_4D4244 == 0x17) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
        g_fe_4D4248 = mode;
    }
    bool idle = false;          // the game's loop tests the stream state in the loop, not in front of it
    while (!idle) {
        if (g_fe_4D4244 == 0x17)
            idle = true;
        else
            WidgetStreamPoll();
    }
    {
        CVec4 c;
        c.x = 1.0f;
        c.y = 1.0f;
        c.z = 1.0f;
        c.w = 0.0f;
        ((CFeFlashSprite *)g_fe4A1D50)->colour.v = c.v;
    }
    g_fe4A1D5C = g_audioTime;
    g_fe4A1D64 = 0.0f;
    g_fe4A1D6C = false;
}

// ... and take the new entry's place (`at` = the layout call's result).
static __forceinline CVec2 &SatNavArrive(CB3SatNavComponent *w, SPickList5 *pl, CVec2 &sc, CVec2 &box, const CVec2 &at)
{
    CVec2 b = at;               // m33x: with `place` below the plain copy gives the game's slots
    b += g_fe4131C8[pl->m_04] / w->Raw<CVec2>(0x18);
    g_fe57173C_14 = b;
    g_fe57173C_4 = pl->Position();
    return sc;
}

// Steady state of a vehicle page: the preview panel zooms in at the entry's box (`at`, the layout call's own result: the
// reference parameter keeps the temporary alive through the helper, as in SatNavShowPreview); sc = the panel's size.
static __forceinline void SatNavZoomIn(CB3SatNavComponent *w, SPickList5 *pl, const CVec2 &at, CVec2 &sc, float &tt,
                                       CVec2 &box)
{
    box = at;
    box += g_fe4131C8[pl->m_04] / w->Raw<CVec2>(0x18);
    tt = g_audioTime - g_fe4A1D5C;
    // the preview stays at full size: the game stores 1.0 (0x3B168C) in the last arm (0xDBC2E); an earlier draft had
    // (0, 0), which made the preview vanish as soon as its zoom finished
    SatNavInRest(w, box, sc,
        tt < 0.5f ? (sc = CVec2(0.0f, 0.0f))
        : tt >= 0.5f && tt < krZoomOutLineEnd ? (sc = Lerp(kEntryLineScale, kEntryBarScale, (tt - 0.5f) / (krZoomOutLineEnd - 0.5f)))
        : tt >= 0.5f && tt < krZoomOutHoldEnd ? (sc = kEntryBarScale)
        : tt >= 0.5f && tt < krZoomOutGrowEnd ? (sc = Lerp(kZoomHoldScale, kEntryFullScale, (tt - krZoomOutHoldEnd) / (krZoomOutGrowEnd - krZoomOutHoldEnd)))
        : (sc = CVec2(1.0f, 1.0f)));
}
SVec2Init g_fe4131C0Data(144.0f, 108.0f);        // 0x004131C0
float g_fe41A4A8 = 0.5f;                                 // 0x0041A4A8
float g_fe4A1D60;                                        // 0x004A1D60

// FUNCTION: 0x000db4e0 ?Func_DB4E0@CB3SatNavComponent@@QAEXXZ (m49x 91 -> MATCH, 20 builds: the entry's place comes from one inline getter (SPickList5::Position) at all five places, the two point comparisons from CVec2's member operator==; the copy of x at 0xDB641 is the getter's second, equal result. The rest is history. m33x 159 -> 91 with the real GetTrackValue (0x158770, camera_002: writes through a pointer, so its call stays in place). The entry's place is a point of its own (`place`), the box in SatNavArrive copied plainly: every slot is the game's now (89 with the old fitted copy, slots wrong). Left: the first sum loads the box before the place (0xDB5E4), the copy of x (0xDB641), one loop pad. No gain: the x compare through helpers (91-118), the sum written out 111-252. Older, against a wrong stand-in: m20w 95 -> 89, 35 builds: SatNavArrive's own box copied by component; left: its sum lands in a temporary's slot, `b = at` in place gets the quotient's slot (97), a struct of both 91; the copy of x. m9w 95 unchanged, 10 more forms of the x compare (a multiply by one, equal arms, x reassigned, compare helpers) 95-122. m6x 99 -> 95: the panel's two zero points in the
// other order. A box of its own in SatNavArrive puts two other slots right but exchanges it with the quotient: 97; ten forms
// of `x == g_fe57173C_4.x` never copy x. m5x 223 -> 99: both zoom chains are one long
// expression handed to a helper that covers the rest (SatNavOutRest / SatNavInRest), and the out arm has a size of its own:
// frame 0x74 as in the game, 864 instructions of 867. Left: the box of SatNavArrive and two temporaries exchange slots,
// `g_fe57173C_4.x == x` copies x in the game (0xDB641), and two
// loop pads that follow the size. Older: m4x 237 -> 223: SatNavZoomIn above, the first box
// position used without a name, one CVec4 per colour store. Left: 8 rows and the slots (frame 0x64, game 0x74): the Lerp results still
// share one slot. Older: l1x 282 -> 237:EventFirstId written out with a
// second id at all three places (-38), the list stores through the full path (-5), `tt` after the box sum (-2). Left: 12
// unaligned rows and the slots: the game gives each by-value result a slot of its own (0x58, 0x30, 0x20, 0x60, 0x68, 0x70; true
// offsets), ours one (0x58); 0xDAED0's last row is the same fault. No effect on that: block scopes, goto chain, `?:`, named /
// reference results, an opaque / plain / memory-writing Lerp. j1x 314 -> 282:`tt >= 0.5f` in every arm of both zoom
// chains (the game's jb leaves for the last else); ~290 forms of the box point, Lerp results, mode and wait loop: no gain; i8w 314: the 0x20 missing frame bytes are four Lerp / box result slots (0x24, 0x30, 0x64, 0x68, 0x70 in the game, all 0x58 in ours); the zoom chains as `?:`, as inlines with one return per arm, named results: 314-743; i7w 363 -> 314: the first layout box position is a named local; left: the game gives most by-value results a slot of their own (frame 0x74, ours 0x54); ~55 forms, among them unbraced arms, const references, wrappers and one `half` for the arm; i6w 527 -> 363:the three box reads call the plain GetLayoutBoxPosAt (480), `sc = a * b; sc = sc / c;` in two statements, the event arm's flag store in its own break-out block, the real GetTrackInfo in the driver; behaviour: the event list panel's tint.w is 1.0f (0xDC1B8..0xDC1D0), ours was 0; left: the game gives every by-value call result its own slot (frame 0x74, ours 0x54); older: i5w 783 -> 527(484 with g_fe4A1D50 escaped in the driver, not kept: it does not escape in the game and costs 0xDAED0): read again from the game: `anchor` / `size` are two function-level points, the vehicle's anchor is its point plus the layout box (BUG fixed: Init got the unit), the hold arm sits in its natural place, the stream wait is a flag loop, `sc` serves both arms, `box` and the colours are declared, then assigned. With a plain twin of GetLayoutBoxPos (as GetLayoutBoxEndAt; the game keeps XMM1 / XMM2 across the call, so it is no COMDAT) 392: a merge item for camera_003.cpp. Older: h18w 800 -> 783: the zoom chain's hold arm last; h12w 843 -> 800 (link 811 -> 753): both zoom chains test
// `tt >= 0.5f && tt < end` in their second arm (the game's extra jb at 0xDB790 / 0xDBB4D; the 409 misaligned rows of the
// old diff came from that one missing branch), `sc` and `s8` are function-level locals, the box point is added in place.
// Left: frame 0x54 / 0x74 (one slot per CVec2 temporary in the game), `mode` in ESI. Older: w49p 872 (unchanged): the game keeps the `anchor = box + pt` sum (7 + 5 instructions: pt bounced through two stack copies, the sum stored back, a dead local VC keeps only when its slot is referenced elsewhere) which ours deletes; tried w49p: all 15 positions of carCount / l8 / unit among the six leading locals (872-916, none better), `pt`/`anchor` as declare-then-assign (914 / 872); conv lines agree (GetTrackInfo / GetTrackValue show DIFF(stack?) only because the stand-ins read one of the two dwords of the 64-bit id); older: w12a 1392 -> 886: CVec2 operator forms (`unit = CVec2(a, b) / Raw<CVec2>(0x18)`: the scale at this+0x18 is a CVec2 read by reference, so the divisor is a memory operand; `sz = sc * K / Raw<CVec2>(0x18)`, `s8 = CVec2(a, b) * k`, event blink `sz = CVec2(..) * 0.6f / ext`), `half` built per call site, locals declared region/pos/id/unit/l8/carCount, `.colour.v = c.v` (the CVec4 operator= copy ran out of the inline budget), the g_fe57173C pairs stored as CVec2 copies, the cycle stores before the box call; behaviour fixes: locked entry -> movie 0x80 (was inverted) and the early return when g_fe4A1D50 is null. Left: frame 0x54 vs 0x74 (the game keeps `unit`'s operator temporary and the dead `anchor` sum, a2/pt2 CVec2 temporaries in more slots), the game keeps `mode` in ESI and reloads g_fe4A1D50 (escaping it in the driver drops the 0x158840 call: 1059), the dead `anchor = box + pt` is not kept; earlier: convention (this on stack, ret 4), `and esp,-16`, 35-call sequence follow the game; frame 0x74 equal; game pushes ebx/esi/edi at entry and loads its early locals (region, id, unit, car-slot count) up front while ours shrink-wraps and loads them lazily; tried: a GetLayoutBoxPosAt plain twin (R6e; no help, dropped: 0x158840 matches as the header inline's out-of-line copy) (opaque in the harness) for the out-of-line 0x158840, CVec4 scoped in a block)
// Per-frame step of state 3. A vehicle page scales the point list panel in from the previous entry's
// position (time since the pick against 0.5 / the phase ends), and once the loader is ready fades the
// panel and shows the entry's pulse rect; an event page blinks the track-record sprites (five rows at
// +0x1F0) and re-targets the list panel when the entry changes.
void CB3SatNavComponent::Func_DB4E0()
{
    CONV_STACK_THIS();
    int region = m_region;
    int pos = m_pos;
    int id = m_ids[region][pos];
    // two points for the whole function: the flash sprite's anchor and the marker's size, both set to the unit first
    CVec2 anchor(kEntrySize.x / Raw<CVec2>(0x18).x, kEntrySize.y / Raw<CVec2>(0x18).y);
    CVec2 size = anchor;
    int l8 = m_layer + 8;
    int carCount = *(int *)((char *)&g_carSlots + 0x5BC);
    CVec2 sc;
    if (m_isVehicle) {
        int entry = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
        SPickList5 *pl = &g_fe_419B90[FindVehicleIndex(g_vehicleIds[entry])];
        CVec2 place;                // m33x: the entry's place is a point of its own, not `anchor` again
        place = pl->Position();     // m49x: the getter at all five places, no x / y locals
        place += GetLayoutBoxPosAt(region, pos);            // the game reads the result through EAX (0xDB5E4)
        int mode;
        if (!IsLocked(entry))
            mode = pl->m_08;
        else
            mode = 0x80;
        if (!g_fe4A1D50)
            return;
        float tt;
        CVec2 box;
        bool same = (g_fe_4D4248 == 0x1A || g_fe_4D4248 == mode) && g_fe57173C_4 == pl->Position();
        if (!same && !g_fe4A1D6C) {
            Raw<char>(0x290) = 1;
            g_fe4A1D6C = true;
            g_fe4A1D60 = g_audioTime;
            return;
        }
        if (g_fe4A1D6C) {
            // the panel zooms out towards the new entry
            tt = g_audioTime - g_fe4A1D60;
            float T = krZoomInTime;
            if (Raw<SUiPanel *>(0x22C)) {
                float k = MinF(tt / T, 1.0f);
                CVec4 c;
                c.x = 1.0f;
                c.y = 1.0f;
                c.z = 1.0f;
                c.w = 1.0f - k;
                Raw<SUiPanel *>(0x22C)->m_color = c;
            }
            FeBlend(g_fe4A1D64 - 0.5f, 0);
            // FeSetPulseRect(spr, anchor = EDX, size = ECX): the game passes the event's point 0x571740 as the anchor
            // (0xDB759) and the unit as the size; an earlier draft had them crossed (a map-sized marker off the screen)
            FePulseRect((CFeFlashSprite *)g_fe4A1D50, &g_fe57173C_4, &size, 1.0f - tt / T);
            // j1x: the lower bound in every arm (0xDB790 -> 0xDB853)
            SatNavOutRest(this, sc,
                tt < 0.5f ? (sc = CVec2(1.0f, 1.0f))
                : tt >= 0.5f && tt < krZoomInLineEnd ? (sc = Lerp(kEntryFullScale, kZoomHoldScale, (tt - 0.5f) / (krZoomInLineEnd - 0.5f)))
                : tt >= 0.5f && tt < krZoomInHoldEnd ? (sc = kZoomHoldScale)
                : tt >= 0.5f && tt < T ? (sc = Lerp(kEntryBarScale, kEntryLineScale, (tt - krZoomInHoldEnd) / (T - krZoomInHoldEnd)))
                : (SatNavOutDone(mode, sc), SatNavArrive(this, pl, sc, box, GetLayoutBoxPosAt(m_region, m_pos))));
            return;
        }
        // steady state: the panel zooms in at the entry
        if (g_fe_4D4244 == 0x17) {
            SatNavZoomIn(this, pl, GetLayoutBoxPosAt(region, pos), sc, tt, box);
        } else {
            if (g_fe4A1D58) {
                g_feFade.m_texDict.Free(l8, g_fe4A1D58);
                g_fe4A1D58 = 0;
            }
        }
        if (!(tt >= 0.5f))
            return;
        sc = CVec2(kEntrySize.x, kEntrySize.y) * g_k3A69B4;
        CVec2 half(0.5f, 0.5f);
        // Init(anchor = EDI, pivot = ESI, size = ECX): the size is `sc` (0xDBD84), the anchor the entry's point plus the
        // layout box (slot 0x40, stored at 0xDB5B6; i5w: until then this passed the unit); the pulse rect's anchor is the
        // entry's point pt2 (EDX, 0xDBDE6), its size the unit. Earlier drafts had both crossed: the Crash Nav event
        // screen drew this marker 300-500 px wide over the top-left corner.
        ((CFeFlashSprite *)g_fe4A1D50)->Init(&place, &half, &sc, &g_feFade.m_white, 0.0f, id, 0x40, 0x40,
                                             0xFF);
        float tt2 = FeBlend(g_fe4A1D64 - 0.5f, 0);
        CVec2 pt2 = pl->Position();
        FePulseRect((CFeFlashSprite *)g_fe4A1D50, &pt2, &size, tt2);
        if (Raw<char>(0x290)) {
            Raw<SUiItemList>(0x294).m_items = pl->items;
            Raw<SUiItemList>(0x294).m_count = pl->count;
            Raw<SUiItemList>(0x294).m_08 = 10.0f;
            Raw<SUiItemList>(0x294).m_0c = 1.0f;
            CVec4 tint;
            tint.x = 1.0f;
            tint.y = 1.0f;
            tint.z = 1.0f;
            tint.w = tt2;
            CVec2 scale(0.0f, 0.0f);        // m6x: before `origin`, as in the event page (99 -> 95)
            CVec2 origin(0.0f, 0.0f);
            Raw<SUiPanel *>(0x22C)->Init(&origin, &scale, &tint, -g_k3A69B4, carCount, &Raw<SUiItemList>(0x294));
            Raw<char>(0x290) = 0;
        }
        if (Raw<SUiPanel *>(0x22C)) {
            CVec4 c;
            c.x = 1.0f;
            c.y = 1.0f;
            c.z = 1.0f;
            c.w = tt2;
            Raw<SUiPanel *>(0x22C)->m_color.v = c.v;
        }
        return;
    }
    // an event page
    sc = Raw<CVec2>(0x18);
    if (sc.x > g_fe41A4A8)
        sc.x = g_fe41A4A8;
    if (sc.y > g_fe41A4A8)
        sc.y = g_fe41A4A8;
    *((char *)&g_game + 0x2D09A) = 1;
    int sel = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
    int last = Raw<int>(0x300);
    if (last != sel) {
        // l1x: EventFirstId written out with a second id (282 -> 244), as in Func_E0740
        CgsID lastId = g_events[last];
        CgsID lastFirst = lastId < kNumEventGroups ? g_eventGroups[lastId][0] : lastId;
        CgsID prev = GetEventTrack(lastFirst);
        Raw<int>(0x300) = sel;
        CgsID selId = g_events[sel];
        CgsID selFirst = selId < kNumEventGroups ? g_eventGroups[selId][0] : selId;
        CgsID track = GetEventTrack(selFirst);
        Raw<float>(0x708) = 0.0f;
        Func_E09F0();
        if (track != prev) {
            CVec2 old = Raw<CVec2>(0x2D8);
            GetTrackInfo(track, (CTrackInfo *)&Raw<CVec2>(0x2D8));
            CVec2 &row0 = Raw<CVec2>(0x2D8);
            do {                            // one flag store for "same point" and "freed", its own in the first arm
            if (!(old == row0)) {
                if (row0.x >= 0.0f) {
                    if (!Raw<void *>(0x1F0))
                        Raw<void *>(0x1F0) = g_feFade.m_texDict.Alloc(Raw<int>(0x228), l8);
                    float f30 = GetTrackValue(track) + 90.0f;
                    CVec2 zero(0.0f, 0.0f);
                    CVec2 half(0.5f, 0.5f);
                    // anchor = the unit (EDI), size zero (ECX, 0xDC095: xmm6 = 0); was crossed
                    Raw<CFeFlashSprite *>(0x1F0)->Init(&anchor, &half, &zero, &g_feFade.m_white, f30, id,
                                                       0x37, 0x8F, -1);
                    Raw<CFeFlashSprite *>(0x1F0)->SetPhase(0.0f, 0.0f);
                    Raw<char>(0x290) = 1;
                    break;
                }
                if (Raw<void *>(0x1F0)) {
                    g_feFade.m_texDict.Free(l8, Raw<void *>(0x1F0));
                    Raw<void *>(0x1F0) = 0;
                }
            }
            Raw<char>(0x290) = 1;
            } while (0);
        }
    }
    if (Raw<char>(0x290)) {
        CgsID eventId = g_events[Raw<int>(0x300)];
        CgsID firstId = eventId < kNumEventGroups ? g_eventGroups[eventId][0] : eventId;
        CgsID tr = GetEventTrack(firstId);
        int index = m_id;
        int off = (PickRegionBase(m_region) + index) * sizeof(SPickList2);      // Func_E1CA0's form
        Raw<SUiItemList>(0x294).m_items = ((SPickList2 *)((char *)g_fe_41A360 + off))->items;
        Raw<SUiItemList>(0x294).m_count = ((SPickList2 *)((char *)g_fe_41A360 + off))->count;
        Raw<SUiItemList>(0x294).m_08 = 10.0f;
        Raw<SUiItemList>(0x294).m_0c = 1.0f;
        // the game stores 1.0 in all four components (0xDC1B8 .. 0xDC1D0, XMM7); w was 0 here until i6w, which made
        // the event list's panel invisible
        CVec4 tint;
        tint.x = 1.0f;
        tint.y = 1.0f;
        tint.z = 1.0f;
        tint.w = 1.0f;
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        Raw<SUiPanel *>(0x22C)->Init(&origin, &scale, &tint, g_fe_39F530[FindTrackIndex(tr)] * g_k3A69B4, *(int *)((char *)&g_carSlots + 0x5BC), &Raw<SUiItemList>(0x294));
        Raw<char>(0x290) = 0;
    }
    float t64 = g_fe4A1D64;
    CFeFlashSprite **slot = &Raw<CFeFlashSprite *>(0x1F0);
    CVec2 *row = &Raw<CVec2>(0x2D8);
    if (t64 <= 0.5f) {
        for (int n = 5; n != 0; n--, row++, slot++) {
            if (*slot) {
                CVec2 sz;
                sz = CVec2(kEntrySize.x, kEntrySize.y) * 0.6f / sc;
                FePulseRect(*slot, row, &sz, t64 * 2.0f);   // anchor = the junction's point (EDX = EBX), size sz (ECX)
                CFeFlashParams *fp = &(*slot)->p;
                fp->m_24 = 0.0f;
                fp->m_28 = 1.0f;
            }
        }
    } else {
        for (int n = 5; n != 0; n--, row++, slot++) {
            if (*slot) {
                CVec2 sz;
                sz = CVec2(kEntrySize.x, kEntrySize.y) * 0.6f / sc;
                FePulseRect(*slot, row, &sz, 1.0f);
                CFeFlashParams *fp = &(*slot)->p;
                fp->m_24 = 0.0f;
                fp->m_28 = 1.0f;
            }
        }
    }
}

// Constants of the picker's open set-up (Func_DC3E0). 0x5715xx/0x5716xx/0x5717xx are dynamic initialisers in the
// game, 0x4081xx and 0x4A345x plain .data.
extern const int g_pickTitleText[];             // 0x0039F9B0 (declared again below)

// The game calls the header inline Min (0x114E0, core/maths.h) out of line here.
extern "C" int __cdecl Min_114E0(int a, int b);
#pragma comment(linker, "/alternatename:_Min_114E0=?Min@@YAHHH@Z")

// The profile's per-entry status byte (signed); "no entry" (-1) reads as locked (above every threshold).
static __forceinline int PickStatus(const signed char *profile, int base, int id)
{
    if (id == -1)
        return 99;
    return profile[base + id];
}

static __forceinline void PickSetText(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, float height, const unsigned short *text)
{
    spr->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, height, 1.0f, text, 0x12, FLT_MAX);
}

static __forceinline void PickPlacePanel(CFeSpriteDef *box, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour)
{
    AssignRef(box->invSize, CVec2(1.0f / size.x, 1.0f / size.y));   // k1t: through a pointer, 21 -> 8
    // matching: both through one pointer (AssignRef on each: 8). m_2C is an integer zero (the same bits as 0.0f): the
    // game keeps one zero in EBX from the arrows to here, which also decides where the code after the two scan arms is placed
    struct SPanelInts { int m_28, m_2C; };
    SPanelInts *ints = (SPanelInts *)&box->m_28;
    ints->m_28 = 0x48;
    ints->m_2C = 0;
    ((CFeSprite *)box)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)DrawFePanelEx);
}
extern const int           g_pickTitleText[];   // 0x0039F9B0 (per layout row: caption text id)

// FUNCTION: 0x000dc3e0 ?Func_DC3E0@CB3SatNavComponent@@QAEXXZ (MATCH since k1t: 40 -> 21 with the real SetText in the driver, -> 0
// with the last panel's +0x20 and +0x28 / +0x2C stores through pointers. History: i7w 149 -> 40: the vehicle arm's scan uses `found` itself (48), the +0x23C image's +0x34 after both uv corners; left: XMM3 / XMM4 swapped (kBarBase), the last panel's +0x20 / +0x28 stores; i6w 191 -> 149:the title text read into a local before PickSetText; left: XMM3 / XMM4 swapped (kBarBase), +0x34's place in the fourth sprite; older: i5w 1154 -> 191,1001 insns both: (1) the layout: the panel's
// +0x2C is an INTEGER 0; one more use of the zero in EBX joins the two zero webs, the edge from the event arm gets its own `xor ebx,ebx`
// block and the join moves up behind that arm (888 -> 414); (2) one `found` for both arms, `pick` for the vehicle arm's second scan, both
// status tests through PickStatus / IsEntryLocked on the indexed member (1154 -> 888); (3) colours declared, then assigned (frame 0x48);
// (4) all arguments of a sprite's set-up as temporaries of one inline (414 -> 316 -> 265); (5) AssignRef on five stores. Left: the vehicle
// arm loads `found` before its -1 test (game: compares the slot), XMM3 / XMM4 exchanged in the last sprites. Older notes: h12w 1154 kept: the game places the join (Min(sel,
// 5), the hidden-entry loop's head) right after the event arm and the vehicle arm behind it, jumping back; none of 15
// layouts (goto join, do/while(0), switch, a show-style `arrows` flag, tail in a helper or in both arms, scans as
// inlines with one or two returns) gives that. A second `if (m_isVehicle)` around the vehicle arm scores 969 but the game
// has no second test: not kept. Older: w49p 1181 -> 1154 (`int l0f = layer + 0xF;` declared first: the seven layer sums then come out in the game's order (+0x10, +0xA, +0x11, +0x12, +0x13, +0xF, +0x14: the whole prologue now matches but for slot offsets; the 42 one-item moves of that order are all >= 1154); left: frame 0x58 vs 0x48; the node's second store group (pos, size, colour through `active`) is stored size/colour first and the zero pos pair next to the `p` store, the game stores it in source order (`CVec2` / one-statement forms of the pos, size and p stores: identical or worse, 1192); layout as below) older: w41b 1192 -> 1181 (insns 1001 game / 998 ours, skeleton 370 -> 369): PickAddChild in the HudAddChild store order (parent, pos, `block++; n = block`, size, colour) gives the game's first store group exactly (1192 -> 1181); Place with CVec2 temporaries is neutral here (all-constant / kBarBase operands). THE DOMINANT DIFFERENCE IS LAYOUT (about 270 `moved` rows): the game's order is [non-vehicle scans][join: `sel = Min(sel,5)` + the free loop head][vehicle arm][arrows][free-loop bodies][sprites]; the vehicle arm jumps BACK into the join (`jle +0x2cc` after the arrows test, `jmp +0x2ce` after them) and the free loop's bodies sit after the arrows; ours is [scans][vehicle arm][join at +0x696]. Tried in a toy TU (build/agent_w41b/toy*.cpp, XDK cl /O2): an if/else with a loop-bearing shared tail in either arm order, an out-of-line call at the head of the second arm, the tail duplicated through a `__forceinline` helper in both arms (no tail merge): all give [arm][arm][join]; one `found` variable shared by both arms (`sel = found` copy at the end of each, as the game's `mov edx,[esp+8]; mov [esp+8],edx` suggests): skeleton 439 (worse); a goto-based [A][join][goto tail][B][goto join] layout (not kept, plain-source rule): 936 insns, score 1760. Open: what source puts the join between the two arms. (older: w38 1209 -> 1192 (w37a landed 1391 -> 1209)): the node's eight pos/size/colour stores are written through `CGt2dFrame *active = (CGt2dFrame *)Active()` so the AddChild copy of them is not deleted as dead (the game keeps both groups; see Func_D8530); tried w38 (worse, reverted): `if (m_isVehicle) { B } else { A }` for the scan arms (1460: the game's `test al,al; jne B` is the then-arm-first layout already); left: the game's join (`sel = Min(sel, 5)` + the free loop) sits right after the non-vehicle arm with the vehicle arm placed after it, ours puts the vehicle arm first and jumps to a later join (ours `jne +0x2d3` / `jmp +0x696`); the game's `IsEventLocked` second `cmp eax,-1` after the PickStatus branch is folded away in ours; esc174: Min_114E0 stand-in clobbers like the COMDAT original, 1458 -> 1393)
// Oldest note (long before the match): the control flow, both Min calls, the null-block free-list pops, the entry/arrow/free loops and the
// seven sprite set-ups follow the disassembly, and the convention (this=EDI, and esp,-16) agrees. Differs: frame
// 0x78 vs the game's 0x48 (ours keeps separate slots for the SetText pivot/pos and the Place temporaries, the game
// overlaps them in [esp+0x38..0x4c]), so every [esp+N] after the prologue shifts; the inlined AddChild stores the
// parent after `add eax,8` (game: [eax+0x50] before it); the scans keep profile in a register where the game
// reloads it from its spill slot and compares a loaded movsx value; the sprites' constant loads are scheduled
// differently. Tried: AddChild/Alloc free-list pops with and without the null early return (the early-return form
// matches the game's `xor eax,eax; jmp`), Place with named locals, pointer-walk scans with an int status local.
// Opens the picker's page: roots the node tree, builds the entries of the current row (selecting the entry to
// show, scrolling to it when it is beyond the sixth), and allocates and fills the seven chrome sprites (strips,
// panel images, title text, label box and the highlight bar).
// TODO(merge): the sprite pointers at +0x230..+0x248, +0x78C (entries per row), +0x8DC/+0x8E5/+0x8E7 are raw.
void CB3SatNavComponent::Func_DC3E0()
{
    int root = g_feFade.m_texDict.m_textureId;
    int layer = m_layer;
    int l0f = layer + 0xF;
    int l10 = layer + 0x10;
    int l0a = layer + 0xA;
    int l11 = layer + 0x11;
    int l12 = layer + 0x12;
    int l13 = layer + 0x13;
    int l14 = layer + 0x14;
    CTexDict *textures = g_feTextures;
    signed char *profile = (signed char *)g_profile;
    struct CTexture *arrowTex = textures->Find("CarArrow");
    int cnt = Raw<int>(0x78C + m_pos * 4);
    m_sel = 0;
    Count() = (unsigned short)cnt;
    Raw<char>(0x8E5) = -1;
    Raw<int>(0x8DC) = 0;
    CGt2dFrame *node = PickAddChild((CGt2dFrame *)root);
    Active() = (int)node;
    {
        CGt2dFrame *active = (CGt2dFrame *)Active();
        AssignRef(active->pos.x, 0.0f);
        AssignRef(active->pos.y, 0.0f);
        active->size.x = 1.0f;
        active->size.y = 1.0f;
        active->colour.x = 1.0f;
        active->colour.y = 1.0f;
        active->colour.z = 1.0f;
        active->colour.w = 1.0f;
        CVec2 p(krPanelHiddenX, 0.0f);
        ((CGt2dFrame *)Active())->pos = p;
    }
    // the game forms these two layers' byte offsets once and keeps them for the allocations below
    int off0f = l0f * sizeof(CFeHeapLayer);
    int off10 = l10 * sizeof(CFeHeapLayer);
    *(int *)((char *)g_feFade.m_texDict.m_layers + off0f + offsetof(CFeHeapLayer, mode)) = 8;
    *(int *)((char *)g_feFade.m_texDict.m_layers + off10 + offsetof(CFeHeapLayer, mode)) = 0x10;
    for (int i = 0; i < Count(); i++) {
        void **e = (void **)EntryRaw(i);
        if (!e[0])
            e[0] = g_feFade.m_texDict.Alloc(Active(), l13);
        if (!e[1])
            e[1] = g_feFade.m_texDict.Alloc(Active(), l13);
        Func_D6D20(e, 0.0f, 0);
    }
    Raw<char>(0x8E7) = 1;
    g_fe4A1D54 = true;
    // the last open entry that is not finished yet, else the last open one below status 3, else the first
    int found = -1;
    int sel;
    int n;
    if (!m_isVehicle) {
        n = Raw<int>(0x78C + m_pos * 4);
        int i;
        for (i = 0; i < n; i++) {
            if (PickStatus(profile, 0x386, m_entries[i].index) <= 0 && !IsEntryLocked(m_entries[i].index, false) && *(void **)EntryRaw(i))
                found = i;
        }
        if (found == -1) {
            found = 0;
            for (i = 0; i < n; i++) {
                if (PickStatus(profile, 0x386, m_entries[i].index) < 3 && !IsEntryLocked(m_entries[i].index, false) && *(void **)EntryRaw(i))
                    found = i;
            }
        }
        sel = found;
    } else {
        n = Min_114E0(Raw<int>(0x78C + m_pos * 4), 6);
        int i;
        for (i = 0; i < Raw<int>(0x78C + m_pos * 4); i++) {
            if (PickStatus(profile, 0x3CF, m_entries[i].index) <= 0 && !IsEntryLocked(m_entries[i].index, true) && *(void **)EntryRaw(i))
                found = i;
        }
        if (found == -1) {          // i7w: `found` itself, as in the event arm: no local for the second scan (149 -> 48)
            found = 0;
            for (i = 0; i < Raw<int>(0x78C + m_pos * 4); i++) {
                if (PickStatus(profile, 0x3CF, m_entries[i].index) < 3 && !IsEntryLocked(m_entries[i].index, true) && *(void **)EntryRaw(i))
                    found = i;
            }
        }
        sel = found;
        if (found > 5) {
            for (int k = 0; k < found; k++) {
                MoveNext();
                sel = 5;            // in the loop: the game stores it behind the loop's own entry test
            }
        } else {
            Scroll() = found;
        }
        if (Raw<int>(0x78C + m_pos * 4) > 6) {
            if (!ArrowUp())
                ArrowUp() = (CFeSprite *)PickAlloc(Active(), l13);
            if (!ArrowDown())
                ArrowDown() = (CFeSprite *)PickAlloc(Active(), l13);
            CVec4 colUp;
            colUp = kFullColour;
            if (Scroll() <= 0)
                colUp = kDimColour;
            CVec4 colDown;
            colDown = kDimColour;
            if (Scroll() < ScrollMax())
                colDown = kFullColour;
            SPickImage *up = (SPickImage *)ArrowUp();
            AssignRef(up->m_34, 0);
            up->tex = arrowTex;
            up->uv0 = kUpArrowUV0;
            up->uv1 = kUpArrowUV1;
            up->pos = kUpArrowPosition - kPageArrowSize * kPageArrowPivot;
            up->size = kPageArrowSize;
            up->colour = colUp;
            up->draw = (PFN_FeSpriteFn)Draw2DImage;
            SPickImage *down = (SPickImage *)ArrowDown();
            down->tex = arrowTex;
            down->m_34 = 0;
            down->uv0 = kDownArrowUV0;
            down->uv1 = kDownArrowUV1;
            down->pos = kDownArrowPosition - kPageArrowSize * kPageArrowPivot;
            down->size = kPageArrowSize;
            down->colour = colDown;
            down->draw = (PFN_FeSpriteFn)Draw2DImage;
        }
    }
    sel = Min_114E0(sel, 5);
    for (int i = 6; i < Count(); i++) {
        void **e = (void **)EntryRaw(i);
        if (e[0]) {
            FreeLayerBlock(e[0], l13);
            e[0] = 0;
        }
        if (e[1]) {
            FreeLayerBlock(e[1], l13);
            e[1] = 0;
        }
        if (e[2]) {
            FreeLayerBlock(e[2], l14);
            e[2] = 0;
        }
    }
    m_sel = (unsigned short)sel;
    AssignRef(Count(), (unsigned short)n);
    Raw<CFeSpriteDef *>(0x230) = PickAlloc(Active(), l0a);
    Raw<CFeSpriteDef *>(0x234) = PickAllocAtOffset(Active(), off0f);
    Raw<CFeSpriteDef *>(0x238) = PickAllocAtOffset(Active(), off0f);
    Raw<CFeSpriteDef *>(0x23C) = PickAllocAtOffset(Active(), off10);
    Raw<CFeSpriteDef *>(0x240) = PickAlloc(Active(), l11);
    Raw<CFeSpriteDef *>(0x244) = PickAlloc(Active(), l12);
    Raw<CFeSpriteDef *>(0x248) = PickAlloc(root, l13);
    ((CFeSprite *)Raw<CFeSpriteDef *>(0x230))->Place(CVec2(0.0f, 0.0f), CVec2(1.0f, 0.0f), CVec2(16.0f, krListEdgeShadeHeight), kEdgeShade, Draw2DSprite);
    ((CFeSprite *)Raw<CFeSpriteDef *>(0x234))->Place(CVec2(0.0f, 0.0f), CVec2(1.0f, 0.0f), CVec2(2.0f, krListEdgeLineHeight), g_feFade.m_panelA, Draw2DSprite);
    PickPlaceImage((SPickImage *)Raw<CFeSpriteDef *>(0x238), CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krListColumnWidth, krListColumnHeight),
                   g_feFade.m_white, g_feTexture464658, CVec2(krListPictureLeftU, 0.0f), CVec2(krListPictureRightU, krListPictureBottomV));
    PickPlaceImageUvFirst((SPickImage *)Raw<CFeSpriteDef *>(0x23C), CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krListColumnWidth, krListColumnHeight), g_feFade.m_colourF0,
                   g_fe464660, CVec2(krOneOverTilePixels, krOneOverTilePixels), CVec2(krListTileColumns - krOneOverTilePixels, krListTileRows - krOneOverTilePixels));
    // i6w: the text in a local first (191 -> 149): the game stores the two points after its load
    const unsigned short *title = g_textBank->strings[g_pickTitleText[m_pos + LayoutBase(g_screenMgr.m_s0CE0.m_08)]];     // m18w: 0x55A078, the region the picker was opened for
    PickSetText((CFeSprite *)Raw<CFeSpriteDef *>(0x244), CVec2(krListColumnWidth * 0.5f, 78.0f), CVec2(0.5f, 0.0f), 24.0f, title);
    PickPlacePanel(Raw<CFeSpriteDef *>(0x240), CVec2(krListColumnWidth, 75.0f), CVec2(1.0f, 0.0f), CVec2(krListColumnWidth - 10.0f, 30.0f), g_feFade.m_white);
    PlaceBar(1.0f);
}

// The selected entry and the entry count (+0x250 / +0x252), always written together. The setter matters: its
// stores go through its own `this`, so the loop guards after it read the count back from memory.
struct SPickRange
{
    unsigned short sel, count;
    __forceinline void Set(unsigned short s, unsigned short c)
    {
        sel = s;
        count = c;
    }
};

// esc410 (154 -> 74): AllocEntryBlock's pop is its own inline TakeEntryBlock returning 0 on an empty free
// list (the game's `xor eax,eax; jmp` arm) with list->used in a local and the empty test first.
// h1i (74 -> MATCH): both {sel, count} writes through SPickRange::Set. The store through the inline's pointer
// keeps the second loop's `cmp [count],0; jbe` guard, and the 6 passed to the last Set shares EAX with `i = 6`.
// FUNCTION: 0x000dd250 ?Rebuild@CB3SatNavComponent@@QAEXXZ
// Rebuilds the entry sprites: frees every entry's blocks, builds all twelve entries fresh (so
// their bars are set up), then frees the extra six again and restores the selection.
void CB3SatNavComponent::Rebuild()
{
    SatNavAlign16();
    int i;
    int layerA = m_layer + 0x13;
    int layerB = m_layer + 0x14;
    unsigned sel = m_sel;
    for (i = 0; i < Count(); i++) {
        void **e = (void **)EntryRaw(i);
        if (e[0]) {
            FreeEntryBlock(e[0], layerA);
            e[0] = 0;
        }
        if (e[1]) {
            FreeEntryBlock(e[1], layerA);
            e[1] = 0;
        }
        if (e[2]) {
            FreeEntryBlock(e[2], layerB);
            e[2] = 0;
        }
    }
    int base;
    switch (m_region) {
    case 0: base = 0; break;
    case 1: base = 9; break;
    case 2: base = 0x15; break;
    }
    (void)base;
    ((SPickRange *)&m_sel)->Set(0, 12);
    Raw<char>(0x8E5) = -1;
    Raw<char>(0x8E7) = 0;
    Raw<int>(0x8DC) = 0;
    for (i = 0; i < Count(); i++) {
        void **e = (void **)EntryRaw(i);
        if (!e[0])
            e[0] = AllocEntryBlock(layerA, Active());
        if (!e[1])
            e[1] = AllocEntryBlock(layerA, Active());
        Func_D6D20(e, 0.0f, 0);
    }
    Raw<char>(0x8E7) = 1;
    for (i = 6; i < Count(); i++) {
        void **e = (void **)EntryRaw(i);
        if (e[0]) {
            FreeEntryBlock(e[0], layerA);
            e[0] = 0;
        }
        if (e[1]) {
            FreeEntryBlock(e[1], layerA);
            e[1] = 0;
        }
        if (e[2]) {
            FreeEntryBlock(e[2], layerB);
            e[2] = 0;
        }
    }
    ((SPickRange *)&m_sel)->Set(sel, 6);
}

// FUNCTION: 0x000dd630
// Positions the highlight bar of the selected entry, `t` blending it in from the side.
void CB3SatNavComponent::PlaceBar(float t)
{
    float **rect = (float **)EntryRaw(m_sel);
    float row = (float)m_sel * krEntryRowPitch + krFirstEntryY;
    float x;
    if (*rect == 0) {
        x = 640.0f;
    } else {
        // the game reads two words of the object at 0x567174 here and drops them
        MATCH_VOLATILE int *v = (MATCH_VOLATILE int *)g_menuFlow.m_current;   // MATCH_VOLATILE: only form found (plain loses 0xDD630)
        if (v) {
            int a = v[2];
            int b = v[3];
            (void)a; (void)b;
        }
        x = (*rect)[2] + (*rect)[0];
    }
    x = x - krEntryTextInsetX;
    x = x + krSelectBarOverhang * 2.0f;
    float s = x;
    float xt = (x - krSelectBarTravel) * t + krSelectBarTravel;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor((krSelectBarShownX - krSelectBarHiddenX) * t + krSelectBarHiddenX, row);
    Bar()->SetupBar(&anchor, &pivot, (krSelectBarRightX - s) + xt + 64.0f, 64.0f, xt, &g_feFade.m_white);
}

// FUNCTION: 0x000dd740
// Fades each entry's bar by how far t has run through its slice of [0, 0.9], then places the bar.
void CB3SatNavComponent::UpdateBars(float t)
{
    CVec2 dead(0.0f, 0.0f); (void)dead;
    if (Active() == 0)
        return;
    float step = g_k3A69C0 / (float)Count();
    Field700() = 0;
    memset((char *)this + 0x544, 0, 0x38);
    for (int i = 0; i < Count(); i++) {
        float lo = (float)i * step;
        float hi = krEntryStaggerTime + lo;
        float c = ClampF(t, lo, hi);
        float f = (c - lo) * krInvEntryStaggerTime;
        Func_D6D20(EntryRaw(i), (1.0f - f) * krEntrySlideWidth, 0);
    }
    Field700() = 0;
    PlaceBar(t);
}

// FUNCTION: 0x000dd850 ?Func_DD850@CB3SatNavComponent@@QAEXM@Z
// (esc198 72 -> 12: the colour loop reads the entry's +8 sprite, the game's `lea eax,[esi+0xac]`; esc236 12 -> 6:
// the driver no longer escapes g_fe4A1D68 (write-only in the game), so its store sinks past the loop-guard compare;
// 6 -> MATCH: the MATCH_VOLATILE read of dt, see below.)
// Moves the highlight to the newly selected entry (cue sound once), resets the entry flash colours
// and, while the intro timer runs, ramps the selected entry's +0x2C value.
void CB3SatNavComponent::Func_DD850(float dt)
{
    signed char &cur = *(signed char *)&m_8e5;
    if (m_sel != cur) {
        if (cur >= 0)
            Func_D6D20(EntryRaw(cur), 0.0f, 0);
        signed char sel = (signed char)m_sel;
        cur = sel;
        Func_D6D20(EntryRaw(sel), 0.0f, 1);
        PlaceBar(1.0f);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                SfxPlayInline(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
    g_fe4A1D68 = 0.0f;
    for (int i = 0; i < Count(); i++) {
        CFeSpriteDef *spr = *(CFeSpriteDef **)(EntryRaw(i) + 8);   // the entry's second sprite (0xDD920 lea +0xAC)
        if (spr) {
            CVec4 c;
            c.x = 1.0f;
            c.y = 1.0f;
            c.z = 1.0f;
            c.w = 0.0f;
            spr->colour = c;
        }
    }
    float &timer = *(float *)((char *)this + 0x70C);
    if (!(0.0f > timer)) {
        // MATCH_VOLATILE: the game loads dt first (`movss xmm0,[ebp+8]; addss xmm0,[esi+0x70c]`), M5's field-first
        // case with a stack param; every plain form loads the timer first: `dt + timer`, `timer + dt`, `timer += dt`,
        // `v = dt; v += timer`, `dt += timer; timer = dt`, a dt copy local, the sum through a second lvalue form
        // (worse, 23), `if (timer < 0) return;` (esc198, esc236).
        timer = *(MATCH_VOLATILE float *)&dt + timer;
        float a = timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
        CFeSpriteDef **entry = (CFeSpriteDef **)EntryRaw((signed char)m_8e5);
        if (*entry)
            (*entry)->m_2C = a;
    }
}

// FUNCTION: 0x000dd9c0 ?Func_DD9C0@CB3SatNavComponent@@QAEXXZ
// esc398 129 -> MATCH, behaviour fix: the 0x248 block is freed from layer + 0x13 (the game reloads the l13 spill
// into EBP for that Free's ECX), not layer + 0x10; the EBX/EBP swap below came from that one wrong argument.
// (history: esc169: 133 -> 129, the wait loop as Slot0's done-flag loop gives the game's `mov edi,0x17; cmp [g],edi`; only a `lea ecx,[ecx]` head pad is left there, from the register differences in front (esc166); esc167: 141 -> 133 with the esc164 do-while; structure, prologue sums, spill slots and all free blocks match; the callee-saved homes differ: the game keeps the zero in EBX and layer+0x10 in EBP, ours the reverse, which shifts every later register; tried: named sums in the game's lea order, sums declared in reversed order (fixed the spill slots), g_feHeapLayers-based inline free, no layer local)
// Tears the picker's sprites down (p452):clears the layer modes, frees the root sprite and the
// heap blocks of the bar, flash and entry sprites, then (once) stops the movie and waits for the
// loader to reach state 0x17.
void CB3SatNavComponent::Func_DD9C0()
{
    int l13 = m_layer + 0x13;
    int l14 = m_layer + 0x14;
    int l0f = m_layer + 0xF;
    int l11 = m_layer + 0x11;
    int l12 = m_layer + 0x12;
    int l10 = m_layer + 0x10;
    int l0a = m_layer + 0xA;
    g_feFade.m_texDict.m_layers[l0f].mode = 0;
    g_feFade.m_texDict.m_layers[l10].mode = 0;
    FeFreeRootSprite(Raw<CFeSpriteDef *>(0x24C));
    Raw<CFeSpriteDef *>(0x24C) = 0;
    g_feFade.m_texDict.Free(l0a, Raw<void *>(0x230));
    Raw<void *>(0x230) = 0;
    g_feFade.m_texDict.Free(l0f, Raw<void *>(0x238));
    Raw<void *>(0x238) = 0;
    g_feFade.m_texDict.Free(l0f, Raw<void *>(0x234));
    Raw<void *>(0x234) = 0;
    g_feFade.m_texDict.Free(l10, Raw<void *>(0x23C));
    Raw<void *>(0x23C) = 0;
    g_feFade.m_texDict.Free(l12, Raw<void *>(0x244));
    Raw<void *>(0x244) = 0;
    g_feFade.m_texDict.Free(l11, Raw<void *>(0x240));
    Raw<void *>(0x240) = 0;
    g_feFade.m_texDict.Free(l13, Raw<void *>(0x248));     // esc398: layer + 0x13 (the game's ECX = the l13 reload), was l10
    Raw<void *>(0x248) = 0;
    void **p = (void **)((char *)this + 0xAC);
    for (int n = 12; n; n--, p += 4) {
        if (p[-2]) {
            FreeLayerBlock(p[-2], l13);
            p[-2] = 0;
        }
        if (p[-1]) {
            FreeLayerBlock(p[-1], l13);
            p[-1] = 0;
        }
        if (p[0]) {
            FreeLayerBlock(p[0], l14);
            p[0] = 0;
        }
    }
    if (Raw<void *>(0x220)) {
        FreeLayerBlock(Raw<void *>(0x220), l13);
        Raw<void *>(0x220) = 0;
    }
    if (Raw<void *>(0x224)) {
        FreeLayerBlock(Raw<void *>(0x224), l13);
        Raw<void *>(0x224) = 0;
    }
    if (FeLoaderRaw<int>(0x240) != 0x1A) {
        g_frontEnd.Func_154A0();
        g_frontEnd.StopMovie();
        FeLoaderRaw<int>(0x240) = 0x1A;
        bool idle = false;              // esc169 done-flag loop (Slot0)
        while (!idle) {
            if (FeLoaderRaw<int>(0x23C) == 0x17)
                idle = true;
            else
                WidgetStreamPoll();
        }
    }
    FeLoaderRaw<bool>(0x232) = true;
}

// The free-list pop of CFeTexDict::Alloc (0x1C6850) expanded in place (Alloc itself is called out of line
// for the first two layers of Func_DDCF0 and inlined for the other three).
// esc557: render2d_006's FeMoveBlock form (early `return 0` on an empty heap, `used` read once, b->next stored
// in both arms): the game's `xor eax,eax; jmp` null path and its two link tails.
static inline CFeBlock *FeMoveBlockW(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}

static __forceinline CFeSpriteDef *AllocInline(int layer, int parent)
{
    CFeBlock *block = FeMoveBlockW(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

extern const int kPickerBackTex[6];     // 0x39F830 (.rdata: {0x45, 0x46}, {0x51, 0x52}, {0x5D, 0x5E} per region)
extern const int kPickerFrontTex[6];    // 0x39F848 (.rdata: {0x42, 0x43}, {0x4E, 0x4F}, {0x5A, 0x5B} per region)

// Makes a sprite the 3D view's closing quad: its draw callback ends the front-end view (FeEndView 0xFAC70).
// g12: a helper of its own. Taking FeEndView's address in Func_DDCF0's own body, next to that body's CVec2 /
// CVec4 objects, is an aligned call edge (R7c) from a forced-alignment caller: in the whole-program link it
// put the EBX records of FeViewPassA 0x41480 / FeViewPassB 0x41EC0 on the stack (R7a) and cost FeEndView and
// FeViewDrawPasses 0x42AD0 their matches. The game's passes take the record in EBX.
// m10l / m10w: matching: this helper also fills the quad, through four inlines that must stay four different
// functions, each with a CVec2 of its own. That gives FeEndView 0xFAC70 its register pushes at entry, as in the
// game (20 -> 0 in the whole-program link).
static __forceinline void FeQuadUv0(CVec2 *p, const CVec2 &v) { CVec2 r = v; *p = r; }
static __forceinline void FeQuadUv1(CVec2 *p, const CVec2 &v) { CVec2 r = v; *p = r; }
static __forceinline void FeQuadPos(CVec2 *p, const CVec2 &v) { CVec2 r = v; *p = r; }
static __forceinline void FeQuadSize(CVec2 *p, const CVec2 &v) { CVec2 r = v; *p = r; }
static __forceinline void FeEndViewQuad(CFeSpriteDef *quad, const CVec2 &uv0, const CVec2 &uv1, const CVec2 &anchor,
                                        const CVec2 &size)
{
    FeQuadUv0(&((CVec2 *)((char *)quad + 0x20))[0], uv0);
    FeQuadUv1(&((CVec2 *)((char *)quad + 0x20))[1], uv1);
    ((float *)quad)[0x30 / 4] = 1.0f;
    ((float *)quad)[0x34 / 4] = 0.7f;
    FeQuadPos(&quad->pos, anchor);
    CVec2 *sz = &quad->size;            // esc628 (esc612's size pointer): 92 -> 84
    FeQuadSize(sz, size);
    quad->colour = g_feFade.m_white;
    quad->draw = (PFN_FeSpriteDraw)FeEndView;
}

// Fills one backdrop image sprite: texture, the uv rectangle of the first icon, w x h at the origin, the
// front-end colour.
static __forceinline void FeBackdropSprite(CFeSpriteDef *spr, int tex, float w, float h)
{
    ((struct CTexture **)spr)[0x30 / 4] = (struct CTexture *)g_feIconTextures[tex];
    ((int *)spr)[0x34 / 4] = 0;
    ((int *)spr)[0x20 / 4] = ((int *)g_iconRects)[0];
    ((int *)spr)[0x24 / 4] = ((int *)g_iconRects)[1];
    ((int *)spr)[0x28 / 4] = ((int *)g_iconRects)[2];
    ((int *)spr)[0x2C / 4] = ((int *)g_iconRects)[3];
    CVec2 size(w, h);
    CVec2 anchor(0.0f, 0.0f);
    CVec2 off0(0.0f, 0.0f);
    CVec2 pivot = off0;
    CVec2 pos = anchor - pivot;
    spr->pos = pos;
    spr->size = size;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// esc557: 279 -> 92: AllocInline's pop rewritten as render2d_006's FeMoveBlock (an inline with an early
// `return 0`: the game's `xor eax,eax; jmp` null path, `cmp eax,edi` zero register and two link tails all
// match now); AllocInline(layer, parent) vs (parent, layer): same 92. Left: frame slots (game parent at
// [esp+0xc] and the list temp at [esp+0x18]; ours 0x10/0x20, one slot more below), and the SIB order of the
// layer address ([edx+ecx+4], ours [ecx+edx+4]: the 0x1C6850 Alloc residue). esc628: 92 -> 84 with a size
// pointer for the quad; the SIB order did not move with a `layers` local or a copy of the layer param.
// w25c: 84 -> 60 by declaring the quad's `uv1` BEFORE `uv0` (the game's stack pair order: uv1 at [esp+0x20],
// uv0 at [esp+0x28], copies uv0 -> quad+0x20 first). Left: 48 stack-slot rows: the game keeps the backdrop
// helper's `anchor - pivot` sum in its own pair ([esp+0x18], size at 0x10 sharing the dead parent slot,
// pivot 0x20, anchor 0x28) where ours folds the sum into anchor's pair (0x28) and puts size at 0x18; tried:
// `spr->pos = anchor - pivot` / named `CVec2 pos` local / size declared first (all 84 or 60, no slot change).
// CFeTexDict::Alloc 0x1C6850 with the layer as the first parameter (m9h, defined in src/hud/hud_012.cpp; /OPT:ICF folds the two bodies).
struct CTexDictNodes : CFeTexDict
{
    CFeSpriteDef *AllocNode(int layer, int parent);
};
// FUNCTION: 0x000ddcf0 ?Func_DDCF0@CB3SatNavComponent@@QAEXXZ (MATCH m42x 2 -> 0, 1 build: the first loop calls CTexDictNodes::AllocNode(layer, parent):
// arguments are set up right to left, so the parent is loaded and pushed before the layer sum takes EAX. History: m35x 2 unchanged, 6 builds: the layer sum or the parent under a name in the loop, a layer counter, a dead read of the parent. m13w 2 unchanged, 11 forms: equal arms on parent, layer, slot and result, in and before the loop, 2-205. m10w 2 unchanged, 8 forms (parent volatile, equal arms); the quad is filled by FeEndViewQuad. m9w 2 unchanged, 10 forms. i3w 48 -> 2: each pair of sprites is a loop of two that
// VC unrolls: all slots and SIB orders follow. Left: `parent` goes through ECX in the Alloc loop, the game's through EAX (20
// forms of the loop, the locals' order and a wrapper: all 2; CFeTexDict::Alloc's parameter order is settled, esc621).
// i1w 60 -> 48: the quad's four points built before
// its first store, so all four are live at once and the frame has the game's four pairs. The helper's code is SetImage
// 0x1C19A0 inlined with a zero pivot; written that way it is the same code. Left: the helper's sum shares off0's slot
// (26 forms) and the layer address SIB order. h6w: 13 more forms of FeBackdropSprite (assigned pivot, blocks, size built last), 60 / 109, none better. w32e 60 unchanged, 48 of 56 rows are one slot permutation in the four inlined FeBackdropSprite blocks: the game has FOUR CVec2 pairs (size [esp+0x10] sharing the dead parent slot, `anchor - pivot` sum [esp+0x18], pivot [esp+0x20], off0 [esp+0x28]; pivot = off0 is the int copy movss [0x28] -> [0x20]) where ours has three: the sum shares off0's slot (0x28) and size sits at 0x18, i.e. the game's off0 is still live when the sum is stored; `CVec2 pivot = anchor` with no off0 local: identical code (60), so the lever is a later use of the zero pair, not its name; score 92; prologue, frame (0x24), both Alloc calls, the Alloc loop and the 5-store uv copies match; differs in: the inline free-list pops (game keeps a zero register in EDI and compares `cmp eax,edi`; ours uses test and a different list/heap register), the pivot-copy temporaries of the backdrop sprites; tried: parent as local with &g_feTextureId escaped, layer sums in game order, int-wise uv copy, pivot copied through a second CVec2, i++,slots++ loop)
// Allocates the picker's five sprites (layers +0, +1, +2, +3 and +10), fills the four backdrop images for the
// current region and the full-screen fade quad, and clears the clocks (this=EAX; and esp,-16 frame).
void CB3SatNavComponent::Func_DDCF0()
{
    int layer = m_layer;
    int parent = g_feFade.m_texDict.m_textureId;
    int layerC = layer + 2;
    int layerFar = layer + 10;
    // i3w: every pair is a loop of two, which VC unrolls (48 -> 2)
    for (int i = 0; i < 2; i++)
        (&Raw<CFeSpriteDef *>(0x204))[i] = ((CTexDictNodes &)g_feFade.m_texDict).AllocNode(i + layer, parent);     // m42x
    for (int i = 0; i < 2; i++) {
        (&Raw<CFeSpriteDef *>(0x20C))[i] = AllocInline(layerC + i, parent);
        g_feFade.m_texDict.m_layers[layerC + i].mode = 8;
    }
    Raw<CFeSpriteDef *>(0x218) = AllocInline(layerFar, parent);

    for (int i = 0; i < 2; i++)
        FeBackdropSprite((&Raw<CFeSpriteDef *>(0x204))[i], kPickerFrontTex[m_region * 2 + i], 640.0f, 416.0f);
    for (int i = 0; i < 2; i++)
        FeBackdropSprite((&Raw<CFeSpriteDef *>(0x20C))[i], kPickerBackTex[m_region * 2 + i], 640.0f, 416.0f);

    CFeSpriteDef *quad = Raw<CFeSpriteDef *>(0x218);
    CVec2 uv1(g_k3A69C0, g_k3A69C0);
    CVec2 uv0(0.1f, 0.1f);
    CVec2 anchor(0.0f, 0.0f);
    CVec2 size(640.0f, 640.0f);
    FeEndViewQuad(quad, uv0, uv1, anchor, size);
    Raw<float>(0x704) = 0.0f;
    g_fe4A1D64 = 0.0f;
    Raw<float>(0x9B0) = 0.0f;
    Raw<int>(0x21C) = 0;
    Func_DE220(0.0f);
}

// Phase times of the picker's intro (dynamic initialisers in the game: .data 0x571560..0x5717D0, values
// read from the start-up snapshot; names are placeholders).

// The zoom of a backdrop image's texture window about its centre (the half rectangle): uv0 = centre - centre*s,
// uv1 = centre*s + centre.
static __forceinline void ZoomUV(CVec2 &uv0, CVec2 &uv1, const CVec2 &centre, float s)
{
    uv0 = centre - centre * s;
    uv1 = centre * s + centre;
}

static __forceinline void SetSpriteColour(CFeSprite *spr, float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    spr->colour = c;
}

static __forceinline void SetSpriteColour(CVec4 &c, CFeSprite *spr, float x, float y, float z, float w)
{
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    spr->colour = c;
}

// One full-screen backdrop image of the picker's intro: every call builds its own position, pivot, size and
// colour (the game stores them right before each SetImage call, and homes them in separate slots).
static __forceinline void SetBackdrop(CFeSprite *spr, C2DTexture *tex, CVec2 &uv0, CVec2 &uv1, float a)
{
    CVec4 colour;
    colour.x = a;
    colour.y = a;
    colour.z = a;
    colour.w = a;
    CVec2 size(640.0f, 416.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &colour, (CTexture *)tex, &uv0, &uv1, 0);
}

static __forceinline void SetBackdropFade(CFeSprite *spr, C2DTexture *tex, CVec2 &uv0, CVec2 &uv1, float a)
{
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = a;
    CVec2 size(640.0f, 416.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &colour, (CTexture *)tex, &uv0, &uv1, 0);
}

// esc683: the RESOLVE cue through an inline candidate. Func_DE220 is an aligned frame; its direct calls took
// FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2; stubbing named this function).
// esc568's rule. The Play calls of this file go through sfxplayer.h's SfxPlayInline for the same reason.
static __forceinline void SatNavResolveCue()
{
    g_sfx.PlayResolve();
}

// FUNCTION: 0x000de220 ?Func_DE220@CB3SatNavComponent@@QAEXM@Z (h3s MATCH 33 -> 0: only the harness was wrong, SetImage's stand-in pinned uv0 and the UV locals escaped. History: w10c 1537 -> 387 (w9c) -> 33: SetImage's pivot/size/pos/colour are per-call locals (SetBackdrop helpers, colour first, then size, pivot, pos), ZoomUV is `uv0 = c - c * s; uv1 = c * s + c` with c read from a separate `centre` local (frame slots the game's); w10c: the six-sprite colour groups of cases 10/11/default share one block-scope `CVec4 c` (slot 0x30), the first arm of each merged-tail pair (cases 1/5/7) ends `{ phase = N; return; }` so the late cross-jump keeps its copy and the later arm (2/6/8) jumps back, cases 3/4/7 name the zoom factor (`float zs = d + 1.0f`; case 4 also `zx` before the first zoom); left: case 0's first ZoomUV operator temporaries sit at 8/0xc where the game has 0x10/0x14, the m_region*8 index load is scheduled between the centre multiplies in the game (4 moved rows + 3 operands at +4e..+74); tried: function-scope pivot/size/pos, a named `half`, a CFeUVRect uv struct (frame 0x38), one function-scope `CVec4 c` for all SetSpriteColour (frame 0x58), texA/texB before centre (122), `int region = m_region` first (143), a `tex` local, `now` local, `!(t < K)`, swapped case order; permuter 420 s / 812 variants: 33 -> 33; w11a: case-0 `zs` local, `a` computed after the zoom, block-scope uv0/uv1 in case 0 (120) or in every case (225), texB first (371-379) / texA before centre (110) / texA,texB before centre (122), `region2`/`const int *tp`/2-D index for the tex index (67 / 67 / 33 same code), `centre` assigned instead of copy-initialised (33 same code), permuter 200 s / 280 variants: 33 -> 33; case 0's `a` is not the cause: with `a` dropped the r_cs1 temps still land at 8/0xc; f1b 33 -> 33 (docs/research/batches/f1b.md): ZoomUV reads `centre` directly (the `c` copy was redundant, same code); case 0's odd slots exist only because case 4's `fade` has a stack home at 0x8 (without it case 0 packs like case 1): its temporaries take free homes in the order uv1/centre 0x18, uv0 0x10, fade 0x8, new, and ours never lends uv0's home 0x10 to the first product; the top block differs by the order of the r -> centre copy (game load x, store x, region load, load y; ours load x, load y, store x); tried without gain: centre as a reference to the temporary (451), built from two float products (435, centre enregistered), through an inline helper, const, direct-init, the centre / tex statements after the blanking block (188 / 139), case 0's zoom written inline, the zoom factor by const reference; f5d 33 -> 33: ZoomUV as a macro (346: the factor expression is evaluated per use), a named `CVec2 half = centre * s` in ZoomUV (33, same code: the T1 copy IS a named local's), the first product assigned to uv1 (`uv1 = centre * s; uv0 = centre - uv1; uv1 = centre * s + centre`: 180, centre and uv0 swap homes))
// Per-frame intro animation of the picker (this=ESI, t=XMM0; and esp,-16 frame): advances the clocks, blanks
// the sprites, then by phase (+0x21C, 0..11 through a jump table, past it the outro) zooms the backdrop
// images in and fades them, cueing the sounds, and moves to the next phase when the clock passes its time.
void CB3SatNavComponent::Func_DE220(float t)
{
    Raw<float>(0x704) = t + Raw<float>(0x704);
    Clock() = t + Clock();

    CVec2 uv0;
    CVec2 uv1;
    CVec2 centre = g_iconRects[0].uv1 * 0.5f;
    int texA = kPickerFrontTex[m_region * 2];
    int texB = kPickerFrontTex[m_region * 2 + 1];

    {
        CVec4 c;
        SetSpriteColour(c, Raw<CFeSprite *>(0x204), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x208), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x20C), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x210), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x214), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x164), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x168), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x16C), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x170), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x174), 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x178), 0.0f, 0.0f, 0.0f, 0.0f);
    }
    ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.7f;

    switch (Raw<int>(0x21C)) {
    case 0: {
        float a = Raw<float>(0x704) * 10.0f;
        float b = Raw<float>(0x704) / krIntroMapTime;
        if (a > 1.0f)
            a = 1.0f;
        if (b > 1.0f)
            b = 1.0f;
        float d = b * -0.975f;
        ZoomUV(uv0, uv1, centre, d + 1.0f);
        SetBackdrop(Raw<CFeSprite *>(0x204), g_feIconTextures[texA], uv0, uv1, a);
        if (Raw<float>(0x704) >= krIntroPhase1)
            Raw<int>(0x21C) = 1;
        break;
    }
    case 1: {
        float b = Raw<float>(0x704) / krIntroMapTime;
        if (b > 1.0f)
            b = 1.0f;
        float d = b * -0.975f;
        ZoomUV(uv0, uv1, centre, d + 1.0f);
        SetBackdrop(Raw<CFeSprite *>(0x204), g_feIconTextures[texA], uv0, uv1, 1.0f);
        if (Raw<float>(0x704) >= krIntroPhase2) {
            Raw<int>(0x21C) = 3;
            return;
        }
        break;
    }
    case 2: {
        SetSpriteColour(Raw<CFeSprite *>(0x204), 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        if (Raw<float>(0x704) >= krIntroPhase3)
            Raw<int>(0x21C) = 3;
        break;
    }
    case 3: {
        float b = (Raw<float>(0x704) - krIntroPhase3 + g_k3A69B4) / krIntroMapTime;
        if (b > 1.0f)
            b = 1.0f;
        float d = b * -0.975f;
        float zs = d + 1.0f;
        ZoomUV(uv0, uv1, centre, zs);
        SetBackdrop(Raw<CFeSprite *>(0x204), g_feIconTextures[texA], uv0, uv1, 1.0f);
        if (Raw<float>(0x704) >= krIntroPhase4)
            Raw<int>(0x21C) = 4;
        break;
    }
    case 4: {
        float x = Raw<float>(0x704) - krIntroPhase4;
        float y = (Raw<float>(0x704) - krIntroPhase3 + g_k3A69B4) / krIntroMapTime;
        float fade = x * 40.0f;
        x = x / krIntroTextTime;
        if (fade > 1.0f)
            fade = 1.0f;
        if (y > 1.0f)
            y = 1.0f;
        if (x > 1.0f)
            x = 1.0f;
        float dy = y * -0.975f;
        float dx = x * -0.75f;
        float zx = dx + 1.0f;
        float zy = dy + 1.0f;
        ZoomUV(uv0, uv1, centre, zy);
        SetBackdrop(Raw<CFeSprite *>(0x204), g_feIconTextures[texA], uv0, uv1, 1.0f);
        ZoomUV(uv0, uv1, centre, zx);
        SetBackdropFade(Raw<CFeSprite *>(0x208), g_feIconTextures[texB], uv0, uv1, fade);
        if (Raw<float>(0x704) >= krIntroPhase5)
            Raw<int>(0x21C) = 5;
        break;
    }
    case 5: {
        *((char *)&g_game + 0x2D09A) = 1;
        float x = (Raw<float>(0x704) - krIntroPhase4) / krIntroTextTime;
        if (x > 1.0f)
            x = 1.0f;
        float dx = x * -0.75f;
        ZoomUV(uv0, uv1, centre, dx + 1.0f);
        SetBackdrop(Raw<CFeSprite *>(0x208), g_feIconTextures[texB], uv0, uv1, 1.0f);
        if (Raw<float>(0x704) >= krIntroPhase6) {
            Raw<int>(0x21C) = 7;
            return;
        }
        break;
    }
    case 6:
        SetSpriteColour(Raw<CFeSprite *>(0x208), 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        if (Raw<float>(0x704) >= krIntroPhase7)
            Raw<int>(0x21C) = 7;
        break;
    case 7: {
        float x = (Raw<float>(0x704) - krIntroPhase7 + 0.025f) / krIntroTextTime;
        if (x > 1.0f)
            x = 1.0f;
        float m = 1.0f - x;
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = m * 0.7f;
        float q = m * m;
        float dx = (1.0f - q) * -0.75f;
        float zs = dx + 1.0f;
        ZoomUV(uv0, uv1, centre, zs);
        SetBackdrop(Raw<CFeSprite *>(0x208), g_feIconTextures[texB], uv0, uv1, 1.0f);
        if (Raw<float>(0x704) >= krIntroPhase8) {
            SatNavResolveCue();
            Raw<int>(0x21C) = 9;
            return;
        }
        break;
    }
    case 8: {
        ZoomUV(uv0, uv1, centre, 0.25f);
        SetBackdrop(Raw<CFeSprite *>(0x208), g_feIconTextures[texB], uv0, uv1, 1.0f);
        SetSpriteColour(Raw<CFeSprite *>(0x20C), 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        if (Raw<float>(0x704) >= krIntroPhase9) {
            SatNavResolveCue();
            Raw<int>(0x21C) = 9;
        }
        break;
    }
    case 9: {
        float y = (Raw<float>(0x704) - krIntroPhase9) * 2.0f;
        if (y > 1.0f)
            y = 1.0f;
        y = y * 2.0f - 1.0f;
        if (0.0f > y)
            y = 0.0f;
        SetSpriteColour(Raw<CFeSprite *>(0x20C), 1.0f, 1.0f, 1.0f, 1.0f);
        float y2 = y * y;
        SetSpriteColour(Raw<CFeSprite *>(0x210), 1.0f, 1.0f, 1.0f, y2 * y2);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        if (Raw<float>(0x704) >= krIntroPhase10) {
            SatNavResolveCue();
            Raw<int>(0x21C) = 10;
        }
        break;
    }
    case 10: {
        float y = (Raw<float>(0x704) - krIntroPhase10) * 2.0f;
        if (y > 1.0f)
            y = 1.0f;
        y = y * 2.0f - 1.0f;
        if (0.0f > y)
            y = 0.0f;
        SetSpriteColour(Raw<CFeSprite *>(0x210), 1.0f, 1.0f, 1.0f, 1.0f);
        float y2 = y * y;
        float w = y2 * y2;
        CVec4 c;
        SetSpriteColour(c, Raw<CFeSprite *>(0x164), 1.0f, 1.0f, 1.0f, w);
        SetSpriteColour(c, Raw<CFeSprite *>(0x168), 1.0f, 1.0f, 1.0f, w);
        SetSpriteColour(c, Raw<CFeSprite *>(0x16C), 1.0f, 1.0f, 1.0f, w);
        SetSpriteColour(c, Raw<CFeSprite *>(0x170), 1.0f, 1.0f, 1.0f, w);
        SetSpriteColour(c, Raw<CFeSprite *>(0x174), 1.0f, 1.0f, 1.0f, w);
        SetSpriteColour(c, Raw<CFeSprite *>(0x178), 1.0f, 1.0f, 1.0f, w);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        if (Raw<float>(0x704) >= krIntroPhase11) {
            SfxPlayInline(g_sfx.m_channelB, 0xB1364C0B2E8A8000ui64, 0.4f, 1.0f, false, 0.0f);
            Raw<int>(0x21C) = 11;
        }
        break;
    }
    case 11: {
        float x = (Raw<float>(0x704) - krIntroPhase11) * (10.0f / 3.0f);
        if (x > 1.0f)
            x = 1.0f;
        Func_E1AF0(x);
        CVec4 c;
        SetSpriteColour(c, Raw<CFeSprite *>(0x164), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x168), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x16C), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x170), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x174), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x178), 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        if (Raw<float>(0x704) >= krIntroPhase12)
            Raw<int>(0x21C) = 12;
        break;
    }
    default:
        if (!g_sfx.m_busy) {
            g_sfx.m_busy = 5;
            SfxPlayInline(g_sfx.m_channelB, 0x7C84FEBD5F43FA40ui64, 0.4f, 1.0f, false, 0.0f);
        }
        CVec4 c;
        SetSpriteColour(c, Raw<CFeSprite *>(0x164), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x168), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x16C), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x170), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x174), 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, Raw<CFeSprite *>(0x178), 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)Raw<CFeSprite *>(0x218))[0x34 / 4] = 0.0f;
        Func_E1AF0(1.0f);
        Flag8E8() = false;
        Func_DF6E0();
        break;
    }
}

// FeFree (CFeTexDict::FreeInline) forced inline: five expansions in one function exceed the plain
// inline limit.
static __forceinline void FreeBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000df6e0 (i4w 16 -> MATCH: the null test in FreeBlock's unlink. Older: w2b: permuter 16 -> 1 with the 0x208 `= 0` store moved out of its if (unconditional: a null stays null, but it writes where the game does not), `int off20c = 0x20C;` for the 0x20C slot (a literal offset lets the 0x20C test rise above the 0x208 store) and `layer2 = layer10;` before the 0x218 free: the code is then the game's except that `je` lands on the store instead of past it; with the store inside its if (the game's form) the tail takes EBX (`lea eax,[ebx+edx]`, 16) again, and a DropPickBlock(void **slot, int layer) forceinline helper for the four slots is 172 (this arrives in EAX); esc394 121 -> 16: the fourth block is `layer2 + 1` (the game builds it from the spilled +2 sum: mov edx,[ebp-4]; shl; [edx+eax+0x10]), which also fixed the +2/+10 spill order; the layout point is LayoutPointOff (shl eax,2; [eax+abs]); left: LayoutBase's result takes EBX (coalesced with the zero register: case 0/default reuse it, lea eax,[ebx+edx]) where the game has its own EAX with `xor eax,eax`; esc396 tried (all keep the EBX coalescing): `int base = LayoutBase(..)` local (18), `int base = 0; switch {case 1/2}` init form, `int pos = m_pos` read first (16), `m_pos + LayoutBase()` operand order, int stores for the float zeros; earlier tried: spilled locals declared top/first-use, swapped declaration order, own forced-inline FreeBlock copy)
// f38e (16, nothing moved; 7 variants, build/agent_f38e/df6e0a.py): the residue is LayoutBase's `base = 0` taking
// the entry zero register (EBX) where the game makes a fresh `xor eax,eax`: the same zero-register reach as
// FeFindRowSource 0xE4E10 (there ours keeps EBX busy where the game frees it). Slot pointer locals in every block
// 259, in the 0x208 block 55, in the 0x20C block 71, a `layer1` local 149, a `void **slots` view of the four
// pointers 16, an int null store 16, mode cleared after the free 68.
// Hands the picker's sprite blocks back to their heap layers (m_layer .. +3, +10) and parks it at
// the current layout point.
void CB3SatNavComponent::Func_DF6E0()
{
    int layer = m_layer;
    int layer2 = layer + 2;
    int layer10 = layer + 10;
    if (Raw<void *>(0x204)) {
        g_feFade.m_texDict.m_layers[layer].mode = 0;
        FreeBlock(Raw<void *>(0x204), layer);
        Raw<void *>(0x204) = 0;
    }
    if (Raw<void *>(0x208)) {
        g_feFade.m_texDict.m_layers[layer + 1].mode = 0;
        FreeBlock(Raw<void *>(0x208), layer + 1);
        Raw<void *>(0x208) = 0;
    }
    if (Raw<void *>(0x20C)) {
        g_feFade.m_texDict.m_layers[layer2].mode = 0;
        FreeBlock(Raw<void *>(0x20C), layer2);
        Raw<void *>(0x20C) = 0;
    }
    if (Raw<void *>(0x210)) {
        g_feFade.m_texDict.m_layers[layer2 + 1].mode = 0;
        FreeBlock(Raw<void *>(0x210), layer2 + 1);
        Raw<void *>(0x210) = 0;
    }
    if (Raw<void *>(0x218)) {
        FreeBlock(Raw<void *>(0x218), layer10);
        Raw<void *>(0x218) = 0;
    }
    Raw<CVec2>(0x28) = LayoutPointOff(m_region, m_pos);
    Raw<char>(0x8E4) = 2;
    Raw<float>(0x704) = 0.0f;
    Raw<float>(0x9B0) = 0.0f;
}
#define g_feTexture464514 IN_OBJECT(g_carSlots, 0x4fc, struct CTexture **)  // 0x00464514 (g_carSlots+0x4FC; placeholder name)
#define g_feTexture464504 IN_OBJECT(g_carSlots, 0x4ec, struct CTexture **)  // 0x00464504 (g_carSlots+0x4EC; placeholder name)

// The profile's status byte of an event (3 = none for the -1 id).
static __forceinline int EventStatusOf(const signed char *profile, int id)
{
    if (id == -1)
        return 3;
    return profile[0x386 + id];
}

// IsEventLocked (camera/tracktables.h) with the -1 test unsigned: the game tests the id a second time in EventStatusOf,
// and two equal signed tests fold into one.
static __forceinline bool SatNavEventLocked(int id)
{
    if (id == 0xFFFFFFFF)
        return false;
    return g_calculatedData.m_eventUnlocked[id] == 0;
}

// esc682 (esc568 wrapper; stubloop on WStrFormat 0x1B2FF0's EBX named Func_DF960, which holds CVec2 locals):
// its FormatInt 0x589E0 call goes through an inline candidate.
static __forceinline void SatNavCountText(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(value, dst, fmt);
}

// FUNCTION: 0x000df960 ?Func_DF960@CB3SatNavComponent@@QAEXXZ (m9w 6 -> MATCH: the count text's address in equal arms on its format string (the string pushed first, then the address, as in the game). i4w 8 -> 6:the reverse flag through a named pointer. i1w 114 -> 8: m_layer read at every sum, l13 after
// the root load; the kind test in the if itself, no pointer; the lock test unsigned (SatNavEventLocked), so the second -1
// test stays; `zero` in a block that ends before the last slide and q one sum (q's temporaries take zero's slot, 36 -> 28);
// the badge texture escaped in the driver (28 -> 8). Left: the SIB order of the two g_pickReverse byte loads and one
// push / lea pair at the FormatInt call (25 forms of each: same). Older: h11w 301 -> 114: the kind test as `if (mode == 0x2F && ev) .. else if (mode != 0x2F && ev) .. else ..` (301 -> 182; the gotos hid it), both layout points through LayoutPointOff, i before p in the loop, the icon as a named pointer; left: the layer register in the prologue, the second `cmp esi,-1`, the 0x2F compare in memory; older: w51h, 306 unchanged: the prologue's layer register (game: layer stays in ECX, l10 is a last `lea eax,[ecx+0xa]`; ours `add eax,0xa` in place) is the same code with l10 as a named local or written `layer + 10` at the Alloc (306 both); w19d 330 -> 310: the final slide-in vector is `q = CVec2(q.x + w, q.y)` assigned back into q (the game builds the sum in a temporary and copies it into q's slot, as 0xE0250) instead of a new `CVec2 v`; left: the game's q shares the zero pivot's slot ebp-0x40 (ours -0x30: a block scope for `zero` moved the zero to -0x38 and scored 328, so the sharing is not plain scoping), the game's SetImage uv0 sits below uv1 (-0x38/-0x30; ours reversed: a function-scope uv0 shared by both arms 342), the kind/event registers, the game's second `cmp esi,-1` (an `IsLocked`-style forceinline helper in front of EventStatusOf: same 330); earlier: convention (this=EAX, caller-pop), prologue, title/caption section, jump table and every callee set-up match; differs in frame 0x3C vs 0x44 (the game keeps the zero pivot at ebp-0x40, ours ebp-0x38), kind/event registers (game: kind=EDX, event=EAX; ours swapped), the game keeps a second `cmp esi,-1` before the status read that ours folds, and the textBank string-load register names; tried: nested if for the unlocked test, EventStatusOf forceinline helper, ev/kind declaration order, GetLayoutPoint inline copies, slot-2 pointer view)
// Builds both slide slots of the picker for the current layout row: the caption and the
// event-kind / count text sprites of the first slot, the number sprites and icon of the second.
void CB3SatNavComponent::Func_DF960()
{
    int l10 = m_layer + 10;
    int l11 = m_layer + 11;
    int l12 = m_layer + 12;
    int root = g_feFade.m_texDict.m_textureId;
    int l13 = m_layer + 13;
    char *base2 = (char *)this + 0x80;
    {
    CVec2 zero(0.0f, 0.0f);         // (its block ends before the last slide: `q` takes over its slot)
    signed char *profile = (signed char *)g_profile;
    Raw<bool>(0x8E9) = false;
    Raw<CFeSpriteDef *>(0x40) = g_feFade.m_texDict.Alloc(root, l10);
    Raw<CFeSpriteDef *>(0x44) = g_feFade.m_texDict.Alloc(root, l13);
    Raw<CFeSpriteDef *>(0x48) = g_feFade.m_texDict.Alloc(root, l13);
    char *reverse = &Raw<char>(0x4C);           // i4w: the pointer first (SIB order of the table load)
    *reverse = g_pickReverse[LayoutBase(m_region) + m_pos];
    SfxPlayInline(g_sfx.m_channelB, 0xBCDF4D7A44AC0000ui64, 0.16f, 1.0f, false, 0.0f);
    Raw<CFeSpriteDef *>(0x44)->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_feFade.m_white, g_textBank->strings[g_pickTitleText[LayoutBase(m_region) + m_pos]], (PFN_FeSpriteDraw)Draw2DTextB);
    if (g_pickKindMode[g_pickKindIdx[m_pos + LayoutBase(m_region)]] == 0x2F && Raw<int>(0x1C0 + m_pos * 4)) {
        int i = 0;
        if (Raw<int>(0x78C + m_pos * 4) > 0) {
            int *p = &Raw<int>(0x304 + m_pos * 0x30);
            do {
                int id = *p;
                if (!SatNavEventLocked(id) && EventStatusOf(profile, id) <= 0) {
                    int type = GetEventType(id);
                    CgsID first = EventFirstId(id);
                    if (IsSpecialEvent(first)) {
                        Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x26A0 / 4];
                    } else {
                        switch (type) {
                        case 1:
                            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x3C4 / 4];
                            break;
                        case 6:
                            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x3BC / 4];
                            break;
                        case 7:
                            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x2698 / 4];
                            break;
                        case 8:
                            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x3C8 / 4];
                            break;
                        case 9:
                            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x3CC / 4];
                            break;
                        case 2:
                            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x3C0 / 4];
                            break;
                        }
                    }
                }
                i++;
                p++;
            } while (i < Raw<int>(0x78C + m_pos * 4));
        }
    } else if (Raw<int>(0x1C0 + m_pos * 4)) {
        Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x2C88 / 4];
    } else {
        int *value = &Raw<int>(0x71C + m_pos * 4);
        if (*value == 1) {
            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x460 / 4];
        } else if (Raw<int>(0x2A4 + m_pos * 4) == 4) {
            Raw<const unsigned short *>(0x8EC) = g_textBank->strings[0x3B8 / 4];
        } else {
            Raw<bool>(0x8E9) = true;
            // m9w: the equal arms change nothing at run time; they count one use of fmt more, and its push then stands
            // behind the address of the buffer, as in the game (6 -> 0; without them, or on the string itself, 6 / 28).
            const UTF16 *fmt = g_textBank->strings[0x3B4 / 4];
            UTF16 *dst = fmt ? (UTF16 *)((char *)this + 0x930) : (UTF16 *)((char *)this + 0x930);
            SatNavCountText(value, dst, fmt);
        }
    }
    {
        const unsigned short *text = Raw<bool>(0x8E9) ? (const unsigned short *)((char *)this + 0x930)
                                                      : Raw<const unsigned short *>(0x8EC);
        CPickSlot *slot0 = &Raw<CPickSlot>(0x40);
        ((CFeSpriteDef **)slot0)[2]->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_feFade.m_white, text, (PFN_FeSpriteDraw)Draw2DTextB);
        CVec2 p = LayoutPointOff(m_region, m_pos);
        FeSlotSlideTo(slot0, &p, 0.0f);
    }
    CFeSprite *icon;
    CFeSpriteDef **slot2 = (CFeSpriteDef **)base2;      // the second slot: sprites at +0, +4, +8, +0xC
    slot2[1] = g_feFade.m_texDict.Alloc(root, l11);
    slot2[0] = g_feFade.m_texDict.Alloc(root, l12);
    base2[0x22] = g_pickReverse[m_pos + LayoutBase(m_region)];
    if (Raw<int>(0x86C + m_pos * 4) == 0) {
        slot2[2] = g_feFade.m_texDict.Alloc(root, l13);
        slot2[3] = g_feFade.m_texDict.Alloc(root, l13);
        char buf[4];
        sprintf(buf, "%d/", Raw<int>(0x7FC + m_pos * 4));
        Utf8ToUnicodeChecked(buf, (UTF16 *)(base2 + 0x10), 4);
        CFeSpriteDef *num = slot2[2];
        num->SetupFontText(30.0f, g_graphicsManager.m_font, &zero, &zero, &g_feFade.m_white, (UTF16 *)(base2 + 0x10), (PFN_FeSpriteDraw)g_hudFontTextDraw);
        *(CVec2 *)&num->textScale = CVec2(0.8f / num->size.x, 0.8f / num->size.y);
        sprintf(buf, "%d", Raw<int>(0x71C + m_pos * 4));
        Utf8ToUnicodeChecked(buf, (UTF16 *)(base2 + 0x18), 4);
        CFeSpriteDef *den = slot2[3];
        den->SetupFontText(17.0f, g_graphicsManager.m_font, &zero, &zero, &g_feFade.m_white, (UTF16 *)(base2 + 0x18), (PFN_FeSpriteDraw)g_hudFontTextDraw);
        *(CVec2 *)&den->textScale = CVec2(0.8f / den->size.x, 0.8f / den->size.y);
        icon = (CFeSprite *)slot2[0];
        CVec2 uv1(1.0f, 1.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 size(28.0f, 28.0f);
        icon->SetImage(&zero, &zero, &size, &g_feFade.m_white, g_feTexture464504, &uv0, &uv1, 0);
    } else {
        icon = (CFeSprite *)slot2[0];
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(47.0f, 23.5f);
        icon->SetImage(&zero, &zero, &size, &g_feFade.m_white, g_feTexture464514, &uv0, &uv1, 0);
    }
    }
    float w = Raw<CFeSpriteDef *>(0x40)->size.x / Raw<CFeSpriteDef *>(0x228)->size.x;
    CVec2 q = LayoutPointOff(m_region, m_pos) + CVec2(w, 0.0f);
    FeSlotSlideFrom(&q, (CPickSlot *)base2, 0.0f, false);
}

// esc44: Func_DF960 is called through a wrapper holding no aligned object (the caller below
// holds CVec2 locals, which would move the callee's `this` to the stack).
static __forceinline void BuildSlotsWrapped(CB3SatNavComponent *picker)
{
    picker->Func_DF960();
}

// FUNCTION: 0x000e0080 ?Func_E0080@CB3SatNavComponent@@QAEXM@Z (h15w MATCH 84 -> 0: GetLayoutPointAt has a third parameter it does not read, and the address the game stores before the calls is &m_isVehicle passed for it; the open questions below are answered by that. h1i 146 -> 84: the shifted points are `GetLayoutPointAt(..) + CVec2(width ratio, 0.0f)` temporaries passed by address. The reverse arm's `push ecx` + `add esp,8` is the stack alignment pad (ours has it too), not a second argument as read below; still open: the dead store of &m_isVehicle to [ebp-0x1c] before the first GetLayoutPointAt of each arm. Before h1i: the body shape follows (EBP frame, ClampF spill pattern, four calls of the plain GetLayoutPointAt 0x1587E0 (R6e, esc41)) but LTCG keeps the declared convention here (this EAX copied to ESI, dt on the stack, ret 4) where the game has this=ESI direct, dt=XMM0, caller-pop, so every register/offset after the entry differs; tried: dt + timer, ternary clamp, CVec2 instead of CVec4 caller frame, slot declaration order. esc198 178 -> 156: the convention is the game's now (this=ESI, dt=XMM0, caller-pop) with `float t = dt; t += Raw(0x708);`: with `dt + timer` or `timer += dt` LTCG makes dt the memory operand of the addss, so dt stays on the stack (R2); left: frame 0x18 vs 0x20, the game stores `&m_isVehicle` (lea [esi+0x8e6]) into the high half of the first GetLayoutPointAt result slot and pushes it again in the reverse arm (an unexplained extra argument or dead copy), shifting the later slots; tried: timer += dt, dt += timer, hi-bound local (all 178); esc403 reading (no edit): in the reverse arm the game pushes 0 (FeSlotSlideFrom's flag), then `lea ecx,[esi+0x8e6]; push ecx`, then the index, calls GetLayoutPointAt and pops BOTH with `add esp,8`, so &m_isVehicle is a second stack argument of that 0x1587E0 call (the callee reads only [esp+4]; esc384: an unread arg LTCG keeps = a by-value aggregate or a different declaration of the callee at this site), and in the first arm the same value lands in the result slot's high half instead of a push: lead = a GetLayoutPointAt overload/wrapper with an extra unread argument used only by this function; esc404 reading (no edit): in BOTH arms the first GetLayoutPointAt call is preceded by a store of &m_isVehicle into [ebp-0x1c] = the high half (y) of that call's own result slot [ebp-0x20] (a dead store the callee overwrites; the slot escapes to the callee), and the reverse arm additionally pushes it as a second cdecl argument popped with the index (add esp,8); the later GetLayoutPointAt calls in each arm have neither, so it belongs to the `&GetLayoutPointAt(..)` temporaries passed to FeSlotSlideTo/From, not to the callee: look for a temporary whose initialiser writes a pointer into its second dword before the call (e.g. a CVec2-sized struct temp built from `{x, &m_isVehicle}`-like code, or a by-reference default argument))
// Advances the picker's reveal timer (+0x708, clamped to 0..1.2): below 0.4 it only runs the
// early phase (E09F0); after that both slide slots follow the current layout point, the first
// one towards it and the second one away from it, by u = (t - 0.4) * 1.25.
void CB3SatNavComponent::Func_E0080(float dt)
{
    float t = dt;
    t += Raw<float>(0x708);
    Raw<float>(0x708) = t;
    float &timer = Raw<float>(0x708);
    timer = ClampF(t, 0.0f, krPickTotalTime);
    if (0.4f > timer) {
        Func_E09F0();
        return;
    }
    float u = (timer - 0.4f) * krInvPickSlide;
    CPickSlot *b = &Raw<CPickSlot>(0x80);
    CPickSlot *a = &Raw<CPickSlot>(0x40);
    if (!a->spr0)
        BuildSlotsWrapped(this);
    if (!a->reverse) {
        FeSlotSlideTo(a, &GetLayoutPointAt(m_region, m_pos, m_isVehicle), u);
        FeSlotSlideFrom(&(GetLayoutPointAt(m_region, m_pos, m_isVehicle)
                          + CVec2(a->spr0->size.x / Raw<CFeSpriteDef *>(0x228)->size.x, 0.0f)), b, u, 0);
    } else {
        FeSlotSlideFrom(&GetLayoutPointAt(m_region, m_pos, m_isVehicle), b, u, 0);
        FeSlotSlideTo(a, &(GetLayoutPointAt(m_region, m_pos, m_isVehicle)
                           - CVec2(b->spr1->size.x / Raw<CFeSpriteDef *>(0x228)->size.x, 0.0f)), u);
    }
}


// esc236 R11 forwarders (esc195 form): E0250 is W (its CVec2 locals) and E1F10 holds a CVec2 too; a direct call
// from such a body moves the callee's EBX `this` to the stack (E0740: game this=EBX direct).
static __forceinline void PickE0740(CB3SatNavComponent *w)
{
    w->Func_E0740();
}

// FUNCTION: 0x000e0250 ?Func_E0250@CB3SatNavComponent@@QAEXM@Z (MATCH since m22w, 11 -> 0: a dead copy of ClampF * kPickScale and EventFirstId in front, see the body; history: m9w 11 unchanged, 14 forms: a multiply by one, equal arms on the clamp result, kPickScale or its address, volatile kPickScale, a BLOCK_BORDER all the same. h1i 30 -> 11: both blocks compute u in one expression and the second adds a named CVec2 shift to q. Left: the first block's `u * kPickScale` loads kPickScale first (the game u); 24 forms give 11 or 17. Before h1i: 30; w2b permuter: the second block's tail duplicated in an always-true `if (a) {T} else {T}` (a is &this->m_40) scores 11, NOT kept (not plausible source; the block layout it changes is the lead); left: the first block's `u * kPickScale` loads the constant first (game `movss xmm0,[u]` hoisted above the EventFirstId `test ecx,ecx`), kPickScale * u / ClampF()*k / split declarations all 11; esc236 101 -> 36: convention and frame are the game's now (this on the stack -> EBX, dt XMM0, ret 4, E0740 called with EBX direct): E0740 through the PickE0740 forwarder (R11 wrapper), E1F10's call through PickE0250, CONV_STACK_THIS, the slid value in a new local `e` (reassigning dt kept dt on the stack), `b` declared after the first block, `q = CVec2(q.x + w, q.y)` (the game's temporary copied back into q's slot), FeSlotSlideFrom __stdcall; left: two loads in the other operand order (`u * kPickScale`: game loads u first; `q.x + w`: game loads q.x into a new register); `*(MATCH_VOLATILE float *)&q.x + w` gives 17 but no MATCH (not kept); tried for u: `kPickScale * u`, `u *= k`, `ClampF() * k`, a reference, a volatile read (43); earlier esc198: CVec2 locals in helpers, driver helper drops)
// f40b (30, no change; docs/research/batches/f40b.md): two basins only. 30: `w + q.x`, a `qx` local, the product in
// a second local `c`/`u` (block 1 or both), a PickReveal(e) forceinline for both blocks, a named `s0` sprite
// pointer, `CVec2 r(..); q = r`, kPickScale as an extern (escaped or not), start/timer declaration order. 36: w
// written inline in the CVec2(..), a ShiftX(const CVec2 &, float / const float &) forceinline. Worse: `q.x = q.x + w`
// 54, the track point kept as a pointer 67, w computed before q 103.
// Advances the picker's reveal timer; before g_fePickStart only the early phase (E09F0) runs,
// afterwards the two slide slots are moved to the current event's track point (the second one
// beside the first slot's sprite), by u = clamp(t - start, 0, 0.8) * 1.25.
void CB3SatNavComponent::Func_E0250(float dt)
{
    CONV_STACK_THIS();
    // m22w: never runs. VC numbers the operands of an inlined expression at its first expansion: with this one in front,
    // the first `u * kPickScale` below loads u first, as the second one does (11 -> 0). Both inlines are needed.
    if (0)
        dt = ClampF(dt, 0.0f, 0.8f) * krInvPickSlide + (float)EventFirstId(Raw<int>(0x300));
    float start = krPickStartTime;
    float timer = dt;
    timer += Raw<float>(0x708);
    Raw<float>(0x708) = timer;
    if (start > timer) {
        Func_E09F0();
        return;
    }
    CPickSlot *a = &Raw<CPickSlot>(0x40);
    float e = timer - start;
    if (!a->spr0)
        PickE0740(this);
    if (a->spr0) {
        float u = ClampF(e, 0.0f, 0.8f) * krInvPickSlide;
        CVec2 p = *GetTrackPoint(GetEventTrack(EventFirstId(Raw<int>(0x300))));
        FeSlotSlideTo(a, &p, u);
    }
    CPickSlot *b = &Raw<CPickSlot>(0x80);
    if (b->spr1) {
        float u = ClampF(e, 0.0f, 0.8f) * krInvPickSlide;
        CVec2 q = *GetTrackPoint(GetEventTrack(EventFirstId(Raw<int>(0x300))));
        CVec2 shift(a->spr0->size.x / Raw<CFeSpriteDef *>(0x228)->size.x, 0.0f);
        q = q + shift;
        FeSlotSlideFrom(&q, b, u, 1);
    }
}


// One sprite's alpha fades by k, down to 0 (the colour block is copied through a local).
static __forceinline void FeFadeSpriteAlpha(CFeSpriteDef *spr, float k)
{
    if (spr) {
        CVec4 c = spr->colour;
        c.w = MaxF(c.w - k, 0.0f);
        spr->colour = c;
    }
}

// FUNCTION: 0x000e0440 ?Func_E0440@CB3SatNavComponent@@QAEXH@Z
// Fades out the picker's slot sprites: four slots of three sprites (+0x40, stride 0x10), then
// the extra slot at +0x80 (sprites 1, 2, 3, 0); arg is the frame time (a float, on the stack).
void CB3SatNavComponent::Func_E0440(int arg)
{
    float k = krInvPickFadeTime * *(float *)&arg;
    CFeSpriteDef **s = &Raw<CFeSpriteDef *>(0x48);
    int n = 4;
    do {
        FeFadeSpriteAlpha(s[-2], k);
        FeFadeSpriteAlpha(s[-1], k);
        FeFadeSpriteAlpha(s[0], k);
        s += 4;
    } while (--n);
    FeFadeSpriteAlpha(Raw<CFeSpriteDef *>(0x84), k);
    FeFadeSpriteAlpha(Raw<CFeSpriteDef *>(0x88), k);
    FeFadeSpriteAlpha(Raw<CFeSpriteDef *>(0x8C), k);
    FeFadeSpriteAlpha(Raw<CFeSpriteDef *>(0x80), k);
}

// FUNCTION: 0x000e0740 ?Func_E0740@CB3SatNavComponent@@QAEXXZ (MATCH since k2x, 2 -> 0: the profile pointer is set once before `sel` and read again after the call, which makes it the index register of `[sel + profile + disp]`; history: i8w 21 -> 2, in the whole-program link 51 -> 32: the selection read into a second local in front of FindEventVehicle; left here: the base / index order of the two profile loads. The index written out again at its uses after the call scores 0 in the harness but 116 in the link, where it is loaded again: not kept; earlier: h8w 27 -> 21: the driver has the real EventKindText. 71 forms of the status / locked chains: none removes the jump past the second compare; h1i 107 -> 27: the badge's uv / size points in their own block (frame 0x30), the reward id tested as one __int64, the lock test's entry compared unsigned (two compares as in the game), `zero` declared after the texture id, g_feTexture464514 escaped in the driver. Left: ours jumps from the status branch's -1 arm past the second compare with its own `xor cl,cl` (every later branch target is 2 off), the SIB order of the two profile reads, one `shl ecx,4`; tried: status and lock as inline helpers with int / unsigned / reference parameters, ternaries, `entry < 0`, `~entry == 0`. Before h1i: esc585 255 -> 173: the shared EventFirstId
// written out in the body as `id = g_events[..]; first = id < kNumEventGroups ? g_eventGroups[id][0] : id;` (the
// header helper stays: changing it lost 0xE27E0, esc584); the ternary straight into GetEventTrack(..) 295, the
// two lines above the root load 192; esc377 272 -> 255: status and locked as
// two separate `entry == -1` / isVehicle if-chains (the game tests `cmp esi,-1` twice), not one merged chain;
// esc236 300 -> 281: this=EBX direct now (E0250 calls it through the PickE0740 forwarder; the driver's own CallE0740 site is gone, the game has one caller); left: homes/frame (ours 0x38 vs 0x30) and the prologue's lea/spill schedule; before: the game has this=EBX direct (never saved), root=ESI, slot=EDI; ours this=EAX copied to EDI, slot=EBX, three saves, frame 0x3c vs 0x30; control flow and callees follow the disassembly; tried: slot-twice stand-in for FeSlotSlideTo (slot lands in ESI not EDI), extra live local in that stand-in (this went to the stack), a direct ALIGN_PROVIDER caller helper)
// Builds the picker's first slot for the current event (cue, track point, event-kind caption), and
// for a locked-in career event with a reward vehicle the second slot's badge sprite.
void CB3SatNavComponent::Func_E0740()
{
    int layer = m_layer;
    int l10 = layer + 10;
    int l13 = layer + 13;
    int l11 = layer + 11;
    int l12 = layer + 12;
    int root = g_feFade.m_texDict.m_textureId;
    CVec2 zero(0.0f, 0.0f);
    CgsID id = g_events[Raw<int>(0x300)];   // esc585: EventFirstId written out as a ternary (255 -> 173)
    CgsID first = id < kNumEventGroups ? g_eventGroups[id][0] : id;
    SfxPlayInline(g_sfx.m_channelB, 0xBCDF4D7A44AC0000ui64, 0.16f, 1.0f, false, 0.0f);
    CPickSlot *slot = &Raw<CPickSlot>(0x40);
    slot->spr0 = g_feFade.m_texDict.Alloc(root, l10);
    slot->spr1 = g_feFade.m_texDict.Alloc(root, l13);
    slot->reverse = false;
    int trackIdx = FindTrackIndex(GetEventTrack(first));
    CVec2 &s_pos = TrackPointSlot();        // b4x: GetTrackPoint's own static (0x7547F0), not a second one
    s_pos.x = g_trackPoints[trackIdx].x;
    s_pos.y = g_trackPoints[trackIdx].y;
    CVec2 p = s_pos;
    int entry = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
    slot->spr1->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_feFade.m_white, g_textBank->strings[EventKindText(entry)], (PFN_FeSpriteDraw)Draw2DTextB);
    FeSlotSlideTo(slot, &p, 0.0f);
    entry = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
    // i8w: a second read of the selection, in front of the call, used by the later tests: the second -1 test stays (21 -> 2).
    // Read after the call instead it scores 0 here, but the whole-program link then loads it again (116 there).
    // k2x: `profile` gets its first value before `sel` does and is read again after the call: the variable defined later
    // is the base register of `profile[0x386 + sel]`, the earlier one the index (2 -> 0).
    signed char *profile = (signed char *)g_profile;
    int sel = Raw<int>((g_widgetMgr.m_w0070.m_sel + 11) << 4);
    CVehicle *veh = FindEventVehicle(entry);
    profile = (signed char *)g_profile;
    bool isVehicle = g_widgetMgr.m_w0070.m_isVehicle;
    int status;
    if (entry == -1)
        status = 3;
    else if (!isVehicle)
        status = profile[0x386 + sel];
    else
        status = profile[0x3CF + sel];
    bool locked;
    if ((unsigned)sel == 0xFFFFFFFF)    // h1i: compared unsigned here, signed above (107 -> 58 with the block below)
        locked = false;
    else if (!isVehicle)
        locked = g_calculatedData.m_eventUnlocked[entry] == 0;
    else
        locked = g_calculatedData.m_crashUnlocked[entry] == 0;
    if (isVehicle || !veh || locked)
        return;
    char *v = (char *)veh;
    if (!((*(__int64 *)(v + 0x10) != 0 && status != 3) || (*(int *)(v + 0x30) == 2 && status <= 0)))
        return;
    Raw<CFeSpriteDef *>(0x84) = g_feFade.m_texDict.Alloc(root, l11);
    CFeSpriteDef *badge = g_feFade.m_texDict.Alloc(root, l12);
    Raw<CFeSpriteDef *>(0x80) = badge;
    Raw<bool>(0xA2) = false;
    {
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(47.0f, 23.5f);
        ((CFeSprite *)badge)->SetImage(&zero, &zero, &size, &g_feFade.m_white, g_feTexture464514,
                                       &uv0, &uv1, 0);
    }
}

// FeFree (see FreeBlock below) expanded for the sprite-block slots of Func_E09F0.
static __forceinline void FreeSlotBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000e09f0
// Hands the picker's slot sprite blocks (+0x40..+0x7C and +0x80..+0x88) back to their heap layers.
void CB3SatNavComponent::Func_E09F0()
{
    int layer = m_layer;
    int l10 = layer + 10;
    int l11 = layer + 11;
    int l12 = layer + 12;
    int l13 = layer + 13;
    char *slot = (char *)this + 0x48;
    for (int n = 4; n; n--, slot += 0x10) {
        void **p = (void **)slot;
        if (p[-2]) {
            FreeSlotBlock(p[-2], l10);
            p[-2] = 0;
        }
        if (p[-1]) {
            FreeSlotBlock(p[-1], l13);
            p[-1] = 0;
        }
        if (p[0]) {
            FreeSlotBlock(p[0], l13);
            p[0] = 0;
        }
    }
    if (Raw<void *>(0x88)) {
        FreeSlotBlock(Raw<void *>(0x88), l13);
        Raw<void *>(0x88) = 0;
    }
    if (Raw<void *>(0x8C)) {
        FreeSlotBlock(Raw<void *>(0x8C), l13);
        Raw<void *>(0x8C) = 0;
    }
    if (Raw<void *>(0x84)) {
        FreeSlotBlock(Raw<void *>(0x84), l11);
        Raw<void *>(0x84) = 0;
    }
    if (Raw<void *>(0x80)) {
        FreeSlotBlock(Raw<void *>(0x80), l12);
        Raw<void *>(0x80) = 0;
    }
}

// FUNCTION: 0x000e0ca0 ?Func_E0CA0@CB3SatNavComponent@@QAEXXZ
// MATCH since esc305 un-escaped the driver's never-address-taken globals. Older notes: (esc288 16 -> 8:the offset pair stored through a
// `CVec2 *off` view like the scale pair (the +0x20 store now lands before the second cvt); left: only the dead [ebp-0x10] copy
// of the second lookup's x, which the game stores right after +0x24 and ours after the g_fe4A1D64 store; tried (esc288): off view
// declared at the top (8), `= CVec2(nx, ny)` (30), off->y computed in place (111), g_fe4A1D64 after 9B4/9B8 (15), nx store
// before the second lookup (46), ny stored direct (14), named CVec2 lookup locals (16). esc253 68 -> 16 (ddc's nx/ny locals stored after both
// lookups, CVec2 assignment to Active()); left: the +0x20 store before the second cvt and the dead [ebp-0x10] spill's place
// (ddc 14, with D_ externs for the globals). Older: esc198 111 -> 68: the scale pair stored through a `CVec2 *` view (sc->x, sc->y) makes the game's reload of m_region/m_pos after the stores, and the box lookups read the members directly; left: XMM numbering (game s=XMM2 with the cvt in XMM0, ours s=XMM0) and the +0x20 store is scheduled before the third lookup; tried: offset pair through a second CVec2 view (131), sc[1] for the offset (134), ref-width local first (80), box local (111); earlier: region/pos copy locals, scale helper + named box locals)
// Scales the picker so that the current layout box is 416 units wide, puts the offset at the
// box origin and resets the scroll / flash state (hand-over from the loader).
void CB3SatNavComponent::Func_E0CA0()
{
    float s = krLayoutViewWidth / (float)g_layoutBoxes[LayoutBase(m_region) + m_pos].w;
    CVec2 *sc = &Raw<CVec2>(0x18);
    sc->x = s;
    sc->y = s;
    Raw<char>(0x8E7) = 0;
    float nx = 0.0f - GetLayoutBoxPos(m_region, m_pos).x * s;
    float ny = 0.0f - GetLayoutBoxPos(m_region, m_pos).y * s;
    CVec2 *off = &Raw<CVec2>(0x20);
    off->x = nx;
    off->y = ny;
    Raw<char>(0x8E4) = 5;
    Raw<float>(0x704) = 0.0f;
    g_fe4A1D64 = 0.0f;
    Raw<int>(0x9B4) = 0;
    Raw<int>(0x9B8) = 0;
    Func_DC3E0();
    CVec2 *act = (CVec2 *)Active();
    if (act)
        *act = CVec2((krPanelShownX - krPanelHiddenX) * 0.0f + krPanelHiddenX, 0.0f);
    if (!g_sfx.m_countBusy) {
        g_sfx.m_countBusy = 60;
        SfxPlayInline(g_sfx.m_channelB, 0x8ED9B9DFCF600000ui64, 0.0f, 1.0f, false, 0.0f);
    }
}

// esc198: the CVec2 temporary lives in a call-free inline helper. Written in E0E80's own body it made E0E80 W
// (R11/esc57), which moved GetCourseStatus's EBX profile param to the stack below RefreshStatus (0xD8400 69).
static __forceinline void PickStoreActive(CVec2 *act, float x)
{
    *act = CVec2(x, 0.0f);
}

// FUNCTION: 0x000e0e80
// Parks the picker in its idle state (m_8e4 = 6): frees the slot blocks (E09F0), resets the status
// and the active marker, plays the cue and hands every heap block of the picker back.
void CB3SatNavComponent::Func_E0E80()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();
    int layer = m_layer + 8;
    Func_DA0B0();
    Func_E09F0();
    RefreshStatus();
    CVec2 *act = (CVec2 *)Active();
    float zero = krBoxTotalTime;
    Raw<char>(0x8E7) = 0;
    Raw<char>(0x8E4) = 6;
    Raw<float>(0x704) = zero;
    if (act)
        PickStoreActive(act, (krPanelShownX - krPanelHiddenX) + krPanelHiddenX);
    SfxPlayInline(g_sfx.m_channelB, 0xE137FC2324D40000ui64, 0.24f, 1.0f, false, 0.0f);
    g_fe4A1D54 = false;
    if (g_fe4A1D50) {
        g_feFade.m_texDict.Free(layer, g_fe4A1D50);
        g_fe4A1D50 = 0;
    }
    if (g_fe4A1D58) {
        g_feFade.m_texDict.Free(layer, g_fe4A1D58);
        g_fe4A1D58 = 0;
    }
    if (Raw<void *>(0x1F0)) {
        FreeSlotBlock(Raw<void *>(0x1F0), layer);
        Raw<void *>(0x1F0) = 0;
    }
    if (Raw<void *>(0x1F4)) {
        FreeSlotBlock(Raw<void *>(0x1F4), layer);
        Raw<void *>(0x1F4) = 0;
    }
    if (Raw<void *>(0x1F8)) {
        FreeSlotBlock(Raw<void *>(0x1F8), layer);
        Raw<void *>(0x1F8) = 0;
    }
    if (Raw<void *>(0x1FC)) {
        FreeSlotBlock(Raw<void *>(0x1FC), layer);
        Raw<void *>(0x1FC) = 0;
    }
    if (Raw<void *>(0x200)) {
        FreeSlotBlock(Raw<void *>(0x200), layer);
        Raw<void *>(0x200) = 0;
    }
}

// FUNCTION: 0x000e1130 ?MovePrev@CB3SatNavComponent@@QAE_NXZ
// `on` lives for the whole block and `c` is declared in each branch: with both at the top the
// allocator gives c XMM0 and on XMM1, swapped against the game (esc11, XMM scope rule).
bool CB3SatNavComponent::MovePrev()
{
    if (m_isVehicle) {
        CVec4 on;
        on = kFullColour;
        if (m_sel == 0) {
            CVec4 c;
            c = on;
            if (Scroll() <= 1)
                c = kDimColour;
            if (ArrowUp())
                ArrowUp()->colour = c;
            if (ArrowDown())
                ArrowDown()->colour = on;
            int n = Scroll();
            if (n > 0) {
                n--;
                Scroll() = n;
                ScrollFocus() = ScrollTrail(n);
                Rebuild();
                return true;
            }
            return false;
        }
        CVec4 c;
        c = on;
        if (Scroll() <= 1)
            c = kDimColour;
        if (ArrowUp())
            ArrowUp()->colour = c;
        if (ArrowDown())
            ArrowDown()->colour = on;
        Scroll()--;
    }
    if (m_sel == 0)
        return false;
    m_sel--;
    return true;
}

// FUNCTION: 0x000e11f0
bool CB3SatNavComponent::MoveNext()
{
    if (m_isVehicle) {
        CVec4 c;
        c = kFullColour;
        int max = ScrollMax();
        if (m_sel == 5) {
            int last = max - 1;
            if (Scroll() + 1 >= last)
                c = kDimColour;
            if (ArrowUp())
                ArrowUp()->colour = kFullColour;
            if (ArrowDown())
                ArrowDown()->colour = c;
            int n = Scroll();
            if (n < last) {
                ScrollFocus() = m_entries[1].index;
                Scroll() = n + 1;
                Rebuild();
                return true;
            }
            return false;
        }
        if (Scroll() + 1 >= max - 1)
            c = kDimColour;
        if (ArrowUp())
            ArrowUp()->colour = kFullColour;
        if (ArrowDown())
            ArrowDown()->colour = c;
        Scroll()++;
    }
    if (m_sel + 1 >= Count())
        return false;
    m_sel++;
    return true;
}



// UpdateBars (this=EBX) reached through a wrapper with no aligned object (esc44): called directly
// from the 16-aligned Func_E12D0 it costs UpdateBars 0xDD740 its MATCH.
static __forceinline void CallUpdateBars(CB3SatNavComponent *w, float t)
{
    w->UpdateBars(t);
}

// esc693: the same cut for GetLayoutBoxEndAt 0x1588A0 (layout=ECX, index=EDX, result=EAX in the game): called
// directly from the aligned body the whole-program link left index on the stack.
static __forceinline CVec2 CallLayoutBoxEndAt(int layout, int index)
{
    return GetLayoutBoxEndAt(layout, index);
}

// The picker's box sprite (+0x214): spans boxPos..boxEnd in the given colour (w47a: the game expands this
// twice, once per colour arm of Func_E12D0, each with its own epilogue).
static __forceinline void SetBoxSprite(CFeSpriteDef *box, const CVec2 &boxPos, const CVec2 &boxEnd, const CVec4 &colour)
{
    CVec2 d = boxEnd - boxPos;
    box->pos = boxPos - d * 0.0f;
    CVec2 *size = &box->size;               // through a pointer: the size is stored before the colour is built (esc612)
    *size = d;
    box->colour = colour;
    box->draw = (PFN_FeSpriteDraw)Draw2DSprite;
}

// Places the two edge sprites of a corner: the upright at p.x, the bar at p.y, less a share `off` of the 12 x 6 margin.
static __forceinline void PlaceCorner(CFeSpritePair *pair, const CVec2 &p, float off)
{
    CFeSpriteDef **spr = (CFeSpriteDef **)pair;
    spr[0]->pos = CVec2(p.x - off * 12.0f, 0.0f);
    spr[1]->pos = CVec2(0.0f, p.y - off * 6.0f);
}

// FUNCTION: 0x000e12d0 ?Func_E12D0@CB3SatNavComponent@@QAEXM_N@Z (MATCH i3w 235 -> 0: `target`
// set in each of the last three arms, the two corners through PlaceCorner, the slide-in's start corner built twice, the zero
// colour as an unrolled loop, size and pos computed as values before both are stored, the order of the plain stores per arm.
// Older notes: i1w 368 -> 235: `grow` set before the two
// points in the first phase, `cur` before `barsT` in the second, the angle in its own local in both arms of the third,
// the parent sprite read again for each store; w47a 878 -> 368 (insns 454 game 456; skeleton diff 105 -> 70): (a) every phase test is written `t <= K` (the game's `comiss K,t; jb` falls into the false arm: the true arm of `K < t` is placed after it): the phase tree is a flat chain slide-out (t <= 5715FC) / slide-in (<= 57176C) / bars (<= 5717C4) / grow (<= 571798) / last, 878 -> 658, which also removed the Play merge (two calls now); (b) the 0x1E cue's id is 0xE137F7FCF1000000 (the game pushes E137F7FC first: the dwords were reversed in the old constant, a behaviour bug); (c) `CVec2 target;` is uninitialised and the slide-out arm assigns `target = start` (the game copies start into the target slot there; initialised from the globals the target aliased start: 656 -> 602); (d) `cur = boxEnd; down = 0; off = 0` written in each of the last three arms (the game duplicates them per arm, shares target / alpha / barsT at the join), 602 -> 606 but 414 -> 421 insns; (e) the box sprite (+0x214) is a TU-local forceinline SetBoxSprite(box, boxPos, boxEnd, colour) called once per colour arm (`if (bars) .. g_fe408150 else .. none`): the game has the box set-up twice, each with its own epilogue: 606 -> 368, frame 0x74 = game. Left: the slide-in arm's from.x / from.y loads (the game loads from.x first, then boxEnd, then k, then from.y; declaring `from` before `k` made it 374), xmm numbering (the game uses xmm6 for the third operand), the first arm's zero register (xorps xmm2 early). Older: w33a 884 -> 878 (channel read into a local before SfxPlayInline); callset: the game calls CSfxPlayer::Play 0x141010 TWICE (7 calls vs 8 here) - ours cross-jumps the two cue arms into one `mov eax,[channel]; call Play` because it loads EAX after the pushes, the game loads `mov eax,[0x4115dc]` BEFORE the pushes and keeps the busy-byte store between the last push and the call (so the arms share only a lone call); direct g_sfx.Play(g_sfx.m_channelB, ..) is identical (884); 456 game insns vs 405. Older: frame 0x54 vs the game's 0x74 and every instruction after the prologue shifts; the phase tree, sin calls, sprite stores and callee order follow the game; causes: the game keeps the start corner in XMM4/XMM5 and builds each CVec2 operator result through a stack temporary (about 0x20 more frame), and GetLayoutBoxEndAt (0x1588A0, ECX/EDX) gets its index on the stack in the harness (the same unsolved issue as camera_003 GetLayoutBoxEnd); tried: target copied from start vs constructed from the globals)
// Lays the picker out for animation time t (flag: the direction of the final grow): slides the
// corner at +0x28 away (t before the first phase), or the box corner / end towards the layout box in
// phases, places the two edge pairs and the list sprites, fades them and sets the box sprite (+0x214).
void CB3SatNavComponent::Func_E12D0(float t, bool flag)
{
    CVec2 start(krCursorEndX, krCursorEndY);
    CVec2 cur;
    CVec2 target;
    CVec2 boxPos = GetLayoutBoxPos(m_region, m_pos);
    CVec2 boxEnd = CallLayoutBoxEndAt(m_region, m_pos);
    float k, grow, off, alpha, down, barsT;
    bool bars = false;
    Flag8E8() = true;
    if (t <= krMoveInEnd) {
        k = krInvMoveInTime * t;
        grow = 0.0f;
        alpha = 1.0f - k;
        cur = Raw<CVec2>(0x28);
        target = start;
        down = alpha;
        off = 0.5f;
        barsT = 0.0f;
        if (Raw<signed char>(0x8E4) == 5 && !g_sfx.pad6A[0]) {
            g_sfx.pad6A[0] = 0x1E;
            int channel = g_sfx.m_channelB;
            SfxPlayInline(channel, 0xE137F7FCF1000000ui64, 0.3f, 1.0f, false, 0.0f);
        }
    } else {
        if (t <= krBoxGrowEnd) {
            k = (t - krMoveInEnd) * krInvBoxGrowTime;
            grow = 0.0f;                    // before the two points (i1w: 368 -> 333)
            // i3w: the slide's start corner is built twice; as a named local its two loads come in another order
            cur = (boxEnd - CVec2(krCursorStartX, krCursorStartY)) * k + CVec2(krCursorStartX, krCursorStartY);
            target = (boxPos - start) * k + start;
            alpha = 1.0f;
            down = 0.0f;
            off = 0.0f;
            barsT = 0.0f;
            if (!g_sfx.m_countBusy) {
                g_sfx.m_countBusy = 0x3C;
                int channel = g_sfx.m_channelB;
                SfxPlayInline(channel, 0x8ED9B9DFCF600000ui64, 0.0f, 1.0f, false, 0.0f);
            }
        } else {
            if (t <= krBoxHoldEnd) {
                k = (t - krBoxGrowEnd) * krInvBoxHoldTime;
                grow = 0.0f;
                cur = boxEnd;
                target = boxPos;            // i3w: in each of the three arms, not once after them
                down = 0.0f;
                off = 0.0f;
                alpha = 1.0f;
                barsT = 0.0f;
                bars = true;
            } else if (t <= krBoxShrinkEnd) {
                k = (t - krBoxHoldEnd) * krInvBoxShrinkTime;
                if (flag) {
                    float degrees = k * 90.0f;
                    grow = Sin(degrees * g_k3A1248);
                } else {
                    float degrees = k * 90.0f;
                    grow = 1.0f - Sin((degrees + 90.0f) * g_k3A1248);
                }
                cur = boxEnd;
                alpha = 1.0f - k;
                target = boxPos;
                barsT = 0.0f;
                down = 0.0f;
                off = 0.0f;
            } else {
                k = (t - krBoxShrinkEnd) * krInvBoxFadeTime;
                grow = 1.0f;
                cur = boxEnd;
                target = boxPos;
                down = 0.0f;
                alpha = 0.0f;
                off = 0.0f;
                barsT = k;
            }
        }
    }
    CVec2 grown = (Raw<CVec2>(0x18) - Raw<CVec2>(0x10)) * grow;
    CVec2 size = grown + Raw<CVec2>(0x10);
    CVec2 pos = Raw<CVec2>(0x20) * grow;
    Raw<CFeSpriteDef *>(0x228)->size = size;
    Raw<CFeSpriteDef *>(0x228)->pos = pos;
    PlaceCorner(&Raw<CFeSpritePair>(0x30), cur, off);
    PlaceCorner(&Raw<CFeSpritePair>(0x38), target, 1.0f);
    FeSetPairAlpha(&Raw<CFeSpritePair>(0x30), alpha);
    FeSetPairAlpha(&Raw<CFeSpritePair>(0x38), alpha);
    Func_DA910(down);
    Func_E1CA0(k);
    if (CVec2 *line = Raw<CVec2 *>(0x24C)) {
        *line = CVec2(krPanelHiddenX + (krPanelShownX - krPanelHiddenX) * grow, 0.0f);
    }
    CallUpdateBars(this, barsT);
    CFeSpriteDef *box = Raw<CFeSpriteDef *>(0x214);
    if (bars) {
        SetBoxSprite(box, boxPos, boxEnd, kCursorColour);
    } else {
        CVec4 none;
        for (int i = 0; i < 4; i++)         // unrolled by VC (i3w)
            (&none.x)[i] = 0.0f;
        SetBoxSprite(box, boxPos, boxEnd, none);
    }
}

// FUNCTION: 0x000e1af0 ?Func_E1AF0@CB3SatNavComponent@@QAEXM@Z
// esc107: each arm copies the layout point into float x/y (the game's XMM0/XMM1 loads at the end of each arm),
// then one CVec2(x, y) temporary feeds operator-.
// Blends the box corner at +0x28 towards the layout point of the current entry by t and puts the
// two edge sprites (+0x30, +0x34) on the blended x / y, then updates the rest (DA910).
void CB3SatNavComponent::Func_E1AF0(float t)
{
    float x, y;
    if (m_isVehicle) {
        CVec2 p = LayoutPointOff(m_region, m_pos);
        x = p.x;
        y = p.y;
    } else {
        CVec2 p = LayoutPointOff(m_region, m_pos);
        x = p.x;
        y = p.y;
    }
    CVec2 r = Raw<CVec2>(0x28) + (CVec2(x, y) - Raw<CVec2>(0x28)) * t;
    Raw<CFeSpriteDef *>(0x30)->pos = CVec2(r.x - 6.0f, 0.0f);
    Raw<CFeSpriteDef *>(0x34)->pos = CVec2(0.0f, r.y - 3.0f);
    Func_DA910(t);
}

// FUNCTION: 0x000e1ca0 ?Func_E1CA0@CB3SatNavComponent@@QAEXM@Z
// (f33a 12 -> MATCH: the list count is stored in each arm through `this` (`m_count = pl->count`), not from a shared `n` local after the join: the game's two stores are tail-merged behind the m_isVehicle load, so the count lives in EDX across it; store order / bool local / count through `list` all stayed 12; f32a 20 -> 12: the driver's SUiPanel::Init stand-in roles; history: esc599: 360 and pi/180 multiplies split so the game's 360-first order comes out (datacheck; score 20 either way); esc544 50 -> 20: the game's first m_28c store (dead in C) is kept by writing the two statements through two access paths: `*blinkT = field + dt` through a pointer local, `field -= (int)*blinkT` through the raw field (the reverse order drops it again, 62); scale declared before origin in both Init arms (slots = game); left: count ESI/list EDI (ours swapped), n in EDX stored after the float stores (ours EAX, stored before); declaration order of list/count and m_count store order: no change; esc412 164 -> 50: `colour.x = colour.y = colour.z = 1.0f` (the game stores z, y, x), one Init call per arm with block-scoped origin/scale zero pairs (the game writes the four zeros in each arm and tail-merges the call: frame 0x34 now = game, 96), the vehicle arm through an SPickList5 pointer and `list` assigned in each arm (lea edi per arm), PickRegionBase + a byte offset `(base + id) * sizeof(SPickList2)` (shl eax,3; [eax+abs]), m_id read into a local before the m_290 test (the game loads it there), and the stores after the join through `this` (mov [ebx+0x2a0]) (50); left: the game keeps the first m_28c store (`+= dt` stored before the frac; ours drops it as dead: += / -= and a `p` local both tried), count in ESI and list in EDI (ours the reverse), n in EDX; tried esc412: colour/scale/origin in an inner scope (no frame change), an `if (m_290) {}` body instead of the early return (worse), colour built in per-arm block locals (worse); earlier: blink temp + colour copy, tint = colour (movaps), panel reloaded vs local, zero-pair declaration order; best score 50)
// Blinks the panel's colour (state 2) and points the panel at the list of the current entry.
void CB3SatNavComponent::Func_E1CA0(float dt)
{
    CONV_STACK_THIS();
    CVec4 colour;
    int count;
    if (m_8e4 == 2) {
        float *blinkT = (float *)((char *)this + 0x28C);
        *blinkT = *(float *)((char *)this + 0x28C) + dt;
        *(float *)((char *)this + 0x28C) -= (float)(int)*blinkT;
        // esc599: separate statements, or VC reassociates the 360 literal behind pi/180 (the game multiplies
        // by 0x3B1C1C 360 first, as SwapRows 0xE8420 does)
        float ph = *(float *)((char *)this + 0x28C);
        ph = ph * 360.0f;
        ph = ph * g_k3A1248;
        float s = Sin(ph);
        float a = s * 0.25f + 0.75f;
        CVec4 blink;
        blink.x = 1.0f;
        blink.y = 1.0f;
        blink.z = 1.0f;
        blink.w = a;
        colour = blink;
        count = *(int *)((char *)&g_carSlots + 0x5C0);
    } else {
        colour.x = colour.y = colour.z = 1.0f;
        if (m_8e4 == 3) {
            colour.w = 1.0f;
            count = *(int *)((char *)&g_carSlots + 0x5BC);
        } else {
            colour.w = dt;
            count = *(int *)((char *)&g_carSlots + 0x5C0);
        }
    }
    (*(SUiPanel **)((char *)this + 0x22C))->m_color = colour;
    CVec4 tint;
    tint = colour;
    int id = m_id;
    if (!*(bool *)((char *)this + 0x290))
        return;
    SUiItemList *list;
    // f33a: each arm stores the count itself, through `this` (the game tail-merges the two stores behind the
    // m_isVehicle load: mov [ebx+0x298],edx); a shared `n` local stored after the join took EAX and was stored
    // before the load
    if (m_isVehicle && m_8e4 == 3) {
        SPickList5 *pl = &g_fe_419B90[FindVehicleIndex(g_vehicleIds[m_entries[g_widgetMgr.m_w0070.m_sel].index])];
        list = (SUiItemList *)((char *)this + 0x294);
        list->m_items = pl->items;
        ((SUiItemList *)((char *)this + 0x294))->m_count = pl->count;
    } else {
        int off = (PickRegionBase(m_region) + id) * sizeof(SPickList2);
        list = (SUiItemList *)((char *)this + 0x294);
        list->m_items = ((SPickList2 *)((char *)g_fe_41A360 + off))->items;
        ((SUiItemList *)((char *)this + 0x294))->m_count = ((SPickList2 *)((char *)g_fe_41A360 + off))->count;
    }
    // the stores after the join address the list through `this` (mov [ebx+0x2a0]): the arms' list pointers differ
    ((SUiItemList *)((char *)this + 0x294))->m_0c = 1.0f;
    *(float *)&((SUiItemList *)((char *)this + 0x294))->m_08 = 10.0f;
    if (!m_isVehicle && m_8e4 == 3) {
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        (*(SUiPanel **)((char *)this + 0x22C))->Init(&origin, &scale, &tint,
            g_fe_39F530[FindTrackIndex(GetEventTrack(GetEventMember(*(int *)((char *)this + 0x300), 0)))] * g_k3A69B4,
            count, list);
    } else {
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        // esc393: the game pushes the folded constant (push 0xBE4CCCCD at 0xE1EDF)
        (*(SUiPanel **)((char *)this + 0x22C))->Init(&origin, &scale, &tint, -0.2f, count, list);
    }
    *(bool *)((char *)this + 0x290) = false;
}
static __forceinline void PickE0250(CB3SatNavComponent *w, float dt)
{
    w->Func_E0250(dt);
}

// FUNCTION: 0x000e1f10 ?Func_E1F10@CB3SatNavComponent@@QAEXM@Z
// (esc250, from decompdecomp: the state-6 test against the pool zero g_k3B16E0 (kills the EDI zero), state 1 as
// if/else with the 0.4 pool constant g_k3B16E8, and g_fe571668 no longer escaped in the driver (the game only writes it
// from its dynamic initialiser), so state 5 loads it before its +0x704 store.)
// Per-frame update of the picker, by state (+0x8E4): 5 slides the layout in, 6 slides it out,
// 1 blends the box corner to the layout point, 2 and 3 animate the sprites (3 also the reveal).
// dt is the frame time (on the stack).
void CB3SatNavComponent::Func_E1F10(float dt)
{
    switch (Raw<signed char>(0x8E4)) {
    case 5: {
        float t = Raw<float>(0x704) + dt;
        Raw<float>(0x704) = t;
        if (krBoxTotalTime > t) {
            Func_E12D0(t, true);
        } else {
            Func_DAED0();
            Func_E12D0(krBoxTotalTime, true);
            Raw<float>(0x704) = 0.0f;
            Raw<float>(0x708) = 0.0f;
            Raw<signed char>(0x8E4) = 3;
        }
        Func_E0440(*(int *)&dt);
        Raw<bool>(0x290) = true;
        Func_E1CA0(1.0f);
        break;
    }
    case 6: {
        float t = Raw<float>(0x704) - dt;
        Raw<float>(0x704) = t;
        Raw<int>(0x9B4) = 0;
        if (t > g_k3B16E0) {
            Func_E12D0(t, false);
        } else {
            Func_E12D0(0.0f, false);
            FeSetPairAlpha(&Raw<CFeSpritePair>(0x30), 1.0f);
            Raw<float>(0x704) = 0.0f;
            Raw<float>(0x708) = 0.0f;
            Raw<signed char>(0x8E4) = 2;
            Raw<int>(0x8DC) = 0;
            Raw<int>(0x8E0) = 0;
            Func_DD9C0();
        }
        Func_E0440(*(int *)&dt);
        Raw<bool>(0x290) = true;
        break;
    }
    case 1: {
        m_710 = dt + m_710;
        if (g_k3B16E8 > m_710) {
            dt = m_710 * krInvCursorFlashTime;
        } else {
            dt = 1.0f;
            m_last = m_pos;
            m_710 = 0.0f;
            Raw<float>(0x708) = 0.0f;
            Raw<signed char>(0x8E4) = 2;
            Raw<bool>(0x290) = true;
            Raw<CVec2>(0x28) = GetLayoutPointAt(m_region, m_pos, m_isVehicle);
        }
        Func_E1AF0(dt);
        break;
    }
    case 2:
        Raw<float>(0x704) = Raw<float>(0x704) + dt;
        Raw<float>(0x9B0) = Raw<float>(0x9B0) + dt;
        Func_DAC70();
        Func_E0080(dt);
        Func_E1CA0(dt);
        break;
    case 3:
        Raw<float>(0x704) = Raw<float>(0x704) + dt;
        g_fe4A1D64 = g_fe4A1D64 + dt;
        Func_DB4E0();
        if (!m_isVehicle)
            PickE0250(this, dt);
        Func_DD850(dt);
        break;
    case 4:
        break;
    }
}
// ==== end of data ====

// ---- widgets_004.cpp until q2x (tools/filemerge.py) ----
// Parks the picker on entry `index` of the course `course` at list position `pos`.
static __forceinline void SelectEntry(CB3SatNavComponent *w, int region, int pos, bool isVehicle, int index, int course)
{
    w->m_pos = pos;
    w->m_isVehicle = isVehicle;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsVehicle[w->m_region] = w->m_isVehicle;
    if (w->m_pos != w->m_last) {
        w->m_710 = 0.0f;
        w->m_8e4 = true;
    }
    w->m_id = course;
}

// FUNCTION: 0x000e21d0 ?PrevEntry@CB3SatNavComponent@@QAE_NXZ
// esc120: matched by FindTrackIndex in its return form (now TrackIndexOf in assets/trackregion.h, esc167), m_region read once inside a
// `pos >= 0` guard (the game loads it after the js; a plain `for` hoists it above the guard, a
// `return false` guard duplicates the exit), and the vehicle-region cases written `if (c == X) break;
// continue;` as in NextEntry 0xE2480.
// Walks the region's list of courses backwards from the current position; for each course it
// looks for an event (then a vehicle) on that course that is unlocked, and parks the picker on it.
bool CB3SatNavComponent::PrevEntry()
{
    CONV_STACK_THIS();
    int pos = m_pos - 1;
    if (pos >= 0) {
        int region = m_region;
        for (; pos >= 0; pos--) {
            int *pc = &m_ids[region][pos];
            int course = *pc;
            int i;
            for (i = 0; i < kNumEvents; i++) {
                CgsID event = EventFirstId(i);
                if (region == EventTrackRegion(event) && IsEventOnCourse(i, region, course) && !IsEventLocked(i)) {
                    SelectEntry(this, region, pos, false, i, course);
                    return true;
                }
            }
            for (i = 0; i < kNumVehicleIds; i++) {
                char name[13];
                CgsIDToString(g_vehicleIds[i], name);
                switch (region) {
                case 0:
                    if (name[6] == 'U')
                        break;
                    continue;
                case 1:
                    if (name[6] == 'E')
                        break;
                    continue;
                case 2:
                    if (name[6] == 'A')
                        break;
                    continue;
                default:
                    continue;
                }
                if (IsOnCourse(region, i, course) && !IsLocked(i)) {
                    SelectEntry(this, region, pos, true, i, course);
                    return true;
                }
            }
        }
    }
    return false;
}

// ---- widgets_005.cpp until q2x (tools/filemerge.py) ----
// Parks the picker on entry `index` of the course `course` at list position `pos`.
static __forceinline void SelectEntry5(CB3SatNavComponent *w, int region, int pos, bool isVehicle, int index, int course)
{
    w->m_pos = pos;
    w->m_isVehicle = isVehicle;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsVehicle[w->m_region] = w->m_isVehicle;
    if (w->m_pos != w->m_last) {
        w->m_710 = 0.0f;
        w->m_8e4 = true;
    }
    w->m_id = course;
}

// FUNCTION: 0x000e2480 ?NextEntry@CB3SatNavComponent@@QAE_NXZ
// esc120: matched by FindTrackIndex in its return form (now TrackIndexOf in assets/trackregion.h, esc167) and the vehicle-region cases
// written `if (c == X) break; continue;` (`if (c != X) continue; break;` lets VC cross-jump the A/E
// compares into the U case's jne).
// Walks the region's list of courses forwards from the current position; for each course it
// looks for an event (then a vehicle) on that course that is unlocked, and parks the picker on it.
bool CB3SatNavComponent::NextEntry()
{
    CONV_STACK_THIS();
    int count;
    int region = m_region;
    switch (region) {
    case 0:
        count = 9;
        break;
    case 1:
        count = 12;
        break;
    case 2:
        count = 7;
        break;
    default:
        count = 0;
        break;
    }
    for (int pos = m_pos + 1; pos < count; pos++) {
        int *pc = &m_ids[region][pos];
        int course = *pc;
        for (int i = 0; i < kNumEvents; i++) {
            CgsID event = EventFirstId(i);
            if (region == EventTrackRegion(event) && IsEventOnCourse(i, region, course) && !IsEventLocked(i)) {
                SelectEntry5(this, region, pos, false, i, course);
                return true;
            }
        }
        for (int i = 0; i < kNumVehicleIds; i++) {
            char name[13];
            CgsIDToString(g_vehicleIds[i], name);
            switch (region) {
            case 0:
                if (name[6] == 'U')
                    break;
                continue;
            case 1:
                if (name[6] == 'E')
                    break;
                continue;
            case 2:
                if (name[6] == 'A')
                    break;
                continue;
            default:
                continue;
            }
            if (IsOnCourse(region, i, course) && !IsLocked(i)) {
                SelectEntry5(this, region, pos, true, i, course);
                return true;
            }
        }
    }
    return false;
}

// ---- widgets_006.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x000e2780
// esc584: 19 -> MATCH with the group lookup as a ternary inside the call argument (the event id stays unchanged
// on the non-group path instead of being reassigned: `id = groups[id][0]` merged a reassigned id, which put its
// low half in ECX and hoisted m_index above the branch). `if (id >= 7) ev = id; else ev = group` gives 7.
// The track of the current event (or vehicle) entry.
CgsID CB3SatNavComponent::CurrentTrack()
{
    if (!m_isVehicle) {
        CgsID id = g_events[m_index];
        return GetEventTrack(id < kNumEventGroups ? g_eventGroups[id][0] : id);
    }
    return GetEventTrack(g_vehicleIds[m_index]);
}

// FUNCTION: 0x000e27e0
CgsID CB3SatNavComponent::SelectedId()
{
    unsigned long index = m_entries[g_widgetMgr.m_w0070.m_sel].index;
    return m_isVehicle ? g_vehicleIds[index] : EventFirstId(index);
}

// FUNCTION: 0x000e2840
bool CB3SatNavComponent::IsSelectedLocked()
{
    int index = m_entries[g_widgetMgr.m_w0070.m_sel].index;
    if (index == -1) {
        return false;
    }
    if (!m_isVehicle) {
        if (g_calculatedData.m_eventUnlocked[index] == 0) {
            return true;
        } else {
            return false;
        }
    }
    if (g_calculatedData.m_crashUnlocked[index]) {
        return false;
    } else {
        return true;
    }
}
