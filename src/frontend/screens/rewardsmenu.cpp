// The REWARDS menu: trophies, garage, signature takedowns, special events, crash headlines, with a picture for each
// (CB3MyBurnoutRewardsPage, g_screenMgr+0x1030).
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
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "core/vec4init.h"
#include "frontend/screenviews.h"
#include "frontend/online/lobbypage.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/feicons.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
#include "core/vec4init.h"

// The game has seven objects in this block that leave nothing in the image; zero vectors fit. Their names are guesses.
const CVec2 kIconPivot(0.0f, 0.0f);
const float krIconTotalWidth = krTilePixels * 4.0f;                     // 0x0056BCD4 64
const float krIconHeight = krTilePixels * 4.0f;                         // 0x0056BCB0 64
const float krListRowExtentY = krTilePixels * 2.0f;                     // 0x0056BC6C 32
const float krRowSpacing = krHelpBarPixels * 0.65f;                     // 0x0056BC98 20.8
const float krButtonListX = krTilePixels * 3.0f;                        // 0x0056BD44 48
const float krPanelPosY = krTilePixels * 3.0f;                          // 0x0056BD10 48
const float krRightSpace = krTilePixels * 3.0f;                         // 0x0056BD38 48
const float krLowerBorder = krTilePixels * 3.0f;                        // 0x0056BCA8 48
const CVec2 kRowPivot(0.0f, 0.0f), kTitlePivot(0.0f, 0.0f), kListPivot(0.0f, 0.0f);
const CVec2 kPanelPivot(0.0f, 0.0f), kTextPivot(0.0f, 0.0f), kPictureOffset(0.0f, 0.0f);   // the last one: 0x004A2D20
const float krArrowWidth = krTilePixels * 6.0f;                         // 0x0056BC90 96
const float krButtonPivotX = krArrowWidth * 0.5f;                       // 0x0056BCA4 48
const CVec2 kPicturePosition(450.0f, 215.0f);                           // 0x00403D70
const CVec2 kPicturePivot(0.5f, 0.5f);                                  // 0x00403D78
const CVec2 kPictureSize(240.0f, 272.0f);                               // 0x00403D80
const CVec4F kPictureColour(1.0f, 1.0f, 1.0f, 1.0f);                    // 0x00403D90
extern const CVec2 kPictureScale(1.0f, 1.0f);                           // 0x00403DA0
const float krButtonFullHeight = krTilePixels * 3.0f;                   // 0x0056BC9C 48
const float krArrowMargin = krTilePixels * 3.0f;                        // 0x0056BCF4 48
const float krPhotoSpan = krTilePixels * 5.0f;                          // 0x0056BCB8 80
const float krListImageHalfWidth = krPhotoSpan * 0.5f;                  // 0x0056BD2C 40

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants224(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000813b0 ?PrepareRewardsPage@@YG_NPAVCB3MyBurnoutRewardsPage@@@Z
// Opens the screen with the cursor on its current entry: five text rows, the title, the fader and the help line.
// The locals firstItem, thirdItem, lastItem and helpText must stay.
bool __stdcall PrepareRewardsPage(CB3MyBurnoutRewardsPage *list)
{
    CONV_STACK(list);       // ONLY-MATCHING
    CB3MyBurnoutRewardsPage *view = list;
    if (&g_screenMgr.m_loadingScreen == g_frontEndShared.m_screen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = list;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    view->m_list.pos = view->m_cursor;
    view->m_list.count = CB3MyBurnoutRewardsPage::NUM_ENTRIES;
    CMenuItem *firstItem = view->m_items;
    firstItem->text = g_textBank->strings[TEXT_TROPHIES];
    firstItem->disabled = false;
    firstItem->isNew = false;
    view->m_items[1].text = g_textBank->strings[TEXT_GARAGE];
    view->m_items[1].disabled = false;
    view->m_items[1].isNew = false;
    CMenuItem *thirdItem = &view->m_items[2];
    thirdItem->text = g_textBank->strings[TEXT_SIGNATURE_TAKEDOWNS];
    thirdItem->disabled = false;
    thirdItem->isNew = false;
    view->m_items[3].text = g_textBank->strings[TEXT_SPECIAL_EVENTS];
    view->m_items[3].disabled = false;
    view->m_items[3].isNew = false;
    view->m_items[4].text = g_textBank->strings[TEXT_CRASH_HEADLINES];
    CMenuItem *lastItem = &view->m_items[4];
    lastItem->disabled = false;
    lastItem->isNew = false;
    view->m_08 = -1;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &view->m_list, firstItem, false, krScreenWidth, false);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_REWARDS]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *helpText = g_textBank->strings[TEXT_HELP_REWARDS];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = helpText;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    ShowRewardsPicture(view->m_cursor);
    return true;
}

// FUNCTION: 0x00081550
// The update while idle: back leaves, up/down move the selection (and change the
// picture), accept opens the selected page.
void CB3MyBurnoutRewardsPage::Update()
{
    CB3MyBurnoutRewardsPage *listView = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CPad *input = &g_pads[g_padOfPlayer1];
    if (input->menu.rep[kMenuBack].pressed) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
    } else {
        if (input->menu.rep[kMenuUp].pressed && listView->m_list.pos != 0) {
            listView->m_list.pos--;
        } else if (input->menu.rep[kMenuDown].pressed && listView->m_list.pos + 1 < listView->m_list.count) {
            listView->m_list.pos++;
        } else {
            if (input->menu.rep[kMenuAccept].pressed) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_pad = g_game.input.acceptPad;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
            }
            return;
        }
        listView->m_cursor = listView->m_list.pos;
        ShowRewardsPicture(listView->m_cursor);
    }
}

// FUNCTION: 0x000816d0
// Shows the picture of an entry of the menu (CB3MyBurnoutRewardsPage::ENTRY_).
void ShowRewardsPicture(int entry)
{
    if (g_widgetMgr.m_imageRow.m_active)
        g_widgetMgr.m_imageRow.Release();
    switch (entry) {
    case CB3MyBurnoutRewardsPage::ENTRY_TROPHIES: {
        int iconId = FEICON_TROPHY;
        g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case CB3MyBurnoutRewardsPage::ENTRY_GARAGE: {
        int iconId = FEICON_CAR;
        g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case CB3MyBurnoutRewardsPage::ENTRY_SIGNATURES: {
        int iconId = FEICON_POLAROIDS;
        g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case CB3MyBurnoutRewardsPage::ENTRY_SPECIAL_EVENTS: {
        int iconId = FEICON_LETTER;
        g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case CB3MyBurnoutRewardsPage::ENTRY_HEADLINES: {
        int iconId = FEICON_NEWSPAPER;
        g_widgetMgr.m_imageRow.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    }
}
