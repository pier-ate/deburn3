// The list of the online Road Rage: the name of the player's team as the title, and one row for each car of the blue team, in
// race order, with the name and the distance to the finish. (The red team are the pursuers.)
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
#include "hud/racestate.h"
#include "hud/scorelist.h"
#include "core/textbank.h"
#include <float.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename or move them alone.
const float krScoreListBarWidth    = 210.0f;
const float krScoreListTitleHeight = 40.0f;
const float krScoreListTextHeight  = 24.0f;
const float krScoreListNameGap     = 10.0f;
const float krScoreListTop         = 120.0f;
static const wchar_t kEllipsisText[] = { 0x2026, 0 };                   // 0x00389948

const float krValueColumnRight = krScoreListTextHeight * 7.0f;          // 0x0054FC8C 168
const float krScoreListRowPitch = krHudPanelGap;                        // 0x0054FC90 27

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Where the code below has the same values, it must keep them as numbers.
inline float UnplacedConstants114(float r) { return r * krScoreListBarWidth; }

// 0x00058F80 (defined below)
void __stdcall RefreshScoreList(CB3HUDScoreList *w);

// From the front-end's 2D library, whose headers clash with hudwidget.h's CFont.
float MeasureFeText(const unsigned short *text, unsigned char flags);   // 0xF67B0
struct CFeSprite;
struct CFeImageCtx;
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx);                    // 0x1C1A60 (image draw callback)
extern int g_hudIconTextures[17];                                      // 0x004608F0 the HUD's icon textures
#define g_strikePipTexture ((void *)g_hudIconTextures[1])                     // 0x004608F4 "hud_sign_skull"

// A copy of CFeTexDict::Alloc 0x1C6850 to be expanded: the game expands it in Init and calls it from RefreshScoreList.
static __forceinline CHudSprite *InitAllocSprite(CHudView *view, int pool, CHudSprite *parent)
{
    CFeTexDict *dict = (CFeTexDict *)view;
    CFeBlockList *list = &dict->m_layers[pool].blocks;
    CFeBlock *block = list->heap->freeList;
    if (block) {
        list->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *used = list->used;
        if (!used) {
            block->next = used;
        } else {
            block->next = used;
            used->prev = block;
        }
        list->used = block;
    }
    CHudSprite *spr = (CHudSprite *)(block + 1);
    spr->parent = (CHudSprite *)parent;
    return spr;
}

// Places a split-bar sprite: its texture scale for the current HUD grid, then position, size and colour (the block of the
// front-end's SetSplitBar, widgets/postevent.cpp).
static __forceinline void SetSplitBar(CHudSprite *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size)
{
    float *uv = &spr->u;
    float k = 19.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    uv[0] = 0.0f;
    uv[1] = k * (size.y / size.x);
    spr->pos = anchor - size * pivot;
    spr->size = size;
    spr->colour = g_hudManager.barColour;
    spr->draw = DrawSplitBar;
}

