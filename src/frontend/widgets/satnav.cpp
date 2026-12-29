// CB3SatNavComponent (g_widgetMgr+0x70): the World Tour map of one region, with its locations, the list of a location's
// events, and the flash sprites that mark them. A location has race events (g_events) or crash junctions (g_crashEventIds).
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
#include "frontend/barsprites.h"
#include "net/netsession.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "game/b3game.h"
#include "camera/screenlayout.h"     // GetLayoutPoint
#include "camera/tracktables.h"       // GetTrackPoint
#include "camera/trackpointslot.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"          // g_audioTime
#include "cg1/uilist.h"
#include "game/eventrequest.h"
#include "assets/progressiondata.h"
#include "assets/events.h"
#include "assets/trackregion.h"      // EventTrackRegion (BuildEventListEntry)
#include "frontend/randomunlock.h"   // IsCrashEventLocked
#include "cg1/fenode.h"              // CGt2dFrame (Release)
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
// The phases of UpdateZoom, in seconds. Not all names say what happens in the phase; the comments do.
const float krLinesFadeTime       = 0.3f;                  // the cursor's lines fade out
const float krBoxGrowTime      = 0.4f;                  // four lines run in and frame the location
const float krBoxHoldTime      = 0.2f;                  // the frame is filled
const float krMapGrowTime    = 0.8f;                  // the map grows, the lines fade
const float krRowsInTime      = 0.4f;                  // the rows of the list come in
const float krPanelInTime      = 0.3f;
const float krPanelOutTime     = 0.3f;
const float krPanelFadeTime    = 0.4f;
const float krPanelSpeedPixels = 80.0f;
const float krPanelLeftMargin  = 32.0f;
// The lengths of the intro's phases in seconds, A = INTRO_FADE_IN to L = INTRO_CURSOR (krIntroPhase1 to 12 below: where each ends).
const float krIntroFadeInTime       = 0.1f;
const float krIntroZoom1Time       = 0.1f;
const float krIntroHold1Time       = 0.0f;
const float krIntroZoom1LastTime       = 0.3f;
const float krIntroFadeTo2Time       = 0.025f;
const float krIntroZoom2Time       = 0.0f;
const float krIntroHold2Time       = 0.0f;
const float krIntroSlowDownTime       = 0.4f;
const float krIntroHoldBackTime       = 0.0f;
const float krIntroFadeBackTime       = 0.5f;
const float krIntroFadeMapTime       = 0.5f;
const float krIntroCursorTime       = 0.3f;
const float krCursorSpare      = 40.0f;
const float krCursorSpareB     = 4.0f;
const float krCursorBarWidth   = 12.0f;
const float krCursorBarHeight  = 6.0f;
const float krCursorMoveTime  = 0.4f;                  // the cursor's way to another location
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
// The panel with a junction's preview film. In spite of their names the krZoomOut times are those of its opening (a line, a bar, the
// full picture), the krZoomIn times those of its closing; before both it waits half a second.
const CVec2 kEntryLineScale(0.2f, 0.0015f);                             // 0x004080D0 the panel squeezed to a line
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
const float krInvMoveInTime = 1.0f / krLinesFadeTime;                  // 0x00571630 3.33333
const float krInvBoxGrowTime = 1.0f / krBoxGrowTime;                     // 0x00571620 2.5
const float krInvBoxHoldTime = 1.0f / krBoxHoldTime;              // 0x00571794 5
const float krInvBoxShrinkTime = 1.0f / krMapGrowTime;            // 0x00571748 1.25
const float krInvBoxFadeTime = 1.0f / krRowsInTime;              // 0x005717B8 2.5
const float krMoveInEnd = krLinesFadeTime;                            // 0x005715FC 0.3
const float krBoxGrowEnd = krMoveInEnd + krBoxGrowTime;               // 0x0057176C 0.7
const float krBoxHoldEnd = krBoxGrowEnd + krBoxHoldTime;               // 0x005717C4 0.9
const float krBoxShrinkEnd = krBoxHoldEnd + krMapGrowTime;         // 0x00571798 1.7
const float krBoxFadeEnd = krBoxShrinkEnd + krRowsInTime;      // 0x005717C0 2.1
const float krBoxTotalTime = krBoxFadeEnd;                   // 0x00571668 2.1
const float krInvPanelInTime = 1.0f / krPanelInTime;         // 0x005716A8 3.33333
const float krInvPanelOutTime = 1.0f / krPanelOutTime;       // 0x005716B0 3.33333
const float krPanelBothTime = krPanelInTime + krPanelOutTime;           // 0x00571758 0.6
const float krInvPanelFadeTime = 1.0f / krPanelFadeTime;         // 0x00571770 2.5
const float krInvPanelSpeedPixels = 1.0f / krPanelSpeedPixels;   // 0x0057179C 0.0125
const float krPanelRightX = krMapWidth;                                 // 0x00571678 640
const float krPanelLeftX = -krPanelLeftMargin;                    // 0x00571734 -32
const float krPanelTravel = krPanelLeftX - krPanelRightX; // 0x005716BC -672
const float krIntroPhase1 = krIntroFadeInTime;                             // 0x00571560 0.1
const float krIntroPhase2 = krIntroPhase1 + krIntroZoom1Time;        // 0x00571690 0.2
const float krIntroPhase3 = krIntroPhase2 + krIntroHold1Time;       // 0x00571564 0.2
const float krIntroPhase4 = krIntroPhase3 + krIntroZoom1LastTime;        // 0x005717D0 0.5
const float krIntroPhase5 = krIntroPhase4 + krIntroFadeTo2Time;     // 0x005715B8 0.525
const float krIntroPhase6 = krIntroPhase5 + krIntroZoom2Time; // 0x0057178C 0.525
const float krIntroPhase7 = krIntroPhase6 + krIntroHold2Time; // 0x005716D4 0.525
const float krIntroPhase8 = krIntroPhase7 + krIntroSlowDownTime;      // 0x0057161C 0.925
const float krIntroPhase9 = krIntroPhase8 + krIntroHoldBackTime;        // 0x005717AC 0.925
const float krIntroPhase10 = krIntroPhase9 + krIntroFadeBackTime;     // 0x005716B8 1.425
const float krIntroPhase11 = krIntroPhase10 + krIntroFadeMapTime;    // 0x005715BC 1.925
const float krIntroPhase12 = krIntroPhase11 + krIntroCursorTime;        // 0x0057156C 2.225
const float krIntroMapTime = krIntroFadeInTime + krIntroZoom1Time + krIntroZoom1LastTime + krIntroFadeTo2Time; // 0x00571590 0.525: the zoom into the first picture
const float krIntroTextTime = krIntroSlowDownTime + krIntroFadeTo2Time;         // 0x005716CC 0.425: the zoom into the second picture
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
const float krInvCursorFlashTime = 1.0f / krCursorMoveTime;         // 0x0057173C 2.5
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
const float krSlotHiddenY = krSlotOutY;                                // 0x005717A8 50: height of a panel with two lines of text
const float krSlotShownY = krFollowerOffset * krSlotScale;                 // 0x00571570 30: with one line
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
const CVec4F kCursorColour(1.0f, 1.0f, 1.0f, 0.3f);                     // 0x00408150 of the location's box (m_box)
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
    g_frontEnd.OpenMovieFile();
}
#include "hud/timerwidget.h"         // FormatTitleText (PrepareTrackIcons)
#include <float.h>                   // FLT_MAX
#include "app/feloadtask.h"          // the movie decoder's functions (Release)
#include "cg1/audioengine.h"         // GetOnlineMemHooks (Release)
#include <string.h>
#include "render/matrix2d.h"         // TransformPoints (FeDrawFlash)
#include "cg1/twod.h"               // g_2dCorners, Set2DTexture, Draw2DTexturedStrip
#include "cg1/wstring.h"            // IntToWStr, g_minusSign
#include "hud/takedownswidget.h"    // g_hudFontTextDraw
#include "cg1/unicode.h"            // Utf8ToUnicodeChecked (BuildSlots)
#include "score/crashmessage.h"     // FormatInt (BuildSlots)
#include <stdio.h>                  // sprintf (BuildSlots)
#include "cg1/cgsid.h"

int GetCourseStatus(int region, int course, SProfileRecord *profile);   // 0x00157B40 (profile EBX)
void FeDrawFlash(CFeFlashSprite *spr, void *ctx);                 // 0x000D77A0

// Where the medals stand in a profile, as offsets for ProfileEntryState and PickStatus (PROFILEMEDAL_ values).
enum { RACE_MEDALS = offsetof(SProfileRecord, raceMedal), CRASH_MEDALS = offsetof(SProfileRecord, crashMedal) };

// How many locations a region has on the map (9 / 12 / 7), and how many of them, the first ones, are race tracks (6 / 8 / 4);
// the others are places of crash junctions.
static __forceinline int RegionEntryCount(int region)
{
    switch (region) {
    case REGION_US: return 9;
    case REGION_EU: return 12;
    case REGION_AS: return 7;
    }
    return 0;
}

static __forceinline int RegionFullCount(int region)
{
    switch (region) {
    case REGION_US: return 6;
    case REGION_EU: return 8;
    case REGION_AS: return 4;
    }
    return 0;
}

// Both counts at once.
static __forceinline void RegionCounts(int region, int &count, int &full)
{
    switch (region) {
    case REGION_US: count = 9; break;
    case REGION_EU: count = 12; break;
    case REGION_AS: count = 7; break;
    default: count = 0; break;
    }
    switch (region) {
    case REGION_US: full = 6; break;
    case REGION_EU: full = 8; break;
    case REGION_AS: full = 4; break;
    default: full = 0; break;
    }
}

#include "frontend/freeroot.h"         // FreeRootInline (0xD9860)
#include "core/vec2init.h"

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"

// FUNCTION: 0x000d6600
// Fades a pair of the map's lines: the upright one is white with 0.35, the level one with 0.15 of the given alpha.
void FeSetPairAlpha(CFeSpritePair *pair, float alpha)
{
    CVec4 c = kFadedColour;
    c.w = alpha * kPoint35;
    pair->a->colour = c;
    c.w = alpha * kPoint15;
    pair->b->colour = c;
}

void FeOpenNamePanel(CPickSlot *slot, const CVec2 *p, float u);           // 0xD6670 (slot must be the first parameter: the order in which callers load the registers)
void __stdcall FeOpenCountPanel(const CVec2 *p, CPickSlot *slot, float u, bool flag);   // 0xD6980


extern const float g_k396EB0;                            // 0x00396EB0 320 (loadingstrip.cpp)

// FUNCTION: 0x000d6670 ?FeOpenNamePanel@@YAXPAUCPickSlot@@PBUCVec2@@M@Z
// Opens the panel with a name beside the point p of the map (in units of the map's node), u 0..1 = how far. The panel is
// 20 wider than its longest text and grows downwards in the first 0.3 of u, to 30 high with one line of text and 50 with two;
// in the rest the texts fade in. FeOpenCountPanel does the same for the other panel.
void FeOpenNamePanel(CPickSlot *slot, const CVec2 *p, float u)
{
    if (!slot->panel)
        return;
    // First the panel opens, then its texts fade in.
    float opened, textAlpha;
    if (0.3f > u) {
        opened = krInvSlideShare * u;
        textAlpha = 0.0f;
    } else {
        opened = 1.0f;
        textAlpha = (u - 0.3f) * krInvSlideRestShare;
    }
    // The point on the screen, and the side of it on which there is room.
    CGt2dFrame *map = g_widgetMgr.m_satNav.m_root;
    CVec2 point = map->pos + map->size * *p;
    float toLeft = 1.0f;
    if (slot->opensLeft < 0) {
        if (!(point.x > k320))
            toLeft = 0.0f;
    } else {
        toLeft = (float)slot->opensLeft;
    }
    CVec2 anchor;
    if (toLeft > 0.0f)
        anchor = CVec2(point.x - 5.0f, point.y + 5.0f);
    else
        anchor = CVec2(point.x + 5.0f, point.y + 5.0f);
    float textWidth, height;
    if (slot->line) {
        textWidth = MaxF(slot->name->size.x, slot->line->size.x);
        height = krSlotHiddenY;
    } else {
        textWidth = slot->name->size.x;
        height = krSlotShownY;
    }
    CVec2 from(textWidth + kTwenty, 2.0f);
    CVec2 to(textWidth + kTwenty, height);
    CVec2 size = from + (to - from) * opened;
    CVec2 pivot(toLeft, 0.0f);
    slot->panel->SetupBox(&anchor, &pivot, &size, FEBOX_FILL | FEBOX_SHADOW | FEBOX_FLAT_EDGES, 8.0f);
    slot->name->pos = CVec2(slot->panel->pos.x + kFollowerOffsetA.x, slot->panel->pos.y + kFollowerOffsetA.y);
    CVec4 textColour = g_frontEndShared.m_selected;
    textColour.w = textAlpha;
    slot->name->colour = textColour;
    if (slot->line) {
        slot->line->pos = CVec2(slot->panel->pos.x + kFollowerOffsetB.x, slot->panel->pos.y + kFollowerOffsetB.y);
        slot->line->colour = textColour;
    }
}

// FUNCTION: 0x000d6980 ?FeOpenCountPanel@@YGXPBUCVec2@@PAUCPickSlot@@M_N@Z
// The same for the panel with the counts "won / unlocked" and their icon, or with the icon alone: 50 wide, and 50 high or, with
// `flag`, 30. The two numbers stand side by side in its lower half, the icon in its middle (7 higher above numbers).
void __stdcall FeOpenCountPanel(const CVec2 *p, CPickSlot *slot, float u, bool flag)
{
    CPickCountSlot *countSlot = (CPickCountSlot *)slot;
    if (!countSlot->panel)
        return;
    float opened, contentAlpha;
    if (0.3f > u) {
        opened = krInvSlideShare * u;
        contentAlpha = 0.0f;
    } else {
        opened = 1.0f;
        contentAlpha = (u - 0.3f) * krInvSlideRestShare;
    }
    // The point on the screen. The reference sprite must be read at each use, not kept in a local.
    CVec2 anchor = g_widgetMgr.m_satNav.m_root->pos + g_widgetMgr.m_satNav.m_root->size * *p;
    float toLeft;
    if (countSlot->opensLeft < 0)
        toLeft = anchor.x > k320 ? 1.0f : 0.0f;
    else
        toLeft = (float)countSlot->opensLeft;
    if (toLeft > 0.0f)
        anchor = CVec2(anchor.x - 5.0f, anchor.y + 5.0f);
    else
        anchor = CVec2(anchor.x + 5.0f, anchor.y + 5.0f);
    CVec2 from(50.0f, 2.0f);
    CVec2 to(50.0f, flag ? krSlotShownY : krSlotHiddenY);
    CVec2 size = from + (to - from) * opened;
    CVec2 pivot(toLeft, 0.0f);
    countSlot->panel->SetupBox(&anchor, &pivot, &size, FEBOX_FILL | FEBOX_SHADOW | FEBOX_FLAT_EDGES, 8.0f);
    // "won / unlocked"
    if (countSlot->won) {
        CFeSpriteDef *label = countSlot->won;
        float width = label->size.x;
        float left = 25.0f;
        left -= (width + countSlot->unlocked->size.x) * 0.5f;
        float top = krSlotHiddenY * 0.5f - label->size.y * 0.25f;
        CVec2 offset(left, top);
        label->pos = countSlot->panel->pos + offset;
        countSlot->unlocked->pos = countSlot->panel->pos + CVec2(left + width, top + 13.0f);
        CVec4 textColour = g_frontEndShared.m_selected;
        textColour.w = contentAlpha;
        countSlot->won->colour = textColour;
        countSlot->unlocked->colour = textColour;
    }
    if (countSlot->icon) {
        CVec2 panelSize = countSlot->panel->size;
        CVec2 iconOffset(panelSize.x - countSlot->icon->size.x, panelSize.y - countSlot->icon->size.y);
        CVec4 iconColour;
        iconColour.x = 1.0f;
        iconColour.y = 1.0f;
        iconColour.z = 1.0f;
        iconColour.w = contentAlpha;
        iconOffset.x *= 0.5f;           // must be halved here, after the colour is built
        iconOffset.y *= 0.5f;
        if (countSlot->won)
            iconOffset.y -= 7.0f;
        // The test does nothing (the pointer is not null here); it must stay for the order of the x and y stores.
        (countSlot->icon ? countSlot->icon : 0)->pos = countSlot->panel->pos + iconOffset;
        countSlot->icon->colour = iconColour;
    }
}

bool IsOnCourse(int region, int entry, int course);   // 0x1579A0

void __stdcall BuildEventListEntry(void *entry, float offsetX, bool selected);   // 0xD6D20

