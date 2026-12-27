// HUD TU 107 (provisional; config/tu_split.csv, 0x58AD0-0x59850, .CRT$XCU seg 101). Only the
// speed accessor at its end is decompiled; the widget at 0x58AD0-0x59837 (Init, Update, a 2.2 KB
// Refresh) is not attempted yet.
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
#include "hud/hud013widget.h"
#include "core/textbank.h"
#include <float.h>

// The file's own constants, in the game's order (row 114 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krScoreListBarWidth    = 210.0f;
const float krScoreListTitleHeight = 40.0f;
const float krScoreListTextHeight  = 24.0f;
const float krScoreListNameGap     = 10.0f;
const float krScoreListTop         = 120.0f;
static const wchar_t kEllipsisText[] = { 0x2026, 0 };                   // at 0x00389948 (q24x: a constant of the file, not a literal, which is one object for the program)

const float krValueColumnRight = krScoreListTextHeight * 7.0f;          // 0x0054FC8C 168
const float krScoreListRowPitch = krHudPanelGap;                        // 0x0054FC90 27

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants114(float r) { return r * krScoreListBarWidth; }

// TU-local constants (.CRT$XCU 0x267EA0 / 0x267EC0; the names carry the .bss address 0x54fcXX).

// 0x00058F80 (defined below): ret 4, the widget on the stack.
void __stdcall Func_58F80(CB3HUDScoreList *w);

// Callees in the front-end 2D library (their headers clash with hudwidget.h's CFont; same mangling).
float MeasureFeText(const unsigned short *text, unsigned char flags);   // 0xF67B0 (text=EAX, flags on the stack)
struct CFeSprite;
struct CFeImageCtx;
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx);                    // 0x1C1A60 (image draw callback)
extern int g_strikePipLayers[17];                                      // 0x004608F0 the HUD's icon textures
#define g_fe_4608F4 ((void *)g_strikePipLayers[1])                     // 0x004608F4 icon texture (b6x)

// CFeTexDict::Alloc (0x1C6850, render2d_006) expanded: the game inlines it into Init's three sprite
// allocations and calls the out-of-line copy from Func_58F80 (w32c: one `inline` definition could not do
// both; the real body is the out-of-line one, this is the expanded form).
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
    *(int *)((char *)spr + 0x38) = (int)parent;
    return spr;
}

// Places a split-bar sprite: its texture scale for the current HUD grid, then position, size and colour (the block of the
// front-end's SetSplitBar, C_vt_003AB500.cpp).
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