// FUNCTION: 0x00058ad0 ?Init@CB3HUDScoreList@@QAEXXZ
// Creates the sprites: a bar, a name and a distance for each racer who is no pursuer, and the title with its bar. The title
// is RED TEAM if the first racer (the player) is a pursuer, else BLUE TEAM.
void CB3HUDScoreList::Init()
{
    CHudView *view = &m_owner->players[m_player].view;
    m_ready = true;
    int n = 1;
    for (int r = 0; r < g_raceState.numRacers; r++) {
        bool done = g_raceState.racers[r]->progress.isPursuer;
        if (!done)
            n += 2;
    }
    CB3HUDComponent::Init(2, 0, n, 1, m_anchor0, m_flags0);
    m_poolNext = m_poolId + 1;
    m_poolBase = m_poolId;
    int i;
    for (i = 0; i < n; i++)
        m_sprites[i] = InitAllocSprite(view, m_poolNext, m_root);
    for (; i < 12; i++)
        m_sprites[i] = 0;
    int c = 0;
    do {
        m_icons[c] = 0;
    } while (++c < 5);
    int j = 0;
    int k;
    for (k = 0; k < g_raceState.numRacers; k++) {
        if (g_raceState.racers[k]->progress.isPursuer)
            continue;
        m_bars[j] = InitAllocSprite(view, m_poolBase, m_root);
        float y = (float)j * krScoreListRowPitch + krScoreListTop;
        SetSplitBar(m_bars[j], CVec2(-30.0f, y), CVec2(0.0f, 0.0f), CVec2(210.0f, krScoreListTextHeight));
        j++;
    }
    m_bars[k] = InitAllocSprite(view, m_poolBase, m_root);
    SetSplitBar(m_bars[k], CVec2(-30.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(210.0f, 27.0f));
    CVec4 colA, colB;
    int id;
    if (g_raceState.racerPool[0].progress.isPursuer) {
        colA = g_hudManager.colourHi;
        colB = g_hudManager.colourMid;
        id = 0x89c;         // RED TEAM
    } else {
        colA = g_hudManager.lightBlue;
        CVec4 t;
        t.x = 0.2f;
        t.y = 0.4f;
        t.z = 0.6f;
        t.w = 1.0f;
        colB = t;
        id = 0x89b;         // BLUE TEAM
    }
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    m_sprites[n - 1]->SetText(&pos, &pivot, &colA, &colB, krScoreListTitleHeight, 1.0f, g_textBank->strings[id], FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
    RefreshScoreList(this);
}


// FUNCTION: 0x00058f70 ?Update@CB3HUDScoreList@@
// Draws the list anew each frame (dt is unused).
void CB3HUDScoreList::Update(float dt)
{
    RefreshScoreList(this);
}

// The image-draw callback's context, at sprite + 0x20 (Draw2DImage 0x1C1A60: uv rectangle,
// texture, palette).
struct SHudImageCtx
{
    CVec2 uv0, uv1;
    const void *texture;
    int palette;
};
typedef char CheckSize_SHudImageCtx[sizeof(SHudImageCtx) == 0x18 ? 1 : -1];

// Bounded copies of cg1/wstring.cpp (WStrNCpy 0x1B2E20 / WStrNCat 0x1B2EA0), expanded in place.
static __forceinline void HudNCpy(const UTF16 *src, UTF16 *dst, int size)      // the source must stay first
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *last = 0;
}

static __forceinline void HudNCat(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *last = 0;
}

// WStrCat (0x1B2E60) expanded.
static __forceinline void HudCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

// Must stay a wrapper: a direct call from RefreshScoreList changes how IntToWStr takes its arguments.
static __forceinline void ScoreTenthDigit(UTF16 *s, unsigned tenth)
{
    IntToWStr(s, tenth, 1, 0);
}

// One decimal, with a minus sign in front of a negative value.
static __forceinline void ScoreDistance(UTF16 *s, float value)
{
    if (value < 0.0f) {
        value = 0.0f - value;
        *s++ = g_minusSign;
    }
    int whole = (int)value;
    s = FormatInt(s, whole);
    *s = g_decimalPoint;
    ScoreTenthDigit(s + 1, (unsigned)((value - (float)whole) * 10.0f));
}

// CRaceProgress::LapDistance (0x194380) expanded.
static __forceinline float RacerLapDistance(CRaceProgress *p)
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = sp[p->split - 1].distance;
    float seg = sp[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
}

// The distance driven since the first lap began, all laps together (0 before that).
static __forceinline float RacerDriven(CRaceProgress *p)
{
    if (p->lapStart == -1.0f)
        return 0.0f;
    return RacerLapDistance(p) - p->lapStart;
}

// The distance a racer still has to cover (as escapedistance.cpp's DistanceToGo).
static __forceinline float DistanceToGo(CRaceProgress *p)
{
    float d;
    if (g_raceState.pointToPoint) {
        float total = RaceLength(p->numLaps);
        d = total - RacerLapDistance(p) - p->distanceOffset;
    } else {
        float total = RaceLength(p->numLaps);
        d = total - RacerDriven(p);
    }
    return d;
}

// A new sprite in the widget's text and icon pool, for a row of the list.
// Must stay as it is: the parent is a parameter, the pool is read in here.
static __forceinline CHudSprite *AllocRowSprite(CB3HUDScoreList *w, CFeTexDict *dict, CHudSprite *parent)
{
    return (CHudSprite *)dict->Alloc((int)parent, w->m_poolNext);
}

// FUNCTION: 0x00058f80 ?RefreshScoreList@@YGXPAVCB3HUDScoreList@@@Z
// Fills the rows, one per car of the blue team in position order: name left, right the distance to the finish (for a player of
// the red team how far the car is ahead of the player, in red if it is behind) or, for a car that is out, a skull. Must stay:
// w->m_distances[slot] written out at each use, not through a local.
void __stdcall RefreshScoreList(CB3HUDScoreList *w)
{
    CFeTexDict *dict = (CFeTexDict *)&w->m_owner->players[w->m_player].view;
    int slot = 0;
    for (int pos = 0; pos < g_raceState.numRacers; pos++) {
        // The racer holding this race position (the last racer if none does).
        CRacer *r = 0;
        int idx;
        for (idx = 0; idx < g_raceState.numRacers; idx++) {
            r = g_raceState.racers[idx];
            if (r->progress.rank == pos + 1)
                break;
        }
        if (r->progress.isPursuer)
            continue;

        CVec4 colA, colB;
        unsigned char flags;
        if (r == &g_raceState.racerPool[0]) {
            colA = g_hudManager.barColour;
            colB = g_hudManager.lightBlue;
            flags = FETEXT_OUTLINE;
        } else {
            colA = g_hudManager.lightBlue;
            colB = g_hudManager.lightBlue;
            flags = FETEXT_OUTLINE | FETEXT_ONE_COLOUR;
        }
        float y = (float)slot * krScoreListRowPitch + krScoreListTop;

        bool showIcon = r->progress.retired || (r->progress.kind == RACERKIND_NETWORK && r->progress.ai->disabled);
        if (showIcon) {
            // The skull in the distance's place.
            if (w->m_sprites[slot * 2 + 1]) {
                dict->FreeInline(w->m_sprites[slot * 2 + 1], w->m_poolNext);
                w->m_sprites[slot * 2 + 1] = 0;
                w->m_icons[slot] = AllocRowSprite(w, dict, w->m_root);
            }
            CHudSprite *icon = w->m_icons[slot];
            SHudImageCtx *ctx = (SHudImageCtx *)&icon->u;
            ctx->texture = g_strikePipTexture;
            ctx->uv0 = CVec2(0.0f, 0.0f);
            ctx->uv1 = CVec2(1.0f, 1.0f);
            ctx->palette = 0;
            {
                CVec2 anchor(krValueColumnRight, y);
                CVec2 pivot(1.0f, 0.0f);
                CVec2 size(krScoreListTextHeight, krScoreListTextHeight);
                icon->Place(anchor, pivot, size, g_hudManager.barColour, (HudDrawFn)Draw2DImage);
            }
        } else {
            // Distance text.
            if (w->m_icons[slot]) {
                dict->FreeInline(w->m_icons[slot], w->m_poolNext);
                w->m_icons[slot] = 0;
                w->m_sprites[slot * 2 + 1] = AllocRowSprite(w, dict, w->m_root);
            }
            bool behind = false;
            UTF16 space[2] = { 0x20, 0 };
            float distance;
            CRaceProgress *p = &r->progress;
            if (g_raceState.racerPool[0].progress.isPursuer) {
                distance = g_raceState.racerPool[0].progress.gaps[idx];     // stored by UpdateRacerGaps 0x18E0E0
                if (distance < 0.0f)
                    behind = true;
            } else
                distance = DistanceToGo(p);

            const UTF16 *unitText;
            if (g_language == 0 || g_language == 1) {               // the two kinds of English
                distance *= krMetresToMiles;
                unitText = g_textBank->strings[TEXT_UNIT_MILES];
            } else {
                distance *= 0.001f;
                unitText = g_textBank->strings[TEXT_UNIT_KM];
            }

            ScoreDistance(w->m_distances[slot], distance);
            HudNCat(w->m_distances[slot], space, 0x20);
            HudNCat(w->m_distances[slot], unitText, 0x20);

            if (behind) {
                colA = g_hudManager.colourHi;
                colB = g_hudManager.colourMid;
            } else if (r == &g_raceState.racerPool[0]) {
                colA = g_hudManager.barColour;
                colB = g_hudManager.colourLo;
            } else {
                colA = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
                colB = g_hudManager.colourHi;
            }
            w->m_sprites[slot * 2 + 1]->SetText(&CVec2(krValueColumnRight, y), &CVec2(1.0f, 0.0f), &colA, &colB, krScoreListTextHeight, 1.0f, w->m_distances[slot], FETEXT_OUTLINE | FETEXT_KEEP_OFFSET, FLT_MAX);
        }

        // The racer's name, shortened with an ellipsis to fit left of the distance. The game forgets to multiply the width of the
        // ellipsis by the letter height, so a shortened name can still reach into the distance (0x59716).
        float avail;
        if (w->m_sprites[slot * 2 + 1])
            avail = w->m_sprites[slot * 2 + 1]->pos.x - w->m_sprites[slot * 2]->pos.x - krScoreListNameGap;
        else
            avail = w->m_icons[slot]->pos.x - w->m_sprites[slot * 2]->pos.x - krScoreListNameGap;
        UTF16 *name = w->m_names[slot];
        HudNCpy((const UTF16 *)r->progress.name, name, 16);
        float width = MeasureFeText(name, flags | FETEXT_KEEP_OFFSET) * krScoreListTextHeight;
        if (width > avail) {
            float ellipsis = MeasureFeText(kEllipsisText, flags | FETEXT_KEEP_OFFSET);
            int len = WStrLen(name);
            while (len > 1 && width + ellipsis > avail) {
                len--;
                name[len] = 0;
                width = MeasureFeText(name, flags | FETEXT_KEEP_OFFSET) * krScoreListTextHeight;
            }
            HudCat(name, kEllipsisText);
        }
        w->m_sprites[slot * 2]->SetText(&CVec2(0.0f, y), &CVec2(0.0f, 0.0f), &colA, &colB, krScoreListTextHeight, 1.0f, name, flags, FLT_MAX);
        slot++;
    }
}