// The file has its own inline copies of CFeSpritePool's Free and Alloc (0x1C6850); this pair is for Rebuild.
static __forceinline void FreeEntryBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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
    CFeBlock *block = TakeEntryBlock(&g_frontEndShared.m_spritePool.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

// The same free for Release and CloseEventList.
static __forceinline void FreeLayerBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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
    CFeBlockList *list = (CFeBlockList *)((char *)g_frontEndShared.m_spritePool.m_layers + off + offsetof(CFeHeapLayer, blocks));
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

// Whether any challenge of the progression data has this event's id. `count` must be a variable of the caller (NextEvent below).
static __forceinline bool ChallengeExists(CgsID id, int &count)
{
    for (int g = 0; g < g_progressionData->numSets; g++) {
        CChallengeSet *set = &g_progressionData->sets[g];
        int c = 0;                          // must be set before the count is read
        count = set->numGroups;
        for (; c < count; c++) {
            CChallengeGroup *group = &set->groups[c];
            // Must stay a guarded do-while, which reads the count twice.
            int v = 0;
            if (group->numChallenges > 0) {
                do {
                    if (group->challenges[v].stages->event == id)
                        return true;
                } while (++v < group->numChallenges);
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

static __forceinline bool IsEntryLocked(int index, bool isCrashJunction)
{
    if (index == -1)
        return false;
    if (!isCrashJunction)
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
static __forceinline void ReleaseEntrySlot(CFeSpriteDef *&slot, int layer)
{
    if (slot) {
        FreeLayerBlock(slot, layer);
        slot = 0;
    }
}

// The next race event of the map's region and location (its "course") that is in the event database.
// `count` belongs to the search of the database, but must be declared here, in front of n: that decides which of the two is read back first.
static __forceinline bool NextEvent(CB3SatNavComponent &w, int &event)
{
    int count = 0;
    for (int n = w.m_nextEvent; n < kNumEvents; n++) {
        CgsID id = EventMemberId(n);
        if (ChallengeExists(id, count)) {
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
extern bool  g_eventListBuilt;                // 0x004A1D54 (the list has been made once: m_listedJunctions is complete)
struct CTexture;

// FUNCTION: 0x000d6d20
// Builds the sprites of one row of the event list (`entryPtr`, one of m_entries): finds the location's next race event or
// crash junction, sets the icon of its medal or lock, its name, and a badge for a race that still has a car to win. The badge
// is never seen: it is made with alpha 0, and UpdateListCursor keeps it so.
// `offsetX` is how far to the right the row still is.
// When nothing is left it frees the row's sprites.
void __stdcall BuildEventListEntry(void *entryPtr, float offsetX, bool selected)
{
    CB3SatNavComponent &w = g_widgetMgr.m_satNav;
    CB3SatNavComponent::Entry *e = (CB3SatNavComponent::Entry *)entryPtr;
    int idx = (int)(((unsigned)entryPtr - (unsigned)g_widgetMgr.m_satNav.m_entries) >> 4);     // through the global: not a subtraction of w
    SProfileRecord *profile = g_profile;
    float y = (float)idx * krEntryRowPitch + krFirstEntryY;
    CVec2 pivot(0.0f, 0.5f);
    int sel;
    float labelH;
    if (selected) {
        sel = 1;
        labelH = 21.0f;
        w.m_textTime = 0.0f;
    } else {
        sel = 0;
        labelH = 19.0f;
    }
    int rowLayer = w.m_layer + 0x13;
    int badgeLayer = w.m_layer + 0x14;
    bool show = false;                              // whether this entry has something to show
    int textId = CB3SatNavComponent::NO_ENTRY_TEXT;
    int n;
    // In the records and rankings the map is used for crash junctions only.
    if (g_menuFlow.m_current) {
        CgsID page = g_menuFlow.m_current->m_id;
        if (page == kMenuStateMyBurnoutRecords || page == kMenuStateOnlineRankings) {
            if (!w.m_isCrashJunction)
                return;
        }
    }
    // While the list is made: find what belongs in this row. Later: show it again.
    if (!w.m_listBuilt) {
        if (!w.m_isCrashJunction) {
            if (!NextEvent(w, n))
                goto end;
            show = true;
            int kind = GetEventType(n);
            if (IsSpecialEventIndex(n))
                w.m_entryTexts[idx] = TEXT_SPECIAL_EVENT;
            else
                w.m_entryTexts[idx] = g_eventTexts[n].listText;
            textId = w.m_entryTexts[idx];
            e->index = n;
            n++;
            w.m_nextEvent = n;
            if (w.m_viewState == CB3SatNavComponent::VIEW_ZOOM_IN)
                w.m_kindCounts[kind]++;
        } else {
            // The next crash junction of the region that belongs to this location.
            int v = w.m_nextJunction;
            if (v < kNumCrashEventIds) {
                int id = w.m_id;
                int region = w.m_region;
                do {
                    if (IsInRegion(v, region) && IsOnCourse(region, v, id))
                        goto foundJunction;
                    v++;
                } while (v < kNumCrashEventIds);
            }
            goto end;
        foundJunction:
            show = true;
            textId = (v >= 0) ? v + TEXT_CRASH_EVENT_NAME_CAPITALS : TEXT_LOBBY_INVALID_GAME_ID;
            e->index = v;
            if (w.m_viewState == CB3SatNavComponent::VIEW_ZOOM_IN) {
                w.m_numJunctions++;
                if (!g_eventListBuilt) {
                    w.m_listedJunctions[w.m_numJunctions - 1] = v;
                    w.m_junctionCount = w.m_numJunctions;
                }
            }
            v++;
            w.m_nextEvent = v;
            w.m_nextJunction = v;
        }
    } else if (!w.m_isCrashJunction) {
        // Must be set first and then cleared: `if (textId != NO_ENTRY_TEXT) show = true` turns the branches round.
        GetEventType(e->index);
        textId = w.m_entryTexts[idx];
        show = true;
        if (textId == CB3SatNavComponent::NO_ENTRY_TEXT)
            show = false;
    } else {
        show = true;
        textId = (e->index >= 0) ? e->index + TEXT_CRASH_EVENT_NAME_CAPITALS : TEXT_LOBBY_INVALID_GAME_ID;
    }
end:
    if (show) {
        // The icon: the medal the profile has here, else locked or open.
        int index = e->index;
        int status;
        if (index == -1)
            status = PROFILEMEDAL_GOLD;
        else if (!w.m_isCrashJunction)
            status = *((signed char *)profile + RACE_MEDALS + index);
        else
            status = *((signed char *)profile + CRASH_MEDALS + index);
        int icon;
        switch (status) {
        case PROFILEMEDAL_BRONZE: icon = FEICON_TICK_BRONZE; break;
        case PROFILEMEDAL_SILVER: icon = FEICON_TICK_SILVER; break;
        case PROFILEMEDAL_GOLD: icon = FEICON_TICK_GOLD; break;
        default:
            if (IsEntryLocked(index, w.m_isCrashJunction))
                icon = FEICON_PADLOCK;
            else
                icon = FEICON_TICK_NO_MEDAL;
            break;
        }

        if (!e->icon)
            e->icon = g_frontEndShared.m_spritePool.Alloc((int)w.m_listNode, rowLayer);
        {
            // The game has a literal 26 here; only the badge below reads krEntryIconWidth / krEntryIconHeight.
            CVec2 size(26.0f, 26.0f);
            CVec2 pos(krEntryTextInsetX + offsetX, y);
            ((CFeSprite *)e->icon)->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white,
                                          (CTexture *)g_feIconTextures[icon], &g_iconRects[0].uv0,
                                          &g_iconRects[0].uv1, 0);   // 0x5576B0 / 0x5576B8
        }
        // The name.
        if (!e->label)
            e->label = g_frontEndShared.m_spritePool.Alloc((int)w.m_listNode, rowLayer);
        CFeSpriteDef *label;
        {
            CVec2 pos(krEntryLabelX + offsetX, y);
            label = e->label;       // must be read after the position is built
            label->SetupFontText(labelH, g_graphicsManager.m_font, &pos, &pivot, (const CVec4 *)&(&g_frontEndShared.colour)[sel], (const unsigned short *)g_textBank->strings[textId], DrawFeMenuText);
        }
        ShowWhole(label);

        // The badge: an open race without its gold medal that wins a car, or a Grand Prix without a medal.
        CChallengeInfo *challenge = FindEventChallenge(e->index);
        if (!w.m_isCrashJunction && challenge && icon != FEICON_PADLOCK &&
            (challenge->m_carToWin != 0 && icon != FEICON_TICK_GOLD ||
             challenge->kind == CHALLENGEKIND_SERIES && icon == FEICON_TICK_NO_MEDAL)) {
            CVec4 colour = g_frontEndShared.m_white;
            colour.w = 0.0f;
            if (!e->badge)
                e->badge = g_frontEndShared.m_spritePool.Alloc((int)w.m_listNode, badgeLayer);
            CVec2 size(krEntryIconWidth, krEntryIconHeight);
            CVec2 pos(krEntryIconX + offsetX, y);
            ((CFeSprite *)e->badge)->SetImage(&pos, &pivot, &size, &colour, (CTexture *)g_feIconTextures[FEICON_CAR_NOT_WON],
                                          &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
            return;
        }
        if (e->badge) {
            FreeLayerBlock(e->badge, badgeLayer);
            e->badge = 0;
        }
        return;
    }

    ReleaseEntrySlot(((CB3SatNavComponent::Entry *)entryPtr)->label, rowLayer);
    ReleaseEntrySlot(((CB3SatNavComponent::Entry *)entryPtr)->icon, rowLayer);
    ReleaseEntrySlot(((CB3SatNavComponent::Entry *)entryPtr)->badge, badgeLayer);
}

// FUNCTION: 0x000d7610
void CFeFlashSprite::Init(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *col,
                          float angle, int id, unsigned char icon, unsigned char outlineIcon, signed char number)
{
    p.m_icon = icon;
    p.m_outlineIcon = outlineIcon;
    p.m_number = number;
    p.m_angle = angle;
    p.m_id = id;
    p.m_outlinePhase = 0.0f;
    p.m_pulse = 0.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = *col;
    draw = FeDrawFlash;
    p.m_scale = 1.0f;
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
    p.m_scale = 1.0f;
}

// CFeFlashSprite::Init's body as an inline copy: the game has it inlined in PrepareTrackIcons and calls Init elsewhere (0xDB014, 0xDBDA0, 0xDC0B9).
static __forceinline void FlashSpriteInit(CFeFlashSprite *s, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec2 *size, const CVec4 *col, float angle, int id,
                                          unsigned char icon, unsigned char outlineIcon, unsigned char number)
{
    CFeFlashParams *p = &s->p;          // the order of the stores below must stay
    p->m_icon = icon;
    p->m_angle = angle;
    p->m_id = id;
    p->m_outlineIcon = outlineIcon;
    p->m_outlinePhase = 0.0f;
    p->m_pulse = 0.0f;
    p->m_number = number;
    s->pos = *anchor - *pivot * *size;
    s->size = *size;
    s->colour = *col;
    s->draw = FeDrawFlash;
    p->m_scale = 1.0f;                     // must go through p: the first position store comes too late otherwise
}

// FUNCTION: 0x000d7730 ?SetPhase@CFeFlashSprite@@QAEXMM@Z
// The blink at time t: m_pulse goes 0 -> 1 -> 0 over each unit (it is -1 before 0); m_outlinePhase goes 0 -> 1 once, over the
// first half unit, and then stays 1 (no outline).
void CFeFlashSprite::SetPhase(float unused, float t)
{
    float f = t - (float)(int)t;
    if (t < 0.0f) {
        p.m_pulse = -1.0f;
    } else if (f >= 0.5f) {
        p.m_pulse = (f - 1.0f) * -2.0f;
    } else {
        p.m_pulse = f * 2.0f;
    }
    if (0.5f <= t)
        p.m_outlinePhase = 1.0f;
    else
        p.m_outlinePhase = f * 2.0f;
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
// Draws a flash sprite: its outline, if it has one, which grows and fades with m_outlinePhase, the icon (1.3 times its size,
// shrinking to 1 with m_pulse; 0.8 when m_pulse is negative), and its number. Everything is scaled and turned about the centre.
void FeDrawFlash(CFeFlashSprite *spr, void *context)
{
    const CFeFlashParams *ctx = (const CFeFlashParams *)context;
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
    float angle = (0.0f - ctx->m_angle) * kDegToRad;
    CMatrix2D rot;
    rot = FlashRotation(angle);
    // The outline. A location where everything is won has none.
    if (ctx->m_outlineIcon != FLASH_NO_OUTLINE && ctx->m_icon != FEICON_RACE_HOLLOW && ctx->m_icon != FEICON_CRASH_HOLLOW) {
        float scale;
        if (0.0f > ctx->m_pulse)
            scale = 0.5f;
        else
            scale = ctx->m_outlinePhase * 2.1f + kPoint9;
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
    // The icon.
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
    // The number of the location, on its icon.
    if (ctx->m_number != FLASH_NO_NUMBER && ctx->m_icon != FEICON_GRAND_PRIX) {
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
        CFeSpriteDef &digitsRef = digits;   // (its address stays in ESI from the set-up to the draw call)
        digitsRef.SetupFontText(17.0f, g_graphicsManager.m_font, &spr->pos, &pivot, &textColour, text, (PFN_FeSpriteDraw)g_hudFontTextDraw);
        *(CVec2 *)&digitsRef.textScale = CVec2(0.8f / digitsRef.size.x, 0.8f / digitsRef.size.y);
        CVec2 mid;
        mid = spr->pos + spr->size * 0.5f;
        CVec2 *digitsSize = &digitsRef.size;
        *digitsSize = *digitsSize * k;
        digitsRef.pos = mid - digitsRef.size * 0.5f;
        digitsRef.draw(&digitsRef, &digitsRef.invSize);
    }
}
// FUNCTION: 0x000d7e00 ?FeSetPulseRect@@YAXPAUCFeFlashSprite@@PBUCVec2@@1M@Z
// A marker that opens (t = 0..1): it grows from 0.2 to its full `size` about `anchor` and fades in with t.
// The colour copy must be the first statement.
void FeSetPulseRect(CFeFlashSprite *spr, const CVec2 *anchor, const CVec2 *size, float t)
{
    CVec4 c = g_frontEndShared.m_white;
    float s = t * 0.8f + kFifth;
    CVec2 sz = *size * s;
    CVec2 half = sz * 0.5f;
    CVec2 p = *anchor - half;
    c.w = t;
    spr->colour = c;
    spr->pos = p;
    spr->size = sz;
}

// FUNCTION: 0x000d7f00 ?Init@CB3SatNavComponent@@QAEXXZ
// Clears the sprite pointers and, for each region, the location last chosen. The groups at +0x30 and +0x1F0 must stay loops.
void CB3SatNavComponent::Init()
{
    Register(0x15);
    m_grid = 0;
    m_root = 0;
    m_box = 0;
    m_introQuad = 0;
    m_barShade = 0;
    m_titleBar = 0;
    m_mapTiles[0] = 0;
    m_mapTiles[1] = 0;
    m_mapTiles[2] = 0;
    m_mapTiles[3] = 0;
    m_mapTiles[4] = 0;
    m_mapTiles[5] = 0;
    for (int i = 0; i < 4; i++)
        ((CFeSprite **)m_cursorLines)[i] = 0;
    for (int i = 0; i < 12; i++)
        m_icons[i] = 0;
    m_flash = 0;
    m_listNode = 0;
    m_edgeShade = 0;
    m_edgeLine = 0;
    m_listImage = 0;
    m_listGrid = 0;
    m_titlePanel = 0;
    m_titleText = 0;
    m_selectBar = 0;
    m_nameSlots[0].panel = 0;
    m_nameSlots[0].name = 0;
    m_nameSlots[0].line = 0;
    m_nameSlots[1].panel = 0;
    m_nameSlots[1].name = 0;
    m_nameSlots[1].line = 0;
    m_nameSlots[2].panel = 0;
    m_nameSlots[2].name = 0;
    m_nameSlots[2].line = 0;
    m_nameSlots[3].panel = 0;
    m_nameSlots[3].name = 0;
    m_nameSlots[3].line = 0;
    Entry *e = m_entries;
    for (int n = 12; n; n--, e++) {
        e->label = 0;
        e->icon = 0;
    }
    for (int i = 0; i < 12; i++)
        m_newLabels[i] = 0;
    for (int i = 0; i < 5; i++)
        m_trackSprites[i] = 0;
    m_regionId[0] = -1;
    m_regionId[1] = -1;
    m_regionId[2] = -1;
    m_regionIsCrashJunction[0] = false;
    m_regionIsCrashJunction[1] = false;
    m_regionIsCrashJunction[2] = false;
    m_shownEvent = -1;
}
CChallengeInfo *FindCrashEventChallenge(int index);     // 0x157760 (assets_008)

// The profile's medal for an event (3 = gold); entry -1 counts as gold.
static __forceinline int ProfileEntryState(const signed char *profile, int base, int entry)
{
    if (entry == -1)
        return PROFILEMEDAL_GOLD;
    return profile[base + entry];
}

// FUNCTION: 0x000d80e0 ?CountEvents@CB3SatNavComponent@@QAEHHH@Z
// Fills the slot's list with the events of its location (race events when it is one of the region's first ones, the race
// tracks; crash junctions otherwise) and counts how many of them are unlocked, won with gold (+0x7FC) and still have a
// car to win (+0x86C; also a Grand Prix without a medal, and a crash junction with a car even when it has gold). Returns the
// unlocked count.
int CB3SatNavComponent::CountEvents(int region, int slot)
{
    CONV_STACK(slot);
    int unlocked = 0;
    signed char *profile = (signed char *)g_profile;
    CgsID event;
    int s = slot;
    m_numUnlocked[s] = m_numGold[s] = 0;
    m_numWithCar[s] = 0;
    m_numEntries[s] = 0;
    int course = m_ids[region][s];
    int courseCount;
    switch (region) {
    case REGION_US: courseCount = 6; break;
    case REGION_EU: courseCount = 8; break;
    case REGION_AS: courseCount = 4; break;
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
            m_locationEntries[s][m_numEntries[s]] = i;
            m_numEntries[s]++;
            if (IsEventLocked(i))
                continue;
            unlocked++;
            m_numUnlocked[s] = unlocked;
            if (ProfileEntryState(profile, RACE_MEDALS, i) == PROFILEMEDAL_GOLD)
                m_numGold[s]++;
            CChallengeInfo *challenge = FindEventChallenge(i);
            if (!challenge)
                continue;
            if (challenge->m_carToWin != 0 && ProfileEntryState(profile, RACE_MEDALS, i) != PROFILEMEDAL_GOLD)
                m_numWithCar[s]++;
            else if (challenge->kind == CHALLENGEKIND_SERIES && ProfileEntryState(profile, RACE_MEDALS, i) < PROFILEMEDAL_BRONZE)
                m_numWithCar[s]++;
        }
    } else {
        for (; i < kNumCrashEventIds; i++) {
            char name[16];
            CgsIDToString(g_crashEventIds[i], name);
            switch (region) {
            case REGION_US:
                if (name[6] != 'U')
                    continue;
                break;
            case REGION_EU:
                if (name[6] == 'E')
                    break;
                continue;
            case REGION_AS:
                if (name[6] == 'A')
                    break;
                continue;
            default:
                continue;
            }
            if (!IsOnCourse(region, i, course))
                continue;
            m_locationEntries[s][m_numEntries[s]] = i;
            m_numEntries[s]++;
            if (IsCrashEventLocked(i))
                continue;
            unlocked++;
            m_numUnlocked[s] = unlocked;
            if (ProfileEntryState(profile, CRASH_MEDALS, i) == PROFILEMEDAL_GOLD)
                ++m_numGold[s];
            CChallengeInfo *challenge = FindCrashEventChallenge(i);
            if (challenge) {
                if (challenge->m_carToWin != 0)
                    m_numWithCar[s]++;
            }
        }
    }
    return unlocked;
}

// FUNCTION: 0x000d8400 ?RefreshStatus@CB3SatNavComponent@@QAEXXZ
// Works out the status of every location of the current region again (COURSE_LOCKED .. COURSE_DONE). COURSE_NEW and
// COURSE_NEW_GRAND_PRIX are both marked "NEW".
void CB3SatNavComponent::RefreshStatus()
{
    CONV_STACK_THIS();
    SProfileRecord *profile = (SProfileRecord *)g_profile;
    int count, full;
    RegionCounts(m_region, count, full);
    for (int i = 0; i < count; i++) {
        int id = m_ids[m_region][i];
        if (id < full)
            m_status[i] = GetRegionCourseStatus(m_region, id, profile);
        else
            m_status[i] = GetCourseStatus(m_region, id, profile);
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
// CFeSpritePool::Alloc (0x1C6850), inlined.
static __forceinline CFeSpriteDef *PickAlloc(int parent, int layer)
{
    CFeBlock *block = PickTakeBlock(&g_frontEndShared.m_spritePool.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}
// PickAlloc with the layer as a byte offset into the layer table, which the caller works out once per iteration.
static __forceinline CFeSpriteDef *PickAllocAtOffset(int parent, int off)
{
    CFeBlock *block = PickTakeBlock((CFeBlockList *)((char *)g_frontEndShared.m_spritePool.m_layers + off + offsetof(CFeHeapLayer, blocks)));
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

// An image sprite of the map: the CFeSprite rectangle, the uv rectangle at +0x20 and the texture at +0x30.
struct SPickImage
{
    CVec2 pos;                          // +0x00
    CVec2 size;                         // +0x08
    CVec4 colour;                       // +0x10
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    struct CTexture *tex;               // +0x30
    int   palette;                         // +0x34
    char  m_pad38[4];
    PFN_FeSpriteFn draw;                // +0x3C
};

// The set-up of one image sprite of the map. All arguments are formed before the first store, last one first.
static __forceinline void PickPlaceImage(SPickImage *img, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour,
                                         struct CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    img->tex = tex;
    img->palette = 0;
    img->uv0 = uv0;
    img->uv1 = uv1;
    ((CFeSprite *)img)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}

// The same for the pattern of small tiles (m_grid, m_listGrid), where +0x34 must be stored after the two uv corners.
static __forceinline void PickPlaceImageUvFirst(SPickImage *img, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour,
                                                struct CTexture *tex, const CVec2 &uv0, const CVec2 &uv1)
{
    img->tex = tex;
    img->uv0 = uv0;
    img->uv1 = uv1;
    AssignRef(img->palette, 0);
    ((CFeSprite *)img)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)Draw2DImage);
}

extern const unsigned char g_pickKindIdx[];     // 0x0039F990 per layout row: index into g_pickKindMode
extern const int g_pickKindMode[];              // 0x0039F978 the icon of the kind: FEICON_RACE = a location with race events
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
    case REGION_US: return 0;
    case REGION_EU: return 9;
    case REGION_AS: return 9 + 12;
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
extern const int           g_pickKindMode[];    // 0x0039F978 (FEICON_RACE = race events)

// FUNCTION: 0x000d8530?Prepare@CB3SatNavComponent@@QAE_NHHH@Z
// Opens the map of region `newRegion`: resets the state, numbers the region's locations (race tracks from 0, crash junctions
// behind them), chooses the location to start on (that of a new event, of the kind last played), then
// builds the sprites: the box of a location (still invisible), the six tiles of the map, the two bars, the lines of the cursor, the icons of
// the locations and the outline. Returns true. `kind`: OPEN_MAP starts with the map and its intro, otherwise the location's
// list is open at once. `start` is one of START_NEW ..
bool CB3SatNavComponent::Prepare(int kind, int newRegion, int start)
{
    CONV_STACK(kind);
    CONV_STACK(newRegion);
    CONV_STACK(start);
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    int outlineLayer = m_layer + 5;
    int titleBarLayer = m_layer + 0xE;
    int gridLayer = m_layer + 6;
    int mapLayer = m_layer + 4;
    int cursorLayer = m_layer + 7;
    SProfileRecord *profile = g_profile;
    int off = 0, gridLayerOffset = 0, titleBarLayerOffset = 0;               // byte offsets into the layer table; must be declared here
    bool anyJunction = false;
    bool anyRace = false;
    g_eventListBuilt = false;
    m_fadeIcons = true;
    // Three zeros must be read back from the fields just cleared: it gives no code of its own, but the store into
    // m_regionIsCrashJunction below comes out differently without it.
    m_showCount = m_0B;
    m_clock = 0.0f;
    m_blinkTime = m_clock;
    m_outlineChanged = 0;
    m_6fc = m_outlineChanged;
    m_region = newRegion;
    m_nextEvent = 0;
    m_listBuilt = 0;
    m_numLocations = 0;
    m_718 = 0;
    m_index = 0;
    m_260 = 0;
    m_slotText = 0;
    m_nextJunction = 0;
    m_junctionPos = 0;
    m_junctionCount = 0;
    if (start != START_KEEP_LOCATION)
        m_isCrashJunction = false;
    memset(m_kindCounts, 0, sizeof(m_kindCounts));
    // Number the locations: race tracks from 0, crash junctions behind them.
    int count = RegionEntryCount(m_region);     // two calls, with nextTrackNumber set between them: must stay so
    int nextTrackNumber = 0;
    int full = RegionFullCount(m_region);
    int nextJunctionNumber = full;
    for (int i = 0; i < count; i++) {
        int row = PickRegionBase(m_region) + i;
        if (g_pickKindMode[g_pickKindIdx[row]] == FEICON_RACE) {
            m_ids[m_region][i] = nextTrackNumber;
            nextTrackNumber++;
            anyRace = true;
        } else {
            m_ids[m_region][i] = nextJunctionNumber;
            nextJunctionNumber++;
            anyJunction = true;
        }
        CountEvents(m_region, i);
    }
    PickRefreshStatus(this);
    // Choose the location to start on: that of a new race or a new crash event, whichever kind was played last.
    if (start != START_KEEP_LOCATION) {
        m_last = -1;
        m_pos = -1;
        bool tryJunction = false;
        if (profile->lastWasRace || !anyJunction) {
            if (anyRace) {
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
                tryJunction = anyJunction;
            }
        } else {
            tryJunction = true;
        }
        if (tryJunction) {
            int best = HighestCrashEventRank();
            for (int v = 0; v < kNumCrashEventIds; v++) {
                char name[16];
                CgsIDToString(g_crashEventIds[v], name);
                switch (m_region) {
                case REGION_US:
                    if (name[6] != 'U')
                        continue;
                    break;
                case REGION_EU:
                    if (name[6] == 'E')
                        break;
                    continue;
                case REGION_AS:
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
        // Nothing is new: the location chosen last time in this region, else the first one with something open.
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
                    if (m_status[m_pos]) {
                        m_id = m_ids[m_region][m_pos];
                        int pos = m_pos;
                        m_isCrashJunction = g_pickKindMode[g_pickKindIdx[PickRegionBase(m_region) + pos]] != FEICON_RACE;
                        break;
                    }
                    m_pos++;
                }
            picked:;
            } else {
                m_pos = IndexOfId(id);
                m_isCrashJunction = m_regionIsCrashJunction[region];
            }
            // Its first event.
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
        m_regionIsCrashJunction[m_region] = m_isCrashJunction;
    } else {
        m_id = m_ids[m_region][m_pos];
    }
    m_stateTime = 0.0f;
    m_slotTime = 0.0f;
    m_moveTime = 0.0f;
    // Make the sprites, from the back to the front.
    gridLayerOffset = gridLayer * sizeof(CFeHeapLayer);         // used again by the allocations below
    ((CFeHeapLayer *)((char *)g_frontEndShared.m_spritePool.m_layers + gridLayerOffset))->mode = 0x10;
    titleBarLayerOffset = titleBarLayer * sizeof(CFeHeapLayer);
    ((CFeHeapLayer *)((char *)g_frontEndShared.m_spritePool.m_layers + titleBarLayerOffset))->mode = 8;
    g_entryViewTime = 0.0f;
    CGt2dFrame *node = PickAddChild(root);
    m_root = node;
    {
        CGt2dFrame *active = m_root;      // must be read back: the game sets the node's fields twice
        active->pos.x = 0.0f;
        active->pos.y = 0.0f;
        active->size.x = 1.0f;
        active->size.y = 1.0f;
        active->colour.x = 1.0f;
        active->colour.y = 1.0f;
        active->colour.z = 1.0f;
        active->colour.w = 1.0f;
    }
    m_box = PickAlloc((int)m_root, cursorLayer);
    m_mapScale = CVec2(0.41666666f, 0.40625f);
    int parent;                             // must be one variable for the three reads
    int mapLayerOffset = mapLayer * sizeof(CFeHeapLayer);   // must be a second variable, worked out in front of the loop
    for (int i = 0; i < 2; i++) {           // two rows of three tiles at +0x164
        off = mapLayerOffset;
        parent = (int)m_root;
        m_mapTiles[i * 3] = (CFeSprite *)PickAllocAtOffset(parent, off);
        parent = (int)m_root;
        m_mapTiles[i * 3 + 1] = (CFeSprite *)PickAllocAtOffset(parent, off);
        parent = (int)m_root;
        m_mapTiles[i * 3 + 2] = (CFeSprite *)PickAllocAtOffset(parent, off);
    }
    m_barShade = PickAllocAtOffset((int)root, titleBarLayerOffset);
    m_titleBar = PickAllocAtOffset((int)root, titleBarLayerOffset);
    {
        CVec4 black;
        black.x = 0.0f;
        black.y = 0.0f;
        black.z = 0.0f;
        black.w = 0.0f;
        ((CFeSprite *)m_box)->Place(CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(640.0f, 480.0f), black, Draw2DSprite);
    }
    for (int i = 0; i < 2; i++) {
        for (int k = 0; k < 3; k++) {
            int t = i * 3 + k;
            SPickImage *img = (SPickImage *)m_mapTiles[t];
            CVec2 *uv = &img->uv0;                  // +0x20 .. +0x34 must all go through this one pointer
            ((int *)uv)[4] = (int)g_feIconTextures[g_pickBgIcons[m_region * 6 + t]];    // tex
            ((int *)uv)[5] = 0;                     // palette
            uv[0] = g_iconRects[0].uv0;             // 0x5576B0..0x5576BC
            uv[1] = g_iconRects[0].uv1;
            ((CFeSprite *)img)->Place(CVec2((float)k * 512.0f, (float)i * 512.0f), CVec2(0.0f, 0.0f), CVec2(512.0f, 512.0f),
                                      g_frontEndShared.m_white, (PFN_FeSpriteFn)Draw2DImage);
        }
    }
    PickPlaceImage((SPickImage *)m_titleBar, CVec2(0.0f, krContentOuterHeight), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krTitleBarHeight),
                   g_frontEndShared.m_white, g_backdropTexture, kHelpRowArea.uv0, kHelpRowArea.uv1);
    {
        SPickImage *quad = (SPickImage *)m_barShade;
        ((float *)quad)[0xC] = 0.0f;                // the icon quad keeps two floats in +0x30 / +0x34 instead of a texture
        ((float *)quad)[0xD] = 1.0f;
        quad->uv0 = kBottomFadeArea.uv0;
        quad->uv1 = kBottomFadeArea.uv1;
        ((CFeSprite *)quad)->Place(CVec2(0.0f, krContentHeight), CVec2(0.0f, 0.0f), CVec2(krMenuTotalWidth, krHelpBarRowHeight),
                                   g_frontEndShared.m_white, (PFN_FeSpriteFn)DrawFeBackgroundQuad);
    }
    m_grid = PickAllocAtOffset((int)root, gridLayerOffset);
    PickPlaceImageUvFirst((SPickImage *)m_grid, CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krScrollPixelsX, krTileGridSizeY), g_frontEndShared.m_colourF0,
                   g_gridTexture, CVec2(krOneOverTilePixels, krOneOverTilePixels), CVec2(krBackdropColumns - krOneOverTilePixels, krTileMapCellsY - krOneOverTilePixels));
    {
        // The outline of the starting location's track. ONLY-MATCHING: a byte offset, and equal arms on the id.
        int location = m_id;
        int off = (PickRegionBase(m_region) + (location ? location : location)) * sizeof(g_locationPaths[0]);
        m_outlineList.m_items = ((SLocationPath *)((char *)g_locationPaths + off))->items;
        m_outlineList.m_count = ((SLocationPath *)((char *)g_locationPaths + off))->count;
        m_outlineList.m_flatness = 1.0f;
        m_outlineList.m_thickness = 10.0f;
        m_outline = (SUiPanel *)PickAlloc((int)m_root, outlineLayer);
        CVec4 tint;
        tint.x = 1.0f;
        tint.y = 1.0f;
        tint.z = 1.0f;
        tint.w = 1.0f;
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        m_outline->Init(&origin, &scale, &tint, -kFifth, (int)g_feIconTextures[FEICON_TRACK_GLOW],
                                     &m_outlineList);
    }
    {
        for (int n = 0; n < 2; n++) {
            CFeSpriteDef **bar = (CFeSpriteDef **)&m_cursorLines[0].b + n * 2;   // must be indexed, not stepped
            off = cursorLayer << 4;             // * sizeof(CFeHeapLayer); must be written as a shift
            bar[-1] = PickAllocAtOffset((int)m_root, off);
            bar[0] = PickAllocAtOffset((int)m_root, off);
            ((CFeSprite *)bar[-1])->Place(CVec2(krCursorStartX, 0.0f), CVec2(0.0f, 0.0f), CVec2(12.0f, krCrossHairHeight), kFadedColour, Draw2DSprite);
            ((CFeSprite *)bar[0])->Place(CVec2(0.0f, krCursorStartY), CVec2(0.0f, 0.0f), CVec2(krCrossHairWidth, 6.0f), kFadedColour, Draw2DSprite);
        }
    }
    // Start with the flight down to the map, or in the list of the location's events.
    if (kind == OPEN_MAP) {
        PrepareTrackIcons();
        AssignRef(m_viewState, VIEW_INTRO);
        m_zoomScale.x = 1.0f;
        m_zoomScale.y = 1.0f;
        m_zoomOffset.x = 0.0f;
        m_zoomOffset.y = 0.0f;
        OpenIntro();
        m_cursor.x = krCursorStartX;
        m_cursor.y = krCursorStartY;
        g_frontEnd.m_movie.m_worldMapMoving = false;
        switch (start) {
        case START_NEW:
        case START_KEEP_LOCATION:
            UpdateZoom(0.0f, true);
            break;
        case START_ZOOMED:
            UpdateZoom(krBoxTotalTime, false);
            break;
        }
    } else {
        OpenEntryView();
        OpenLocation();
        m_viewState = VIEW_EVENT_LIST;
        switch (start) {
        case START_NEW:
            UpdateZoom(0.0f, true);
            break;
        case START_ZOOMED:
            UpdateZoom(krBoxTotalTime, false);
            break;
        case START_KEEP_LOCATION:
            UpdateZoom(krBoxTotalTime, false);
            break;
        }
    }
    m_714 = 0.0f;
    UpdateTrackIconsAnim(0.0f);
    UpdateTrackOutline(0.0f);
    m_outlineChanged = 1;
    return true;
}
extern float g_fe4A1D68;                // 0x004A1D68

extern void *g_junctionMovieSprite;                // 0x004A1D58 (a sprite of layer + 8: the junction's preview film)

// FUNCTION: 0x000d9730 ?UpdateFrame@CB3SatNavComponent@@
// Per-frame update (the argument is the frame time, a float in an int slot). In VIEW_INTRO the intro runs. After it,
// while the screen is shown, Update; while the screen fades out, the panels fade and a junction's preview film is replaced by
// the menus' background movie (number 0x1A, D:\tracks\_FEMain.xmv), waiting until that one is open (loader state 0x17). In
// every fade the map's alpha follows the screen's.
void CB3SatNavComponent::UpdateFrame(int arg)
{
    if (!m_viewState) {
        UpdateIntro(*(float *)&arg);
        return;
    }
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_SHOWN:
        Update(*(float *)&arg);
        return;
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK:
        FadeOutSlots(arg);
        if (g_frontEnd.m_movieNumber != FEMOVIE_MENU_BACKGROUND) {
            if (g_junctionMovieSprite) {
                g_frontEndShared.m_spritePool.Free(m_layer + 8, g_junctionMovieSprite);
                g_junctionMovieSprite = 0;
            }
            g_frontEnd.CloseMovie();
            g_frontEnd.StopMovieSound();
            g_frontEnd.m_movieNumber = FEMOVIE_MENU_BACKGROUND;
            bool idle = false;          // must stay a loop on a flag, not `while (state != 0x17)`
            while (!idle) {
                if (g_frontEnd.m_movieState == MOVIESTATE_DONE)
                    idle = true;
                else
                    WidgetStreamPoll();
            }
        }
        g_frontEnd.m_movie.m_worldMapMoving = false;
        // fall through
    case CFrontEndShared::PHASE_FADE_IN:
        {
            CGt2dFrame *node = m_root;
            CVec4 c = node->colour;
            c.w = g_frontEndShared.m_progress;
            node->colour = c;
        }
        break;
    }
}

extern void *g_junctionMarkerSprite;             // 0x004A1D50 (a sprite of layer + 8: the junction's marker)
extern void (*g_onlineFree)(void *mem);                // 0x007593D8
extern CFeStreamBuffer *g_memHookOwner;                // 0x004A1ED8

extern void *g_junctionMarkerSprite;                // 0x004A1D50

// FUNCTION: 0x000d9860 ?Release@CB3SatNavComponent@@UAEXXZ
// Closes the map: frees all its sprites, then stops the preview film of a crash junction (CB3FrontEnd::CloseMovie and
// CFeStreamBuffer::Release expanded; film 0x1A is the menus' background movie) and waits until the background movie
// runs again (loader state 0x17). The order of the statements and declarations at the top must stay.
void CB3SatNavComponent::Release()
{
    m_active = false;
    int captionLayer = m_layer + 9;
    int outlineLayer = m_layer + 5;
    int mapLayer = m_layer + 4;
    int cursorLayer = m_layer + 7;
    int iconLayer = m_layer + 8;
    int titleBarLayer = m_layer + 0xE;
    int flashLayer = m_layer + 0xD;
    if (m_grid) {
        g_frontEndShared.m_spritePool.Free(m_layer + 6, m_grid);
        m_grid = 0;
    }
    if (m_barShade) {
        FreeLayerBlock(m_barShade, titleBarLayer);
        m_barShade = 0;
    }
    if (m_titleBar) {
        FreeLayerBlock(m_titleBar, titleBarLayer);
        m_titleBar = 0;
    }
    void **p = (void **)m_mapTiles;
    for (int n = 6; n; n--, p++) {
        if (*p) {
            FreeLayerBlock(*p, mapLayer);
            *p = 0;
        }
    }
    if (m_box) {
        FreeLayerBlock(m_box, cursorLayer);
        m_box = 0;
    }
    if (m_root) {
        FreeRootInline((CFeSpriteDef *)m_root);
        m_root = 0;
    }
    int cursorLayerOffset = cursorLayer * sizeof(CFeHeapLayer);
    void **q = (void **)&m_cursorLines[0].b;
    for (int n = 2; n; n--, q += 2) {
        FreeLayerBlockAtOffset(q[-1], cursorLayerOffset);
        q[-1] = 0;
        FreeLayerBlockAtOffset(q[0], cursorLayerOffset);
        q[0] = 0;
    }
    p = (void **)m_icons;
    for (int n = 12; n; n--, p++) {
        if (*p) {
            FreeLayerBlock(*p, iconLayer);
            *p = 0;
        }
    }
    if (m_flash) {
        FreeLayerBlock(m_flash, flashLayer);
        m_flash = 0;
    }
    if (m_listNode)
        CloseEventList();
    FreeSlots();
    if (m_outline) {
        FreeLayerBlock(m_outline, outlineLayer);
        m_outline = 0;
    }
    p = (void **)m_newLabels;
    for (int n = 12; n; n--, p++) {
        if (*p) {
            FreeLayerBlock(*p, captionLayer);
            *p = 0;
        }
    }
    if (g_junctionMarkerSprite) {
        FreeLayerBlock(g_junctionMarkerSprite, iconLayer);
        g_junctionMarkerSprite = 0;
    }
    if (g_junctionMovieSprite) {
        FreeLayerBlock(g_junctionMovieSprite, iconLayer);
        g_junctionMovieSprite = 0;
    }
    if (m_trackSprites[0]) {
        FreeLayerBlock(m_trackSprites[0], iconLayer);
        m_trackSprites[0] = 0;
    }
    if (m_trackSprites[1]) {
        FreeLayerBlock(m_trackSprites[1], iconLayer);
        m_trackSprites[1] = 0;
    }
    if (m_trackSprites[2]) {
        FreeLayerBlock(m_trackSprites[2], iconLayer);
        m_trackSprites[2] = 0;
    }
    if (m_trackSprites[3]) {
        FreeLayerBlock(m_trackSprites[3], iconLayer);
        m_trackSprites[3] = 0;
    }
    if (m_trackSprites[4]) {
        FreeLayerBlock(m_trackSprites[4], iconLayer);
        m_trackSprites[4] = 0;
    }
    // A junction's preview film was playing: close it and wait until the menus' background movie is open.
    CB3FrontEnd *frontEnd = &g_frontEnd;
    if (frontEnd->m_movieNumber != FEMOVIE_MENU_BACKGROUND) {
        if (frontEnd->m_movieState != MOVIESTATE_CLOSED) {
            XMVDecoder_TerminateImmediately(frontEnd->m_movie.m_decoder);
            frontEnd->m_movie.m_paused = true;
            while (!frontEnd->m_movie.m_finished)
                frontEnd->m_movie.Update();
            frontEnd->m_movie.Close();
            CFeStreamBuffer *buf = &frontEnd->m_buffer;
            if (buf == g_memHookOwner) {
                *GetOnlineMemHooks() = g_defaultMemHooks;
                g_memHookOwner = 0;
            }
            void **data = &buf->m_buf;
            if (*data) {
                g_onlineFree(*data);
                *data = 0;
            }
            buf->m_base = 0;
            buf->m_end = 0;
            buf->m_cur = 0;
            buf->m_used = 0;
        }
        frontEnd->m_movieState = MOVIESTATE_CLOSED;
        g_frontEnd.StopMovieSound();
        frontEnd->m_movieNumber = FEMOVIE_MENU_BACKGROUND;
        bool idle = false;
        while (!idle) {
            if (frontEnd->m_movieState == MOVIESTATE_DONE)
                idle = true;
            else
                WidgetStreamPoll();
        }
    }
    g_frontEnd.m_movie.m_worldMapMoving = false;
    m_listBuilt = false;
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
static __forceinline void PlaceNewLabel(CB3SatNavComponent *w, CFeSpriteDef **captionSlot, int layer, CVec2 &pt, float rev)
{
    if (!*captionSlot)
        *captionSlot = g_frontEndShared.m_spritePool.Alloc((int)w->m_root, layer);
    if (rev > 0.0f) {                   // both components must be written in each arm
        pt.x -= 35.0f;
        pt.y -= 15.0f;
    } else {
        pt.x += 35.0f;
        pt.y -= 15.0f;
    }
    wchar_t *text = (wchar_t *)w->m_newText;
    FormatTitleText(text, (const wchar_t *)g_textBank->strings[TEXT_NEW], 0x20, false);
    CVec2 pivot(rev, 1.0f);
    ((CHudSprite *)*captionSlot)->SetPromptText(g_graphicsManager.m_font, &pt, &pivot, &g_frontEndShared.m_white, 1, 2, 0, 60.0f, text, 0, FLT_MAX);
}

extern const unsigned char g_pickReverse[];     // 0x0039FA20 (per layout row: slot direction flag)

// FlashSpriteInit for PrepareTrackIcons, with the icon codes as ints and another order of the stores, which must stay.
static __forceinline void EntryFlashInit(CFeFlashSprite *s, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                         const CVec4 *col, float angle, int id, int icon, int outlineIcon, int number)
{
    CFeFlashParams *p = &s->p;
    p->m_icon = (unsigned char)icon;
    p->m_outlineIcon = (unsigned char)outlineIcon;
    p->m_id = id;
    p->m_angle = angle;
    p->m_outlinePhase = 0.0f;
    p->m_pulse = 0.0f;
    p->m_number = (unsigned char)number;
    s->pos = *anchor - *pivot * *size;
    s->size = *size;
    s->colour = *col;
    s->draw = FeDrawFlash;
    s->p.m_scale = 1.0f;
}

// The flash sprite of a location with races (ids below `full`) and, in EntryFlashOther, of a crash junction. Must stay two functions.
static __forceinline void EntryFlashCourse(CB3SatNavComponent *w, CFeSpriteDef **slot, CFeSpriteDef **captionSlot, int i,
                                           int id, int tag, int iconLayer, int captionLayer, CVec2 &pt, CVec2 &size)
{
    if (!*slot)
        *slot = g_frontEndShared.m_spritePool.Alloc((int)w->m_root, iconLayer);
    pt = LayoutPointOff(w->m_region, i);
    float rev = (float)(signed char)g_pickReverse[LayoutBase(w->m_region) + i];
    int icon = FEICON_RACE, outlineIcon = FEICON_RACE_PULSE;
    CVec4 white;
    white.w = white.z = white.y = white.x = 1.0f;
    size = kEntrySize;
    switch (w->m_status[i]) {
    case COURSE_DONE:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        icon = FEICON_RACE_HOLLOW;
        break;
    case COURSE_NEW_GRAND_PRIX:
        icon = FEICON_GRAND_PRIX;
        outlineIcon = FEICON_GRAND_PRIX_PULSE;
        break;
    case COURSE_OPEN:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        break;
    }
    EntryFlashInit((CFeFlashSprite *)*slot, &pt, &CVec2(0.5f, 0.5f), &size, &white, 0.0f, id, icon, outlineIcon, (unsigned char)(tag + id));
    int now = w->m_status[i];
    if (now == COURSE_NEW || now == COURSE_NEW_GRAND_PRIX)
        PlaceNewLabel(w, captionSlot, captionLayer, pt, rev);
}

static __forceinline void EntryFlashOther(CB3SatNavComponent *w, CFeSpriteDef **slot, CFeSpriteDef **captionSlot, int i,
                                          int id, int iconLayer, int captionLayer, CVec2 &pt, CVec2 &size)
{
    if (!*slot)
        *slot = g_frontEndShared.m_spritePool.Alloc((int)w->m_root, iconLayer);
    pt = LayoutPointOff(w->m_region, i);
    float rev = (float)(signed char)g_pickReverse[LayoutBase(w->m_region) + i];
    int icon = FEICON_CRASH;
    CVec4 white;
    white.w = white.z = white.y = white.x = 1.0f;
    size = kEntrySize;
    switch (w->m_status[i]) {
    case COURSE_DONE:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        icon = FEICON_CRASH_HOLLOW;
        break;
    case COURSE_OPEN:
        size = CVec2(kEntrySize.x * 0.5f, kEntrySize.y * 0.5f);
        break;
    }
    EntryFlashInit((CFeFlashSprite *)*slot, &pt, &CVec2(0.5f, 0.5f), &size, &white, 0.0f, id, icon, FEICON_CRASH_PULSE, FLASH_NO_NUMBER);
    int now = w->m_status[i];
    if (now == COURSE_NEW || now == COURSE_NEW_GRAND_PRIX)
        PlaceNewLabel(w, captionSlot, captionLayer, pt, rev);
}

// The number shown on the first location of a region.
static __forceinline int RegionFirstTag(int region)
{
    return region == REGION_EU ? 7 : (region == REGION_AS ? 15 : 1);
}

// A location with nothing unlocked (COURSE_LOCKED) gives back both its sprites, icon and "NEW".
static __forceinline void ReleaseEntrySlots(CFeSpriteDef **slot, CFeSpriteDef **captionSlot, int iconLayer, int captionLayer)
{
    if (*slot) {
        g_frontEndShared.m_spritePool.Free(iconLayer, *slot);
        *slot = 0;
    }
    if (*captionSlot) {
        g_frontEndShared.m_spritePool.Free(captionLayer, *captionSlot);
        *captionSlot = 0;
    }
}

extern const unsigned char g_pickReverse[];     // 0x0039FA20 (per layout row: slot direction flag)

// FUNCTION: 0x000da0b0 ?PrepareTrackIcons@CB3SatNavComponent@@QAEXXZ
// Makes the icons of the region's locations (+0x18C) and their "NEW" captions (+0x1C0) again: a location with something
// unlocked gets an icon at its place on the map (which one depends on the status, and on whether it is a race track, which has
// a number, or a place of crash junctions); one with a new event also gets the caption. The others up to 12 are freed.
void CB3SatNavComponent::PrepareTrackIcons()
{
    CONV_STACK_THIS();
    int iconLayer = m_layer + 8;
    int captionLayer = m_layer + 9;
    m_numLocations = RegionEntryCount(m_region);
    int full = RegionFullCount(m_region);
    int tag = RegionFirstTag(m_region);
    CVec2 size, pt;     // must be shared by both arms
    for (int i = 0; i < m_numLocations; i++) {
        CFeSpriteDef **slot = (CFeSpriteDef **)&m_icons[i];
        CFeSpriteDef **captionSlot = slot + 13;       // m_newLabels[i]
        int id = m_ids[m_region][i];
        // Must stay one chain with one release for both kinds.
        if (id < full && m_status[i])
            EntryFlashCourse(this, slot, captionSlot, i, id, tag, iconLayer, captionLayer, pt, size);
        else if (id >= full && m_status[i])
            EntryFlashOther(this, slot, captionSlot, i, id, iconLayer, captionLayer, pt, size);
        else
            ReleaseEntrySlots(slot, captionSlot, iconLayer, captionLayer);
    }
    for (int n = m_numLocations; n < 12; n++) {
        if (m_icons[n]) {
            FreeLayerBlock(m_icons[n], iconLayer);
            m_icons[n] = 0;
        }
        if (m_newLabels[n]) {
            FreeLayerBlock(m_newLabels[n], captionLayer);
            m_newLabels[n] = 0;
        }
    }
}

// FUNCTION: 0x000da910 ?UpdateTrackIconsAnim@CB3SatNavComponent@@QAEXM@Z
// The locations' icons while the cursor moves on (t = 0..1) or the map zooms: frees the blinking copy and the panels of the
// last selection, then sets every icon's size: COURSE_OPEN and COURSE_DONE are half as large, the selected one grows to full size with t
// and the one left shrinks. A full icon is 40 units wide on the map before the zoom.
void CB3SatNavComponent::UpdateTrackIconsAnim(float t)
{
    CVec4 col = g_frontEndShared.m_white;
    m_clock = 0.0f;
    if (m_fadeIcons)
        col.w = t;
    else {
        col.w = 0.0f;
        if (!(0.0f >= t))
            col.w = 1.0f;
    }
    if (m_flash) {
        g_frontEndShared.m_spritePool.Free(m_layer + 0xD, m_flash);
        m_flash = 0;
        m_icons[m_last]->p.m_scale = 1.0f;
        FreeSlots();
    }
    int count, limit;
    switch (m_region) {
    case REGION_US: count = 9; break;
    case REGION_EU: count = 12; break;
    case REGION_AS: count = 7; break;
    default: count = 0; break;
    }
    switch (m_region) {
    case REGION_US: limit = 6; break;
    case REGION_EU: limit = 8; break;
    case REGION_AS: limit = 4; break;
    default: limit = 0; break;
    }
    float s;
    for (int i = 0; i < count; i++) {
        bool isJunction = m_ids[m_region][i] >= limit;
        CFeFlashSprite *spr = m_icons[i];
        if (!spr)
            continue;
        switch (m_status[i]) {
        case COURSE_DONE:
            if (i == m_pos) {
                *(unsigned char *)&spr->p.m_icon = isJunction ? FEICON_CRASH : FEICON_RACE;
                float k = t * 0.5f;             // k must stay: the compiler regroups the expression otherwise
                s = k + 0.5f;
            } else if (i == m_last) {
                *(unsigned char *)&spr->p.m_icon = isJunction ? FEICON_CRASH_HOLLOW : FEICON_RACE_HOLLOW;
                float k = t * -0.5f;
                s = k + 1.0f;
            } else {
                *(unsigned char *)&spr->p.m_icon = isJunction ? FEICON_CRASH_HOLLOW : FEICON_RACE_HOLLOW;
                s = 0.5f;
            }
            break;
        case COURSE_OPEN:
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
        case COURSE_NEW:
        case COURSE_NEW_GRAND_PRIX:
            s = 1.0f;
            break;
        }
        CVec2 sz;                               // must be declared first and then assigned
        sz = CVec2(kEntrySize.x / m_mapScale.x, kEntrySize.y / m_mapScale.y);
        CVec2 pt = LayoutPointOff(m_region, i);
        CVec2 half = sz * 0.5f;
        pt -= half;
        m_icons[i]->pos = pt;
        m_icons[i]->size = sz;
        CFeFlashParams *flash = &m_icons[i]->p;
        flash->m_pulse = 0.0f;
        flash->m_outlinePhase = 0.0f;
        m_icons[i]->p.m_scale = s;
        m_icons[i]->colour.v = col.v;
        if (m_newLabels[i])
            m_newLabels[i]->colour.v = col.v;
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
static __forceinline void FlashWave(CFeFlashParams *flash, float t)
{
    float f = t - (float)(int)t;
    if (t < 0.0f) {
        flash->m_pulse = -1.0f;
    } else if (f >= 0.5f) {
        flash->m_pulse = (f - 1.0f) * -2.0f;
    } else {
        flash->m_pulse = f * 2.0f;
    }
    if (0.5f <= t)
        flash->m_outlinePhase = 1.0f;
    else
        flash->m_outlinePhase = f * 2.0f;
}

// FUNCTION: 0x000dac70 ?UpdateTrackIcons@CB3SatNavComponent@@QAEXXZ
// Blinks the icon of the selected location, together with a copy of it in a layer above (m_flash); the others stand still, at
// full size with a new event and half size otherwise. Plays a sound in the first blink, between 0.6 and 0.8 of it.
void CB3SatNavComponent::UpdateTrackIcons()
{
    SatNavAlign16();
    m_fadeIcons = false;
    int count;
    switch (m_region) {
    case REGION_US: count = 9; break;
    case REGION_EU: count = 12; break;
    case REGION_AS: count = 7; break;
    default: count = 0; break;
    }
    float t;
    for (int i = 0; i < count; i++) {
        CFeFlashSprite *s = m_icons[i];
        if (s) {
            t = m_clock * krInvBlinkTime;
            if (i == m_pos) {
                if (!m_flash) {
                    m_flash = (CFeFlashSprite *)g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 0xD);
                    m_flash->CopyFrom(m_icons[m_pos]);
                    if (m_last != -1)
                        m_icons[m_pos]->p.m_scale = 0.0f;
                }
                FlashWave(&m_flash->p, t);
                m_flash->p.m_scale = 1.0f;
                FlashWave(&m_icons[i]->p, t);
                m_icons[i]->p.m_scale = 1.0f;
            } else {
                s->p.m_pulse = 0.0f;
                s->p.m_outlinePhase = 0.0f;
                if (m_status[i] == COURSE_NEW_GRAND_PRIX || m_status[i] == COURSE_NEW)
                    m_icons[i]->p.m_scale = 1.0f;
                else
                    m_icons[i]->p.m_scale = 0.5f;
            }
        }
    }
    g_frontEnd.m_movie.m_worldMapMoving = true;
    if (t > 0.6f && t < 0.8f && g_sfx.m_busy == 0) {
        g_sfx.m_busy = 8;
        SfxPlayInline(g_sfx.m_frontEndBank, SOUND_ICONPULSE, kFifth, 1.0f, false, 0.0f);
    }
}

extern CVec2 g_junctionMarkerPos, g_junctionMovieAnchor;   // 0x00571740 / 0x00571750
extern float g_junctionMovieStartTime;                // 0x004A1D5C (the audio clock when the film's panel opened)
extern CVec2 g_satNavPanelOffsets[4];         // 0x004131C8 where the film's panel stands in the location's box, one of four corners

// Must stay a wrapper: a direct call from OpenEntryView or UpdateEntryView changes the registers of SetupMovieSpriteWithBorder (0x1C58A0).
static __forceinline void SatNavSetupScaled(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    SetupMovieSpriteWithBorder((CFeSpriteDef *)g_junctionMovieSprite, anchor, &g_frontEndShared.m_white, pivot, size,
                        &kEntryDoubleScale, &g_frontEnd.m_movie);
}

// Places and shows the panel with the crash junction's preview film, still at size zero: the layout box's position plus the entry's offset over
// the widget's scale. `box` must be a const reference that gets the call's result directly, and SatNavInitList a helper of its own.
static __forceinline void SatNavShowPreview(CB3SatNavComponent *w, SCrashEventPath *junctionPath, const CVec2 &box, int iconLayer)
{
    CVec2 anchor2;
    anchor2 = box;
    CVec2 quot;
    const CVec2 *unit = &g_satNavPanelOffsets[junctionPath->moviePlace];
    quot = CVec2(unit->x / w->m_zoomScale.x, unit->y / w->m_zoomScale.y);
    anchor2 += quot;
    // The game copies both pairs as CVec2s (integer moves).
    g_junctionMovieAnchor = anchor2;
    g_junctionMarkerPos = junctionPath->Position();
    if (!g_junctionMovieSprite)
        g_junctionMovieSprite = g_frontEndShared.m_spritePool.Alloc((int)w->m_root, iconLayer);
    CVec2 zero(0.0f, 0.0f);
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&anchor2, &half, &zero);
}

// Sets up the junction's outline from its path `list`, still invisible (alpha 0).
static __forceinline void SatNavInitList(CB3SatNavComponent *w, SUiItemList *list)
{
    CVec4 tint;
    tint.x = 1.0f;
    tint.y = 1.0f;
    tint.z = 1.0f;
    tint.w = 0.0f;
    CVec2 scale(0.0f, 0.0f);
    CVec2 origin(0.0f, 0.0f);
    w->m_outline->Init(&origin, &scale, &tint, -kFifth, (int)g_feIconTextures[FEICON_TRACK_GLOW], list);
}

// FUNCTION: 0x000daed0?OpenEntryView@CB3SatNavComponent@@QAEXXZ
// Prepares the map behind the list for the selected event. A crash junction: its marker, its outline and its preview film,
// which this waits for. A race: up to five markers on the track (m_trackSprites), of which the first has an icon of its own
// and a direction; a point with a negative x is unused.
void CB3SatNavComponent::OpenEntryView()
{
    CONV_STACK_THIS();
    int iconLayer = m_layer + 8;
    int outlineLayer = m_layer + 5;
    int region = m_region;
    int pos = m_pos;
    int id = m_ids[region][pos];
    // Must be one point for both arms. The event arm reads it without having set it, as the game does.
    CVec2 pt;
    if (m_isCrashJunction) {
        int entry = m_entries[g_widgetMgr.m_satNav.m_sel].index;
        SCrashEventPath *junctionPath = &g_crashEventPaths[FindCrashEventIndex(g_crashEventIds[entry])];
        {
            pt = junctionPath->Position();
            pt += GetLayoutBoxPosAt(region, pos);
            if (!g_junctionMarkerSprite)
                g_junctionMarkerSprite = g_frontEndShared.m_spritePool.Alloc((int)m_root, iconLayer);
            CVec2 zero(0.0f, 0.0f);
            CVec2 half(0.5f, 0.5f);
            ((CFeFlashSprite *)g_junctionMarkerSprite)->Init(&pt, &half, &zero, &g_frontEndShared.m_white, 0.0f, id,
                                                  FEICON_TRAFFIC_CAMERA, FEICON_TRAFFIC_CAMERA, -1);
        }
        g_entryViewTime = 0.0f;
        g_junctionChanging = false;
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
        // A locked entry shows static noise, any other its own (the game re-reads the selection here).
        if (!IsCrashEventLocked(m_entries[g_widgetMgr.m_satNav.m_sel].index))
            g_movieNumber = junctionPath->movie;
        else
            g_movieNumber = FEMOVIE_STATIC;
        bool idle = false;              // must stay a loop on a flag
        while (!idle) {
            if (g_movieState == MOVIESTATE_DONE)
                idle = true;
            else
                WidgetStreamPoll();
        }
        SatNavShowPreview(this, junctionPath, GetLayoutBoxPosAt(m_region, m_pos), iconLayer);
        // The list must be written through `this`, and its address taken afterwards.
        float now = g_audioTime;            // must be read before the list is written
        m_outlineList.m_items = junctionPath->items;
        m_outlineList.m_count = junctionPath->count;
        g_junctionMovieStartTime = now;
        m_outlineList.m_flatness = 1.0f;
        m_outlineList.m_thickness = 10.0f;
        SUiItemList *list = &m_outlineList;
        if (!m_outline)
            m_outline = (SUiPanel *)g_frontEndShared.m_spritePool.Alloc((int)m_root, outlineLayer);
        SatNavInitList(this, list);
        return;
    }
    int ev = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    m_shownEvent = ev;
    CgsID track = GetEventTrack(EventFirstId(ev));
    GetTrackMapMarks(track, (CTrackMapMarks *)m_trackPoints);
    for (int i = 0; i < 5; i++) {
        if (m_trackPoints[i].x >= 0.0f) {
            CFeFlashSprite *&slot = m_trackSprites[i];
            if (!slot)
                slot = (CFeFlashSprite *)g_frontEndShared.m_spritePool.Alloc((int)m_root, iconLayer);
            float angle;
            int icon;
            if (i == 0) {
                icon = FEICON_START_FLAG;
                angle = g_startFlagAngle[FindTrackIndex(track)] + 90.0f;
            } else {
                icon = FEICON_TAKEDOWN;
                angle = 0.0f;
            }
            // A sprite of size zero at `pt`, which has no value here; UpdateEntryView places it.
            CVec2 zero(0.0f, 0.0f);
            CVec2 half(0.5f, 0.5f);
            FlashSpriteInit(slot, &pt, &half, &zero, &g_frontEndShared.m_white, angle, id, icon, FLASH_NO_OUTLINE, FLASH_NO_NUMBER);
            CFeFlashParams *flash = &m_trackSprites[0]->p;
            flash->m_pulse = 0.0f;
            flash->m_outlinePhase = 0.0f;
        } else if (m_trackSprites[i]) {
            g_frontEndShared.m_spritePool.Free(iconLayer, m_trackSprites[i]);
            m_trackSprites[i] = 0;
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
    float lo = (float)step * kFifth;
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
    CVec2 size = sc * g_satNavMovieSize / w->m_zoomScale;
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&g_junctionMovieAnchor, &half, &size);
}

static __forceinline void SatNavInRest(CB3SatNavComponent *w, const CVec2 &box, CVec2 &sc, const CVec2 &)
{
    sc = sc * g_satNavMovieSize;
    sc = sc / w->m_zoomScale;
    CVec2 half(0.5f, 0.5f);
    SatNavSetupScaled(&box, &half, &sc);
}

// The film's panel has gone: start the new junction's film (number `mode`), wait until it is open, and hide the marker.
static __forceinline void SatNavOutDone(int mode, CVec2 &sc)
{
    sc = CVec2(0.0f, 0.0f);
    if (g_movieState == MOVIESTATE_DONE) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
        g_movieNumber = mode;
    }
    bool idle = false;          // must stay a loop on a flag
    while (!idle) {
        if (g_movieState == MOVIESTATE_DONE)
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
static __forceinline CVec2 &SatNavArrive(CB3SatNavComponent *w, SCrashEventPath *junctionPath, CVec2 &sc, CVec2 &box, const CVec2 &at)
{
    CVec2 b = at;
    b += g_satNavPanelOffsets[junctionPath->moviePlace] / w->m_zoomScale;
    g_junctionMovieAnchor = b;
    g_junctionMarkerPos = junctionPath->Position();
    return sc;
}

// Steady state of a crash junction: the film's panel zooms in at its place (`at` must be a reference, as in
// SatNavShowPreview); sc = the panel's size.
static __forceinline void SatNavZoomIn(CB3SatNavComponent *w, SCrashEventPath *junctionPath, const CVec2 &at, CVec2 &sc, float &panelTime,
                                       CVec2 &box)
{
    box = at;
    box += g_satNavPanelOffsets[junctionPath->moviePlace] / w->m_zoomScale;
    panelTime = g_audioTime - g_junctionMovieStartTime;
    // Hidden for half a second, then a line, a bar, the full picture, which stays.
    SatNavInRest(w, box, sc,
        panelTime < 0.5f ? (sc = CVec2(0.0f, 0.0f))
        : panelTime >= 0.5f && panelTime < krZoomOutLineEnd ? (sc = Lerp(kEntryLineScale, kEntryBarScale, (panelTime - 0.5f) / (krZoomOutLineEnd - 0.5f)))
        : panelTime >= 0.5f && panelTime < krZoomOutHoldEnd ? (sc = kEntryBarScale)
        : panelTime >= 0.5f && panelTime < krZoomOutGrowEnd ? (sc = Lerp(kZoomHoldScale, kEntryFullScale, (panelTime - krZoomOutHoldEnd) / (krZoomOutGrowEnd - krZoomOutHoldEnd)))
        : (sc = CVec2(1.0f, 1.0f)));
}
// The state of the event list and the preview film. The order and the written zeros must stay.
void *g_junctionMarkerSprite = 0;                                    // 0x004A1D50
bool g_eventListBuilt = false;                                 // 0x004A1D54
void *g_junctionMovieSprite = 0;                                    // 0x004A1D58
float g_junctionMovieStartTime = 0.0f;                                 // 0x004A1D5C
float g_junctionChangeTime = 0.0f;                                 // 0x004A1D60
float g_entryViewTime = 0.0f;                                 // 0x004A1D64
float g_fe4A1D68 = 0.0f;                                 // 0x004A1D68 only cleared; nothing reads it
bool g_junctionChanging = false;                                 // 0x004A1D6C

// FUNCTION: 0x000db4e0 ?UpdateEntryView@CB3SatNavComponent@@QAEXXZ
// Per-frame step of VIEW_EVENT_LIST, the map behind the list of a location's events. For a crash junction: a marker and a small
// preview film at its place; when another one is selected both shrink at the old place (g_junctionChanging) and open at the
// new one as soon as its film runs. For races: the markers of the track (m_trackSprites) and its outline, made
// anew when the selected event is on another track.
void CB3SatNavComponent::UpdateEntryView()
{
    CONV_STACK_THIS();
    int region = m_region;
    int pos = m_pos;
    int id = m_ids[region][pos];
    // two points for the whole function: the flash sprite's anchor and the marker's size, both set to the unit first
    CVec2 anchor(kEntrySize.x / m_zoomScale.x, kEntrySize.y / m_zoomScale.y);
    CVec2 size = anchor;
    int iconLayer = m_layer + 8;
    int outlineTexture = (int)g_feIconTextures[FEICON_TRACK_GLOW];
    CVec2 sc;
    if (m_isCrashJunction) {
        int entry = m_entries[g_widgetMgr.m_satNav.m_sel].index;
        SCrashEventPath *junctionPath = &g_crashEventPaths[FindCrashEventIndex(g_crashEventIds[entry])];
        CVec2 place;                // the entry's place on the map
        place = junctionPath->Position();
        place += GetLayoutBoxPosAt(region, pos);
        int mode;
        if (!IsCrashEventLocked(entry))
            mode = junctionPath->movie;
        else
            mode = FEMOVIE_STATIC;
        if (!g_junctionMarkerSprite)
            return;
        float panelTime;
        CVec2 box;
        bool same = (g_movieNumber == FEMOVIE_MENU_BACKGROUND || g_movieNumber == mode) && g_junctionMarkerPos == junctionPath->Position();
        if (!same && !g_junctionChanging) {
            m_outlineChanged = 1;
            g_junctionChanging = true;
            g_junctionChangeTime = g_audioTime;
            return;
        }
        if (g_junctionChanging) {
            // the panel and the marker close at the old junction's place
            panelTime = g_audioTime - g_junctionChangeTime;
            float closeTime = krZoomInTime;
            if (m_outline) {
                float k = MinF(panelTime / closeTime, 1.0f);
                CVec4 c;
                c.x = 1.0f;
                c.y = 1.0f;
                c.z = 1.0f;
                c.w = 1.0f - k;
                m_outline->m_color = c;
            }
            FeBlend(g_entryViewTime - 0.5f, 0);
            FePulseRect((CFeFlashSprite *)g_junctionMarkerSprite, &g_junctionMarkerPos, &size, 1.0f - panelTime / closeTime);
            // The lower bound must be tested in every arm.
            SatNavOutRest(this, sc,
                panelTime < 0.5f ? (sc = CVec2(1.0f, 1.0f))
                : panelTime >= 0.5f && panelTime < krZoomInLineEnd ? (sc = Lerp(kEntryFullScale, kZoomHoldScale, (panelTime - 0.5f) / (krZoomInLineEnd - 0.5f)))
                : panelTime >= 0.5f && panelTime < krZoomInHoldEnd ? (sc = kZoomHoldScale)
                : panelTime >= 0.5f && panelTime < closeTime ? (sc = Lerp(kEntryBarScale, kEntryLineScale, (panelTime - krZoomInHoldEnd) / (closeTime - krZoomInHoldEnd)))
                : (SatNavOutDone(mode, sc), SatNavArrive(this, junctionPath, sc, box, GetLayoutBoxPosAt(m_region, m_pos))));
            return;
        }
        // the panel opens at the selected junction's place and stays
        if (g_movieState == MOVIESTATE_DONE) {
            SatNavZoomIn(this, junctionPath, GetLayoutBoxPosAt(region, pos), sc, panelTime, box);
        } else {
            if (g_junctionMovieSprite) {
                g_frontEndShared.m_spritePool.Free(iconLayer, g_junctionMovieSprite);
                g_junctionMovieSprite = 0;
            }
        }
        if (!(panelTime >= 0.5f))
            return;
        sc = CVec2(kEntrySize.x, kEntrySize.y) * kFifth;
        CVec2 half(0.5f, 0.5f);
        ((CFeFlashSprite *)g_junctionMarkerSprite)->Init(&place, &half, &sc, &g_frontEndShared.m_white, 0.0f, id, FEICON_TRAFFIC_CAMERA, FEICON_TRAFFIC_CAMERA,
                                             FLASH_NO_NUMBER);
        float markerShare = FeBlend(g_entryViewTime - 0.5f, 0);
        CVec2 junctionPos = junctionPath->Position();
        FePulseRect((CFeFlashSprite *)g_junctionMarkerSprite, &junctionPos, &size, markerShare);
        if (m_outlineChanged) {
            m_outlineList.m_items = junctionPath->items;
            m_outlineList.m_count = junctionPath->count;
            m_outlineList.m_thickness = 10.0f;
            m_outlineList.m_flatness = 1.0f;
            CVec4 tint;
            tint.x = 1.0f;
            tint.y = 1.0f;
            tint.z = 1.0f;
            tint.w = markerShare;
            CVec2 scale(0.0f, 0.0f);        // must stand before `origin`
            CVec2 origin(0.0f, 0.0f);
            m_outline->Init(&origin, &scale, &tint, -kFifth, outlineTexture, &m_outlineList);
            m_outlineChanged = 0;
        }
        if (m_outline) {
            CVec4 c;
            c.x = 1.0f;
            c.y = 1.0f;
            c.z = 1.0f;
            c.w = markerShare;
            m_outline->m_color.v = c.v;
        }
        return;
    }
    // A race: the markers' size, then the marker of the start when the selected event is on another track.
    sc = m_zoomScale;
    static float s_maxScale = 0.5f;     // 0x0041A4A8 up to this zoom the markers keep their size on the screen, beyond it they grow with the map
    if (sc.x > s_maxScale)
        sc.x = s_maxScale;
    if (sc.y > s_maxScale)
        sc.y = s_maxScale;
    g_frontEnd.m_movie.m_worldMapMoving = true;
    int sel = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    int last = m_shownEvent;
    if (last != sel) {
        // EventFirstId, written out: a second variable is needed for the id.
        CgsID lastId = g_events[last];
        CgsID lastFirst = lastId < kNumEventGroups ? g_eventGroups[lastId][0] : lastId;
        CgsID prev = GetEventTrack(lastFirst);
        m_shownEvent = sel;
        CgsID selId = g_events[sel];
        CgsID selFirst = selId < kNumEventGroups ? g_eventGroups[selId][0] : selId;
        CgsID track = GetEventTrack(selFirst);
        m_slotTime = 0.0f;
        FreeSlots();
        if (track != prev) {
            CVec2 old = m_trackPoints[0];
            GetTrackMapMarks(track, (CTrackMapMarks *)m_trackPoints);
            CVec2 &row0 = m_trackPoints[0];
            do {                            // one flag store for "same point" and "freed", its own in the first arm
            if (!(old == row0)) {
                if (row0.x >= 0.0f) {
                    if (!m_trackSprites[0])
                        m_trackSprites[0] = (CFeFlashSprite *)g_frontEndShared.m_spritePool.Alloc((int)m_root, iconLayer);
                    float angle = GetStartFlagAngle(track) + 90.0f;
                    CVec2 zero(0.0f, 0.0f);
                    CVec2 half(0.5f, 0.5f);
                    m_trackSprites[0]->Init(&anchor, &half, &zero, &g_frontEndShared.m_white, angle, id,
                                                       FEICON_START_FLAG, FLASH_NO_OUTLINE, -1);
                    m_trackSprites[0]->SetPhase(0.0f, 0.0f);
                    m_outlineChanged = 1;
                    break;
                }
                if (m_trackSprites[0]) {
                    g_frontEndShared.m_spritePool.Free(iconLayer, m_trackSprites[0]);
                    m_trackSprites[0] = 0;
                }
            }
            m_outlineChanged = 1;
            } while (0);
        }
    }
    if (m_outlineChanged) {
        CgsID eventId = g_events[m_shownEvent];
        CgsID firstId = eventId < kNumEventGroups ? g_eventGroups[eventId][0] : eventId;
        CgsID shownTrack = GetEventTrack(firstId);
        int index = m_id;
        int off = (PickRegionBase(m_region) + index) * sizeof(SLocationPath);      // must stay a byte offset
        m_outlineList.m_items = ((SLocationPath *)((char *)g_locationPaths + off))->items;
        m_outlineList.m_count = ((SLocationPath *)((char *)g_locationPaths + off))->count;
        m_outlineList.m_thickness = 10.0f;
        m_outlineList.m_flatness = 1.0f;
        CVec4 tint;
        tint.x = 1.0f;
        tint.y = 1.0f;
        tint.z = 1.0f;
        tint.w = 1.0f;
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        m_outline->Init(&origin, &scale, &tint, g_trackOutlineSides[FindTrackIndex(shownTrack)] * kFifth, (int)g_feIconTextures[FEICON_TRACK_GLOW], &m_outlineList);
        m_outlineChanged = 0;
    }
    // The markers grow in the first half second.
    float viewTime = g_entryViewTime;
    CFeFlashSprite **slot = m_trackSprites;
    CVec2 *row = m_trackPoints;
    if (viewTime <= 0.5f) {
        for (int n = 5; n != 0; n--, row++, slot++) {
            if (*slot) {
                CVec2 sz;
                sz = CVec2(kEntrySize.x, kEntrySize.y) * 0.6f / sc;
                FePulseRect(*slot, row, &sz, viewTime * 2.0f);
                CFeFlashParams *flash = &(*slot)->p;
                flash->m_pulse = 0.0f;
                flash->m_outlinePhase = 1.0f;
            }
        }
    } else {
        for (int n = 5; n != 0; n--, row++, slot++) {
            if (*slot) {
                CVec2 sz;
                sz = CVec2(kEntrySize.x, kEntrySize.y) * 0.6f / sc;
                FePulseRect(*slot, row, &sz, 1.0f);
                CFeFlashParams *flash = &(*slot)->p;
                flash->m_pulse = 0.0f;
                flash->m_outlinePhase = 1.0f;
            }
        }
    }
}

extern const int g_pickTitleText[];             // 0x0039F9B0

// Min (core/maths.h), called and not inlined here: the game calls its separate copy at 0x114E0.
extern "C" int __cdecl Min_114E0(int a, int b);
#pragma comment(linker, "/alternatename:_Min_114E0=?Min@@YAHHH@Z")

// The profile's medal for an event; "no entry" (-1) gives 99, better than gold, so that it is never chosen as one still to do.
static __forceinline int PickStatus(const signed char *profile, int base, int id)
{
    if (id == -1)
        return 99;
    return profile[base + id];
}

static __forceinline void PickSetText(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, float height, const unsigned short *text)
{
    spr->SetText(&pos, &pivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, height, 1.0f, text, FETEXT_SHADOW | FETEXT_ITALIC, FLT_MAX);
}

static __forceinline void PickPlacePanel(CFeSpriteDef *box, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size, const CVec4 &colour)
{
    AssignRef(box->invSize, CVec2(1.0f / size.x, 1.0f / size.y));   // must go through a pointer
    // What DrawFePanelEx reads behind the size. Both must go through one pointer, and style must be set to an
    // integer zero (the same bits as 0.0f).
    struct SPanelInts { int flags, style; };
    SPanelInts *ints = (SPanelInts *)&box->drawData;
    ints->flags = 0x48;
    ints->style = 0;
    ((CFeSprite *)box)->Place(anchor, pivot, size, colour, (PFN_FeSpriteFn)DrawFePanelEx);
}
extern const int           g_pickTitleText[];   // 0x0039F9B0 (per layout row: caption text id)

// FUNCTION: 0x000dc3e0 ?OpenEventList@CB3SatNavComponent@@QAEXXZ
// Opens the list of the location's events: builds its rows, selects the last open event that has not been done yet (six
// rows are shown; it scrolls with two arrows when a location has more crash junctions), then the list's background, title
// and the bar behind the selected row. The sum layer + 0xF must stand first.
void CB3SatNavComponent::OpenEventList()
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    int layer = m_layer;
    int listImageLayer = layer + 0xF;
    int listGridLayer = layer + 0x10;
    int edgeShadeLayer = layer + 0xA;
    int listTitleLayer = layer + 0x11;
    int titleTextLayer = layer + 0x12;
    int rowLayer = layer + 0x13;
    int badgeLayer = layer + 0x14;
    CTexDict *textures = g_feTextures;
    signed char *profile = (signed char *)g_profile;
    struct CTexture *arrowTex = textures->Find("CarArrow");
    int cnt = m_numEntries[m_pos];
    m_sel = 0;
    m_count = (unsigned short)cnt;
    m_shownEntry = -1;
    m_numJunctions = 0;
    CGt2dFrame *node = PickAddChild((CGt2dFrame *)root);
    m_listNode = node;
    {
        CGt2dFrame *active = m_listNode;
        AssignRef(active->pos.x, 0.0f);
        AssignRef(active->pos.y, 0.0f);
        active->size.x = 1.0f;
        active->size.y = 1.0f;
        active->colour.x = 1.0f;
        active->colour.y = 1.0f;
        active->colour.z = 1.0f;
        active->colour.w = 1.0f;
        CVec2 p(krPanelHiddenX, 0.0f);
        m_listNode->pos = p;
    }
    // These two layers' byte offsets are used again for the allocations below.
    int listImageLayerOffset = listImageLayer * sizeof(CFeHeapLayer);
    int off10 = listGridLayer * sizeof(CFeHeapLayer);
    *(int *)((char *)g_frontEndShared.m_spritePool.m_layers + listImageLayerOffset + offsetof(CFeHeapLayer, mode)) = 8;
    *(int *)((char *)g_frontEndShared.m_spritePool.m_layers + off10 + offsetof(CFeHeapLayer, mode)) = 0x10;
    for (int i = 0; i < m_count; i++) {
        Entry *e = &m_entries[i];
        if (!e->label)
            e->label = g_frontEndShared.m_spritePool.Alloc((int)m_listNode, rowLayer);
        if (!e->icon)
            e->icon = g_frontEndShared.m_spritePool.Alloc((int)m_listNode, rowLayer);
        BuildEventListEntry(e, 0.0f, 0);
    }
    m_listBuilt = 1;
    g_eventListBuilt = true;
    // Select the last open entry without a medal, else the last open one without gold, else the first.
    int found = -1;
    int sel;
    int n;
    if (!m_isCrashJunction) {
        n = m_numEntries[m_pos];
        int i;
        for (i = 0; i < n; i++) {
            if (PickStatus(profile, RACE_MEDALS, m_entries[i].index) <= 0 && !IsEntryLocked(m_entries[i].index, false) && m_entries[i].label)
                found = i;
        }
        if (found == -1) {
            found = 0;
            for (i = 0; i < n; i++) {
                if (PickStatus(profile, RACE_MEDALS, m_entries[i].index) < PROFILEMEDAL_GOLD && !IsEntryLocked(m_entries[i].index, false) && m_entries[i].label)
                    found = i;
            }
        }
        sel = found;
    } else {
        n = Min_114E0(m_numEntries[m_pos], 6);
        int i;
        for (i = 0; i < m_numEntries[m_pos]; i++) {
            if (PickStatus(profile, CRASH_MEDALS, m_entries[i].index) <= 0 && !IsEntryLocked(m_entries[i].index, true) && m_entries[i].label)
                found = i;
        }
        if (found == -1) {          // must be `found` itself, with no local for the second scan
            found = 0;
            for (i = 0; i < m_numEntries[m_pos]; i++) {
                if (PickStatus(profile, CRASH_MEDALS, m_entries[i].index) < PROFILEMEDAL_GOLD && !IsEntryLocked(m_entries[i].index, true) && m_entries[i].label)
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
            m_junctionPos = found;
        }
        // More than the six rows shown: an arrow above and one below, dim where the list ends.
        if (m_numEntries[m_pos] > 6) {
            if (!m_upArrow)
                m_upArrow = (CFeSprite *)PickAlloc((int)m_listNode, rowLayer);
            if (!m_downArrow)
                m_downArrow = (CFeSprite *)PickAlloc((int)m_listNode, rowLayer);
            CVec4 colUp;
            colUp = kFullColour;
            if (m_junctionPos <= 0)
                colUp = kDimColour;
            CVec4 colDown;
            colDown = kDimColour;
            if (m_junctionPos < m_junctionCount)
                colDown = kFullColour;
            SPickImage *up = (SPickImage *)m_upArrow;
            AssignRef(up->palette, 0);
            up->tex = arrowTex;
            up->uv0 = kUpArrowUV0;
            up->uv1 = kUpArrowUV1;
            up->pos = kUpArrowPosition - kPageArrowSize * kPageArrowPivot;
            up->size = kPageArrowSize;
            up->colour = colUp;
            up->draw = (PFN_FeSpriteFn)Draw2DImage;
            SPickImage *down = (SPickImage *)m_downArrow;
            down->tex = arrowTex;
            down->palette = 0;
            down->uv0 = kDownArrowUV0;
            down->uv1 = kDownArrowUV1;
            down->pos = kDownArrowPosition - kPageArrowSize * kPageArrowPivot;
            down->size = kPageArrowSize;
            down->colour = colDown;
            down->draw = (PFN_FeSpriteFn)Draw2DImage;
        }
    }
    sel = Min_114E0(sel, 5);
    // Give back the rows behind the sixth.
    for (int i = 6; i < m_count; i++) {
        Entry *e = &m_entries[i];
        if (e->label) {
            FreeLayerBlock(e->label, rowLayer);
            e->label = 0;
        }
        if (e->icon) {
            FreeLayerBlock(e->icon, rowLayer);
            e->icon = 0;
        }
        if (e->badge) {
            FreeLayerBlock(e->badge, badgeLayer);
            e->badge = 0;
        }
    }
    m_sel = (unsigned short)sel;
    AssignRef(m_count, (unsigned short)n);
    // The background of the list, its title (the location's name) and the bar behind the selected row.
    m_edgeShade = PickAlloc((int)m_listNode, edgeShadeLayer);
    m_edgeLine = PickAllocAtOffset((int)m_listNode, listImageLayerOffset);
    m_listImage = PickAllocAtOffset((int)m_listNode, listImageLayerOffset);
    m_listGrid = PickAllocAtOffset((int)m_listNode, off10);
    m_titlePanel = PickAlloc((int)m_listNode, listTitleLayer);
    m_titleText = PickAlloc((int)m_listNode, titleTextLayer);
    m_selectBar = (CFeSpriteSetup *)PickAlloc(root, rowLayer);
    ((CFeSprite *)m_edgeShade)->Place(CVec2(0.0f, 0.0f), CVec2(1.0f, 0.0f), CVec2(16.0f, krListEdgeShadeHeight), kEdgeShade, Draw2DSprite);
    ((CFeSprite *)m_edgeLine)->Place(CVec2(0.0f, 0.0f), CVec2(1.0f, 0.0f), CVec2(2.0f, krListEdgeLineHeight), g_frontEndShared.m_panelA, Draw2DSprite);
    PickPlaceImage((SPickImage *)m_listImage, CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krListColumnWidth, krListColumnHeight),
                   g_frontEndShared.m_white, g_backdropTexture, CVec2(krListPictureLeftU, 0.0f), CVec2(krListPictureRightU, krListPictureBottomV));
    PickPlaceImageUvFirst((SPickImage *)m_listGrid, CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(krListColumnWidth, krListColumnHeight), g_frontEndShared.m_colourF0,
                   g_gridTexture, CVec2(krOneOverTilePixels, krOneOverTilePixels), CVec2(krListTileColumns - krOneOverTilePixels, krListTileRows - krOneOverTilePixels));
    // The text must be read into a local first.
    const unsigned short *title = g_textBank->strings[g_pickTitleText[m_pos + LayoutBase(g_screenMgr.m_crashNav.m_region)]];     // 0x55A078, the region the map was opened for
    PickSetText((CFeSprite *)m_titleText, CVec2(krListColumnWidth * 0.5f, 78.0f), CVec2(0.5f, 0.0f), 24.0f, title);
    PickPlacePanel(m_titlePanel, CVec2(krListColumnWidth, 75.0f), CVec2(1.0f, 0.0f), CVec2(krListColumnWidth - 10.0f, 30.0f), g_frontEndShared.m_white);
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
// Makes the rows of the list again after it has scrolled (m_nextJunction is the first one to show): frees them, builds all
// twelve, then frees the six that are not shown and restores the selection.
void CB3SatNavComponent::Rebuild()
{
    SatNavAlign16();
    int i;
    int rowLayer = m_layer + 0x13;
    int badgeLayer = m_layer + 0x14;
    unsigned sel = m_sel;
    for (i = 0; i < m_count; i++) {
        Entry *e = &m_entries[i];
        if (e->label) {
            FreeEntryBlock(e->label, rowLayer);
            e->label = 0;
        }
        if (e->icon) {
            FreeEntryBlock(e->icon, rowLayer);
            e->icon = 0;
        }
        if (e->badge) {
            FreeEntryBlock(e->badge, badgeLayer);
            e->badge = 0;
        }
    }
    int base;
    switch (m_region) {
    case REGION_US: base = 0; break;
    case REGION_EU: base = 9; break;
    case REGION_AS: base = 9 + 12; break;
    }
    (void)base;
    ((SPickRange *)&m_sel)->Set(0, 12);
    m_shownEntry = -1;
    m_listBuilt = 0;
    m_numJunctions = 0;
    for (i = 0; i < m_count; i++) {
        Entry *e = &m_entries[i];
        if (!e->label)
            e->label = AllocEntryBlock(rowLayer, (int)m_listNode);
        if (!e->icon)
            e->icon = AllocEntryBlock(rowLayer, (int)m_listNode);
        BuildEventListEntry(e, 0.0f, 0);
    }
    m_listBuilt = 1;
    for (i = 6; i < m_count; i++) {
        Entry *e = &m_entries[i];
        if (e->label) {
            FreeEntryBlock(e->label, rowLayer);
            e->label = 0;
        }
        if (e->icon) {
            FreeEntryBlock(e->icon, rowLayer);
            e->icon = 0;
        }
        if (e->badge) {
            FreeEntryBlock(e->badge, badgeLayer);
            e->badge = 0;
        }
    }
    ((SPickRange *)&m_sel)->Set(sel, 6);
}

// FUNCTION: 0x000dd630
// Positions the highlight bar of the selected entry, `t` blending it in from the side.
void CB3SatNavComponent::PlaceBar(float t)
{
    float **rect = (float **)&m_entries[m_sel].label;
    float row = (float)m_sel * krEntryRowPitch + krFirstEntryY;
    float x;
    if (*rect == 0) {
        x = 640.0f;
    } else {
        // the game reads two words of the object at 0x567174 here and drops them
        MATCH_VOLATILE int *v = (MATCH_VOLATILE int *)g_menuFlow.m_current;   // ONLY-MATCHING: volatile, or the reads are dropped
        if (v) {
            int unused8 = v[2];
            int unusedC = v[3];
            (void)unused8; (void)unusedC;
        }
        x = (*rect)[2] + (*rect)[0];
    }
    x = x - krEntryTextInsetX;
    x = x + krSelectBarOverhang * 2.0f;
    float textEnd = x;
    float width = (x - krSelectBarTravel) * t + krSelectBarTravel;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor((krSelectBarShownX - krSelectBarHiddenX) * t + krSelectBarHiddenX, row);
    m_selectBar->SetupBar(&anchor, &pivot, (krSelectBarRightX - textEnd) + width + 64.0f, 64.0f, width, &g_frontEndShared.m_white);
}

// FUNCTION: 0x000dd740
// The rows of the list slide in from the right one after the other while t goes 0..1, and the highlight bar with them.
void CB3SatNavComponent::UpdateBars(float t)
{
    CVec2 dead(0.0f, 0.0f); (void)dead;
    if (m_listNode == 0)
        return;
    float step = kPoint9 / (float)m_count;
    m_nextEvent = 0;
    memset(m_kindCounts, 0, sizeof(m_kindCounts));
    for (int i = 0; i < m_count; i++) {
        float rowStart = (float)i * step;
        float rowEnd = krEntryStaggerTime + rowStart;
        float now = ClampF(t, rowStart, rowEnd);
        float shown = (now - rowStart) * krInvEntryStaggerTime;
        BuildEventListEntry(&m_entries[i], (1.0f - shown) * krEntrySlideWidth, 0);
    }
    m_nextEvent = 0;
    PlaceBar(t);
}

// FUNCTION: 0x000dd850 ?UpdateListCursor@CB3SatNavComponent@@QAEXM@Z
// Moves the highlight to the newly selected row, with a sound, keeps the badges invisible, and uncovers the selected row's
// name in the first 0.4 seconds (its clip start, the sprite's +0x2C).
void CB3SatNavComponent::UpdateListCursor(float dt)
{
    signed char &cur = m_shownEntry;
    if (m_sel != cur) {
        if (cur >= 0)
            BuildEventListEntry(&m_entries[cur], 0.0f, 0);
        signed char sel = (signed char)m_sel;
        cur = sel;
        BuildEventListEntry(&m_entries[sel], 0.0f, 1);
        PlaceBar(1.0f);
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                SfxPlayInline(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
    }
    g_fe4A1D68 = 0.0f;
    for (int i = 0; i < m_count; i++) {
        CFeSpriteDef *spr = m_entries[i].badge;
        if (spr) {
            CVec4 c;
            c.x = 1.0f;
            c.y = 1.0f;
            c.z = 1.0f;
            c.w = 0.0f;
            spr->colour = c;
        }
    }
    float &timer = m_textTime;
    if (!(0.0f > timer)) {
        // ONLY-MATCHING: volatile, so that dt is loaded before the timer.
        timer = *(MATCH_VOLATILE float *)&dt + timer;
        float uncovered = timer < 0.4f ? timer * krInvFontScaleY : -1.0f;
        Entry *entry = &m_entries[m_shownEntry];
        if (entry->label)
            entry->label->drawParam = uncovered;
    }
}

// FUNCTION: 0x000dd9c0 ?CloseEventList@CB3SatNavComponent@@QAEXXZ
// Closes the list that OpenEventList opened: frees its sprites and rows, and if a junction's preview film was playing goes
// back to the menus' background movie and waits until that is open.
void CB3SatNavComponent::CloseEventList()
{
    int rowLayer = m_layer + 0x13;
    int badgeLayer = m_layer + 0x14;
    int listImageLayer = m_layer + 0xF;
    int listTitleLayer = m_layer + 0x11;
    int titleTextLayer = m_layer + 0x12;
    int listGridLayer = m_layer + 0x10;
    int edgeShadeLayer = m_layer + 0xA;
    g_frontEndShared.m_spritePool.m_layers[listImageLayer].mode = 0;
    g_frontEndShared.m_spritePool.m_layers[listGridLayer].mode = 0;
    FeFreeNode((CFeSpriteDef *)m_listNode);
    m_listNode = 0;
    g_frontEndShared.m_spritePool.Free(edgeShadeLayer, m_edgeShade);
    m_edgeShade = 0;
    g_frontEndShared.m_spritePool.Free(listImageLayer, m_listImage);
    m_listImage = 0;
    g_frontEndShared.m_spritePool.Free(listImageLayer, m_edgeLine);
    m_edgeLine = 0;
    g_frontEndShared.m_spritePool.Free(listGridLayer, m_listGrid);
    m_listGrid = 0;
    g_frontEndShared.m_spritePool.Free(titleTextLayer, m_titleText);
    m_titleText = 0;
    g_frontEndShared.m_spritePool.Free(listTitleLayer, m_titlePanel);
    m_titlePanel = 0;
    g_frontEndShared.m_spritePool.Free(rowLayer, m_selectBar);
    m_selectBar = 0;
    CFeSpriteDef **p = &m_entries[0].badge;     // ONLY-MATCHING: the pointer runs over the badges, not the entries
    for (int n = 12; n; n--, p += 4) {
        if (p[-2]) {
            FreeLayerBlock(p[-2], rowLayer);
            p[-2] = 0;
        }
        if (p[-1]) {
            FreeLayerBlock(p[-1], rowLayer);
            p[-1] = 0;
        }
        if (p[0]) {
            FreeLayerBlock(p[0], badgeLayer);
            p[0] = 0;
        }
    }
    if (m_upArrow) {
        FreeLayerBlock(m_upArrow, rowLayer);
        m_upArrow = 0;
    }
    if (m_downArrow) {
        FreeLayerBlock(m_downArrow, rowLayer);
        m_downArrow = 0;
    }
    if (g_frontEnd.m_movieNumber != FEMOVIE_MENU_BACKGROUND) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
        g_frontEnd.m_movieNumber = FEMOVIE_MENU_BACKGROUND;
        bool idle = false;              // must stay a loop on a flag
        while (!idle) {
            if (g_frontEnd.m_movieState == MOVIESTATE_DONE)
                idle = true;
            else
                WidgetStreamPoll();
        }
    }
    g_frontEnd.m_movie.m_worldMapMoving = true;
}

// CFeSpritePool::Alloc (0x1C6850) inlined, for the last three sprites of OpenIntro; it calls Alloc for the first two.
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
    CFeBlock *block = FeMoveBlockW(&g_frontEndShared.m_spritePool.m_layers[layer].blocks);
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
    FeQuadUv0(&((CVec2 *)&quad->invSize)[0], uv0);
    FeQuadUv1(&((CVec2 *)&quad->invSize)[1], uv1);
    ((float *)quad)[0x30 / 4] = 1.0f;
    ((float *)quad)[0x34 / 4] = 0.7f;
    FeQuadPos(&quad->pos, anchor);
    CVec2 *sz = &quad->size;            // must go through a pointer
    FeQuadSize(sz, size);
    quad->colour = g_frontEndShared.m_white;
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
    spr->colour = g_frontEndShared.m_white;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// CFeSpritePool::Alloc (0x1C6850) with the layer as the first parameter. It is defined in src/hud/hudscore.cpp; the linker folds the two.
struct CTexDictNodes : CFeSpritePool
{
    CFeSpriteDef *AllocNode(int layer, int parent);
};
// FUNCTION: 0x000ddcf0 ?OpenIntro@CB3SatNavComponent@@QAEXXZ
// Allocates the intro's five sprites (layers +0, +1, +2, +3 and +10), fills the four backdrop images for the
// current region and the quad that ends the 3D view, and clears the clocks. The pairs of sprites must stay loops of two,
// and the quad's four points must all be built first, uv1 before uv0.
void CB3SatNavComponent::OpenIntro()
{
    int layer = m_layer;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    int layerC = layer + 2;
    int layerFar = layer + 10;
    for (int i = 0; i < 2; i++)
        m_introFront[i] = (CFeSprite *)((CTexDictNodes &)g_frontEndShared.m_spritePool).AllocNode(i + layer, parent);     // must be AllocNode, not Alloc
    for (int i = 0; i < 2; i++) {
        m_introBack[i] = (CFeSprite *)AllocInline(layerC + i, parent);
        g_frontEndShared.m_spritePool.m_layers[layerC + i].mode = 8;
    }
    m_introQuad = (CFeSprite *)AllocInline(layerFar, parent);

    for (int i = 0; i < 2; i++)
        FeBackdropSprite((CFeSpriteDef *)m_introFront[i], kPickerFrontTex[m_region * 2 + i], 640.0f, 416.0f);
    for (int i = 0; i < 2; i++)
        FeBackdropSprite((CFeSpriteDef *)m_introBack[i], kPickerBackTex[m_region * 2 + i], 640.0f, 416.0f);

    CFeSpriteDef *quad = (CFeSpriteDef *)m_introQuad;
    CVec2 uv1(kPoint9, kPoint9);
    CVec2 uv0(0.1f, 0.1f);
    CVec2 anchor(0.0f, 0.0f);
    CVec2 size(640.0f, 640.0f);
    FeEndViewQuad(quad, uv0, uv1, anchor, size);
    m_stateTime = 0.0f;
    g_entryViewTime = 0.0f;
    m_clock = 0.0f;
    m_introPhase = INTRO_FADE_IN;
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

// One full-screen backdrop image of the map's intro, with the brightness and alpha a. The order of the locals must stay.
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
// The map's intro, a flight down to the region, one frame of it: every sprite is made invisible, then the phase shows its
// own and goes to the next at its time (INTRO_FADE_IN ..). The zoom is a window that shrinks about the picture's centre.
// The variables of the zoom factors and the early returns of INTRO_ZOOM_1, INTRO_ZOOM_2 and INTRO_SLOW_DOWN must stay.
void CB3SatNavComponent::UpdateIntro(float t)
{
    m_stateTime = t + m_stateTime;
    m_clock = t + m_clock;

    CVec2 uv0;
    CVec2 uv1;
    CVec2 centre = g_iconRects[0].uv1 * 0.5f;
    int firstPicture = kPickerFrontTex[m_region * 2];
    int secondPicture = kPickerFrontTex[m_region * 2 + 1];

    {
        CVec4 c;
        SetSpriteColour(c, m_introFront[0], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_introFront[1], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_introBack[0], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_introBack[1], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, (CFeSprite *)m_box, 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_mapTiles[0], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_mapTiles[1], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_mapTiles[2], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_mapTiles[3], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_mapTiles[4], 0.0f, 0.0f, 0.0f, 0.0f);
        SetSpriteColour(c, m_mapTiles[5], 0.0f, 0.0f, 0.0f, 0.0f);
    }
    ((float *)m_introQuad)[0x34 / 4] = 0.7f;

    switch (m_introPhase) {
    case INTRO_FADE_IN: {
        float fade = m_stateTime * 10.0f;
        float zoomed = m_stateTime / krIntroMapTime;
        if (fade > 1.0f)
            fade = 1.0f;
        if (zoomed > 1.0f)
            zoomed = 1.0f;
        float shrink = zoomed * -0.975f;
        ZoomUV(uv0, uv1, centre, shrink + 1.0f);
        SetBackdrop(m_introFront[0], g_feIconTextures[firstPicture], uv0, uv1, fade);
        if (m_stateTime >= krIntroPhase1)
            m_introPhase = INTRO_ZOOM_1;
        break;
    }
    case INTRO_ZOOM_1: {
        float zoomed = m_stateTime / krIntroMapTime;
        if (zoomed > 1.0f)
            zoomed = 1.0f;
        float shrink = zoomed * -0.975f;
        ZoomUV(uv0, uv1, centre, shrink + 1.0f);
        SetBackdrop(m_introFront[0], g_feIconTextures[firstPicture], uv0, uv1, 1.0f);
        if (m_stateTime >= krIntroPhase2) {
            m_introPhase = INTRO_ZOOM_1_LAST;
            return;
        }
        break;
    }
    case INTRO_HOLD_1: {
        SetSpriteColour(m_introFront[0], 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        if (m_stateTime >= krIntroPhase3)
            m_introPhase = INTRO_ZOOM_1_LAST;
        break;
    }
    case INTRO_ZOOM_1_LAST: {
        float zoomed = (m_stateTime - krIntroPhase3 + kFifth) / krIntroMapTime;
        if (zoomed > 1.0f)
            zoomed = 1.0f;
        float shrink = zoomed * -0.975f;
        float window = shrink + 1.0f;
        ZoomUV(uv0, uv1, centre, window);
        SetBackdrop(m_introFront[0], g_feIconTextures[firstPicture], uv0, uv1, 1.0f);
        if (m_stateTime >= krIntroPhase4)
            m_introPhase = INTRO_FADE_TO_2;
        break;
    }
    case INTRO_FADE_TO_2: {
        float zoomed2 = m_stateTime - krIntroPhase4;
        float zoomed1 = (m_stateTime - krIntroPhase3 + kFifth) / krIntroMapTime;
        float fade = zoomed2 * 40.0f;
        zoomed2 = zoomed2 / krIntroTextTime;
        if (fade > 1.0f)
            fade = 1.0f;
        if (zoomed1 > 1.0f)
            zoomed1 = 1.0f;
        if (zoomed2 > 1.0f)
            zoomed2 = 1.0f;
        float shrink1 = zoomed1 * -0.975f;
        float shrink2 = zoomed2 * -0.75f;
        float window2 = shrink2 + 1.0f;
        float window1 = shrink1 + 1.0f;
        ZoomUV(uv0, uv1, centre, window1);
        SetBackdrop(m_introFront[0], g_feIconTextures[firstPicture], uv0, uv1, 1.0f);
        ZoomUV(uv0, uv1, centre, window2);
        SetBackdropFade(m_introFront[1], g_feIconTextures[secondPicture], uv0, uv1, fade);
        if (m_stateTime >= krIntroPhase5)
            m_introPhase = INTRO_ZOOM_2;
        break;
    }
    case INTRO_ZOOM_2: {
        g_frontEnd.m_movie.m_worldMapMoving = true;
        float zoomed = (m_stateTime - krIntroPhase4) / krIntroTextTime;
        if (zoomed > 1.0f)
            zoomed = 1.0f;
        float shrink = zoomed * -0.75f;
        ZoomUV(uv0, uv1, centre, shrink + 1.0f);
        SetBackdrop(m_introFront[1], g_feIconTextures[secondPicture], uv0, uv1, 1.0f);
        if (m_stateTime >= krIntroPhase6) {
            m_introPhase = INTRO_SLOW_DOWN;
            return;
        }
        break;
    }
    case INTRO_HOLD_2:
        SetSpriteColour(m_introFront[1], 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        if (m_stateTime >= krIntroPhase7)
            m_introPhase = INTRO_SLOW_DOWN;
        break;
    case INTRO_SLOW_DOWN: {
        float zoomed = (m_stateTime - krIntroPhase7 + 0.025f) / krIntroTextTime;
        if (zoomed > 1.0f)
            zoomed = 1.0f;
        float left = 1.0f - zoomed;
        ((float *)m_introQuad)[0x34 / 4] = left * 0.7f;
        float leftSquared = left * left;
        float shrink = (1.0f - leftSquared) * -0.75f;
        float window = shrink + 1.0f;
        ZoomUV(uv0, uv1, centre, window);
        SetBackdrop(m_introFront[1], g_feIconTextures[secondPicture], uv0, uv1, 1.0f);
        if (m_stateTime >= krIntroPhase8) {
            SatNavResolveCue();
            m_introPhase = INTRO_FADE_BACK;
            return;
        }
        break;
    }
    case INTRO_HOLD_BACK: {
        ZoomUV(uv0, uv1, centre, 0.25f);
        SetBackdrop(m_introFront[1], g_feIconTextures[secondPicture], uv0, uv1, 1.0f);
        SetSpriteColour(m_introBack[0], 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        if (m_stateTime >= krIntroPhase9) {
            SatNavResolveCue();
            m_introPhase = INTRO_FADE_BACK;
        }
        break;
    }
    case INTRO_FADE_BACK: {
        // Nothing for a quarter of a second, then the fourth power of 0..1.
        float fade = (m_stateTime - krIntroPhase9) * 2.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        fade = fade * 2.0f - 1.0f;
        if (0.0f > fade)
            fade = 0.0f;
        SetSpriteColour(m_introBack[0], 1.0f, 1.0f, 1.0f, 1.0f);
        float fadeSquared = fade * fade;
        SetSpriteColour(m_introBack[1], 1.0f, 1.0f, 1.0f, fadeSquared * fadeSquared);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        if (m_stateTime >= krIntroPhase10) {
            SatNavResolveCue();
            m_introPhase = INTRO_FADE_MAP;
        }
        break;
    }
    case INTRO_FADE_MAP: {
        float fade = (m_stateTime - krIntroPhase10) * 2.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        fade = fade * 2.0f - 1.0f;
        if (0.0f > fade)
            fade = 0.0f;
        SetSpriteColour(m_introBack[1], 1.0f, 1.0f, 1.0f, 1.0f);
        float fadeSquared = fade * fade;
        float mapAlpha = fadeSquared * fadeSquared;
        CVec4 c;
        SetSpriteColour(c, m_mapTiles[0], 1.0f, 1.0f, 1.0f, mapAlpha);
        SetSpriteColour(c, m_mapTiles[1], 1.0f, 1.0f, 1.0f, mapAlpha);
        SetSpriteColour(c, m_mapTiles[2], 1.0f, 1.0f, 1.0f, mapAlpha);
        SetSpriteColour(c, m_mapTiles[3], 1.0f, 1.0f, 1.0f, mapAlpha);
        SetSpriteColour(c, m_mapTiles[4], 1.0f, 1.0f, 1.0f, mapAlpha);
        SetSpriteColour(c, m_mapTiles[5], 1.0f, 1.0f, 1.0f, mapAlpha);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        if (m_stateTime >= krIntroPhase11) {
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_RESOLVE, 0.4f, 1.0f, false, 0.0f);
            m_introPhase = INTRO_CURSOR;
        }
        break;
    }
    case INTRO_CURSOR: {
        float moved = (m_stateTime - krIntroPhase11) * (10.0f / 3.0f);
        if (moved > 1.0f)
            moved = 1.0f;
        MoveCursorLines(moved);
        CVec4 c;
        SetSpriteColour(c, m_mapTiles[0], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[1], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[2], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[3], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[4], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[5], 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        if (m_stateTime >= krIntroPhase12)
            m_introPhase = INTRO_END;
        break;
    }
    default:
        if (!g_sfx.m_busy) {
            g_sfx.m_busy = 5;
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_ICONHILITE, 0.4f, 1.0f, false, 0.0f);
        }
        CVec4 c;
        SetSpriteColour(c, m_mapTiles[0], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[1], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[2], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[3], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[4], 1.0f, 1.0f, 1.0f, 1.0f);
        SetSpriteColour(c, m_mapTiles[5], 1.0f, 1.0f, 1.0f, 1.0f);
        ((float *)m_introQuad)[0x34 / 4] = 0.0f;
        MoveCursorLines(1.0f);
        m_fadeIcons = false;
        EndIntro();
        break;
    }
}

// The free again, for EndIntro. Must be __forceinline: five copies in one function are too many for `inline`.
static __forceinline void FreeBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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
// The intro is over: hands its sprite blocks back to their heap layers (m_layer .. +3, +10) and puts the cursor at the
// current location, in VIEW_MAP.
void CB3SatNavComponent::EndIntro()
{
    int layer = m_layer;
    int layer2 = layer + 2;
    int layer10 = layer + 10;
    if (m_introFront[0]) {
        g_frontEndShared.m_spritePool.m_layers[layer].mode = 0;
        FreeBlock(m_introFront[0], layer);
        m_introFront[0] = 0;
    }
    if (m_introFront[1]) {
        g_frontEndShared.m_spritePool.m_layers[layer + 1].mode = 0;
        FreeBlock(m_introFront[1], layer + 1);
        m_introFront[1] = 0;
    }
    if (m_introBack[0]) {
        g_frontEndShared.m_spritePool.m_layers[layer2].mode = 0;
        FreeBlock(m_introBack[0], layer2);
        m_introBack[0] = 0;
    }
    if (m_introBack[1]) {
        g_frontEndShared.m_spritePool.m_layers[layer2 + 1].mode = 0;
        FreeBlock(m_introBack[1], layer2 + 1);
        m_introBack[1] = 0;
    }
    if (m_introQuad) {
        FreeBlock(m_introQuad, layer10);
        m_introQuad = 0;
    }
    m_cursor = LayoutPointOff(m_region, m_pos);
    m_viewState = VIEW_MAP;
    m_stateTime = 0.0f;
    m_clock = 0.0f;
}
#define g_winCarIconTexture IN_OBJECT(g_carSlots, 0x4fc, struct CTexture **)  // 0x00464514 (g_carSlots+0x4FC)
#define g_goldTickTexture IN_OBJECT(g_carSlots, 0x4ec, struct CTexture **)  // 0x00464504 (g_carSlots+0x4EC)

// The profile's medal for an event (3, gold, for the id -1, "no event").
static __forceinline int EventStatusOf(const signed char *profile, int id)
{
    if (id == -1)
        return PROFILEMEDAL_GOLD;
    return profile[RACE_MEDALS + id];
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
// Builds the two panels that slide out beside the current location. The first has the location's name and a line about its
// events ("NEW RACE EVENT", "ALL EVENTS COMPLETE", "%1 EVENTS AVAILABLE"); the second "won / unlocked" as numbers with an
// icon, or only an icon when the location has an event with a reward.
void CB3SatNavComponent::BuildSlots()
{
    int panelLayer = m_layer + 10;
    int countPanelLayer = m_layer + 11;
    int signLayer = m_layer + 12;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    int textLayer = m_layer + 13;
    CPickCountSlot *countSlot = &m_countSlot;
    {
    CVec2 zero(0.0f, 0.0f);         // its block must end before the last slide
    signed char *profile = (signed char *)g_profile;
    m_showCount = false;
    m_nameSlots[0].panel = g_frontEndShared.m_spritePool.Alloc(root, panelLayer);
    m_nameSlots[0].name = g_frontEndShared.m_spritePool.Alloc(root, textLayer);
    m_nameSlots[0].line = g_frontEndShared.m_spritePool.Alloc(root, textLayer);
    char *opensLeft = (char *)&m_nameSlots[0].opensLeft;     // must be a pointer, set first
    *opensLeft = g_pickReverse[LayoutBase(m_region) + m_pos];
    SfxPlayInline(g_sfx.m_frontEndBank, SOUND_TEXTMED, 0.16f, 1.0f, false, 0.0f);
    m_nameSlots[0].name->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_frontEndShared.m_white, g_textBank->strings[g_pickTitleText[LayoutBase(m_region) + m_pos]], (PFN_FeSpriteDraw)Draw2DTextB);
    // The second line of the first panel: which kind of race is new, or how many events there are.
    if (g_pickKindMode[g_pickKindIdx[m_pos + LayoutBase(m_region)]] == FEICON_RACE && m_newLabels[m_pos]) {
        int i = 0;
        if (m_numEntries[m_pos] > 0) {
            int *entry = m_locationEntries[m_pos];
            do {
                int id = *entry;
                if (!SatNavEventLocked(id) && EventStatusOf(profile, id) <= 0) {
                    int type = GetEventType(id);
                    CgsID first = EventFirstId(id);
                    if (IsSpecialEvent(first)) {
                        m_slotText = g_textBank->strings[TEXT_NEW_SPECIAL_EVENT];
                    } else {
                        switch (type) {
                        case EVENTTYPE_RACE:
                            m_slotText = g_textBank->strings[TEXT_NEW_RACE_EVENT];
                            break;
                        case EVENTTYPE_ELIMINATOR:
                            m_slotText = g_textBank->strings[TEXT_NEW_ELIMINATOR_EVENT];
                            break;
                        case EVENTTYPE_ROAD_RAGE:
                            m_slotText = g_textBank->strings[TEXT_NEW_ROAD_RAGE_EVENT];
                            break;
                        case EVENTTYPE_FACE_OFF:
                            m_slotText = g_textBank->strings[TEXT_NEW_FACE_OFF_EVENT];
                            break;
                        case EVENTTYPE_BURNING_LAP:
                            m_slotText = g_textBank->strings[TEXT_NEW_BURNING_LAP_EVENT];
                            break;
                        case EVENTTYPE_GRAND_PRIX:
                            m_slotText = g_textBank->strings[TEXT_NEW_GRAND_PRIX_EVENT];
                            break;
                        }
                    }
                }
                i++;
                entry++;
            } while (i < m_numEntries[m_pos]);
        }
    } else if (m_newLabels[m_pos]) {
        m_slotText = g_textBank->strings[TEXT_NEW_CRASH_EVENT];
    } else {
        int *value = &m_numUnlocked[m_pos];
        if (*value == 1) {
            m_slotText = g_textBank->strings[TEXT_EVENT_AVAILABLE];
        } else if (m_status[m_pos] == COURSE_DONE) {
            m_slotText = g_textBank->strings[TEXT_ALL_EVENTS_COMPLETE];
        } else {
            m_showCount = true;
            // ONLY-MATCHING: the arms are equal and the test changes nothing.
            const UTF16 *fmt = g_textBank->strings[TEXT_EVENTS_AVAILABLE];
            UTF16 *dst = fmt ? m_countText : m_countText;
            SatNavCountText(value, dst, fmt);
        }
    }
    {
        const unsigned short *text = m_showCount ? m_countText : m_slotText;
        CPickSlot *slot0 = &m_nameSlots[0];
        slot0->line->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_frontEndShared.m_white, text, (PFN_FeSpriteDraw)Draw2DTextB);
        CVec2 p = LayoutPointOff(m_region, m_pos);
        FeOpenNamePanel(slot0, &p, 0.0f);
    }
    // The second panel: "won / unlocked" with a gold tick, or the picture of a car to win.
    CFeSprite *icon;
    countSlot->panel = g_frontEndShared.m_spritePool.Alloc(root, countPanelLayer);
    countSlot->icon = g_frontEndShared.m_spritePool.Alloc(root, signLayer);
    countSlot->opensLeft = g_pickReverse[m_pos + LayoutBase(m_region)];
    if (m_numWithCar[m_pos] == 0) {
        countSlot->won = g_frontEndShared.m_spritePool.Alloc(root, textLayer);
        countSlot->unlocked = g_frontEndShared.m_spritePool.Alloc(root, textLayer);
        char buf[4];
        sprintf(buf, "%d/", m_numGold[m_pos]);
        Utf8ToUnicodeChecked(buf, countSlot->wonText, 4);
        CFeSpriteDef *num = countSlot->won;
        num->SetupFontText(30.0f, g_graphicsManager.m_font, &zero, &zero, &g_frontEndShared.m_white, countSlot->wonText, (PFN_FeSpriteDraw)g_hudFontTextDraw);
        *(CVec2 *)&num->textScale = CVec2(0.8f / num->size.x, 0.8f / num->size.y);
        sprintf(buf, "%d", m_numUnlocked[m_pos]);
        Utf8ToUnicodeChecked(buf, countSlot->unlockedText, 4);
        CFeSpriteDef *den = countSlot->unlocked;
        den->SetupFontText(17.0f, g_graphicsManager.m_font, &zero, &zero, &g_frontEndShared.m_white, countSlot->unlockedText, (PFN_FeSpriteDraw)g_hudFontTextDraw);
        *(CVec2 *)&den->textScale = CVec2(0.8f / den->size.x, 0.8f / den->size.y);
        icon = (CFeSprite *)countSlot->icon;
        CVec2 uv1(1.0f, 1.0f);
        CVec2 uv0(0.0f, 0.0f);
        CVec2 size(28.0f, 28.0f);
        icon->SetImage(&zero, &zero, &size, &g_frontEndShared.m_white, g_goldTickTexture, &uv0, &uv1, 0);
    } else {
        icon = (CFeSprite *)countSlot->icon;
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(47.0f, 23.5f);
        icon->SetImage(&zero, &zero, &size, &g_frontEndShared.m_white, g_winCarIconTexture, &uv0, &uv1, 0);
    }
    }
    float panelWidth = m_nameSlots[0].panel->size.x / m_root->size.x;
    CVec2 besidePanel = LayoutPointOff(m_region, m_pos) + CVec2(panelWidth, 0.0f);
    FeOpenCountPanel(&besidePanel, (CPickSlot *)countSlot, 0.0f, false);
}

// Must stay a wrapper: a direct call from UpdateLocationSlots puts BuildSlots's `this` on the stack.
static __forceinline void BuildSlotsWrapped(CB3SatNavComponent *picker)
{
    picker->BuildSlots();
}

// FUNCTION: 0x000e0080 ?UpdateLocationSlots@CB3SatNavComponent@@QAEXM@Z
// Slides out the two panels beside the current location: m_slotTime (0..1.2) runs; below 0.4 there are none (FreeSlots),
// after that they are out by u = (t - 0.4) * 1.25.
void CB3SatNavComponent::UpdateLocationSlots(float dt)
{
    float t = dt;                   // must be added in two steps
    t += m_slotTime;
    m_slotTime = t;
    float &timer = m_slotTime;
    timer = ClampF(t, 0.0f, krPickTotalTime);
    if (0.4f > timer) {
        FreeSlots();
        return;
    }
    float u = (timer - 0.4f) * krInvPickSlide;
    CPickSlot *countSlot = (CPickSlot *)&m_countSlot;
    CPickSlot *nameSlot = &m_nameSlots[0];
    if (!nameSlot->panel)
        BuildSlotsWrapped(this);
    if (!nameSlot->opensLeft) {
        FeOpenNamePanel(nameSlot, &GetLayoutPointAt(m_region, m_pos, m_isCrashJunction), u);
        FeOpenCountPanel(&(GetLayoutPointAt(m_region, m_pos, m_isCrashJunction)
                          + CVec2(nameSlot->panel->size.x / m_root->size.x, 0.0f)), countSlot, u, 0);
    } else {
        FeOpenCountPanel(&GetLayoutPointAt(m_region, m_pos, m_isCrashJunction), countSlot, u, 0);
        FeOpenNamePanel(nameSlot, &(GetLayoutPointAt(m_region, m_pos, m_isCrashJunction)
                           - CVec2(countSlot->name->size.x / m_root->size.x, 0.0f)), u);
    }
}


// Must stay a wrapper: a direct call from UpdateEventSlots puts BuildEventSlots's `this` on the stack.
static __forceinline void CallBuildEventSlots(CB3SatNavComponent *w)
{
    w->BuildEventSlots();
}

// FUNCTION: 0x000e0250 ?UpdateEventSlots@CB3SatNavComponent@@QAEXM@Z
// The same in the list of events: before krPickStartTime there are no panels (FreeSlots), afterwards the two slide out at
// the track of the selected event, the second beside the first, by u = clamp(t - start, 0, 0.8) * 1.25.
void CB3SatNavComponent::UpdateEventSlots(float dt)
{
    CONV_STACK_THIS();
    // ONLY-MATCHING: never runs, but changes the order of the loads below. Both function calls are needed.
    if (0)
        dt = ClampF(dt, 0.0f, 0.8f) * krInvPickSlide + (float)EventFirstId(m_shownEvent);
    float start = krPickStartTime;
    float timer = dt;
    timer += m_slotTime;
    m_slotTime = timer;
    if (start > timer) {
        FreeSlots();
        return;
    }
    CPickSlot *nameSlot = &m_nameSlots[0];
    float sliding = timer - start;
    if (!nameSlot->panel)
        CallBuildEventSlots(this);
    if (nameSlot->panel) {
        float u = ClampF(sliding, 0.0f, 0.8f) * krInvPickSlide;
        CVec2 point = *GetTrackPoint(GetEventTrack(EventFirstId(m_shownEvent)));
        FeOpenNamePanel(nameSlot, &point, u);
    }
    CPickSlot *countSlot = (CPickSlot *)&m_countSlot;
    if (countSlot->name) {
        float u = ClampF(sliding, 0.0f, 0.8f) * krInvPickSlide;
        CVec2 point = *GetTrackPoint(GetEventTrack(EventFirstId(m_shownEvent)));
        CVec2 besidePanel(nameSlot->panel->size.x / m_root->size.x, 0.0f);
        point = point + besidePanel;
        FeOpenCountPanel(&point, countSlot, u, 1);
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
// Fades out the panels that slide out beside a location: m_nameSlots and m_countSlot; arg is the frame time (a float, on the stack).
void CB3SatNavComponent::FadeOutSlots(int arg)
{
    float k = krInvPickFadeTime * *(float *)&arg;
    CFeSpriteDef **s = &m_nameSlots[0].line;     // s[-2], s[-1]: panel, name; must be a biased pointer
    int n = 4;
    do {
        FeFadeSpriteAlpha(s[-2], k);
        FeFadeSpriteAlpha(s[-1], k);
        FeFadeSpriteAlpha(s[0], k);
        s += 4;
    } while (--n);
    FeFadeSpriteAlpha(m_countSlot.panel, k);
    FeFadeSpriteAlpha(m_countSlot.won, k);
    FeFadeSpriteAlpha(m_countSlot.unlocked, k);
    FeFadeSpriteAlpha(m_countSlot.icon, k);
}

// FUNCTION: 0x000e0740 ?BuildEventSlots@CB3SatNavComponent@@QAEXXZ
// Builds the two panels for the selected event: the first says what kind of event it is, the second has a badge when the
// event is unlocked and still has a reward to give. Plays their sound.
void CB3SatNavComponent::BuildEventSlots()
{
    int layer = m_layer;
    int panelLayer = layer + 10;
    int textLayer = layer + 13;
    int countPanelLayer = layer + 11;
    int signLayer = layer + 12;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    CVec2 zero(0.0f, 0.0f);
    CgsID id = g_events[m_shownEvent];   // EventFirstId, must be written out here
    CgsID first = id < kNumEventGroups ? g_eventGroups[id][0] : id;
    SfxPlayInline(g_sfx.m_frontEndBank, SOUND_TEXTMED, 0.16f, 1.0f, false, 0.0f);
    CPickSlot *slot = &m_nameSlots[0];
    slot->panel = g_frontEndShared.m_spritePool.Alloc(root, panelLayer);
    slot->name = g_frontEndShared.m_spritePool.Alloc(root, textLayer);
    slot->opensLeft = false;
    int trackIdx = FindTrackIndex(GetEventTrack(first));
    CVec2 &s_pos = TrackPointSlot();        // GetTrackPoint's own static (0x7547F0)
    s_pos.x = g_trackPoints[trackIdx].x;
    s_pos.y = g_trackPoints[trackIdx].y;
    CVec2 p = s_pos;
    int entry = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    slot->name->SetupFontText(18.0f, g_graphicsManager.m_font, &zero, &zero, &g_frontEndShared.m_white, g_textBank->strings[EventKindText(entry)], (PFN_FeSpriteDraw)Draw2DTextB);
    FeOpenNamePanel(slot, &p, 0.0f);
    // The second panel: an open race that can still win a car, or a Grand Prix without a medal.
    entry = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    // ONLY-MATCHING: the selection is read a second time, before the call; `profile` is set before it and again after the call.
    signed char *profile = (signed char *)g_profile;
    int sel = m_entries[g_widgetMgr.m_satNav.m_sel].index;
    CChallengeInfo *challenge = FindEventChallenge(entry);
    profile = (signed char *)g_profile;
    bool isCrashJunction = g_widgetMgr.m_satNav.m_isCrashJunction;
    int status;
    if (entry == -1)
        status = PROFILEMEDAL_GOLD;
    else if (!isCrashJunction)
        status = profile[RACE_MEDALS + sel];
    else
        status = profile[CRASH_MEDALS + sel];
    bool locked;
    if ((unsigned)sel == 0xFFFFFFFF)    // must be unsigned here, signed above
        locked = false;
    else if (!isCrashJunction)
        locked = g_calculatedData.m_eventUnlocked[entry] == 0;
    else
        locked = g_calculatedData.m_crashUnlocked[entry] == 0;
    if (isCrashJunction || !challenge || locked)
        return;
    if (!((challenge->m_carToWin != 0 && status != PROFILEMEDAL_GOLD) ||
          (challenge->kind == CHALLENGEKIND_SERIES && status <= PROFILEMEDAL_NONE)))
        return;
    m_countSlot.panel = g_frontEndShared.m_spritePool.Alloc(root, countPanelLayer);
    CFeSpriteDef *badge = g_frontEndShared.m_spritePool.Alloc(root, signLayer);
    m_countSlot.icon = badge;
    m_countSlot.opensLeft = false;
    {
        CVec2 uv0(0.0f, 0.0f);
        CVec2 uv1(1.0f, 1.0f);
        CVec2 size(47.0f, 23.5f);
        ((CFeSprite *)badge)->SetImage(&zero, &zero, &size, &g_frontEndShared.m_white, g_winCarIconTexture,
                                       &uv0, &uv1, 0);
    }
}

// FreeBlock (above) again, for the sprite blocks of FreeSlots and LeaveLocation.
static __forceinline void FreeSlotBlock(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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
// Frees the sprites of the panels beside a location (m_nameSlots, m_countSlot).
void CB3SatNavComponent::FreeSlots()
{
    int layer = m_layer;
    int panelLayer = layer + 10;
    int countPanelLayer = layer + 11;
    int signLayer = layer + 12;
    int textLayer = layer + 13;
    char *slot = (char *)&m_nameSlots[0].line;
    for (int n = 4; n; n--, slot += sizeof(CPickSlot)) {
        void **sprites = (void **)slot;     // [-2], [-1]: panel, name; must be a biased pointer
        if (sprites[-2]) {
            FreeSlotBlock(sprites[-2], panelLayer);
            sprites[-2] = 0;
        }
        if (sprites[-1]) {
            FreeSlotBlock(sprites[-1], textLayer);
            sprites[-1] = 0;
        }
        if (sprites[0]) {
            FreeSlotBlock(sprites[0], textLayer);
            sprites[0] = 0;
        }
    }
    if (m_countSlot.won) {
        FreeSlotBlock(m_countSlot.won, textLayer);
        m_countSlot.won = 0;
    }
    if (m_countSlot.unlocked) {
        FreeSlotBlock(m_countSlot.unlocked, textLayer);
        m_countSlot.unlocked = 0;
    }
    if (m_countSlot.panel) {
        FreeSlotBlock(m_countSlot.panel, countPanelLayer);
        m_countSlot.panel = 0;
    }
    if (m_countSlot.icon) {
        FreeSlotBlock(m_countSlot.icon, signLayer);
        m_countSlot.icon = 0;
    }
}

// FUNCTION: 0x000e0ca0 ?OpenLocation@CB3SatNavComponent@@QAEXXZ
// Opens a location: the map zooms in on it and its list of events is made.
// Works out the scale and the offset of the map at which the location's box is 416 wide on the screen (the list begins at
// x = 400), and starts the list at its top. The scale and the offset must be stored through pointers.
void CB3SatNavComponent::OpenLocation()
{
    float factor = krLayoutViewWidth / (float)g_layoutBoxes[LayoutBase(m_region) + m_pos].w;
    CVec2 *scale = &m_zoomScale;
    scale->x = factor;
    scale->y = factor;
    m_listBuilt = 0;
    float offsetX = 0.0f - GetLayoutBoxPos(m_region, m_pos).x * factor;
    float offsetY = 0.0f - GetLayoutBoxPos(m_region, m_pos).y * factor;
    CVec2 *offset = &m_zoomOffset;
    offset->x = offsetX;
    offset->y = offsetY;
    m_viewState = VIEW_ZOOM_IN;
    m_stateTime = 0.0f;
    g_entryViewTime = 0.0f;
    m_nextJunction = 0;
    m_junctionPos = 0;
    OpenEventList();
    CVec2 *listPos = (CVec2 *)m_listNode;
    if (listPos)
        *listPos = CVec2((krPanelShownX - krPanelHiddenX) * 0.0f + krPanelHiddenX, 0.0f);
    if (!g_sfx.m_countBusy) {
        g_sfx.m_countBusy = 60;
        SfxPlayInline(g_sfx.m_frontEndBank, SOUND_LINES, 0.0f, 1.0f, false, 0.0f);
    }
}

// Must stay a helper: written out in LeaveLocation it changes the registers of GetCourseStatus (0xD8400).
static __forceinline void PickStoreActive(CVec2 *listPos, float x)
{
    *listPos = CVec2(x, 0.0f);
}

// FUNCTION: 0x000e0e80
// Leaves the location: the map starts to zoom out again (VIEW_ZOOM_OUT), with its sound. Makes the locations' icons again and
// frees the panels, the junction's marker and film and the track's markers; CloseEventList frees the list after the zoom.
void CB3SatNavComponent::LeaveLocation()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();
    int layer = m_layer + 8;
    PrepareTrackIcons();
    FreeSlots();
    RefreshStatus();
    CVec2 *listPos = (CVec2 *)m_listNode;
    float zoomEnd = krBoxTotalTime;     // the zoom runs backwards from here
    m_listBuilt = 0;
    m_viewState = VIEW_ZOOM_OUT;
    m_stateTime = zoomEnd;
    if (listPos)
        PickStoreActive(listPos, (krPanelShownX - krPanelHiddenX) + krPanelHiddenX);
    SfxPlayInline(g_sfx.m_frontEndBank, SOUND_ZOOMOUT, 0.24f, 1.0f, false, 0.0f);
    g_eventListBuilt = false;
    if (g_junctionMarkerSprite) {
        g_frontEndShared.m_spritePool.Free(layer, g_junctionMarkerSprite);
        g_junctionMarkerSprite = 0;
    }
    if (g_junctionMovieSprite) {
        g_frontEndShared.m_spritePool.Free(layer, g_junctionMovieSprite);
        g_junctionMovieSprite = 0;
    }
    if (m_trackSprites[0]) {
        FreeSlotBlock(m_trackSprites[0], layer);
        m_trackSprites[0] = 0;
    }
    if (m_trackSprites[1]) {
        FreeSlotBlock(m_trackSprites[1], layer);
        m_trackSprites[1] = 0;
    }
    if (m_trackSprites[2]) {
        FreeSlotBlock(m_trackSprites[2], layer);
        m_trackSprites[2] = 0;
    }
    if (m_trackSprites[3]) {
        FreeSlotBlock(m_trackSprites[3], layer);
        m_trackSprites[3] = 0;
    }
    if (m_trackSprites[4]) {
        FreeSlotBlock(m_trackSprites[4], layer);
        m_trackSprites[4] = 0;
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
            if (m_junctionPos <= 1)
                c = kDimColour;
            if (m_upArrow)
                m_upArrow->colour = c;
            if (m_downArrow)
                m_downArrow->colour = on;
            int n = m_junctionPos;
            if (n > 0) {
                n--;
                m_junctionPos = n;
                m_nextJunction = m_listedJunctions[n];
                Rebuild();
                return true;
            }
            return false;
        }
        CVec4 c;
        c = on;
        if (m_junctionPos <= 1)
            c = kDimColour;
        if (m_upArrow)
            m_upArrow->colour = c;
        if (m_downArrow)
            m_downArrow->colour = on;
        m_junctionPos--;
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
        int max = m_junctionCount;
        if (m_sel == 5) {
            int last = max - 1;
            if (m_junctionPos + 1 >= last)
                c = kDimColour;
            if (m_upArrow)
                m_upArrow->colour = kFullColour;
            if (m_downArrow)
                m_downArrow->colour = c;
            int n = m_junctionPos;
            if (n < last) {
                m_nextJunction = m_entries[1].index;
                m_junctionPos = n + 1;
                Rebuild();
                return true;
            }
            return false;
        }
        if (m_junctionPos + 1 >= max - 1)
            c = kDimColour;
        if (m_upArrow)
            m_upArrow->colour = kFullColour;
        if (m_downArrow)
            m_downArrow->colour = c;
        m_junctionPos++;
    }
    if (m_sel + 1 >= m_count)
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

// The location's box (m_box): spans boxPos..boxEnd in the given colour. The game has two copies of it in UpdateZoom.
static __forceinline void SetBoxSprite(CFeSpriteDef *box, const CVec2 &boxPos, const CVec2 &boxEnd, const CVec4 &colour)
{
    CVec2 d = boxEnd - boxPos;
    box->pos = boxPos - d * 0.0f;
    CVec2 *size = &box->size;               // must go through a pointer
    *size = d;
    box->colour = colour;
    box->draw = (PFN_FeSpriteDraw)Draw2DSprite;
}

// Places a pair of lines, the upright one at p.x and the level one at p.y, less a share `off` of their thickness (12 and 6).
static __forceinline void PlaceCorner(CFeSpritePair *pair, const CVec2 &p, float off)
{
    CFeSpriteDef **spr = (CFeSpriteDef **)pair;
    spr[0]->pos = CVec2(p.x - off * 12.0f, 0.0f);
    spr[1]->pos = CVec2(0.0f, p.y - off * 6.0f);
}

// FUNCTION: 0x000e12d0 ?UpdateZoom@CB3SatNavComponent@@QAEXM_N@Z
// The zoom into a location at animation time t; it runs backwards on the way out, with flag false. In phases: the cursor's
// lines fade out; two pairs of lines run in from opposite corners of the map until they frame the location's box; the box is
// filled (m_box); the map grows until the box fills the view, while the list slides in; the rows of the list come in.
// The order of the assignments in each phase must stay, also where the phases set the same value.
void CB3SatNavComponent::UpdateZoom(float t, bool flag)
{
    CVec2 start(krCursorEndX, krCursorEndY);
    CVec2 cur;
    CVec2 target;
    CVec2 boxPos = GetLayoutBoxPos(m_region, m_pos);
    CVec2 boxEnd = CallLayoutBoxEndAt(m_region, m_pos);
    float k, grow, off, alpha, iconAlpha, barsT;
    bool showBox = false;
    m_fadeIcons = true;
    // Where the lines are now (`cur` and `target`, a point for each pair), and how far the map has grown (`grow`, 0..1).
    if (t <= krMoveInEnd) {
        k = krInvMoveInTime * t;
        grow = 0.0f;
        alpha = 1.0f - k;
        cur = m_cursor;
        target = start;
        iconAlpha = alpha;
        off = 0.5f;
        barsT = 0.0f;
        if (m_viewState == VIEW_ZOOM_IN && !g_sfx.m_satNavDelay) {
            g_sfx.m_satNavDelay = 0x1E;
            void *bank = g_sfx.m_frontEndBank;
            SfxPlayInline(bank, SOUND_ZOOM, 0.3f, 1.0f, false, 0.0f);
        }
    } else {
        if (t <= krBoxGrowEnd) {
            k = (t - krMoveInEnd) * krInvBoxGrowTime;
            grow = 0.0f;
            // the start corner must be built twice, not named
            cur = (boxEnd - CVec2(krCursorStartX, krCursorStartY)) * k + CVec2(krCursorStartX, krCursorStartY);
            target = (boxPos - start) * k + start;
            alpha = 1.0f;
            iconAlpha = 0.0f;
            off = 0.0f;
            barsT = 0.0f;
            if (!g_sfx.m_countBusy) {
                g_sfx.m_countBusy = 0x3C;
                void *bank = g_sfx.m_frontEndBank;
                SfxPlayInline(bank, SOUND_LINES, 0.0f, 1.0f, false, 0.0f);
            }
        } else {
            if (t <= krBoxHoldEnd) {
                k = (t - krBoxGrowEnd) * krInvBoxHoldTime;
                grow = 0.0f;
                cur = boxEnd;
                target = boxPos;            // must be set in each of the three phases
                iconAlpha = 0.0f;
                off = 0.0f;
                alpha = 1.0f;
                barsT = 0.0f;
                showBox = true;
            } else if (t <= krBoxShrinkEnd) {
                k = (t - krBoxHoldEnd) * krInvBoxShrinkTime;
                if (flag) {
                    float degrees = k * 90.0f;
                    grow = Sin(degrees * kDegToRad);
                } else {
                    float degrees = k * 90.0f;
                    grow = 1.0f - Sin((degrees + 90.0f) * kDegToRad);
                }
                cur = boxEnd;
                alpha = 1.0f - k;
                target = boxPos;
                barsT = 0.0f;
                iconAlpha = 0.0f;
                off = 0.0f;
            } else {
                k = (t - krBoxShrinkEnd) * krInvBoxFadeTime;
                grow = 1.0f;
                cur = boxEnd;
                target = boxPos;
                iconAlpha = 0.0f;
                alpha = 0.0f;
                off = 0.0f;
                barsT = k;
            }
        }
    }
    // Place the map, the lines, the icons, the list, the bars and the box.
    CVec2 grown = (m_zoomScale - m_mapScale) * grow;
    CVec2 size = grown + m_mapScale;
    CVec2 pos = m_zoomOffset * grow;
    m_root->size = size;
    m_root->pos = pos;
    PlaceCorner(&m_cursorLines[0], cur, off);
    PlaceCorner(&m_cursorLines[1], target, 1.0f);
    FeSetPairAlpha(&m_cursorLines[0], alpha);
    FeSetPairAlpha(&m_cursorLines[1], alpha);
    UpdateTrackIconsAnim(iconAlpha);
    UpdateTrackOutline(k);
    if (CVec2 *line = (CVec2 *)m_listNode) {
        *line = CVec2(krPanelHiddenX + (krPanelShownX - krPanelHiddenX) * grow, 0.0f);
    }
    CallUpdateBars(this, barsT);
    CFeSpriteDef *box = m_box;
    if (showBox) {
        SetBoxSprite(box, boxPos, boxEnd, kCursorColour);
    } else {
        CVec4 none;
        for (int i = 0; i < 4; i++)         // must stay a loop
            (&none.x)[i] = 0.0f;
        SetBoxSprite(box, boxPos, boxEnd, none);
    }
}

// FUNCTION: 0x000e1af0 ?MoveCursorLines@CB3SatNavComponent@@QAEXM@Z
// The cursor's two lines (+0x30, +0x34) on their way from the last location (+0x28) to the selected one, t = 0..1; then the
// icons (0xDA910).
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
    CVec2 r = m_cursor + (CVec2(x, y) - m_cursor) * t;
    m_cursorLines[0].a->pos = CVec2(r.x - 6.0f, 0.0f);
    m_cursorLines[0].b->pos = CVec2(0.0f, r.y - 3.0f);
    UpdateTrackIconsAnim(t);
}

// FUNCTION: 0x000e1ca0 ?UpdateTrackOutline@CB3SatNavComponent@@QAEXM@Z
// The outline on the map: it blinks once a second while a location is chosen (VIEW_MAP), is full in the list of events, and
// has the given alpha otherwise. When m_outlineChanged is set it gets the path of the selected location, junction or track.
// In VIEW_MAP `alpha` is the frame time.
void CB3SatNavComponent::UpdateTrackOutline(float alpha)
{
    CONV_STACK_THIS();
    CVec4 colour;
    int texture;
    // The colour, and the picture of the line: thin on the map, glowing in the list of events.
    if (m_viewState == VIEW_MAP) {
        float *blinkT = &m_blinkTime;       // must be written once through the pointer, once as a field
        *blinkT = m_blinkTime + alpha;
        m_blinkTime -= (float)(int)*blinkT;
        // must stay separate statements: the game multiplies by 360 (0x3B1C1C) first
        float angle = m_blinkTime;
        angle = angle * 360.0f;
        angle = angle * kDegToRad;
        float wave = Sin(angle);
        float blinkAlpha = wave * 0.25f + 0.75f;
        CVec4 blink;
        blink.x = 1.0f;
        blink.y = 1.0f;
        blink.z = 1.0f;
        blink.w = blinkAlpha;
        colour = blink;
        texture = (int)g_feIconTextures[FEICON_TRACK_LINE];
    } else {
        colour.x = colour.y = colour.z = 1.0f;
        if (m_viewState == VIEW_EVENT_LIST) {
            colour.w = 1.0f;
            texture = (int)g_feIconTextures[FEICON_TRACK_GLOW];
        } else {
            colour.w = alpha;
            texture = (int)g_feIconTextures[FEICON_TRACK_LINE];
        }
    }
    m_outline->m_color = colour;
    CVec4 tint;
    tint = colour;
    int id = m_id;
    if (!m_outlineChanged)
        return;
    // Another path to draw: the selected junction's own, else that of the location's track.
    SUiItemList *list;
    // each arm must store the count itself, through `this`
    if (m_isCrashJunction && m_viewState == VIEW_EVENT_LIST) {
        SCrashEventPath *junctionPath = &g_crashEventPaths[FindCrashEventIndex(g_crashEventIds[m_entries[g_widgetMgr.m_satNav.m_sel].index])];
        list = &m_outlineList;
        list->m_items = junctionPath->items;
        m_outlineList.m_count = junctionPath->count;
    } else {
        int off = (PickRegionBase(m_region) + id) * sizeof(SLocationPath);
        list = &m_outlineList;
        list->m_items = ((SLocationPath *)((char *)g_locationPaths + off))->items;
        m_outlineList.m_count = ((SLocationPath *)((char *)g_locationPaths + off))->count;
    }
    // these must go through `this` too, not through `list`
    m_outlineList.m_flatness = 1.0f;
    m_outlineList.m_thickness = 10.0f;
    if (!m_isCrashJunction && m_viewState == VIEW_EVENT_LIST) {
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        m_outline->Init(&origin, &scale, &tint,
            g_trackOutlineSides[FindTrackIndex(GetEventTrack(GetEventMember(m_shownEvent, 0)))] * kFifth,
            texture, list);
    } else {
        CVec2 scale(0.0f, 0.0f);
        CVec2 origin(0.0f, 0.0f);
        m_outline->Init(&origin, &scale, &tint, -0.2f, texture, list);
    }
    m_outlineChanged = false;
}

// Must stay a wrapper: a direct call from Update changes the registers of UpdateEventSlots.
static __forceinline void CallUpdateEventSlots(CB3SatNavComponent *w, float dt)
{
    w->UpdateEventSlots(dt);
}

// FUNCTION: 0x000e1f10 ?Update@CB3SatNavComponent@@QAEXM@Z
// Per-frame update of the map after its intro, by m_viewState (VIEW_INTRO ..). dt is the frame time.
void CB3SatNavComponent::Update(float dt)
{
    switch (m_viewState) {
    case VIEW_ZOOM_IN: {
        float t = m_stateTime + dt;
        m_stateTime = t;
        if (krBoxTotalTime > t) {
            UpdateZoom(t, true);
        } else {
            OpenEntryView();
            UpdateZoom(krBoxTotalTime, true);
            m_stateTime = 0.0f;
            m_slotTime = 0.0f;
            m_viewState = VIEW_EVENT_LIST;
        }
        FadeOutSlots(*(int *)&dt);
        m_outlineChanged = true;
        UpdateTrackOutline(1.0f);
        break;
    }
    case VIEW_ZOOM_OUT: {
        float t = m_stateTime - dt;
        m_stateTime = t;
        m_nextJunction = 0;
        if (t > kZero) {
            UpdateZoom(t, false);
        } else {
            UpdateZoom(0.0f, false);
            FeSetPairAlpha(&m_cursorLines[0], 1.0f);
            m_stateTime = 0.0f;
            m_slotTime = 0.0f;
            m_viewState = VIEW_MAP;
            m_numJunctions = 0;
            m_numLocations = 0;
            CloseEventList();
        }
        FadeOutSlots(*(int *)&dt);
        m_outlineChanged = true;
        break;
    }
    case VIEW_CURSOR_MOVE: {
        m_moveTime = dt + m_moveTime;
        if (kPoint4 > m_moveTime) {
            dt = m_moveTime * krInvCursorFlashTime;
        } else {
            dt = 1.0f;
            m_last = m_pos;
            m_moveTime = 0.0f;
            m_slotTime = 0.0f;
            m_viewState = VIEW_MAP;
            m_outlineChanged = true;
            m_cursor = GetLayoutPointAt(m_region, m_pos, m_isCrashJunction);
        }
        MoveCursorLines(dt);
        break;
    }
    case VIEW_MAP:
        m_stateTime = m_stateTime + dt;
        m_clock = m_clock + dt;
        UpdateTrackIcons();
        UpdateLocationSlots(dt);
        UpdateTrackOutline(dt);
        break;
    case VIEW_EVENT_LIST:
        m_stateTime = m_stateTime + dt;
        g_entryViewTime = g_entryViewTime + dt;
        UpdateEntryView();
        if (!m_isCrashJunction)
            CallUpdateEventSlots(this, dt);
        UpdateListCursor(dt);
        break;
    case 4:                             // nothing sets this state
        break;
    }
}

// Puts the cursor on event `index` of location `course`, which is number `pos` of the region.
static __forceinline void SelectEntry(CB3SatNavComponent *w, int region, int pos, bool isCrashJunction, int index, int course)
{
    w->m_pos = pos;
    w->m_isCrashJunction = isCrashJunction;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsCrashJunction[w->m_region] = w->m_isCrashJunction;
    if (w->m_pos != w->m_last) {
        w->m_moveTime = 0.0f;
        w->m_viewState = true;      // VIEW_CURSOR_MOVE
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
                case REGION_US:
                    if (name[6] == 'U')
                        break;
                    continue;
                case REGION_EU:
                    if (name[6] == 'E')
                        break;
                    continue;
                case REGION_AS:
                    if (name[6] == 'A')
                        break;
                    continue;
                default:
                    continue;
                }
                if (IsOnCourse(region, i, course) && !IsCrashEventLocked(i)) {
                    SelectEntry(this, region, pos, true, i, course);
                    return true;
                }
            }
        }
    }
    return false;
}

// SelectEntry again, for NextEntry.
static __forceinline void SelectEntry5(CB3SatNavComponent *w, int region, int pos, bool isCrashJunction, int index, int course)
{
    w->m_pos = pos;
    w->m_isCrashJunction = isCrashJunction;
    w->m_index = index;
    w->m_regionId[region] = course;
    w->m_regionIsCrashJunction[w->m_region] = w->m_isCrashJunction;
    if (w->m_pos != w->m_last) {
        w->m_moveTime = 0.0f;
        w->m_viewState = true;      // VIEW_CURSOR_MOVE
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
    case REGION_US:
        count = 9;
        break;
    case REGION_EU:
        count = 12;
        break;
    case REGION_AS:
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
            case REGION_US:
                if (name[6] == 'U')
                    break;
                continue;
            case REGION_EU:
                if (name[6] == 'E')
                    break;
                continue;
            case REGION_AS:
                if (name[6] == 'A')
                    break;
                continue;
            default:
                continue;
            }
            if (IsOnCourse(region, i, course) && !IsCrashEventLocked(i)) {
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
