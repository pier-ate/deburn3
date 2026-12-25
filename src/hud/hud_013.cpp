// HUD TU 107 (provisional; config/tu_split.csv, 0x58AD0-0x59850, .CRT$XCU seg 101). Only the
// speed accessor at its end is decompiled; the widget at 0x58AD0-0x59837 (Init, Update, a 2.2 KB
// Refresh) is not attempted yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/racestate.h"
#include "hud/hud013widget.h"
#include "core/textbank.h"
#include <float.h>

// TU-local constants (.CRT$XCU 0x267EA0 / 0x267EC0; the names carry the .bss address 0x54fcXX).
static float kHud013_8c = 168.0f;
static float kHud013_90 = 27.0f;

// FUNCTION: 0x00059840
// esc519 test: `extern inline` (0x16C4B0 spills an XMM value across it).
extern inline __declspec(noinline) float CPlayerCar::GetSpeed() const
{
    return speed;
}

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
    float k = 19.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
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
        m_50[c] = 0;
    } while (++c < 5);
    int j = 0;
    int k;
    for (k = 0; k < g_raceState.numRacers; k++) {
        if (g_raceState.racers[k]->progress.finished)
            continue;
        m_bars[j] = InitAllocSprite(view, m_poolBase, m_root);
        float y = (float)j * kHud013_90 + 120.0f;
        SetSplitBar(m_bars[j], CVec2(-30.0f, y), CVec2(0.0f, 0.0f), CVec2(210.0f, 24.0f));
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
    m_sprites[n - 1]->SetText(&pos, &pivot, &colA, &colB, 40.0f, 1.0f, g_textBank->strings[id], 0x21, FLT_MAX);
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
        *s = g_minusSign;
        s++;
        value = 0.0f - value;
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

// The sprite slots of row `slot`: [2*slot] is the name, [2*slot+1] the distance text; m_50[slot]
// is the icon that replaces the text for a retired or disabled racer (one of the two is null).
static __forceinline CHudSprite *&IconSprite(CB3HUDScoreList *w, int slot)
{
    return *(CHudSprite **)&w->m_50[slot];
}

// esc449: CFeTexDict::FreeInline (frontend/feheap.h), forced inline here: the game expands it in
// Func_58F80 while our build called the header member out of line.
static __forceinline void ScoreListFree(CFeTexDict *dict, void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlock *next = block->next;       // read before the list, as in the game (m5c)
    CFeBlockList *list = &dict->m_layers[layer].blocks;
    if (next)
        next->prev = block->prev;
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

// FUNCTION: 0x00058f80 ?Func_58F80@@YGXPAVCB3HUDScoreList@@@Z (NONMATCHING 255; m10h unchanged, 42 forms: every subset of buf / dict / idx / r exposed 345-437, r stored volatile 286, idx 285-419, equal arms on slot or w 265-437; m6c unchanged, 12 forms: buf in a register with a volatile spill, r / idx exposed or not (rule 60) 368-465; m5c 417 -> 255, 67 forms: buf, dict and idx
// memory-resident instead of r (buf puts w in EBX and slot in EDI: 373; dict and idx: 255), the freed block's `next` read first
// (-28). Frame and homes are now the game's, 72 rows differ besides slots. Left: the freed block's links go through ECX with the layer in
// EDX (game ESI and ECX), idx's loop reads racers[idx] into EDI (game ECX, everything of the search through ECX), buf is kept in EDI in
// the game as well as in its slot. pos, slot, y, avail or flags exposed too: worse. History: k3c 496 -> 417: r exposed (471), the distance to go in an inlined helper as in hud_004.cpp (417, 550 instructions = the game's). No gain: idx exposed too 514 (498 and the game's frame 0xe4 with pos + 1 taken before the search), the search in a helper 479, w exposed 593. i9p unchanged, ~170 forms: `rank - pos == 1` 491
// (not kept), r volatile 524, the search in helpers 496; the game computes pos + 1 before the loop, not in it. i5p 517 -> 496: HudNCpy takes the source first. No gain: the
// other callees' parameter orders, i4w's folded null test in ScoreListFree, 13 forms of the position search. Left: the game keeps the racer and
// idx only on the stack (w EBX, slot EDI), ours r in EBX. h15d 517 unchanged, ~600 forms climbed over 26 choices; `len` before the ellipsis' width gives 487 but the game measures first, 0x59716. h11d 651 -> 517: the position search as a plain while loop, ScoreDistance and RacerDriven as inlines, SetText's vectors as temporaries, `avail` per arm. Left: homes (game: pos / slot split between ESI / EDI and their stack slots, r and idx only on the stack), frame 0xe4 vs 0xd4. Older: w53d 656 (the sign write as a named element pointer `UTF16 *sign = s++; *sign = g_minusSign;`: identical build); w53b 656 unchanged: RacerAtPosition taking the 0-based position and comparing `rank == pos + 1` inside the loop is the identical build (656; the front end hoists the sum as before); the game recomputes `lea eax,[esi+1]` per iteration only because the loop pos/slot/w take ESI/EDI/EBX and r/idx go to [esp+0x1c]/[esp+0x20] (ours keeps r in EBX and pos in a stack slot); w48f 1182 -> 656 (skeleton 251 -> 98, 544 insns vs 550): (1) the arm layout was the whole `moved` mass: `bool showIcon = retired || (kind == 2 && ai->disabled); if (showIcon) {icon} else {text}` gives the game's icon-first layout (`jne icon; cmp kind; jne text; test; je text; icon: .. jmp end; text:`), written straight into the `if (..)` VC puts the else arm first in either source order (probe build/agent_w48f/lay.cpp F1-F8 vs G1; the w45a/w32c notes below that say the layout is not controllable are superseded); 1182 -> 713; (2) the harness SetText stand-in with the game's convention (H13_SETTEXT_SAME, pivot=ECX; it was a loss before the layout) 713 -> 708 (Init 240 -> 233); (3) SHudImageCtx uv0/uv1 are CVec2 members assigned from CVec2 temporaries (the game's movss [esp+k] / mov r,[esp+k] / mov [ctx],r pairs): 708 -> 656; left: homes (game w=EBX, pos=ESI, slot=EDI and r only on the stack [esp+0x1c]; ours w=EDI, slot=ESI, r=EBX, pos on the stack; out-pointer / non-forceinline RacerAtPosition forms are the identical build), frame 0xc4 vs 0xe4, game recomputes `lea eax,[esi+1]` (rank) inside the inner loop while ours hoists it, `total` in xmm3 vs xmm0; older: w45a (no change, 1182): re-tried the icon arm written first as `if (retired || (kind == 2 && ai->disabled)) {icon} else {text}` (1200, skeleton 251 -> 250: the compiler lays the arms out the same, text first, so the game's icon-first layout is not source order); RacerAtPosition with the count read once into a local (`int count = g_raceState.numRacers`) is the identical build (the inner loop's reload of the global is a register-pressure reload: the game keeps the count in EDX and the index in ECX, ours the reverse); w32c 1280 -> 1182 (skeleton diff 296 -> 251): the harness now has the REAL out-of-line CFeTexDict::Alloc (this=ECX, layer=EAX, parent on the stack, as the game's calls) and Init expands InitAllocSprite (TU-local forceinline copy) instead of the pinned inline member (the pin gave 58F80 the declared convention and merged its two Alloc calls); condition written text-arm-first; left: the compiler lays the icon arm out after the name part (the game: icon arm first, jmp over the text arm) whatever the source order (tried both), register homes (game w=EBX, pos=ESI, slot=EDI; frame 0xe4 vs 0xc4). esc449 1291 -> 1282: FreeInline expanded through ScoreListFree; left: ours lays the text branch first and merges the two Alloc calls into one; earlier: register homes and frame: game keeps w=EBX, pos=ESI, slot=EDI and spills the racer/index and view to the stack, ours has the racer in ESI, w in EDI, slot/pos on the stack; frame 0xe4 vs 0xb4; all ops/branch layout agree; tried: lookup loop inline vs forceinline helper, flags as unsigned char, total-before-lap order)
// Written from the disassembly: the race standings, one row per unfinished racer in position order
// (name left, distance to the finish or a retired icon right).
void __stdcall Func_58F80(CB3HUDScoreList *w)
{
    CHudView *view = &w->m_owner->players[w->m_player].view;
    CFeTexDict *dict = (CFeTexDict *)view;
    CONV_EXPOSE(dict);      // m5c: read from its slot at every use in the game
    int pos = 0;
    int slot = 0;
    for (; pos < g_raceState.numRacers; pos++) {
        // The racer holding this race position (the last racer if none does).
        int idx = 0;
        CRacer *r = 0;
        CONV_EXPOSE(idx);   // m5c: the game keeps the index in its stack slot (322 with r instead, 365 with both)
        while (idx < g_raceState.numRacers) {
            r = g_raceState.racers[idx];
            if (r->progress.rank == pos + 1)
                break;
            idx++;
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
        float y = (float)slot * kHud013_90 + 120.0f;

        bool showIcon = r->progress.retired || (r->progress.kind == 2 && r->progress.ai->disabled);
        if (showIcon) {
            // Icon.
            if (w->m_sprites[slot * 2 + 1]) {
                ScoreListFree(dict, w->m_sprites[slot * 2 + 1], w->m_poolNext);
                w->m_sprites[slot * 2 + 1] = 0;
                IconSprite(w, slot) = (CHudSprite *)dict->Alloc((int)w->m_root, w->m_poolNext);
            }
            CHudSprite *icon = IconSprite(w, slot);
            SHudImageCtx *ctx = (SHudImageCtx *)((char *)icon + 0x20);
            ctx->texture = g_fe_4608F4;
            ctx->uv0 = CVec2(0.0f, 0.0f);
            ctx->uv1 = CVec2(1.0f, 1.0f);
            ctx->palette = 0;
            {
                CVec2 anchor(kHud013_8c, y);
                CVec2 pivot(1.0f, 0.0f);
                CVec2 size(24.0f, 24.0f);
                icon->Place(anchor, pivot, size, g_hudManager.barColour, (HudDrawFn)Draw2DImage);
            }
        } else {
            // Distance text.
            if (IconSprite(w, slot)) {
                ScoreListFree(dict, IconSprite(w, slot), w->m_poolNext);
                IconSprite(w, slot) = 0;
                w->m_sprites[slot * 2 + 1] = (CHudSprite *)dict->Alloc((int)w->m_root, w->m_poolNext);
            }
            bool behind = false;
            UTF16 space[2] = { 0x20, 0 };
            float distance;
            CRaceProgress *p = &r->progress;
            if (g_raceState.racerPool[0].progress.finished) {
                distance = ((float *)((char *)&g_raceState + 0x18F0))[idx];
                if (distance < 0.0f)
                    behind = true;
            } else
                distance = DistanceToGo(p);

            const UTF16 *unitText;
            if (g_language == 0 || g_language == 1) {
                distance *= 0.000621371204f;
                unitText = g_textBank->strings[TEXT_UNIT_MILES];
            } else {
                distance *= 0.001f;
                unitText = g_textBank->strings[TEXT_UNIT_KM];
            }

            UTF16 *buf = (UTF16 *)((char *)w + (slot + 2) * 0x40);
            CONV_EXPOSE(buf);       // m5c: gives w EBX and slot EDI, as in the game
            ScoreDistance(buf, distance);
            HudNCat(buf, space, 0x20);
            HudNCat(buf, unitText, 0x20);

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
            w->m_sprites[slot * 2 + 1]->SetText(&CVec2(kHud013_8c, y), &CVec2(1.0f, 0.0f), &colA, &colB, 24.0f, 1.0f, buf, 0x41, FLT_MAX);
        }

        // The racer's name, shortened with an ellipsis to fit left of the distance.
        float avail;
        if (w->m_sprites[slot * 2 + 1])
            avail = w->m_sprites[slot * 2 + 1]->pos.x - w->m_sprites[slot * 2]->pos.x - 10.0f;
        else
            avail = IconSprite(w, slot)->pos.x - w->m_sprites[slot * 2]->pos.x - 10.0f;
        UTF16 *name = (UTF16 *)((char *)w + (slot + 0xE) * 0x20);
        HudNCpy((const UTF16 *)((char *)r + 0x1984), name, 16);
        float width = MeasureFeText(name, flags | 0x40) * 24.0f;
        if (width > avail) {
            float ellipsis = MeasureFeText(L"\x2026", flags | 0x40);
            int len = WStrLen(name);
            while (len > 1 && width + ellipsis > avail) {
                len--;
                name[len] = 0;
                width = MeasureFeText(name, flags | 0x40) * 24.0f;
            }
            HudCat(name, L"\x2026");
        }
        w->m_sprites[slot * 2]->SetText(&CVec2(0.0f, y), &CVec2(0.0f, 0.0f), &colA, &colB, 24.0f, 1.0f, name, flags, FLT_MAX);
        slot++;
    }
}
