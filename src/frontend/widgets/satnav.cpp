// CB3SatNavComponent (g_widgetMgr+0x70): the World Tour map of one region, with its locations, the list of a location's
// events, and the flash sprites that mark them. The code calls the crash junctions "vehicles" (m_isCrashJunction, g_crashEventIds).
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

const float krSixTenths = 0.6f;         // must stand in front of layout.h; probably from a header, use unknown

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"       // Draw2DTextB
#include "frontend/scrollbar.h"
#include "game/savegame.h"
#include "core/maths.h"
#include "frontend/feicons.h"
#include "frontend/feview.h"
#include "core/conv.h"
#include "core/vec4init.h"
#include "core/assign.h"            // AssignRef (OpenEventList)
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
#include "assets/trackregion.h"      // EventTrackRegion (BuildEventListEntry)
#include "frontend/randomunlock.h"   // IsLocked
#include "cg1/fenode.h"              // CFeNode (Release)
#include "hud/hudwidget.h"           // CHudSprite::SetPromptText (PrepareTrackIcons)

// The file's own constants, in the game's order. The names of the calculated ones decide their order in memory: do not rename them alone.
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
extern const float g_k397EE0   = 144.0f;                 // 0x00397EE0 (the copy that all code reads)
#define krFirstEntryY g_k397EE0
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
const float krEntryIconWidth = krEntryIconPixels;                       // 0x0057165C 26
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

// Must stay a wrapper: a direct call from UpdateFrame, OpenEntryView or UpdateEntryView changes the registers of CMovieFrame::Create (0x1C9200).
static __forceinline void WidgetStreamPoll()
{
    g_frontEnd.StreamReady();
}
#include "hud/timerwidget.h"         // FormatTitleText (PrepareTrackIcons)
#include <float.h>                   // FLT_MAX
#include "app/feloadtask.h"          // SFeLoaderData (Release)
#include "cg1/audioengine.h"         // GetOnlineMemHooks (Release)
#include <string.h>
#include "render/matrix2d.h"         // TransformPoints (FeDrawFlash)
#include "cg1/twod.h"               // g_2dCorners, Set2DTexture, Draw2DTexturedStrip
#include "cg1/wstring.h"            // IntToWStr, g_minusSign
#include "hud/awardswidget.h"       // g_hudFontTextDraw
#include "cg1/unicode.h"            // Utf8ToUnicodeChecked (BuildSlots)
#include "score/scoremessage.h"     // FormatInt (BuildSlots)
#include <stdio.h>                  // sprintf (BuildSlots)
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

void FeSlotSlideTo(CPickSlot *slot, const CVec2 *p, float u);           // 0xD6670 (slot must be the first parameter: the order in which callers load the registers)
void __stdcall FeSlotSlideFrom(const CVec2 *p, CPickSlot *slot, float u, bool flag);   // 0xD6980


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
extern const float g_k396EB0;                            // 0x00396EB0 320 (loadingstrip.cpp)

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
    CFeSpriteDef *ref = *(CFeSpriteDef **)((char *)&g_widgetMgr.m_satNav + 0x228);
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

// FUNCTION: 0x000d6980 ?FeSlotSlideFrom@@YGXPBUCVec2@@PAUCPickSlot@@M_N@Z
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
    // The reference sprite must be read at each use, not kept in a local.
    CVec2 q = g_widgetMgr.m_satNav.Raw<CFeSpriteDef *>(0x228)->pos + g_widgetMgr.m_satNav.Raw<CFeSpriteDef *>(0x228)->size * *p;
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
        d.x *= 0.5f;                    // must be halved here, after the colour is built
        d.y *= 0.5f;
        if (s->spr[2])
            d.y -= 7.0f;
        // The test does nothing (the pointer is not null here); it must stay for the order of the x and y stores.
        (s->spr[0] ? s->spr[0] : 0)->pos = s->spr[1]->pos + d;
        s->spr[0]->colour = col;
    }
}

bool IsOnCourse(int region, int entry, int course);   // 0x1579A0

void __stdcall BuildEventListEntry(void *entry, float alpha, bool selected);   // 0xD6D20

// The file has its own inline copies of CFeTexDict's Free and Alloc (0x1C6850); this pair is for Rebuild.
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
// Takes a block from the list's heap and links it in front of the used blocks; 0 when none is free (the callers do not check).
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
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

// The same free for Release and CloseEventList.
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

// The same free with the layer given as a byte offset into the layer table, for loops that work out the offset once.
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
extern bool  g_eventListBuilt;                // 0x004A1D54

// The picker widget (g_widgetMgr+0x70), reached by absolute address in the game.
template <class T> static __forceinline T &PickerRaw(int offset)
{
    return *(T *)((char *)&g_widgetMgr.m_satNav + offset);
}

