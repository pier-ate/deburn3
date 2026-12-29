// The choice of a track or a crash junction of a region (g_widgetMgr+0x6EF0): "< name >" at the top right, with an arrow on
// each side.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include <float.h>
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // CB3RecordsSelectPage::KIND_
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "assets/progressiondata.h"
#include "assets/events.h"
#include "assets/trackregion.h"         // TrackIndexOf (FindTrackIndex 0x158640, inline)
#include "track/texdict.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krNameGap      = 8.0f;
const float krNameTextSize = 26.0f;

const float krArrowsLastX = krMenuPageRightEdge;                        // 0x00570980 610
const float krRightArrowMiddleY = krTilePixels * 6.0f;                  // 0x00570938 96


// The size of an arrow, and where the two arrows are in the texture "CarArrow".
extern CVec2 g_carArrowSize;            // 0x004073C0 (12, 24)
extern CVec2 g_carArrowLeftUV0;         // 0x004073C8
extern CVec2 g_carArrowRightUV0;        // 0x004073D0
extern CVec2 g_carArrowRightUV1;        // 0x004073D8
#include "core/vec2init.h"
extern SVec2Init g_carArrowLeftUV1Data;  // 0x004073E0
#define g_carArrowLeftUV1 ((CVec2 &)g_carArrowLeftUV1Data)

// FUNCTION: 0x000cae70
// Opens the choice with entry `index`. `mode` 0: the tracks of `region`, 1 and 2: its crash junctions. Called by OpenDetail 0x80730.
bool CB3HSelectComponent::Init(int mode, int region, int index)
{
    m_active = true;
    m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    m_mode = mode;
    m_region = region;
    m_count = BuildList();
    m_index = index;
    m_left = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
    m_right = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
    m_name = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
    Refresh();
    return true;
}

// FUNCTION: 0x000caef0
// Slot 1: closes the choice. Must be a loop.
void CB3HSelectComponent::Release()
{
    m_active = false;
    CFeSprite **p = &m_left;
    for (int i = 0; i < 3; i++) {
        if (p[i]) {
            g_frontEndShared.m_spritePool.FreeInline(p[i], m_layer + 1);
            p[i] = 0;
        }
    }
}

// FUNCTION: 0x000cb010
CgsID CB3HSelectComponent::Next()
{
    if (++m_index >= m_count)
        m_index = 0;
    return Refresh();
}

// FUNCTION: 0x000cb040
// Shows the chosen entry: the right arrow at (610, 96), the name to its left and the left arrow before the name. Returns
// the id of the entry.
CgsID CB3HSelectComponent::Refresh()
{
    CTexture *tex = g_feTextures->Find("CarArrow");
    {
        CVec2 pivot(1.0f, 0.5f);
        CVec2 pos(krArrowsLastX, krRightArrowMiddleY);
        m_right->SetImage(&pos, &pivot, &g_carArrowSize, &g_frontEndShared.m_white, tex, &g_carArrowRightUV0,
                          &g_carArrowRightUV1, 0);
    }

    const unsigned short *text;     // text and id stay unset for a mode below 0 or above 2, as in the game (0xCB112)
    CgsID id;
    if (m_mode != CB3RecordsSelectPage::KIND_RACING) {
        if (m_mode > CB3RecordsSelectPage::KIND_RACING && m_mode <= CB3RecordsSelectPage::KIND_TEAM_CRUSH) {
            text = g_textBank->strings[m_crashEventText[m_index]];
            id = m_crashEvents[m_index];
        }
    } else {
        text = g_textBank->strings[m_trackText[m_index]];
        id = m_tracks[m_index];
    }
    {
        CVec2 namePivot(1.0f, 0.5f);
        CVec2 namePos(krArrowsLastX - (g_carArrowSize.x + krNameGap), krRightArrowMiddleY);
        m_name->SetText(&namePos, &namePivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, krNameTextSize, 1.5f, text, FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
    }

    {
        CVec2 leftPivot(1.0f, 0.5f);
        CVec2 leftPos(m_name->pos.x - krNameGap, krRightArrowMiddleY);
        m_left->SetImage(&leftPos, &leftPivot, &g_carArrowSize, &g_frontEndShared.m_white, tex, &g_carArrowLeftUV0,
                         &g_carArrowLeftUV1, 0);
    }
    return id;
}

// CIdList::GetRegion (0x157630), inline: the region is the first letter of the track's name. Must stay a copy in this file.
static __forceinline int IdRegionInline(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    case 'U':
        return REGION_US;
    }
    return REGION_NONE;
}

// FUNCTION: 0x000cb1f0
// Collects the ids and names of the entries: in mode 0 the tracks of the region, in modes 1 and 2 its crash junctions
// (g_crashEventIds). Returns how many there are.
int CB3HSelectComponent::BuildList()
{
    int n = 0;
    if (m_mode != CB3RecordsSelectPage::KIND_RACING) {
        if (m_mode > CB3RecordsSelectPage::KIND_RACING) {
            if (m_mode > CB3RecordsSelectPage::KIND_RACING && m_mode <= CB3RecordsSelectPage::KIND_TEAM_CRUSH) {
                for (int i = 0; i < kNumCrashEventIds; i++) {
                    if (IsInRegion(i, m_region)) {
                        m_crashEvents[n] = g_crashEventIds[i];
                        m_crashEventText[n] = CrashEventNameText(i);
                        n++;
                    }
                }
            }
        }
    } else {
        {
            int i = 0;
            while (i < g_game.trackList.count) {
                CgsID id = g_game.trackList.ids[i];
                if (IdRegionInline(id) == m_region) {
                    m_tracks[n] = id;
                    m_trackText[n] = GetTrackVariantNameId(TrackIndexOf(id));
                    n++;
                }
                i++;
            }
        }
    }
    return n;
}

CVec2 g_carArrowSize(12.0f, 24.0f);                      // 0x004073c0
CVec2 g_carArrowLeftUV0(0.3125f, 0.0f);                  // 0x004073c8
CVec2 g_carArrowRightUV0(0.5f, 0.0f);                    // 0x004073d0
CVec2 g_carArrowRightUV1(0.3125f, 0.65625f);             // 0x004073d8
#include "core/vec2init.h"
SVec2Init g_carArrowLeftUV1Data(0.5f, 0.65625f); // 0x004073E0
