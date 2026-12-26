// Front-end screen C_vt_003ABE9C (g_screenMgr+0x1030, the extras list) (config/tu_split.csv tu 222,
// 0x813B0-0x817D0: headers H1 H2 H3 H5 H4 H6).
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
#include "frontend/p23_fe.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/textbank.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 224 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"

// Seven objects of two compiler numbers each stand in this block in the game that leave nothing in .data (ownconsts.py: hidden objects): zero vectors, names guessed.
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
const float krArrowWidth =krTilePixels * 6.0f;                         // 0x0056BC90 96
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
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000813b0 ?ExtrasListOpen@@YG_NPAUCExtrasList@@@Z
// (formerly not matching:  same instructions; the list/items Setup LEAs: game list=ECX early and items=EAX late, ours both early with EAX/ECX swapped, and the last item's two flag stores land after the pushes; tried: list/items locals at the top or mid-way, list stores moved late, forceinline Setup wrapper, help store order, no cursor cast; suspect: scheduling/regalloc tie also seen in look-alike 0x85170; best score 28 with the driver's own SetHelp stand-in this=EAX help=EBX; the help block matches since esc142's help-text local)
// Opens the extras list screen with the cursor on its current entry: five text rows, the title, the fader and the help line.
bool __stdcall ExtrasListOpen(CExtrasList *list)
{
    CONV_STACK(list);
    CExtrasListView *view = (CExtrasListView *) list;
    if (&g_screenMgr.m_s0BFC == g_feFade.m_screen) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = list;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    view->m_list.pos = view->m_cursor;
    view->m_list.count = 5;
    CMenuItem *firstItem = view->m_items;
    firstItem->text = g_textBank->strings[434];
    firstItem->enabled = false;
    firstItem->highlight = false;
    view->m_items[1].text = g_textBank->strings[2538];
    view->m_items[1].enabled = false;
    view->m_items[1].highlight = false;
    CMenuItem *thirdItem = &view->m_items[2];
    thirdItem->text = g_textBank->strings[1753];
    thirdItem->enabled = false;
    thirdItem->highlight = false;
    view->m_items[3].text = g_textBank->strings[3032];
    view->m_items[3].enabled = false;
    view->m_items[3].highlight = false;
    view->m_items[4].text = g_textBank->strings[3033];
    CMenuItem *lastItem = &view->m_items[4];
    lastItem->enabled = false;
    lastItem->highlight = false;
    view->m_08 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &view->m_list, firstItem, false, krScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[878]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *helpText = g_textBank->strings[1776];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = helpText;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
    Func_816D0(view->m_cursor);
    return true;
}

// FUNCTION: 0x00081550
// Extras list screen update while idle: back leaves (phase 4), up/down move the selection (and rebuild
// the icon row), accept leaves through the fade-out (phase 3).
void C_vt_003ABE9C::Slot0()
{
    CExtrasListView *listView = (CExtrasListView *)this;
    if (g_feFade.m_phase != 5)
        return;
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    if (P23Raw<short>(input, 0x58)) {           // back
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else {
        if (P23Raw<short>(input, 0x28) && listView->m_list.pos != 0) {                              // up
            listView->m_list.pos--;
        } else if (P23Raw<short>(input, 0x34) && listView->m_list.pos + 1 < listView->m_list.count) {   // down
            listView->m_list.pos++;
        } else {
            if (P23Raw<short>(input, 0x40)) {   // accept
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_pad = g_game.input.m_b38;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
            }
            return;
        }
        listView->m_cursor = listView->m_list.pos;
        Func_816D0(listView->m_cursor);
    }
}

// FUNCTION: 0x000816d0
// Rebuilds the icon row of the extras screen for a list entry (0..4): one icon, whose id is 0x89..0x8D.
void Func_816D0(int entry)
{
    if (g_widgetMgr.m_w6ED0.m_active)
        g_widgetMgr.m_w6ED0.Release();
    switch (entry) {
    case 0: {
        int iconId = 0x89;
        g_widgetMgr.m_w6ED0.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case 1: {
        int iconId = 0x8A;
        g_widgetMgr.m_w6ED0.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case 2: {
        int iconId = 0x8B;
        g_widgetMgr.m_w6ED0.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case 3: {
        int iconId = 0x8C;
        g_widgetMgr.m_w6ED0.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    case 4: {
        int iconId = 0x8D;
        g_widgetMgr.m_w6ED0.Setup(&kPictureColour.x, 1, &iconId, &kPicturePosition.x, &kPicturePivot.x, &kPictureSize.x, &kPictureOffset.x, &kPictureScale.x);
        break;
    }
    }
}