// Whether any vehicle of the database has this event's id. `count` must be a variable of the caller (NextEvent below).
static __forceinline bool VehicleInDb(CgsID id, int &count)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *grp = &g_vehicleDb->groups[g];
        int c = 0;                          // must be set before the count is read
        count = grp->numClasses;
        for (; c < count; c++) {
            CVehicleClass *cls = &grp->classes[c];
            // Must stay a guarded do-while, which reads the count twice.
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
// `count` belongs to the search of the database, but must be declared here, in front of n: that decides which of the two is read back first.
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
extern bool  g_eventListBuilt;                        // 0x004A1D54

struct CTexture;
extern bool  g_eventListBuilt;                // 0x004A1D54 (a flag next to the texture-heap blocks)
struct CTexture;

// FUNCTION: 0x000d6d20
// Builds the sprites of one list entry (the 0x10-byte record at `entryPtr`; its index is its offset
// from the picker): finds the next event (or vehicle) to show, its status icon and label, sets the
// icon, label and reward badge sprites; when nothing is left it frees the entry's sprites.
void __stdcall BuildEventListEntry(void *entryPtr, float alpha, bool selected)
{
    CB3SatNavComponent &w = g_widgetMgr.m_satNav;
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
            if (!w.m_isCrashJunction)
                return;
        }
    }
    if (!PickerRaw<char>(0x8E7)) {
        if (!w.m_isCrashJunction) {
            if (!NextEvent(w, n))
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
            if (v < kNumCrashEventIds) {
                int id = w.m_id;
                int region = w.m_region;
                do {
                    if (IsInRegion(v, region) && IsOnCourse(region, v, id))
                        goto foundVehicle;
                    v++;
                } while (v < kNumCrashEventIds);
            }
            goto end;
        foundVehicle:
            show = true;
            textId = (v >= 0) ? v + 0x549 : 0x47B;
            e[3] = v;
            if (PickerRaw<char>(0x8E4) == 5) {
                PickerRaw<int>(0x8DC)++;
                if (!g_eventListBuilt) {
                    (&w.ScrollMax())[PickerRaw<int>(0x8DC)] = v;
                    w.ScrollMax() = PickerRaw<int>(0x8DC);
                }
            }
            v++;
            w.Field700() = v;
            w.ScrollFocus() = v;
        }
    } else if (!w.m_isCrashJunction) {
        // Must be set first and then cleared: `if (textId != 0) show = true` turns the branches round.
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
        else if (!w.m_isCrashJunction)
            status = *((signed char *)profile + 0x386 + index);
        else
            status = *((signed char *)profile + 0x3CF + index);
        int icon;
        switch (status) {
        case 1: icon = 0x39; break;
        case 2: icon = 0x3A; break;
        case 3: icon = 0x3B; break;
        default:
            if (IsEntryLocked(index, w.m_isCrashJunction))
                icon = 0x3E;
            else
                icon = 0x38;
            break;
        }

        if (!e[1])
            e[1] = (int)g_feFade.m_texDict.Alloc(w.Active(), layerA);
        {
            // The game has a literal 26 here; only the badge below reads krEntryIconWidth / krEntryIconHeight.
            CVec2 size(26.0f, 26.0f);
            CVec2 pos(krEntryTextInsetX + alpha, y);
            ((CFeSprite *)e[1])->SetImage(&pos, &pivot, &size, &g_feFade.m_white,
                                          (CTexture *)g_feIconTextures[icon], &g_iconRects[0].uv0,
                                          &g_iconRects[0].uv1, 0);   // 0x5576B0 / 0x5576B8
        }
        if (!e[0])
            e[0] = (int)g_feFade.m_texDict.Alloc(w.Active(), layerA);
        CFeSpriteDef *label;
        {
            CVec2 pos(krEntryLabelX + alpha, y);
            label = (CFeSpriteDef *)e[0];       // must be read after the position is built
            label->SetupFontText(labelH, g_graphicsManager.m_font, &pos, &pivot, (const CVec4 *)&(&g_feFade.colour)[sel], (const unsigned short *)g_textBank->strings[textId], DrawFeMenuText);
        }
        ShowWhole(label);

        int *ev = (int *)FindEventVehicle(e[3]);
        if (!w.m_isCrashJunction && ev && icon != 0x3E &&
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

// CFeFlashSprite::Init's body as an inline copy: the game has it inlined in PrepareTrackIcons and calls Init elsewhere (0xDB014, 0xDBDA0, 0xDC0B9).
static __forceinline void FlashSpriteInit(CFeFlashSprite *s, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec2 *size, const CVec4 *col, float f30, int i20,
                                          unsigned char b34, unsigned char b35, unsigned char b36)
{
    CFeFlashParams *p = &s->p;          // the order of the stores below must stay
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
    p->m_2c = 1.0f;                     // must go through p: the first position store comes too late otherwise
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

// The flash's rotation, no translation. Must be built field by field and returned by value.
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
    float         m_pulse;                 // < 0: no growth
    float         m_outlinePhase;                 // outline strength
    float         m_scale;                 // scale / alpha
    float         m_angle;                 // angle in degrees
    unsigned char m_icon;                 // icon texture index (main)
    unsigned char m_outlineIcon;                 // icon texture index (outline, 0x8F = none)
    unsigned char m_number;                 // number to print, 0xFF = none
};

// Must stay a wrapper: a direct call from FeDrawFlash changes the registers of IntToWStr (0x1B2EF0) in the whole program.
static __forceinline void FlashDigits(UTF16 *p, int n, int digits)
{
    IntToWStr(p, n, digits, 0);
}
// A signed number in `digits` digits.
static __forceinline void FlashNumber(UTF16 *p, int n, int digits)
{
    if (n < 0) {
        n = -n;
        *p = g_minusSign;
        p++;
    }
    FlashDigits(p, n, digits);
}

// FUNCTION: 0x000d77a0 ?FeDrawFlash@@YAXPAUCFeFlashSprite@@PAX@Z
// Draws a flash sprite: an optional outline pass (fading with m_outlinePhase), the icon, and its number. The
// quad is spr's rectangle scaled about its centre, turned by the angle, as a textured strip.
void FeDrawFlash(CFeFlashSprite *spr, void *context)
{
    const SFlashDrawCtx *ctx = (const SFlashDrawCtx *)context;
    CVec4 colour = spr->colour;
    CVec2 h;                            // the scaled half extent; must be one variable for both passes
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
    float angle = (0.0f - ctx->m_angle) * g_k3A1248;
    CMatrix2D rot;
    rot = FlashRotation(angle);
    if (ctx->m_outlineIcon != 0x8F && ctx->m_icon != 0x31 && ctx->m_icon != 0x34) {
        float scale;
        if (0.0f > ctx->m_pulse)
            scale = 0.5f;
        else
            scale = ctx->m_outlinePhase * 2.1f + g_k3A69C0;
        float k = ctx->m_scale * scale;
        h = half * k;
        float hy = h.y;
        g_2dCorners[0] = CVec2(-h.x, -hy);
        g_2dCorners[1].x = h.x;
        g_2dCorners[3] = h;
        g_2dCorners[1].y = 0.0f - h.y;
        g_2dCorners[2].x = 0.0f - h.x;
        g_2dCorners[2].y = h.y;
        colour.w = colour.w * (1.0f - ctx->m_outlinePhase);
        TransformPoints(g_2dCorners, g_2dCorners, rot, 4);
        Set2DTextureOutOfLine(g_feIconTextures[(signed char)ctx->m_outlineIcon]);
        Draw2DTexturedStrip(&colour, &centre, g_2dCorners, 4, &g_2dCorners[4]);
    }
    float scale;
    if (0.0f > ctx->m_pulse) {
        scale = 0.8f;
    } else {
        float t = ctx->m_pulse * (1.0f - 1.3f);   // folded: 0xBE999998 at 0x3B1F98, not -0.3f (0xBE99999A)
        scale = t + 1.3f;
    }
    float k = scale * ctx->m_scale;
    h = half * CVec2(k, k);
    float hy = h.y;                     // must be a local for the first corner
    g_2dCorners[0] = CVec2(-h.x, -hy);
    g_2dCorners[1].x = h.x;
    g_2dCorners[3] = h;
    g_2dCorners[1].y = 0.0f - h.y;
    g_2dCorners[2].x = 0.0f - h.x;
    g_2dCorners[2].y = h.y;
    TransformPoints(g_2dCorners, g_2dCorners, rot, 4);
    Set2DTexture(g_feIconTextures[(signed char)ctx->m_icon]);
    Draw2DTexturedStrip(&spr->colour, &centre, g_2dCorners, 4, &g_2dCorners[4]);
    if (ctx->m_number != 0xFF && ctx->m_icon != 0x35) {
        UTF16 text[4];                  // a sign, two digits and the terminator
        signed char number = ctx->m_number;
        if (number > 9)
            FlashNumber(text, number, 2);
        else
            FlashNumber(text, number, 1);
        float lo = 0.0f;
        float hi = 1.0f;
        CVec4 textColour = spr->colour;
        float alpha = ClampF((ctx->m_scale - 0.5f) * 2.0f, lo, hi);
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
// A pulsing rectangle: scaled by 0.2 + 0.8 * t about its centre at `anchor`, white with alpha t.
// The colour copy must be the first statement.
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
// Clears the sprite pointers and the cached region state. The groups at +0x30 and +0x1F0 must stay loops.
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

// A profile entry's state byte (3 = done); entry -1 counts as done.
static __forceinline int ProfileEntryState(const signed char *profile, int base, int entry)
{
    if (entry == -1)
        return 3;
    return profile[base + entry];
}

// FUNCTION: 0x000d80e0 ?CountEvents@CB3SatNavComponent@@QAEHHH@Z
// Fills the slot's list with the region's entries (events when the slot's course is one of the
// region's first courses, vehicles otherwise) that run on the slot's course, counting how many of
// them are unlocked, won (+0x7FC) and carry a reward (+0x86C). Returns the unlocked count.
int CB3SatNavComponent::CountEvents(int region, int slot)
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
        for (; i < kNumCrashEventIds; i++) {
            char name[16];
            CgsIDToString(g_crashEventIds[i], name);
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
// Reads the profile's status of every location of the current region again.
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
// The position of a location id in the region's list, -1 if it is not there. Must stay an indexed for loop: with a walked
// pointer the compiler drops RegionCounts' second switch, which the game still has.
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
// CFeTexDict::Alloc (0x1C6850), inlined.
static __forceinline CFeSpriteDef *PickAlloc(int parent, int layer)
{
    CFeBlock *block = PickTakeBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}
// PickAlloc with the layer as a byte offset into the layer table, which the caller works out once per iteration.
static __forceinline CFeSpriteDef *PickAllocAtOffset(int parent, int off)
{
    CFeBlock *block = PickTakeBlock((CFeBlockList *)((char *)g_feFade.m_texDict.m_layers + off + offsetof(CFeHeapLayer, blocks)));
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

// 0x1C1530 CGt2dFrame::AddChild inlined (parent, position, size, colour).
static __forceinline CGt2dFrame *PickAddChild(CGt2dFrame *parent)
{
    CFeBlock *block = PickTakeBlock(&parent->kids);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    // n must be formed again from the block after the position: the order of the stores depends on it.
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

// The same for the picker's second panel image, where +0x34 must be stored after the two uv corners.
static __forceinline void PickPlaceImageUvFirst(SPickImage *img, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour,
                                                struct CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    img->tex = tex;
    img->uv0 = uv0;
    img->uv1 = uv1;
    AssignRef(img->m_34, 0);
    ((CFeSprite *)img)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}

extern const unsigned char g_pickKindIdx[];     // 0x0039F990 per layout row: index into g_pickKindMode
extern const int g_pickKindMode[];              // 0x0039F978 (0x2F = the row lists career events)
extern const int g_pickBgIcons[];               // 0x0039F7E8 per region: two rows of three backdrop icon indices
#include "render/texrect.h"
extern const CTexRect kHelpRowArea, kBottomFadeArea;   // 0x0056FDB0 / 0x0056FE08 (background.cpp)
extern bool  g_junctionChanging;                        // 0x004A1D6C
extern float g_entryViewTime;                        // 0x004A1D64
#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248
int GetCourse(int region, int entry);           // 0x00157A60
bool __stdcall IsNewRace(int best, SProfileRecord *profile, int event);    // 0x0001E1A0
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int entry, int x);       // 0x0001E2B0
int  HighestCrashEventRank();                                                          // 0x0001E050

// The first layout row of a region: the regions have 9, 12 and 7 rows.
static __forceinline int PickRegionBase(int region)
{
    switch (region) {
    case 0: return 0;
    case 1: return 9;
    case 2: return 0x15;
    }
    return 0;
}

// Must stay a wrapper: a direct call from Prepare changes the registers of GetCourseStatus.
static __forceinline void PickRefreshStatus(CB3SatNavComponent *w)
{
    w->RefreshStatus();
}
extern float g_entryViewTime;                // 0x004A1D64
extern bool  g_junctionChanging;                // 0x004A1D6C
#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_game+0x2D0A8)
extern const unsigned char g_pickKindIdx[];     // 0x0039F990 (per layout row: index into g_pickKindMode)
extern const int           g_pickKindMode[];    // 0x0039F978 (0x2F = the row lists career events)

// FUNCTION: 0x000d8530?Prepare@CB3SatNavComponent@@QAE_NHHH@Z
// Opens the picker for a page: resets the state, numbers the region's rows (events first from 0, vehicles
// from the region's first vehicle), picks the starting row (the page's remembered one, else the first row
// the profile allows), then builds the backdrop (black rect, six tiles, two panel images, crosshair bars),
// the track-record list panel and starts the first state. Returns true.
bool CB3SatNavComponent::Prepare(int kind, int sel, int b)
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
    int off = 0, o6 = 0, o14 = 0;               // byte offsets into the layer table; must be declared here
    bool anyVeh = false;
    bool anyEvent = false;
    g_eventListBuilt = false;
    Flag8E8() = true;
    // Three zeros must be read back from the fields just cleared: it gives no code of its own, but the store into
    // m_regionIsVehicle below comes out differently without it.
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
        m_isCrashJunction = false;
    memset((char *)this + 0x544, 0, 0x38);
    int count = RegionEntryCount(m_region);     // two calls, with evNext set between them: must stay so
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
        CountEvents(m_region, i);
    }
    PickRefreshStatus(this);
    if (b != 2) {
        m_last = -1;
        m_pos = -1;
        bool tryVeh = false;
        if (profile->lastWasRace || !anyVeh) {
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
                    if (!IsNewRace(best, profile, e))
                        continue;
                    int region = m_region;
                    m_id = GetEventCourse(e, region ? region : region);     // ONLY-MATCHING: the arms are equal, the test
                    int pos = IndexOfId(m_id);                              // gives no code but changes the registers
                    m_isCrashJunction = false;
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
            int best = HighestCrashEventRank();
            for (int v = 0; v < kNumCrashEventIds; v++) {
                char name[16];
                CgsIDToString(g_crashEventIds[v], name);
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
                if (!IsNewCrashEvent(profile, v, best))
                    continue;
                m_id = GetCourse(m_region, v);
                int pos = IndexOfId(m_id);
                m_isCrashJunction = true;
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
                // ONLY-MATCHING: two equal arms, so that region is still needed after the switch in RegionCounts.
                if (region) { if (cnt <= 0) goto picked; } else { if (cnt <= 0) goto picked; }
                while (m_pos < cnt) {
                    if (Status(m_pos)) {
                        m_id = m_ids[m_region][m_pos];
                        int pos = m_pos;
                        m_isCrashJunction = g_pickKindMode[g_pickKindIdx[PickRegionBase(m_region) + pos]] != 0x2F;
                        break;
                    }
                    m_pos++;
                }
            picked:;
            } else {
                m_pos = IndexOfId(id);
                m_isCrashJunction = m_regionIsVehicle[region];
            }
            int cur = m_id;
            m_index = -1;
            if (m_isCrashJunction) {
                for (int i = 0; i < kNumCrashEventIds; i++) {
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
        m_regionIsVehicle[m_region] = m_isCrashJunction;
    } else {
        m_id = m_ids[m_region][m_pos];
    }
    Raw<float>(0x704) = 0.0f;
    Raw<float>(0x708) = 0.0f;
    m_moveTime = 0.0f;
    o6 = l6 * sizeof(CFeHeapLayer);         // used again by the allocations below
    ((CFeHeapLayer *)((char *)g_feFade.m_texDict.m_layers + o6))->mode = 0x10;
    o14 = l14 * sizeof(CFeHeapLayer);
    ((CFeHeapLayer *)((char *)g_feFade.m_texDict.m_layers + o14))->mode = 8;
    g_entryViewTime = 0.0f;
    CGt2dFrame *node = PickAddChild(root);
    Raw<CGt2dFrame *>(0x228) = node;
    {
        CGt2dFrame *active = Raw<CGt2dFrame *>(0x228);      // must be read back: the game sets the node's fields twice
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
    int parent;                             // must be one variable for the three reads
    int off4 = l4 * sizeof(CFeHeapLayer);   // must be a second variable, worked out in front of the loop
    for (int i = 0; i < 2; i++) {           // two rows of three tiles at +0x164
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
            CVec2 *uv = &img->uv0;                  // +0x20 .. +0x34 must all go through this one pointer
            ((int *)uv)[4] = (int)g_feIconTextures[g_pickBgIcons[m_region * 6 + t]];    // tex
            ((int *)uv)[5] = 0;                     // m_34
            uv[0] = g_iconRects[0].uv0;             // 0x5576B0..0x5576BC
            uv[1] = g_iconRects[0].uv1;
            ((CFeSprite *)img)->Place(CVec2((float)k * 512.0f, (float)i * 512.0f), CVec2(0.0f, 0.0f), CVec2(512.0f, 512.0f),
                                      g_feFade.m_white, (PFN_FeSpriteFn)Draw2DImage);
        }
    }
    PickPlaceImage((SPickImage *)Raw<CFeSpriteDef *>(0x180), CVec2(0.0f, krContentOuterHeight), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krTitleBarHeight),
                   g_feFade.m_white, g_backdropTexture, kHelpRowArea.uv0, kHelpRowArea.uv1);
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
                   g_gridTexture, CVec2(krOneOverTilePixels, krOneOverTilePixels), CVec2(krBackdropColumns - krOneOverTilePixels, krTileMapCellsY - krOneOverTilePixels));
    {
        // The track record of the starting row. ONLY-MATCHING: a byte offset, and equal arms on e.
        int e = m_id;
        int off = (PickRegionBase(m_region) + (e ? e : e)) * sizeof(g_eventPaths[0]);
        Raw<SUiItemList>(0x294).m_items = ((SPickList2 *)((char *)g_eventPaths + off))->items;
        Raw<SUiItemList>(0x294).m_count = ((SPickList2 *)((char *)g_eventPaths + off))->count;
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
            CFeSpriteDef **bar = &Raw<CFeSpriteDef *>(0x34) + n * 2;    // must be indexed, not stepped
            off = l7 << 4;             // * sizeof(CFeHeapLayer); must be written as a shift
            bar[-1] = PickAllocAtOffset(Raw<int>(0x228), off);
            bar[0] = PickAllocAtOffset(Raw<int>(0x228), off);
            ((CFeSprite *)bar[-1])->Place(CVec2(krCursorStartX, 0.0f), CVec2(0.0f, 0.0f), CVec2(12.0f, krCrossHairHeight), kFadedColour, Draw2DSprite);
            ((CFeSprite *)bar[0])->Place(CVec2(0.0f, krCursorStartY), CVec2(0.0f, 0.0f), CVec2(krCrossHairWidth, 6.0f), kFadedColour, Draw2DSprite);
        }
    }
    if (kind == 0) {
        PrepareTrackIcons();
        AssignRef(Raw<char>(0x8E4), 0);
        Raw<float>(0x18) = 1.0f;
        Raw<float>(0x1C) = 1.0f;
        Raw<float>(0x20) = 0.0f;
        Raw<float>(0x24) = 0.0f;
        OpenIntro();
        Raw<float>(0x28) = krCursorStartX;
        Raw<float>(0x2C) = krCursorStartY;
        *((char *)&g_game + 0x2D09A) = 0;
        switch (b) {
        case 0:
        case 2:
            UpdateZoom(0.0f, true);
            break;
        case 1:
            UpdateZoom(krBoxTotalTime, false);
            break;
        }
    } else {
        OpenEntryView();
        OpenLocation();
        Raw<char>(0x8E4) = 3;
        switch (b) {
        case 0:
            UpdateZoom(0.0f, true);
            break;
        case 1:
            UpdateZoom(krBoxTotalTime, false);
            break;
        case 2:
            UpdateZoom(krBoxTotalTime, false);
            break;
        }
    }
    Raw<float>(0x714) = 0.0f;
    UpdateTrackIconsAnim(0.0f);
    UpdateTrackOutline(0.0f);
    Raw<char>(0x290) = 1;
    return true;
}
extern float g_fe4A1D68;                // 0x004A1D68

// The loader's state words (g_movieState = +0x23C and the flags at +0x240 / +0x232, all inside g_frontEnd).
template <class T> static inline T &FeLoaderRaw(int offset) { return *(T *)((char *)&g_frontEnd + offset); }
extern void *g_junctionMovieSprite;                // 0x004A1D58 (a block of the texture heap, layer + 8)

// FUNCTION: 0x000d9730 ?UpdateFrame@CB3SatNavComponent@@
// Per-frame update (virtual slot 0; the argument is the frame time, a float in an int slot). Idle
// until m_viewState; then by screen phase: 5 -> E1F10, 3/4 -> E0440 and, once, switches the background movie
// back to 0x1A (D:\tracks\_FEMain.xmv): closes the current one (CloseMovie), stops its soundtrack, sets
// the movie index and polls StreamReady until the loader reports the new movie open (state 0x17); then
// (also phase 2) the fade colour's alpha at the entry's node is reset.
void CB3SatNavComponent::UpdateFrame(int arg)
{
    if (!m_viewState) {
        UpdateIntro(*(float *)&arg);
        return;
    }
    switch (g_feFade.m_phase) {
    case 5:
        Update(*(float *)&arg);
        return;
    case 3:
    case 4:
        FadeOutSlots(arg);
        if (FeLoaderRaw<int>(0x240) != 0x1A) {
            if (g_junctionMovieSprite) {
                g_feFade.m_texDict.Free(m_layer + 8, g_junctionMovieSprite);
                g_junctionMovieSprite = 0;
            }
            g_frontEnd.CloseMovie();
            g_frontEnd.StopMovie();
            FeLoaderRaw<int>(0x240) = 0x1A;
            bool idle = false;          // must stay a loop on a flag, not `while (state != 0x17)`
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

extern void *g_junctionMarkerSprite;             // 0x004A1D50 (a block of the texture heap, layer + 8)
extern void (*g_onlineFree)(void *mem);                // 0x007593D8
extern CFeStreamBuffer *g_memHookOwner;                // 0x004A1ED8

extern void *g_junctionMarkerSprite;                // 0x004A1D50

// FUNCTION: 0x000d9860 ?Release@CB3SatNavComponent@@UAEXXZ
// Virtual slot 1: frees every heap block of the picker (texture heap and sprite layers), then
// stops the loader's movie (CB3FrontEnd::CloseMovie and CFeStreamBuffer::Release expanded) and waits
// for the loader to reach state 0x17. The order of the statements and declarations at the top must stay.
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
        CloseEventList();
    FreeSlots();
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
    if (g_junctionMarkerSprite) {
        FreeLayerBlock(g_junctionMarkerSprite, l8);
        g_junctionMarkerSprite = 0;
    }
    if (g_junctionMovieSprite) {
        FreeLayerBlock(g_junctionMovieSprite, l8);
        g_junctionMovieSprite = 0;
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

// A location's point on the map (GetLayoutPoint with a byte offset). Must be __forceinline: the game has no separate copy.
static __forceinline CVec2 LayoutPointOff(int layout, int index)
{
    int off = (LayoutBase(layout) + index) << 2;
    CVec2 r;
    r.x = (float)*(const short *)((const char *)&g_layoutPoints[0].x + off);
    r.y = (float)*(const short *)((const char *)&g_layoutPoints[0].y + off);
    return r;
}


// The "NEW" caption (text 244) beside a location's flash sprite, on its left or right side (rev = 1 or 0).
static __forceinline void EntryCaption(CB3SatNavComponent *w, CFeSpriteDef **slot2, int layer, CVec2 &pt, float rev)
{
    if (!*slot2)
        *slot2 = g_feFade.m_texDict.Alloc(w->SprParent(), layer);
    if (rev > 0.0f) {                   // both components must be written in each arm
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

// FlashSpriteInit for PrepareTrackIcons, with the icon codes as ints and another order of the stores, which must stay.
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

// The flash sprite of a location with races (ids below `full`) and, in EntryFlashOther, of a crash junction. Must stay two functions.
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

// The number shown on the first location of a region.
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

// FUNCTION: 0x000da0b0 ?PrepareTrackIcons@CB3SatNavComponent@@QAEXXZ
// Rebuilds the entries' flash sprites (+0x18C) and caption sprites (+0x1C0) for the current region:
// each listed entry with a status gets a flash sprite at its layout point (the byte triple depends
// on the status and on whether the entry is a course), statuses 2 and 3 also get the caption;
// entries without a status free both. The unused slots up to 12 are freed.
void CB3SatNavComponent::PrepareTrackIcons()
{
    CONV_STACK_THIS();
    int l8 = m_layer + 8;
    int l9 = m_layer + 9;
    Raw<int>(0x8E0) = RegionEntryCount(m_region);
    int full = RegionFullCount(m_region);
    int tag = RegionFirstTag(m_region);
    CVec2 size, pt;     // must be shared by both arms
    for (int i = 0; i < Raw<int>(0x8E0); i++) {
        CFeSpriteDef **slot = (CFeSpriteDef **)((char *)this + 0x18C) + i;
        CFeSpriteDef **slot2 = slot + 13;
        int id = m_ids[m_region][i];
        // Must stay one chain with one release for both kinds.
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

// FUNCTION: 0x000da910 ?UpdateTrackIconsAnim@CB3SatNavComponent@@QAEXM@Z
// Updates the region's entry sprites for blend t: releases the flash block of the last selection,
// then for each entry with a sprite picks its scale / colour index from its status (the selected
// entry grows with t, the previous one shrinks) and places it on its layout point, size 40 / box.
void CB3SatNavComponent::UpdateTrackIconsAnim(float t)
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
        FreeSlots();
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
                float k = t * 0.5f;             // k must stay: the compiler regroups the expression otherwise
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
        CVec2 sz;                               // must be declared first and then assigned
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

// Does nothing: gives the callers (0xDD250, 0xDAC70) the game's 16-byte aligned stack frame. Must stay a helper: the unused
// vector written in the callers themselves changes other functions.
static __forceinline void SatNavAlign16()
{
    CVec4 aligned;
    (void)aligned;
}


// CFeFlashSprite::SetPhase (0xD7730) as an inline copy for UpdateTrackIcons, on the parameter block.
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

// FUNCTION: 0x000dac70 ?UpdateTrackIcons@CB3SatNavComponent@@QAEXXZ
// Drives the blink of the region's entry sprites: the selected one gets the flash copy and the triangle
// waves of the clock, the others rest at 0 with a brighter value while their status is 2 or 3. Cues
// a sound once when the clock is in 0.6-0.8.
void CB3SatNavComponent::UpdateTrackIcons()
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
extern float g_junctionMovieStartTime;                // 0x004A1D5C (the audio clock when the picker panel opened)
extern CVec2 g_satNavPanelOffsets[4];         // 0x004131C8 per picker kind: (120, 180)-style panel offset

// Must stay a wrapper: a direct call from OpenEntryView or UpdateEntryView changes the registers of FeCameraSetupScaled (0x1C58A0).
static __forceinline void SatNavSetupScaled(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    FeCameraSetupScaled((CFeSpriteDef *)g_junctionMovieSprite, anchor, &g_feFade.m_white, pivot, size,
                        &kEntryDoubleScale, &g_feCamera);
}

// Places and shows the vehicle's preview panel, still at size zero: the layout box's position plus the entry's offset over
// the widget's scale. `box` must be a const reference that gets the call's result directly, and SatNavInitList a helper of its own.
static __forceinline void SatNavShowPreview(CB3SatNavComponent *w, SPickList5 *pl, const CVec2 &box, int l8)
{
    CVec2 anchor2;
    anchor2 = box;
    CVec2 quot;
    const CVec2 *unit = &g_satNavPanelOffsets[pl->moviePlace];
    quot = CVec2(unit->x / w->Raw<float>(0x18), unit->y / w->Raw<float>(0x1C));
    anchor2 += quot;
    // The game copies both pairs as CVec2s (integer moves).
    g_fe57173C_14 = anchor2;
    g_fe57173C_4 = pl->Position();
    if (!g_junctionMovieSprite)
        g_junctionMovieSprite = g_feFade.m_texDict.Alloc(w->Raw<int>(0x228), l8);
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

// FUNCTION: 0x000daed0?OpenEntryView@CB3SatNavComponent@@QAEXXZ
// Opens the picker's hand-over: for a vehicle entry a flash sprite and a scaled point list panel, for an
// event entry the five track-record blink sprites at +0x1F0 (freed again when the record row is negative).
void CB3SatNavComponent::OpenEntryView()
{
    CONV_STACK_THIS();
    int l8 = m_layer + 8;
    int l5 = m_layer + 5;
    int region = m_region;
    int pos = m_pos;
    int id = m_ids[region][pos];
    // Must be one point for both arms. The event arm reads it without having set it, as the game does.
    CVec2 pt;
    if (m_isCrashJunction) {
        int entry = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
        SPickList5 *pl = &g_crashEventPaths[FindCrashEventIndex(g_crashEventIds[entry])];
        {
            pt = pl->Position();
            pt += GetLayoutBoxPosAt(region, pos);
            if (!g_junctionMarkerSprite)
                g_junctionMarkerSprite = g_feFade.m_texDict.Alloc(Raw<int>(0x228), l8);
            CVec2 zero(0.0f, 0.0f);
            CVec2 half(0.5f, 0.5f);
            ((CFeFlashSprite *)g_junctionMarkerSprite)->Init(&pt, &half, &zero, &g_feFade.m_white, 0.0f, id,
                                                  0x40, 0x40, -1);
        }
        g_entryViewTime = 0.0f;
        g_junctionChanging = false;
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
        // A locked entry plays movie 0x80, any other its own (the game re-reads the selection here).
        if (!IsLocked(Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4)))
            g_movieNumber = pl->movie;
        else
            g_movieNumber = 0x80;
        bool idle = false;              // must stay a loop on a flag
        while (!idle) {
            if (g_movieState == 0x17)
                idle = true;
            else
                WidgetStreamPoll();
        }
        SatNavShowPreview(this, pl, GetLayoutBoxPosAt(m_region, m_pos), l8);
        // The list must be written through `this`, and its address taken afterwards.
        float now = g_audioTime;            // must be read before the list is written
        Raw<SUiItemList>(0x294).m_items = pl->items;
        Raw<SUiItemList>(0x294).m_count = pl->count;
        g_junctionMovieStartTime = now;
        Raw<SUiItemList>(0x294).m_0c = 1.0f;
        Raw<SUiItemList>(0x294).m_08 = 10.0f;
        SUiItemList *list = &Raw<SUiItemList>(0x294);
        if (!Raw<SUiPanel *>(0x22C))
            Raw<SUiPanel *>(0x22C) = (SUiPanel *)g_feFade.m_texDict.Alloc(Raw<int>(0x228), l5);
        SatNavInitList(this, list);
        return;
    }
    int ev = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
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
            // A sprite of size zero at `pt`, which has no value here; UpdateEntryView places it.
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

// Must stay a wrapper: a direct call from UpdateEntryView changes the registers of FeSetPulseRect.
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

extern float g_junctionChangeTime;                // 0x004A1D60 (the audio clock when the new entry was picked)
extern CVec2 g_satNavMovieSize;          // 0x004131C0 (144, 108)
CVec2 Lerp(const CVec2 &a, const CVec2 &b, float t);    // 0x000485F0

// The last two steps of the two zooms: the panel at the size `sc`. The unused reference must stay: it takes the whole choice
// of the size (one long expression that assigns sc), which keeps the results of Lerp alive until the helper is done.
static __forceinline void SatNavOutRest(CB3SatNavComponent *w, const CVec2 &sc, const CVec2 &)
{
    CVec2 size = sc * g_satNavMovieSize / w->Raw<CVec2>(0x18);
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&g_fe57173C_14, &half, &size);
}

static __forceinline void SatNavInRest(CB3SatNavComponent *w, const CVec2 &box, CVec2 &sc, const CVec2 &)
{
    sc = sc * g_satNavMovieSize;
    sc = sc / w->Raw<CVec2>(0x18);
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&box, &half, &sc);
}

// The panel has gone: stop the old movie, wait for the stream and clear the panel's colour.
static __forceinline void SatNavOutDone(int mode, CVec2 &sc)
{
    sc = CVec2(0.0f, 0.0f);
    if (g_movieState == 0x17) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
        g_movieNumber = mode;
    }
    bool idle = false;          // must stay a loop on a flag
    while (!idle) {
        if (g_movieState == 0x17)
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
        ((CFeFlashSprite *)g_junctionMarkerSprite)->colour.v = c.v;
    }
    g_junctionMovieStartTime = g_audioTime;
    g_entryViewTime = 0.0f;
    g_junctionChanging = false;
}

// ... and take the new entry's place (`at` = the layout call's result).
static __forceinline CVec2 &SatNavArrive(CB3SatNavComponent *w, SPickList5 *pl, CVec2 &sc, CVec2 &box, const CVec2 &at)
{
    CVec2 b = at;
    b += g_satNavPanelOffsets[pl->moviePlace] / w->Raw<CVec2>(0x18);
    g_fe57173C_14 = b;
    g_fe57173C_4 = pl->Position();
    return sc;
}

// Steady state of a vehicle page: the preview panel zooms in at the entry's box (`at` must be a reference, as in
// SatNavShowPreview); sc = the panel's size.
static __forceinline void SatNavZoomIn(CB3SatNavComponent *w, SPickList5 *pl, const CVec2 &at, CVec2 &sc, float &tt,
                                       CVec2 &box)
{
    box = at;
    box += g_satNavPanelOffsets[pl->moviePlace] / w->Raw<CVec2>(0x18);
    tt = g_audioTime - g_junctionMovieStartTime;
    // Hidden for half a second, then a line, a bar, the full picture, which stays.
    SatNavInRest(w, box, sc,
        tt < 0.5f ? (sc = CVec2(0.0f, 0.0f))
        : tt >= 0.5f && tt < krZoomOutLineEnd ? (sc = Lerp(kEntryLineScale, kEntryBarScale, (tt - 0.5f) / (krZoomOutLineEnd - 0.5f)))
        : tt >= 0.5f && tt < krZoomOutHoldEnd ? (sc = kEntryBarScale)
        : tt >= 0.5f && tt < krZoomOutGrowEnd ? (sc = Lerp(kZoomHoldScale, kEntryFullScale, (tt - krZoomOutHoldEnd) / (krZoomOutGrowEnd - krZoomOutHoldEnd)))
        : (sc = CVec2(1.0f, 1.0f)));
}
// The picker panel's state. The order and the written zeros must stay.
void *g_junctionMarkerSprite = 0;                                    // 0x004A1D50
bool g_eventListBuilt = false;                                 // 0x004A1D54
void *g_junctionMovieSprite = 0;                                    // 0x004A1D58
float g_junctionMovieStartTime = 0.0f;                                 // 0x004A1D5C
float g_junctionChangeTime = 0.0f;                                 // 0x004A1D60
float g_entryViewTime = 0.0f;                                 // 0x004A1D64
float g_fe4A1D68 = 0.0f;                                 // 0x004A1D68
bool g_junctionChanging = false;                                 // 0x004A1D6C

// FUNCTION: 0x000db4e0 ?UpdateEntryView@CB3SatNavComponent@@QAEXXZ
// Per-frame step of state 3. A vehicle page scales the point list panel in from the previous entry's
// position (time since the pick against 0.5 / the phase ends), and once the loader is ready fades the
// panel and shows the entry's pulse rect; an event page blinks the track-record sprites (five rows at
// +0x1F0) and re-targets the list panel when the entry changes.
void CB3SatNavComponent::UpdateEntryView()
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
    if (m_isCrashJunction) {
        int entry = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
        SPickList5 *pl = &g_crashEventPaths[FindCrashEventIndex(g_crashEventIds[entry])];
        CVec2 place;                // the entry's place on the map
        place = pl->Position();
        place += GetLayoutBoxPosAt(region, pos);
        int mode;
        if (!IsLocked(entry))
            mode = pl->movie;
        else
            mode = 0x80;
        if (!g_junctionMarkerSprite)
            return;
        float tt;
        CVec2 box;
        bool same = (g_movieNumber == 0x1A || g_movieNumber == mode) && g_fe57173C_4 == pl->Position();
        if (!same && !g_junctionChanging) {
            Raw<char>(0x290) = 1;
            g_junctionChanging = true;
            g_junctionChangeTime = g_audioTime;
            return;
        }
        if (g_junctionChanging) {
            // the panel zooms out towards the new entry
            tt = g_audioTime - g_junctionChangeTime;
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
            FeBlend(g_entryViewTime - 0.5f, 0);
            FePulseRect((CFeFlashSprite *)g_junctionMarkerSprite, &g_fe57173C_4, &size, 1.0f - tt / T);
            // The lower bound must be tested in every arm.
            SatNavOutRest(this, sc,
                tt < 0.5f ? (sc = CVec2(1.0f, 1.0f))
                : tt >= 0.5f && tt < krZoomInLineEnd ? (sc = Lerp(kEntryFullScale, kZoomHoldScale, (tt - 0.5f) / (krZoomInLineEnd - 0.5f)))
                : tt >= 0.5f && tt < krZoomInHoldEnd ? (sc = kZoomHoldScale)
                : tt >= 0.5f && tt < T ? (sc = Lerp(kEntryBarScale, kEntryLineScale, (tt - krZoomInHoldEnd) / (T - krZoomInHoldEnd)))
                : (SatNavOutDone(mode, sc), SatNavArrive(this, pl, sc, box, GetLayoutBoxPosAt(m_region, m_pos))));
            return;
        }
        // steady state: the panel zooms in at the entry
        if (g_movieState == 0x17) {
            SatNavZoomIn(this, pl, GetLayoutBoxPosAt(region, pos), sc, tt, box);
        } else {
            if (g_junctionMovieSprite) {
                g_feFade.m_texDict.Free(l8, g_junctionMovieSprite);
                g_junctionMovieSprite = 0;
            }
        }
        if (!(tt >= 0.5f))
            return;
        sc = CVec2(kEntrySize.x, kEntrySize.y) * g_k3A69B4;
        CVec2 half(0.5f, 0.5f);
        ((CFeFlashSprite *)g_junctionMarkerSprite)->Init(&place, &half, &sc, &g_feFade.m_white, 0.0f, id, 0x40, 0x40,
                                             0xFF);
        float tt2 = FeBlend(g_entryViewTime - 0.5f, 0);
        CVec2 pt2 = pl->Position();
        FePulseRect((CFeFlashSprite *)g_junctionMarkerSprite, &pt2, &size, tt2);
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
            CVec2 scale(0.0f, 0.0f);        // must stand before `origin`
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
    static float s_maxScale = 0.5f;     // 0x0041A4A8 the cap of the entry's size
    if (sc.x > s_maxScale)
        sc.x = s_maxScale;
    if (sc.y > s_maxScale)
        sc.y = s_maxScale;
    *((char *)&g_game + 0x2D09A) = 1;
    int sel = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
    int last = Raw<int>(0x300);
    if (last != sel) {
        // EventFirstId, written out: a second variable is needed for the id.
        CgsID lastId = g_events[last];
        CgsID lastFirst = lastId < kNumEventGroups ? g_eventGroups[lastId][0] : lastId;
        CgsID prev = GetEventTrack(lastFirst);
        Raw<int>(0x300) = sel;
        CgsID selId = g_events[sel];
        CgsID selFirst = selId < kNumEventGroups ? g_eventGroups[selId][0] : selId;
        CgsID track = GetEventTrack(selFirst);
        Raw<float>(0x708) = 0.0f;
        FreeSlots();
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
        int off = (PickRegionBase(m_region) + index) * sizeof(SPickList2);      // must stay a byte offset
        Raw<SUiItemList>(0x294).m_items = ((SPickList2 *)((char *)g_eventPaths + off))->items;
        Raw<SUiItemList>(0x294).m_count = ((SPickList2 *)((char *)g_eventPaths + off))->count;
        Raw<SUiItemList>(0x294).m_08 = 10.0f;
        Raw<SUiItemList>(0x294).m_0c = 1.0f;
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
    float t64 = g_entryViewTime;
    CFeFlashSprite **slot = &Raw<CFeFlashSprite *>(0x1F0);
    CVec2 *row = &Raw<CVec2>(0x2D8);
    if (t64 <= 0.5f) {
        for (int n = 5; n != 0; n--, row++, slot++) {
            if (*slot) {
                CVec2 sz;
                sz = CVec2(kEntrySize.x, kEntrySize.y) * 0.6f / sc;
                FePulseRect(*slot, row, &sz, t64 * 2.0f);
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

extern const int g_pickTitleText[];             // 0x0039F9B0

// Min (core/maths.h), called and not inlined here: the game calls its separate copy at 0x114E0.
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
    AssignRef(box->invSize, CVec2(1.0f / size.x, 1.0f / size.y));   // must go through a pointer
    // Both must go through one pointer, and m_2C must be set to an integer zero (the same bits as 0.0f).
    struct SPanelInts { int m_28, m_2C; };
    SPanelInts *ints = (SPanelInts *)&box->m_28;
    ints->m_28 = 0x48;
    ints->m_2C = 0;
    ((CFeSprite *)box)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)DrawFePanelEx);
}
extern const int           g_pickTitleText[];   // 0x0039F9B0 (per layout row: caption text id)

// FUNCTION: 0x000dc3e0 ?OpenEventList@CB3SatNavComponent@@QAEXXZ
// Opens the picker's page: roots the node tree, builds the entries of the current row (selecting the entry to
// show, scrolling to it when it is beyond the sixth), and allocates and fills the seven chrome sprites (strips,
// panel images, title text, label box and the highlight bar). l0f must be the first of the layer sums.
void CB3SatNavComponent::OpenEventList()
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
    // These two layers' byte offsets are used again for the allocations below.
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
        BuildEventListEntry(e, 0.0f, 0);
    }
    Raw<char>(0x8E7) = 1;
    g_eventListBuilt = true;
    // the last open entry that is not finished yet, else the last open one below status 3, else the first
    int found = -1;
    int sel;
    int n;
    if (!m_isCrashJunction) {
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
        if (found == -1) {          // must be `found` itself, with no local for the second scan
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
                sel = 5;            // must be set in the loop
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
                   g_feFade.m_white, g_backdropTexture, CVec2(krListPictureLeftU, 0.0f), CVec2(krListPictureRightU, krListPictureBottomV));
    PickPlaceImageUvFirst((SPickImage *)Raw<CFeSpriteDef *>(0x23C), CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krListColumnWidth, krListColumnHeight), g_feFade.m_colourF0,
                   g_gridTexture, CVec2(krOneOverTilePixels, krOneOverTilePixels), CVec2(krListTileColumns - krOneOverTilePixels, krListTileRows - krOneOverTilePixels));
    // The text must be read into a local first.
    const unsigned short *title = g_textBank->strings[g_pickTitleText[m_pos + LayoutBase(g_screenMgr.m_crashNav.m_region)]];     // 0x55A078, the region the picker was opened for
    PickSetText((CFeSprite *)Raw<CFeSpriteDef *>(0x244), CVec2(krListColumnWidth * 0.5f, 78.0f), CVec2(0.5f, 0.0f), 24.0f, title);
    PickPlacePanel(Raw<CFeSpriteDef *>(0x240), CVec2(krListColumnWidth, 75.0f), CVec2(1.0f, 0.0f), CVec2(krListColumnWidth - 10.0f, 30.0f), g_feFade.m_white);
    PlaceBar(1.0f);
}

// The selected entry and the entry count (+0x250 / +0x252). Must be written through Set, so that the loops after it read
// the count back from memory.
struct SPickRange
{
    unsigned short sel, count;
    __forceinline void Set(unsigned short s, unsigned short c)
    {
        sel = s;
        count = c;
    }
};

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
        BuildEventListEntry(e, 0.0f, 0);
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
        MATCH_VOLATILE int *v = (MATCH_VOLATILE int *)g_menuFlow.m_current;   // ONLY-MATCHING: volatile, or the reads are dropped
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
        BuildEventListEntry(EntryRaw(i), (1.0f - f) * krEntrySlideWidth, 0);
    }
    Field700() = 0;
    PlaceBar(t);
}

// FUNCTION: 0x000dd850 ?UpdateListCursor@CB3SatNavComponent@@QAEXM@Z
// Moves the highlight to the newly selected entry (cue sound once), resets the entry flash colours
// and, while the intro timer runs, ramps the selected entry's +0x2C value.
void CB3SatNavComponent::UpdateListCursor(float dt)
{
    signed char &cur = *(signed char *)&m_shownEntry;
    if (m_sel != cur) {
        if (cur >= 0)
            BuildEventListEntry(EntryRaw(cur), 0.0f, 0);
        signed char sel = (signed char)m_sel;
        cur = sel;
        BuildEventListEntry(EntryRaw(sel), 0.0f, 1);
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
        CFeSpriteDef *spr = *(CFeSpriteDef **)(EntryRaw(i) + 8);   // the entry's badge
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
        // ONLY-MATCHING: volatile, so that dt is loaded before the timer.
        timer = *(MATCH_VOLATILE float *)&dt + timer;
        float a = timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
        CFeSpriteDef **entry = (CFeSpriteDef **)EntryRaw((signed char)m_shownEntry);
        if (*entry)
            (*entry)->m_2C = a;
    }
}

// FUNCTION: 0x000dd9c0 ?CloseEventList@CB3SatNavComponent@@QAEXXZ
// Tears down the sprites of the page that OpenEventList opens: clears the layer modes, frees the root sprite and the
// heap blocks of the bar, flash and entry sprites, then (once) stops the movie and waits for the
// loader to reach state 0x17.
void CB3SatNavComponent::CloseEventList()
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
    g_feFade.m_texDict.Free(l13, Raw<void *>(0x248));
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
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
        FeLoaderRaw<int>(0x240) = 0x1A;
        bool idle = false;              // must stay a loop on a flag
        while (!idle) {
            if (FeLoaderRaw<int>(0x23C) == 0x17)
                idle = true;
            else
                WidgetStreamPoll();
        }
    }
    FeLoaderRaw<bool>(0x232) = true;
}

// CFeTexDict::Alloc (0x1C6850) inlined, for the last three sprites of OpenIntro; it calls Alloc for the first two.
// b->next must be set in both arms.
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
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

extern const int kPickerBackTex[6];     // 0x39F830 (.rdata: {0x45, 0x46}, {0x51, 0x52}, {0x5D, 0x5E} per region)
extern const int kPickerFrontTex[6];    // 0x39F848 (.rdata: {0x42, 0x43}, {0x4E, 0x4F}, {0x5A, 0x5B} per region)

// Makes a sprite the 3D view's closing quad: its draw callback ends the front-end view (FeEndView 0xFAC70).
// ONLY-MATCHING: it must stay a helper of its own, and the four setters four different functions, each with a CVec2 of its
// own. FeEndView and the view passes (0x41480, 0x41EC0, 0x42AD0) come out differently otherwise.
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
    CVec2 *sz = &quad->size;            // must go through a pointer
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

// CFeTexDict::Alloc (0x1C6850) with the layer as the first parameter. It is defined in src/hud/hudscore.cpp; the linker folds the two.
struct CTexDictNodes : CFeTexDict
{
    CFeSpriteDef *AllocNode(int layer, int parent);
};
// FUNCTION: 0x000ddcf0 ?OpenIntro@CB3SatNavComponent@@QAEXXZ
// Allocates the picker's five sprites (layers +0, +1, +2, +3 and +10), fills the four backdrop images for the
// current region and the quad that ends the 3D view, and clears the clocks. The pairs of sprites must stay loops of two,
// and the quad's four points must all be built first, uv1 before uv0.
void CB3SatNavComponent::OpenIntro()
{
    int layer = m_layer;
    int parent = g_feFade.m_texDict.m_textureId;
    int layerC = layer + 2;
    int layerFar = layer + 10;
    for (int i = 0; i < 2; i++)
        (&Raw<CFeSpriteDef *>(0x204))[i] = ((CTexDictNodes &)g_feFade.m_texDict).AllocNode(i + layer, parent);     // must be AllocNode, not Alloc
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
    g_entryViewTime = 0.0f;
    Raw<float>(0x9B0) = 0.0f;
    Raw<int>(0x21C) = 0;
    UpdateIntro(0.0f);
}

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

// One full-screen backdrop image of the picker's intro, with the brightness and alpha a. The order of the locals must stay.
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

// Must stay a wrapper: a direct call from UpdateIntro changes the registers of FindSound (0x1C9E50) in the whole program.
// The file's other sounds go through SfxPlayInline for the same reason.
static __forceinline void SatNavResolveCue()
{
    g_sfx.PlayResolve();
}

// FUNCTION: 0x000de220 ?UpdateIntro@CB3SatNavComponent@@QAEXM@Z
// Per-frame intro animation of the picker: advances the clocks, blanks the sprites, then by phase (+0x21C, 0..11,
// past it the end) zooms the backdrop images in and fades them, cueing the sounds, and moves to the next phase when the
// clock passes its time. The names of the zoom factors and the early returns of cases 1, 5 and 7 must stay.
void CB3SatNavComponent::UpdateIntro(float t)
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
        MoveCursorLines(x);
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
        MoveCursorLines(1.0f);
        Flag8E8() = false;
        EndIntro();
        break;
    }
}

// The free again, for EndIntro. Must be __forceinline: five copies in one function are too many for `inline`.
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
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000df6e0
// The intro is over: hands its sprite blocks back to their heap layers (m_layer .. +3, +10) and puts the picker at the
// current layout point, in state 2.
void CB3SatNavComponent::EndIntro()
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
#define g_winCarIconTexture IN_OBJECT(g_carSlots, 0x4fc, struct CTexture **)  // 0x00464514 (g_carSlots+0x4FC)
#define g_goldTickTexture IN_OBJECT(g_carSlots, 0x4ec, struct CTexture **)  // 0x00464504 (g_carSlots+0x4EC)

// The profile's status byte of an event (3 for the id -1, "no event").
static __forceinline int EventStatusOf(const signed char *profile, int id)
{
    if (id == -1)
        return 3;
    return profile[0x386 + id];
}

// IsEventLocked (camera/tracktables.h) with an unsigned test for -1. Must stay unsigned: the compiler merges two equal tests,
// and the game still has the second one, in EventStatusOf.
static __forceinline bool SatNavEventLocked(int id)
{
    if (id == 0xFFFFFFFF)
        return false;
    return g_calculatedData.m_eventUnlocked[id] == 0;
}

// Must stay a wrapper: a direct call from BuildSlots changes the registers of WStrFormat (0x1B2FF0), which FormatInt (0x589E0) calls.
static __forceinline void SatNavCountText(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(value, dst, fmt);
}

// FUNCTION: 0x000df960 ?BuildSlots@CB3SatNavComponent@@QAEXXZ
// Builds both slide slots of the picker for the current location. The first has the location's name and a line about its
// events ("NEW RACE EVENT", "ALL EVENTS COMPLETE", "%1 EVENTS AVAILABLE"); the second "won / unlocked" as numbers with an
// icon, or only an icon when the location has an event with a reward.
void CB3SatNavComponent::BuildSlots()
{
    int l10 = m_layer + 10;
    int l11 = m_layer + 11;
    int l12 = m_layer + 12;
    int root = g_feFade.m_texDict.m_textureId;
    int l13 = m_layer + 13;
    char *base2 = (char *)this + 0x80;
    {
    CVec2 zero(0.0f, 0.0f);         // its block must end before the last slide
    signed char *profile = (signed char *)g_profile;
    Raw<bool>(0x8E9) = false;
    Raw<CFeSpriteDef *>(0x40) = g_feFade.m_texDict.Alloc(root, l10);
    Raw<CFeSpriteDef *>(0x44) = g_feFade.m_texDict.Alloc(root, l13);
    Raw<CFeSpriteDef *>(0x48) = g_feFade.m_texDict.Alloc(root, l13);
    char *reverse = &Raw<char>(0x4C);           // must be a pointer, set first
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
            // ONLY-MATCHING: the arms are equal and the test changes nothing.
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
        icon->SetImage(&zero, &zero, &size, &g_feFade.m_white, g_goldTickTexture, &uv0, &uv1, 0);
    } else {
        icon = (CFeSprite *)slot2[0];
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(47.0f, 23.5f);
        icon->SetImage(&zero, &zero, &size, &g_feFade.m_white, g_winCarIconTexture, &uv0, &uv1, 0);
    }
    }
    float w = Raw<CFeSpriteDef *>(0x40)->size.x / Raw<CFeSpriteDef *>(0x228)->size.x;
    CVec2 q = LayoutPointOff(m_region, m_pos) + CVec2(w, 0.0f);
    FeSlotSlideFrom(&q, (CPickSlot *)base2, 0.0f, false);
}

// Must stay a wrapper: a direct call from UpdateLocationSlots puts BuildSlots's `this` on the stack.
static __forceinline void BuildSlotsWrapped(CB3SatNavComponent *picker)
{
    picker->BuildSlots();
}

// FUNCTION: 0x000e0080 ?UpdateLocationSlots@CB3SatNavComponent@@QAEXM@Z
// Advances the picker's reveal timer (+0x708, clamped to 0..1.2): below 0.4 it only runs the
// early phase (E09F0); after that both slide slots follow the current layout point, the first
// one towards it and the second one away from it, by u = (t - 0.4) * 1.25.
void CB3SatNavComponent::UpdateLocationSlots(float dt)
{
    float t = dt;                   // must be added in two steps
    t += Raw<float>(0x708);
    Raw<float>(0x708) = t;
    float &timer = Raw<float>(0x708);
    timer = ClampF(t, 0.0f, krPickTotalTime);
    if (0.4f > timer) {
        FreeSlots();
        return;
    }
    float u = (timer - 0.4f) * krInvPickSlide;
    CPickSlot *b = &Raw<CPickSlot>(0x80);
    CPickSlot *a = &Raw<CPickSlot>(0x40);
    if (!a->spr0)
        BuildSlotsWrapped(this);
    if (!a->reverse) {
        FeSlotSlideTo(a, &GetLayoutPointAt(m_region, m_pos, m_isCrashJunction), u);
        FeSlotSlideFrom(&(GetLayoutPointAt(m_region, m_pos, m_isCrashJunction)
                          + CVec2(a->spr0->size.x / Raw<CFeSpriteDef *>(0x228)->size.x, 0.0f)), b, u, 0);
    } else {
        FeSlotSlideFrom(&GetLayoutPointAt(m_region, m_pos, m_isCrashJunction), b, u, 0);
        FeSlotSlideTo(a, &(GetLayoutPointAt(m_region, m_pos, m_isCrashJunction)
                           - CVec2(b->spr1->size.x / Raw<CFeSpriteDef *>(0x228)->size.x, 0.0f)), u);
    }
}


// Must stay a wrapper: a direct call from UpdateEventSlots puts BuildEventSlots's `this` on the stack.
static __forceinline void PickE0740(CB3SatNavComponent *w)
{
    w->BuildEventSlots();
}

// FUNCTION: 0x000e0250 ?UpdateEventSlots@CB3SatNavComponent@@QAEXM@Z
// Advances the picker's reveal timer; before krPickStartTime only the early phase (E09F0) runs,
// afterwards the two slide slots are moved to the current event's track point (the second one
// beside the first slot's sprite), by u = clamp(t - start, 0, 0.8) * 1.25.
void CB3SatNavComponent::UpdateEventSlots(float dt)
{
    CONV_STACK_THIS();
    // ONLY-MATCHING: never runs, but changes the order of the loads below. Both function calls are needed.
    if (0)
        dt = ClampF(dt, 0.0f, 0.8f) * krInvPickSlide + (float)EventFirstId(Raw<int>(0x300));
    float start = krPickStartTime;
    float timer = dt;
    timer += Raw<float>(0x708);
    Raw<float>(0x708) = timer;
    if (start > timer) {
        FreeSlots();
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

// FUNCTION: 0x000e0440 ?FadeOutSlots@CB3SatNavComponent@@QAEXH@Z
// Fades out the picker's slot sprites: four slots of three sprites (+0x40, stride 0x10), then
// the extra slot at +0x80 (sprites 1, 2, 3, 0); arg is the frame time (a float, on the stack).
void CB3SatNavComponent::FadeOutSlots(int arg)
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

// FUNCTION: 0x000e0740 ?BuildEventSlots@CB3SatNavComponent@@QAEXXZ
// Builds the picker's first slot for the selected event (cue, track point, event-kind caption), and the second slot's
// badge when the event is unlocked and still has a reward to give.
void CB3SatNavComponent::BuildEventSlots()
{
    int layer = m_layer;
    int l10 = layer + 10;
    int l13 = layer + 13;
    int l11 = layer + 11;
    int l12 = layer + 12;
    int root = g_feFade.m_texDict.m_textureId;
    CVec2 zero(0.0f, 0.0f);
    CgsID id = g_events[Raw<int>(0x300)];   // EventFirstId, must be written out here
    CgsID first = id < kNumEventGroups ? g_eventGroups[id][0] : id;
    SfxPlayInline(g_sfx.m_channelB, 0xBCDF4D7A44AC0000ui64, 0.16f, 1.0f, false, 0.0f);
    CPickSlot *slot = &Raw<CPickSlot>(0x40);
    slot->spr0 = g_feFade.m_texDict.Alloc(root, l10);
    slot->spr1 = g_feFade.m_texDict.Alloc(root, l13);
    slot->reverse = false;
    int trackIdx = FindTrackIndex(GetEventTrack(first));
    CVec2 &s_pos = TrackPointSlot();        // GetTrackPoint's own static (0x7547F0)
    s_pos.x = g_trackPoints[trackIdx].x;
    s_pos.y = g_trackPoints[trackIdx].y;
    CVec2 p = s_pos;
    int entry = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
    slot->spr1->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_feFade.m_white, g_textBank->strings[EventKindText(entry)], (PFN_FeSpriteDraw)Draw2DTextB);
    FeSlotSlideTo(slot, &p, 0.0f);
    entry = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
    // ONLY-MATCHING: the selection is read a second time, before the call; `profile` is set before it and again after the call.
    signed char *profile = (signed char *)g_profile;
    int sel = Raw<int>((g_widgetMgr.m_satNav.m_sel + 11) << 4);
    CVehicle *veh = FindEventVehicle(entry);
    profile = (signed char *)g_profile;
    bool isVehicle = g_widgetMgr.m_satNav.m_isCrashJunction;
    int status;
    if (entry == -1)
        status = 3;
    else if (!isVehicle)
        status = profile[0x386 + sel];
    else
        status = profile[0x3CF + sel];
    bool locked;
    if ((unsigned)sel == 0xFFFFFFFF)    // must be unsigned here, signed above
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
        ((CFeSprite *)badge)->SetImage(&zero, &zero, &size, &g_feFade.m_white, g_winCarIconTexture,
                                       &uv0, &uv1, 0);
    }
}

// FreeBlock (above) again, for the sprite blocks of FreeSlots and LeaveLocation.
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
void CB3SatNavComponent::FreeSlots()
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

// FUNCTION: 0x000e0ca0 ?OpenLocation@CB3SatNavComponent@@QAEXXZ
// Opens a location: the map zooms in on it (state 5) and its list of events is made.
// Scales the picker so that the current layout box is 416 units wide, puts the offset at the box origin
// and resets the scroll / flash state. The scale and the offset must be stored through pointers.
void CB3SatNavComponent::OpenLocation()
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
    g_entryViewTime = 0.0f;
    Raw<int>(0x9B4) = 0;
    Raw<int>(0x9B8) = 0;
    OpenEventList();
    CVec2 *act = (CVec2 *)Active();
    if (act)
        *act = CVec2((krPanelShownX - krPanelHiddenX) * 0.0f + krPanelHiddenX, 0.0f);
    if (!g_sfx.m_countBusy) {
        g_sfx.m_countBusy = 60;
        SfxPlayInline(g_sfx.m_channelB, 0x8ED9B9DFCF600000ui64, 0.0f, 1.0f, false, 0.0f);
    }
}

// Must stay a helper: written out in LeaveLocation it changes the registers of GetCourseStatus (0xD8400).
static __forceinline void PickStoreActive(CVec2 *act, float x)
{
    *act = CVec2(x, 0.0f);
}

// FUNCTION: 0x000e0e80
// Leaves the location: the map starts to zoom out again (m_viewState = 6). Frees the slot blocks (E09F0), resets the status
// and the active marker, plays the cue and hands every heap block of the picker back.
void CB3SatNavComponent::LeaveLocation()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();
    int layer = m_layer + 8;
    PrepareTrackIcons();
    FreeSlots();
    RefreshStatus();
    CVec2 *act = (CVec2 *)Active();
    float zero = krBoxTotalTime;
    Raw<char>(0x8E7) = 0;
    Raw<char>(0x8E4) = 6;
    Raw<float>(0x704) = zero;
    if (act)
        PickStoreActive(act, (krPanelShownX - krPanelHiddenX) + krPanelHiddenX);
    SfxPlayInline(g_sfx.m_channelB, 0xE137FC2324D40000ui64, 0.24f, 1.0f, false, 0.0f);
    g_eventListBuilt = false;
    if (g_junctionMarkerSprite) {
        g_feFade.m_texDict.Free(layer, g_junctionMarkerSprite);
        g_junctionMarkerSprite = 0;
    }
    if (g_junctionMovieSprite) {
        g_feFade.m_texDict.Free(layer, g_junctionMovieSprite);
        g_junctionMovieSprite = 0;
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
// Moves the selection up one row; the list of crash junctions scrolls, its arrows dim at the ends. False at the first row.
// `c` must be declared in each branch.
bool CB3SatNavComponent::MovePrev()
{
    if (m_isCrashJunction) {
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
// Moves the selection down one row, as MovePrev. False at the last row.
bool CB3SatNavComponent::MoveNext()
{
    if (m_isCrashJunction) {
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



// Must stay a wrapper: a direct call from UpdateZoom changes the registers of UpdateBars (0xDD740).
static __forceinline void CallUpdateBars(CB3SatNavComponent *w, float t)
{
    w->UpdateBars(t);
}

// Must stay a wrapper too, for GetLayoutBoxEndAt (0x1588A0).
static __forceinline CVec2 CallLayoutBoxEndAt(int layout, int index)
{
    return GetLayoutBoxEndAt(layout, index);
}

// The picker's box sprite (+0x214): spans boxPos..boxEnd in the given colour. The game has two copies of it in UpdateZoom.
static __forceinline void SetBoxSprite(CFeSpriteDef *box, const CVec2 &boxPos, const CVec2 &boxEnd, const CVec4 &colour)
{
    CVec2 d = boxEnd - boxPos;
    box->pos = boxPos - d * 0.0f;
    CVec2 *size = &box->size;               // must go through a pointer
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

// FUNCTION: 0x000e12d0 ?UpdateZoom@CB3SatNavComponent@@QAEXM_N@Z
// The zoom into a location at animation time t; it runs backwards on the way out, with flag false. In phases: the cursor
// lines slide away, a box grows around the location, holds, then the map grows until the box fills the view, and the bars
// come in. Places the two pairs of lines, the map and the box sprite (+0x214).
// The order of the assignments in each phase must stay, also where the phases set the same value.
void CB3SatNavComponent::UpdateZoom(float t, bool flag)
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
            grow = 0.0f;
            // the start corner must be built twice, not named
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
                target = boxPos;            // must be set in each of the three phases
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
    UpdateTrackIconsAnim(down);
    UpdateTrackOutline(k);
    if (CVec2 *line = Raw<CVec2 *>(0x24C)) {
        *line = CVec2(krPanelHiddenX + (krPanelShownX - krPanelHiddenX) * grow, 0.0f);
    }
    CallUpdateBars(this, barsT);
    CFeSpriteDef *box = Raw<CFeSpriteDef *>(0x214);
    if (bars) {
        SetBoxSprite(box, boxPos, boxEnd, kCursorColour);
    } else {
        CVec4 none;
        for (int i = 0; i < 4; i++)         // must stay a loop
            (&none.x)[i] = 0.0f;
        SetBoxSprite(box, boxPos, boxEnd, none);
    }
}

// FUNCTION: 0x000e1af0 ?MoveCursorLines@CB3SatNavComponent@@QAEXM@Z
// Blends the box corner at +0x28 towards the layout point of the current entry by t and puts the
// two edge sprites (+0x30, +0x34) on the blended x / y, then updates the rest (DA910).
void CB3SatNavComponent::MoveCursorLines(float t)
{
    float x, y;
    if (m_isCrashJunction) {              // ONLY-MATCHING: equal arms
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
    UpdateTrackIconsAnim(t);
}

// FUNCTION: 0x000e1ca0 ?UpdateTrackOutline@CB3SatNavComponent@@QAEXM@Z
// Blinks the panel's colour (state 2) and points the panel at the list of the current entry.
void CB3SatNavComponent::UpdateTrackOutline(float dt)
{
    CONV_STACK_THIS();
    CVec4 colour;
    int count;
    if (m_viewState == 2) {
        float *blinkT = (float *)((char *)this + 0x28C);    // must be written once through the pointer, once as a field
        *blinkT = *(float *)((char *)this + 0x28C) + dt;
        *(float *)((char *)this + 0x28C) -= (float)(int)*blinkT;
        // must stay separate statements: the game multiplies by 360 (0x3B1C1C) first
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
        if (m_viewState == 3) {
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
    // each arm must store the count itself, through `this`
    if (m_isCrashJunction && m_viewState == 3) {
        SPickList5 *pl = &g_crashEventPaths[FindCrashEventIndex(g_crashEventIds[m_entries[g_widgetMgr.m_satNav.m_sel].index])];
        list = (SUiItemList *)((char *)this + 0x294);
        list->m_items = pl->items;
        ((SUiItemList *)((char *)this + 0x294))->m_count = pl->count;
    } else {
        int off = (PickRegionBase(m_region) + id) * sizeof(SPickList2);
        list = (SUiItemList *)((char *)this + 0x294);
        list->m_items = ((SPickList2 *)((char *)g_eventPaths + off))->items;
        ((SUiItemList *)((char *)this + 0x294))->m_count = ((SPickList2 *)((char *)g_eventPaths + off))->count;
    }
    // these must go through `this` too, not through `list`
    ((SUiItemList *)((char *)this + 0x294))->m_0c = 1.0f;
    *(float *)&((SUiItemList *)((char *)this + 0x294))->m_08 = 10.0f;
    if (!m_isCrashJunction && m_viewState == 3) {
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        (*(SUiPanel **)((char *)this + 0x22C))->Init(&origin, &scale, &tint,
            g_fe_39F530[FindTrackIndex(GetEventTrack(GetEventMember(*(int *)((char *)this + 0x300), 0)))] * g_k3A69B4,
            count, list);
    } else {
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        (*(SUiPanel **)((char *)this + 0x22C))->Init(&origin, &scale, &tint, -0.2f, count, list);
    }
    *(bool *)((char *)this + 0x290) = false;
}

// Must stay a wrapper: a direct call from Update changes the registers of UpdateEventSlots.
static __forceinline void PickE0250(CB3SatNavComponent *w, float dt)
{
    w->UpdateEventSlots(dt);
}

// FUNCTION: 0x000e1f10 ?Update@CB3SatNavComponent@@QAEXM@Z
// Per-frame update of the picker, by state (+0x8E4): 5 zooms into a location and 6 out of it, 1 moves the cursor lines
// to the next location, 2 is the map (choose a location), 3 the list of a location's events. dt is the frame time.
void CB3SatNavComponent::Update(float dt)
{
    switch (Raw<signed char>(0x8E4)) {
    case 5: {
        float t = Raw<float>(0x704) + dt;
        Raw<float>(0x704) = t;
        if (krBoxTotalTime > t) {
            UpdateZoom(t, true);
        } else {
            OpenEntryView();
            UpdateZoom(krBoxTotalTime, true);
            Raw<float>(0x704) = 0.0f;
            Raw<float>(0x708) = 0.0f;
            Raw<signed char>(0x8E4) = 3;
        }
        FadeOutSlots(*(int *)&dt);
        Raw<bool>(0x290) = true;
        UpdateTrackOutline(1.0f);
        break;
    }
    case 6: {
        float t = Raw<float>(0x704) - dt;
        Raw<float>(0x704) = t;
        Raw<int>(0x9B4) = 0;
        if (t > g_k3B16E0) {
            UpdateZoom(t, false);
        } else {
            UpdateZoom(0.0f, false);
            FeSetPairAlpha(&Raw<CFeSpritePair>(0x30), 1.0f);
            Raw<float>(0x704) = 0.0f;
            Raw<float>(0x708) = 0.0f;
            Raw<signed char>(0x8E4) = 2;
            Raw<int>(0x8DC) = 0;
            Raw<int>(0x8E0) = 0;
            CloseEventList();
        }
        FadeOutSlots(*(int *)&dt);
        Raw<bool>(0x290) = true;
        break;
    }
    case 1: {
        m_moveTime = dt + m_moveTime;
        if (g_k3B16E8 > m_moveTime) {
            dt = m_moveTime * krInvCursorFlashTime;
        } else {
            dt = 1.0f;
            m_last = m_pos;
            m_moveTime = 0.0f;
            Raw<float>(0x708) = 0.0f;
            Raw<signed char>(0x8E4) = 2;
            Raw<bool>(0x290) = true;
            Raw<CVec2>(0x28) = GetLayoutPointAt(m_region, m_pos, m_isCrashJunction);
        }
        MoveCursorLines(dt);
        break;
    }
    case 2:
        Raw<float>(0x704) = Raw<float>(0x704) + dt;
        Raw<float>(0x9B0) = Raw<float>(0x9B0) + dt;
        UpdateTrackIcons();
        UpdateLocationSlots(dt);
        UpdateTrackOutline(dt);
        break;
    case 3:
        Raw<float>(0x704) = Raw<float>(0x704) + dt;
        g_entryViewTime = g_entryViewTime + dt;
        UpdateEntryView();
        if (!m_isCrashJunction)
            PickE0250(this, dt);
        UpdateListCursor(dt);
        break;
    case 4:
        break;
    }
}

// Puts the picker on entry `index` of the course `course` at list position `pos`.
static __forceinline void SelectEntry(CB3SatNavComponent *w, int region, int pos, bool isVehicle, int index, int course)
{
    w->m_pos = pos;
    w->m_isCrashJunction = isVehicle;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsVehicle[w->m_region] = w->m_isCrashJunction;
    if (w->m_pos != w->m_last) {
        w->m_moveTime = 0.0f;
        w->m_viewState = true;
    }
    w->m_id = course;
}

// FUNCTION: 0x000e21d0 ?PrevEntry@CB3SatNavComponent@@QAE_NXZ
// Moves to the previous location of the region that has an unlocked event, or else an unlocked crash junction. A crash
// junction's region is the seventh letter of its name: U, E or A. False when there is none.
// The test in front of the loop, and `break; continue;` in the switch, must stay.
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
            for (i = 0; i < kNumCrashEventIds; i++) {
                char name[13];
                CgsIDToString(g_crashEventIds[i], name);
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

// SelectEntry again, for NextEntry.
static __forceinline void SelectEntry5(CB3SatNavComponent *w, int region, int pos, bool isVehicle, int index, int course)
{
    w->m_pos = pos;
    w->m_isCrashJunction = isVehicle;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsVehicle[w->m_region] = w->m_isCrashJunction;
    if (w->m_pos != w->m_last) {
        w->m_moveTime = 0.0f;
        w->m_viewState = true;
    }
    w->m_id = course;
}

// FUNCTION: 0x000e2480 ?NextEntry@CB3SatNavComponent@@QAE_NXZ
// Moves to the next location of the region, as PrevEntry. The regions have 9, 12 and 7 locations.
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
        for (int i = 0; i < kNumCrashEventIds; i++) {
            char name[13];
            CgsIDToString(g_crashEventIds[i], name);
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

// FUNCTION: 0x000e2780
// The track of the current event or crash junction. The group test must stay inside the call.
CgsID CB3SatNavComponent::CurrentTrack()
{
    if (!m_isCrashJunction) {
        CgsID id = g_events[m_index];
        return GetEventTrack(id < kNumEventGroups ? g_eventGroups[id][0] : id);
    }
    return GetEventTrack(g_crashEventIds[m_index]);
}

// FUNCTION: 0x000e27e0
CgsID CB3SatNavComponent::SelectedId()
{
    unsigned long index = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    return m_isCrashJunction ? g_crashEventIds[index] : EventFirstId(index);
}

// FUNCTION: 0x000e2840
bool CB3SatNavComponent::IsSelectedLocked()
{
    int index = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    if (index == -1) {
        return false;
    }
    if (!m_isCrashJunction) {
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