// FUNCTION: 0x00058ad0 ?Init@CB3HUDScoreList@@QAEXXZ (h7d 225 -> MATCH: the real SetText in the harness 225 -> 185; both bars
// through the inlined SetSplitBar with the sprite re-read from m_bars[] 185 -> 69; the racer loop's own counter `k`, not the
// sprite loop's `i` 69 -> 50; m_50 cleared by a do-while, which gives its zero a register of its own 50 -> 0.
// History before that: w51r 233 -> 225: the title text is read at the call, `SetText(.., g_textBank->strings[id])`, no `text` local (the game loads g_textBank after the colour join and stores colB right after the first three pushes; with the local ours loads it before the pushes); tried, no gain: a file-local `const CVec2 &` wrapper for pos/pivot as expression temporaries (233: the first/last block order is unchanged, pos/pivot stores still come before colB's), colA/colB/t declared at function scope (225, the frame stays 0x58 vs 0x68: t and colB still share one slot in ours, the game has t 0x40 / colB 0x50 / colA 0x60 apart), `for (k < 5) m_50[k] = 0` instead of five stores (259: ebx stays the zero register, the game zeroes the five stores with ECX and `xor ebx,ebx` after them). Left: ours hoists 210.0f into XMM6 (a free register in the loops; the game has XMM6/XMM7 as loop temporaries, the `(g-g)*32` product in XMM6, and reloads 210.0 per use), slot layout of colA/colB/t, the zero register of the m_50 stores. Older: w49ab 233 re-measured, insns 302 = 302, frame 0x68 vs 0x58: the game has 0x10 more (colA at the top of the frame, t 0x40, colB 0x50, pos/pivot 4-byte pairs); declaring colB before colA changes nothing (slot order follows use, not declaration); ours hoists 210.0f into XMM6 before the first loop (+1 insn row) where the game reloads it per use; esc616 373 -> 339: both bars' u/v through
// `float *uv = &s->u` (hud_007's esc107 form). Older: written from the disassembly; 272 diff lines from register homes: the game spills the view pointer to [esp+0x14] (ours keeps it in EBX), uses BL as the loop-1 flag temp, keeps n in EDI/EBX differently and has a 0x68 frame (ours 0x78: one extra CVec4 slot); inlined CFeTexDict::Alloc (harness: inline copy + pointer pin) matches in shape; tried: bool temp for racer flag, CVec4 t temp vs direct; esc441 429 -> 373: the driver's inline Alloc now has render2d_006's FeMoveBlock link form (`used` read once, `b->next = used` in both arms: the game's two `mov [eax],ecx`); costs 0x58F80 1259 -> 1291 (it calls Alloc out of line); left: view in EBX (game spills it to [esp+0x14], then BL holds the finished flag), frame 0x78 vs 0x68; tried: the tail bar sprite in its own block (no change), H13_SETTEXT_SAME (372, 0x58F80 1298))
void CB3HUDScoreList::Init()
{
    CHudView *view = &m_owner->players[m_player].view;
    m_ready = true;
    int n = 1;
    for (int r = 0; r < g_raceState.numRacers; r++) {
        bool done = g_raceState.racers[r]->progress.finished;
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
        if (g_raceState.racers[k]->progress.finished)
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
    if (g_raceState.racerPool[0].progress.finished) {
        colA = g_hudManager.colourHi;
        colB = g_hudManager.colourMid;
        id = 0x89c;
    } else {
        colA = g_hudManager.white;
        CVec4 t;
        t.x = 0.2f;
        t.y = 0.4f;
        t.z = 0.6f;
        t.w = 1.0f;
        colB = t;
        id = 0x89b;
    }
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    m_sprites[n - 1]->SetText(&pos, &pivot, &colA, &colB, krScoreListTitleHeight, 1.0f, g_textBank->strings[id], 0x21, FLT_MAX);
    Func_58F80(this);
}


// FUNCTION: 0x00058f70 ?Update@CB3HUDScoreList@@
// Slot 0 forwards `this` to 0x58F80 as a tail call (dt is unused).
void CB3HUDScoreList::Update(float dt)
{
    Func_58F80(this);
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

// Bounded copies of cg1/string_001.cpp (WStrNCpy 0x1B2E20 / WStrNCat 0x1B2EA0), expanded in place.
static __forceinline void HudNCpy(const UTF16 *src, UTF16 *dst, int size)      // i5p: source first, 0x58F80 517 -> 496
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

// esc682 (esc568 wrapper): Func_58F80 holds CVec4 locals; its direct IntToWStr call took the hub's dst=EAX away
// in the whole-program link (build/agent_esc682/scan1.py).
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

// The distance driven since the lap's start mark (0 before it is set).
static __forceinline float RacerDriven(CRaceProgress *p)
{
    if (p->lapStart == -1.0f)
        return 0.0f;
    return RacerLapDistance(p) - p->lapStart;
}

// The distance a racer still has to cover (as hud_004.cpp's DistanceToGo).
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
// matching (m62x): the parent is a parameter and the pool is read in here (0x590E5: root first, then the pool); see Func_58F80's note.
static __forceinline CHudSprite *AllocRowSprite(CB3HUDScoreList *w, CFeTexDict *dict, CHudSprite *parent)
{
    return (CHudSprite *)dict->Alloc((int)parent, w->m_poolNext);
}

// FUNCTION: 0x00058f80 ?Func_58F80@@YGXPAVCB3HUDScoreList@@@Z (m62x 249 -> MATCH, plain C++. (1) 249 -> 56: there is no `buf` local, the
// text's address is written out at each use: a named pointer took EBX from w, the common value the compiler makes has a lower key, and
// w, slot, racer, index and dict get the game's homes without the three exposed locals. (2) racer before index, slot before pos, the
// sign behind the negation: 36. (3) CFeTexDict::FreeInline and AllocRowSprite with the parent as a PARAMETER and the pool read inside: one
// value more in the block of the call, so `list` ties with `next` and is coloured first: 0. m57x-m5c's forms are in git.)
// Written from the disassembly: the race standings, one row per unfinished racer in position order
// (name left, distance to the finish or a retired icon right).
void __stdcall Func_58F80(CB3HUDScoreList *w)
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
        if (r->progress.finished)
            continue;

        CVec4 colA, colB;
        unsigned char flags;
        if (r == &g_raceState.racerPool[0]) {
            colA = g_hudManager.barColour;
            colB = g_hudManager.white;
            flags = 1;
        } else {
            colA = g_hudManager.white;
            colB = g_hudManager.white;
            flags = 9;
        }
        float y = (float)slot * krScoreListRowPitch + krScoreListTop;

        bool showIcon = r->progress.retired || (r->progress.kind == 2 && r->progress.ai->disabled);
        if (showIcon) {
            // Icon.
            if (w->m_sprites[slot * 2 + 1]) {
                dict->FreeInline(w->m_sprites[slot * 2 + 1], w->m_poolNext);
                w->m_sprites[slot * 2 + 1] = 0;
                w->m_icons[slot] = AllocRowSprite(w, dict, w->m_root);
            }
            CHudSprite *icon = w->m_icons[slot];
            SHudImageCtx *ctx = (SHudImageCtx *)((char *)icon + 0x20);
            ctx->texture = g_fe_4608F4;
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
            if (g_raceState.racerPool[0].progress.finished) {
                distance = ((const float *)((char *)&g_raceState.racerPool[0] + 0x18A4))[idx];     // stored by UpdateRacerGaps 0x18E0E0
                if (distance < 0.0f)
                    behind = true;
            } else
                distance = DistanceToGo(p);

            const UTF16 *unitText;
            if (g_language == 0 || g_language == 1) {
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
            w->m_sprites[slot * 2 + 1]->SetText(&CVec2(krValueColumnRight, y), &CVec2(1.0f, 0.0f), &colA, &colB, krScoreListTextHeight, 1.0f, w->m_distances[slot], 0x41, FLT_MAX);
        }

        // The racer's name, shortened with an ellipsis to fit left of the distance.
        float avail;
        if (w->m_sprites[slot * 2 + 1])
            avail = w->m_sprites[slot * 2 + 1]->pos.x - w->m_sprites[slot * 2]->pos.x - krScoreListNameGap;
        else
            avail = w->m_icons[slot]->pos.x - w->m_sprites[slot * 2]->pos.x - krScoreListNameGap;
        UTF16 *name = w->m_names[slot];
        HudNCpy((const UTF16 *)((char *)r + 0x1984), name, 16);
        float width = MeasureFeText(name, flags | 0x40) * krScoreListTextHeight;
        if (width > avail) {
            float ellipsis = MeasureFeText(kEllipsisText, flags | 0x40);
            int len = WStrLen(name);
            while (len > 1 && width + ellipsis > avail) {
                len--;
                name[len] = 0;
                width = MeasureFeText(name, flags | 0x40) * krScoreListTextHeight;
            }
            HudCat(name, kEllipsisText);
        }
        w->m_sprites[slot * 2]->SetText(&CVec2(0.0f, y), &CVec2(0.0f, 0.0f), &colA, &colB, krScoreListTextHeight, 1.0f, name, flags, FLT_MAX);
        slot++;
    }
}
