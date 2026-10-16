// Front-end widgets, second group (config/tu_split.csv tu 283, 0xB5D80-0xB8850, .CRT$XCU segment
// 268: headers H1 H2 H3 H5 H4 H6). The tally widget C_vt_003AB488's helpers. (p13_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <float.h>
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "core/maths.h"                 // Cos (x87 fcos)
#include "cg1/twod.h"
#include "cg1/wstring.h"
#include "hud/hudwidget.h"              // g_hudTextures
#include "core/textbank.h"
#include "fx/fxtypes.h"                 // g_breakerState
#include "game/raceobj.h"               // g_race.Is390
#include "game/racers.h"                // g_raceState
#include "game/eventrequest.h"          // g_crashSetup2P
#include "vehicle/netsnapshot.h"        // g_session
#include "debug/entitymgr.h"            // g_worldTime
#include "frontend/fetext.h"            // FormatMoney
#include "frontend/loadscreen.h"        // FormatWithText
#include "frontend/C_vt_003AB4C0.h"
#include "gamemodes/modec.h"            // g_73B938

extern unsigned short *g_feTextHeap;    // 0x00559278 bump allocator for screen texts
extern C_vt_003AB4C0 g_feWidget550C38;  // 0x00550C38 = g_widgetMgr.m_w0D08 (TODO(merge): use the member)
extern float g_engineDuckTime;          // 0x0040E12C

// The tally's sprite state bytes as the row play-out writes them (TODO(merge): CFeSprite +0x2C/+0x2D are padding).
struct STallySpriteState
{
    char          pad00[0x28];
    float         time;                 // +0x28
    unsigned char state;                // +0x2C
    unsigned char flags;                // +0x2D
};

// Per-row duration of TallyStartRow's row types (.rdata 0x3953C8).
static const float s_rowDuration[21] = {
    0.9f, 0.4f, 0.7f, 0.6f, 0.6f, 0.6f, 0.9f, 0.7f, 0.7f, 0.8f, 0.8f,
    1.5f, 1.0f, 0.9f, 1.0f, 1.0f, 1.5f, 2.0f, 2.0f, 1.2f, 1.2f,
};

// Restarts the sprite's animation clock in `state` (the game does it for every existing sprite of a row).
static __forceinline void RestartSprite(CFeSprite *spr, unsigned char state)
{
    STallySpriteState *s = (STallySpriteState *)spr;
    if (s) {
        s->state = state;
        s->time = 0.0f;
    }
}

// The tally's two halves take their rectangles from the sprite the Show* call made (or the first).
static __forceinline void CopyRects(CFeTallyObj *t, int i, const CFeSpriteDef *sp)
{
    const int *r = (const int *)sp;
    ((int *)&t->m_v[0][i])[0] = r[0];
    ((int *)&t->m_v[0][i])[1] = r[1];
    ((int *)&t->m_v[1][i])[0] = r[2];
    ((int *)&t->m_v[1][i])[1] = r[3];
}

// Cue for a tally mode 1..7 (cash bonus, circuit break, multi, heartbreak).
static __forceinline void PlayModeCue(int mode)
{
    switch (mode) {
    case 1: case 2: case 3:
        g_sfx.PlayCashBonus();
        break;
    case 4:
        g_sfx.PlayCBreak();
        break;
    case 5: case 6:
        g_sfx.PlayMulti();
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
}

// FUNCTION: 0x000b5d80 ?TallyStartRow@@ (NONMATCHING entry registers differ: the game takes type=EAX, arg=ECX, w=EDX, extra on the stack (ret 4, `push ebp; mov ebp,esp; sub esp,0x20`), ours type=ECX, arg=EAX, w=EDX; the cause is the body (ours holds t=&w->m_tally in ESI and extra in EBP, the game keeps arg in ESI, w in EDI, extra in EBX and recomputes w+0x10); p590 tried: swapped declaration order of type/arg (no change), a named `kind = type` copy (no change); the 0xB70-byte draft was never tuned)
// Starts a tally row of type `type` on the tally widget w: stamps the row clock (+0xD4 time, +0xD8 duration)
// and then, per type, sets the prompt text and sprites of the tally (FeTallySetMode / Rebuild / RebuildPair)
// and plays the cue. arg and extra are the two counts/modes the caller (0x72FE0) reads from its row queue.
// NOT MATCHING: written from the disassembly in one pass, never tuned; the inlined tally helpers (ShowLeft/
// ShowRight/Alloc sequences) and the shared sprite loops are a first guess. Case 6 stores sp[3] where the game
// stores the text pointer for row 1 (the register is reused); here it stores 0. Case 17's default arm reads an
// uninitialised local in the game (ebx=[ebp-0x10]); here it is 0.
void __stdcall TallyStartRow(int type, int arg, C_vt_003AB488 *w, int extra)
{
    CFeTallyObj *t = (CFeTallyObj *)&w->m_tally;
    int *counts = (int *)&w->m_a4[0xcc - 0xa4];            // +0xCC, +0xD0 row counts (TODO(merge): name)
    float *clock = (float *)&w->m_a4[0xd4 - 0xa4];         // +0xD4 start time, +0xD8 duration
    int &rowIdx = *(int *)&w->m_a4[0xdc - 0xa4];           // +0xDC
    bool breakerFlag = (&g_breakerState.m_4fa)[1];         // 0x73A15B (TODO(merge): CBreakerState +0x4FB is unnamed)
    const unsigned short *const *str = g_textBank->strings;

    clock[0] = g_audioTime;
    clock[1] = s_rowDuration[type];
    switch (type) {
    case 0:
        FeTallySetMode(str[0x229c / 4], t, t->m_layerW, 0, 0, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 3:
        FeTallyAwardRows(arg, extra, w);
        return;
    case 4: {
        const wchar_t *text = (const wchar_t *)g_feTextHeap;
        g_feTextHeap += 0x10;
        FormatMoney((UTF16 *)text, w->AddPoints(arg, 0));
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        if (!t->m_sprite[0] && text)
            t->ShowCentre(t->m_layerW, false, text);
        CopyRects(t, 0, t->m_sprite[0]);
        t->m_text[0] = text;
        t->m_4c = g_audioTime;
        t->m_b50[0] = 1;
        t->m_b52[0] = 0;
        t->m_b54[0] = 0;
        t->m_b56 = 1;
        rowIdx++;
        RestartSprite(w->m_rows[0][rowIdx], 0x18);
        g_sfx.PlayCashBonus();
        return;
    }
    case 5: {
        const wchar_t *textL = 0, *textR = 0;
        if (arg || counts[0] > 0) {
            textL = (const wchar_t *)g_feTextHeap;
            g_feTextHeap += 0x10;
            FormatMoney((UTF16 *)textL, w->AddPoints(arg, 0));
        }
        if (extra || counts[1] > 0) {
            textR = (const wchar_t *)g_feTextHeap;
            g_feTextHeap += 0x10;
            FormatMoney((UTF16 *)textR, w->AddPoints(extra, 1));
        }
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        for (int i = 0; i < 2; i++) {
            if (!t->m_sprite[i]) {
                if (i == 0) {
                    if (!textL)
                        continue;
                    t->ShowLeft(t->m_layerW, false, textL);
                } else {
                    if (!textR)
                        continue;
                    t->ShowRight(t->m_layerW, false, textR);
                }
            }
            CopyRects(t, i, t->m_sprite[i]);
            t->m_text[i] = i == 0 ? textL : textR;
            t->m_4c = g_audioTime;
            t->m_b50[i] = 1;
            t->m_b52[i] = 0;
            t->m_b54[i] = 0;
            t->m_b56 = 0;
        }
        rowIdx++;
        for (int k = 0; k < 10; k += 5)
            RestartSprite(w->m_rows[0][rowIdx + k], 0x18);
        g_sfx.PlayCashBonus();
        return;
    }
    case 6: {
        for (int i = 0; i < 2; i++) {
            int idx = breakerFlag ? (i == 0) : i;
            int count = counts[idx];
            if (count > 0)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[i] + 0x1754) + count, idx == 1);
        }
        if (g_session && (void *)g_session == (void *)&g_crashSetup2P) {
            t->m_parent = t->m_layerW;
            if (!t->m_0c)
                t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
            for (int i = 0; i < 2; i++) {
                if (t->m_sprite[i]) {
                    CopyRects(t, i, t->m_sprite[i]);
                    t->m_text[i] = 0;
                    t->m_4c = g_audioTime;
                    t->m_b50[i] = 1;
                    t->m_b52[i] = 0;
                    t->m_b54[i] = 0;
                    t->m_b56 = 0;
                }
            }
            return;
        }
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        CopyRects(t, 0, t->m_sprite[0]);
        t->m_text[0] = 0;
        t->m_4c = g_audioTime;
        t->m_b50[0] = 1;
        t->m_b52[0] = 0;
        t->m_b54[0] = 0;
        t->m_b56 = 1;
        g_sfx.PlayCashBonus();
        return;
    }
    case 7:
        FeTallySetMode(str[0x22a0 / 4], t, t->m_layerW, 0, 0, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 8: {
        const unsigned short *text = str[0x22a4 / 4];
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        t->FreeSprites();
        float pivot[2] = { 0.5f, 0.0f };        // plain floats: a CVec2 local would limit every callee to two register params (R11)
        float pos[2] = { 0.0f, 0.0f };
        ((CHudSprite *)t->m_0c)->SetPromptText(g_font, (const wchar_t *)text, (const CVec2 *)pos, (const CVec2 *)pivot, &g_feColourOne, 4,
                                               0, 0, 52.0f, 0, FLT_MAX);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    }
    case 9: {
        int n = w->GetCount(arg);
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        t->FreeSprites();
        t->Rebuild(t->m_layerW, n);
        PlayModeCue(arg);
        return;
    }
    case 10: {
        int a = w->GetCount(extra);
        int b = w->GetCount(arg);
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        t->FreeSprites();
        t->RebuildPair(b, t->m_layerW, a);
        PlayModeCue(arg);
        PlayModeCue(extra);
        return;
    }
    case 11: {
        int a = w->GetCount(extra);
        int b = w->GetCount(arg);
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        t->FreeSprites();
        t->RebuildPair(b, t->m_layerW, a);
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        t->m_b57 = 1;
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    }
    case 12: {
        bool both = arg == extra && arg && extra;
        int n = 0;
        if (both)
            n = w->GetCount(arg);
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        for (int i = 0; i < 2; i++) {
            STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
            if (s) {
                if (both && n) {
                    s->state = 1;
                } else {
                    s->flags |= 1;
                    s->state = 0x21;
                }
                s->time = 0.0f;
            }
        }
        if (both)
            g_sfx.PlayCount();
        else
            g_sfx.PlayNMulti();
        return;
    }
    case 13: {
        if (breakerFlag) {
            if (arg)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), false);
            if (extra)
                g_feWidget550C38.Func_CA700(g_73B938, true);
        } else {
            if (arg)
                g_feWidget550C38.Func_CA700(g_73B938, false);
            if (g_race.Is390() && extra)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), true);
        }
        t->m_parent = t->m_layerW;
        if (!t->m_0c)
            t->m_0c = t->m_dict->Alloc(t->m_layerW, t->m_layerA);
        for (int i = 0; i < 2; i++)
            RestartSprite((CFeSprite *)t->m_extra[i], 1);
        rowIdx++;
        for (int k = 0; k < 10; k += 5)
            RestartSprite(w->m_rows[0][rowIdx + k], 0x18);
        return;
    }
    case 14:
        FeTallySetMode(str[0x261c / 4], t, t->m_layerW, 0, 0xc, *(int *)&w->m_a4[0xc0 - 0xa4], 0);
        g_sfx.PlaySteal();
        return;
    case 15:
        FeTallySetMode(0, t, t->m_layerW, 0, 0xd, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 16:
        g_feWidget550C38.UpdateBounds();
        g_sfx.Func_141F90(1.0f, 1.0f);
        g_sfx.PlaySteal();
        return;
    case 17: {
        const unsigned short *text = 0;           // the game reads an uninitialised local here
        int mode = extra;
        if (arg == 13) {
            text = str[0x99c / 4];
            mode = 2;
            g_engineDuckTime = g_worldTime + 0.25f;
            g_sfx.Play(g_sfx.m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);
            g_sfx.Play(g_sfx.m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        } else if (arg == 12) {
            text = str[0x998 / 4];
            mode = 3;
            g_sfx.PlayMedal(1, false);
        } else if (arg == 11) {
            text = str[0x994 / 4];
            mode = 4;
            g_sfx.PlayMedal(2, false);
        }
        FeTallySetMode(text, t, t->m_layerW, 0, mode, 0, 0);
        return;
    }
    case 18: {
        const unsigned short *text;
        if (arg == 10) {
            text = str[0x2824 / 4];
        } else {
            unsigned short *s = g_feTextHeap;
            g_feTextHeap += 0x10;
            const UTF16 *name = (const UTF16 *)((char *)&g_raceState.racerPool[arg == 8 ? 0 : 1] + 0x1984);
            FormatWithText(&name, str[0xbc0 / 4], s);
            text = s;
        }
        FeTallySetMode(text, t, t->m_layerW, 0, 0, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    }
    case 19:
    case 20: {
        int points;
        if (type == 19) {
            FeTallySetMode(str[0xb78 / 4], t, t->m_layerW, 0, 0, 0, 0);
            points = g_73B938;
        } else {
            FeTallySetMode(str[0xbbc / 4], t, t->m_layerW, 0, 0, 0, 0);
            points = g_73B938 + *(int *)((char *)&g_raceState.racerPool[1] + 0x1768);
        }
        unsigned short *s = g_feTextHeap;
        g_feTextHeap += 0x10;
        FormatMoney(s, points);
        FeTallySetMode(s, t, t->m_layerW, 0, 5, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        g_sfx.PlayCashBonus();
        return;
    }
    }
}

// FUNCTION: 0x000b69a0
// Frees the tally's sprites and zeroes the clock.
void C_vt_003AB488::ResetTally()
{
    *(float *)&m_a4[0xd4 - 0xa4] = 0.0f;
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_0c) {
        t->m_dict->Free(t->m_layerA, t->m_0c);
        t->m_0c = 0;
    }
    t->FreeSprites();
    t->FreeAll();
}

// The heap's block release (0x1C68C0's body), written with the header step as `mem - 8`.
static __forceinline void FreeBlockAt(CFeHeapLayer *layers, void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)((char *)mem - 8);
    CFeBlockList *list = &layers[layer].blocks;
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

static __forceinline void FreeRowSprite(CFeSprite *&slot, int layer)
{
    FreeBlockAt(g_feTexDict.m_layers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b69e0
// Returns the two rows of five sprites to the heap.
void C_vt_003AB488::FreeRows()
{
    int layer = m_layer;
    for (int row = 0; row < 2; row++) {
        if (m_rows[row][0]) FreeRowSprite(m_rows[row][0], layer);
        if (m_rows[row][1]) FreeRowSprite(m_rows[row][1], layer);
        if (m_rows[row][2]) FreeRowSprite(m_rows[row][2], layer);
        if (m_rows[row][3]) FreeRowSprite(m_rows[row][3], layer);
        if (m_rows[row][4]) FreeRowSprite(m_rows[row][4], layer);
    }
}

// FUNCTION: 0x000b6bb0 (NONMATCHING only the two AddTallyRow call sites: the game passes first in AL and this in ECX, ours this=EAX/first=ECX because the NONMATCHING callee 0xB6D00 has that convention; everything else in the body equals the original; tried: 1 run, sv53_08: AddTallyRow body variants; suspect: fix 0xB6D00's entry (this=ECX, first=AL), this body then follows; best score 16)
// Adds a tally row for each non-zero mode (A to the first column, B to the second, both with the
// points step of mode A), plays the row cue and then the cue for each mode (4..7).
void FeTallyAwardRows(int modeA, int modeB, C_vt_003AB488 *w)
{
    if (modeA)
        w->AddTallyRow(true, w->GetCount(modeA), FeTallyPoints(modeA));
    if (modeB)
        w->AddTallyRow(false, w->GetCount(modeB), FeTallyPoints(modeA));
    g_sfx.Play(g_sfx.m_channelB, 0x59515E7D68200000ui64, 1.0f, 1.0f, false, 0.2f);
    switch (modeA) {
    case 4:
        g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
    case 6:
        g_sfx.Play(g_sfx.m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
    switch (modeB) {
    case 4:
        g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
    case 6:
        g_sfx.Play(g_sfx.m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
}

// Calls Setup from a frame with no aligned object (keeps Setup's this=EAX register entry, esc44).
static __forceinline void SetupTallySprite(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, int invX, int invY)
{
    ((CFeTallySprite *)spr)->Setup(anchor, pivot, size, invX, invY);
}

// FUNCTION: 0x000b6d00 (NONMATCHING the game has the bool in EAX and this in ECX; here this takes EAX and the bool ECX, the rest of the body follows that swap; slot index is now &m_rows[col][n] as in the game (n+col*5; score 48, the old 44 used the wrong [0][n+col]); tried: member, free __stdcall (w,first) and (first,w), unsigned char flag, no self copy (no change), col computed by ternary (worse), slot before parent (65); suspect: GetCount 0xB6DC0 MATCHes with this=ECX/mode=EAX, so look for what in this body makes this coalesce with the Alloc layer arg in EAX; best score 48 with correct index)
// Adds a row sprite to the first or second tally column (the column's counter steps up).
void C_vt_003AB488::AddTallyRow(bool first, int count, int points)
{
    C_vt_003AB488 *const self = this;
    int n, col, sign;
    if (first) {
        n = *(int *)((char *)self + 0xc4);
        sign = n;
        col = 0;
        *(int *)((char *)self + 0xc4) = n + 1;
    } else {
        n = *(int *)((char *)self + 0xc8);
        sign = -n;
        col = 1;
        *(int *)((char *)self + 0xc8) = n + 1;
    }
    int parent = *(int *)((char *)self + 0x74 + col * 4);
    CFeSprite **slot = &self->m_rows[col][n];
    CVec2 size(38.0f, 38.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor((float)sign * 40.0f, 0.0f);
    CFeTexDict *dict = &g_feTexDict;
    CFeSpriteDef *spr = dict->Alloc(parent, *(short *)((char *)self + 8));
    *slot = (CFeSprite *)spr;
    SetupTallySprite(spr, &anchor, &pivot, &size, count, points);
    char *tail = (char *)*slot + 0x20;
    *(tail + 0xc) = 6;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b6ed0 (NONMATCHING only the draw (+0x3C) store's slot differs, score 8: the game stores it after xorps, before invY; draw after colour puts it after invY, draw before colour (current) puts it before the colour movaps; sv46: also tried draw first/last, after invX/invY, after m_28, invY before invX (all worse, 3-7 lines vs 2); suspect: the store run is the inlined sprite-init shape of another helper, scheduler tie; best score 8. Earlier notes: this arrived on the stack once (ret 0xc), now EAX/ret 8 OK; esc81: +0x28 is stored as a float (xorps; was an int 0); tried: ALIGNED_FRAME callers for AddTallyRow/Rebuild in the driver (no change), draw/m_28 stores first or last, CONV_STACK on invX/invY on and off, named white vs c.x=c.y=.., static vs extern draw callback)
// A sprite record at anchor - pivot * size, white, with the caller's inverse size words.
void CFeTallySprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX,
                           int invY)
{
    CONV_STACK(invX);
    CONV_STACK(invY);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    draw = DrawTallySprite;
    colour = white;
    *(int *)&invSize.x = invX;
    *(int *)&invSize.y = invY;
    *(float *)&m_28 = 0.0f;
    mode = 0;
    kind = 0;
}

// FUNCTION: 0x000b8410
// Returns the two extra sprites to the heap.
void CFeTallyObj::FreeAll()
{
    {
        {
            {
                {
                    long i = 0;
                    while (i < 2) {
                        if (m_extra[i]) {
                            CFeSpriteDef **tmp0 = m_extra;
                            m_dict->FreeInline(tmp0[i], m_layerB);
                            m_extra[i] = 0;
                        }
                        i++;
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x000b6dc0
// The count kept for a game mode (1-7).
int C_vt_003AB488::GetCount(int mode)
{
    int *counts = (int *)((char *)this + 0xa4);
    switch (mode) {
    case 1: return counts[0];
    case 2: return counts[1];
    case 3: return counts[2];
    case 4: return counts[3];
    case 5: return counts[4];
    case 6: return counts[5];
    case 7: return counts[6];
    default: return 0;
    }
}

// FUNCTION: 0x000b6e20
// The points step for a game mode.
int FeTallyPoints(int mode)
{
    switch (mode) {
    case 1:
    case 4:
        return 5000;
    case 2:
        return 10000;
    case 3:
        return 20000;
    case 5:
        return 2;
    case 6:
        return 4;
    case 7:
        return -1;
    default:
        return 0;
    }
}

// FUNCTION: 0x000b6e70
// Adds the mode's points to a slot's running score and returns it.
int C_vt_003AB488::AddPoints(int mode, int idx)
{
    int *score = (int *)((char *)this + 0xcc) + idx;
    switch (mode) {
    case 2:
        *score += 10000;
        return *score;
    case 3:
        *score += 20000;
        return *score;
    case 1:
    case 4:
        *score += 5000;
        break;
    }
    return *score;
}

// The tally sprite's animation (draw callback 0xB6F90, real extent 0xB6F90-0xB7996; 0xB7120 is the
// middle of it, not a function). The context holds the texture, a number, the phase t (0 to 1) and
// the effect bits: 1 glow grows, 2 and 4 squash the quad with cos(), 8 swell, 0x10 slide up and show
// the number, 0x20 shrink the ring, 0x40 fade out.
struct STallyFx
{
    CTexture     *texture;              // +0x00
    int           number;               // +0x04 (-1: "1/2")
    float         t;                    // +0x08
    unsigned char bits;                 // +0x0C
    unsigned char ring;                 // +0x0D (bit 0: draw the strikeout ring)
};
extern float g_fe_56FB90;               // 0x0056FB90 (0.0 in the image)
extern float g_fe_56FC3C;               // 0x0056FC3C (0.0 in the image)
struct SDrawRect { CVec2 lo, hi; };
// The bitmap font as eatrax.h's CFont/CFontGlyph (that header clashes with hudwidget.h's CFont here).
struct SFontGlyph
{
    CVec2          uv, uvSize, offset;  // 0x00, 0x08, 0x10 (uv.x < 0: nothing to draw)
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
struct SFontView
{
    int         m_00;
    CTexture   *texture;                // 0x04
    CVec2       texSize;                // 0x08
    char        pad10[0x1C - 0x10];
    SFontGlyph *last;                   // 0x1C
    SFontGlyph *buckets[128];           // 0x20
    const SFontGlyph *Find(unsigned short c) const
    {
        const SFontGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};

// FUNCTION: 0x000b6f90 (NONMATCHING)
// Faithful transcription of the 593 instructions (harness window now spans the whole function). Differs in
// register allocation (game: ebx=spr, esi=ctx, constants 0.5/1.0 in xmm5/xmm2; ours xmm7/xmm2, spr in edi) and the
// frame (game 0xc4, ours 0xd4: the game shares the rect/uv/text-colour slots more). g_fe_56FB90 and g_fe_56FC3C are
// set by initialisers (0.0 in the image): their real values are not read yet.
// Tried: dword-copied half-size locals vs scalars, movaps colour copies, reusing col1/col3 for the text colours.
void DrawTallySprite(CFeSpriteDef *spr, void *ctx)
{
    const STallyFx *fx = (const STallyFx *)ctx;
    float t = fx->t;
    unsigned char bits = fx->bits;
    bool ringOn = (fx->ring & 1) != 0;
    bool glowOn = false;
    bool textOn = false;
    CVec2 half(spr->size.x * 0.5f, spr->size.y * 0.5f);
    CVec2 ctr = half;
    CVec2 sc = half;
    CVec4 col1;
    col1 = spr->colour;
    CVec2 ringSz = half;
    CVec4 col2;
    col2 = spr->colour;
    CVec2 glowSz = half;
    CVec4 col3;
    col3 = spr->colour;
    CVec2 off = half;
    float lit = 1.0f;

    if ((bits & 1) && t < 0.5f) {
        float u = t * 2.0f;
        glowSz.x = glowSz.x * (u + 1.0f);
        glowSz.y = glowSz.y * (u + 1.0f);
        col3.w = (1.0f - u) * col3.w;
        glowOn = true;
    }
    float sx = sc.x;
    if ((bits & 2) && t < 0.75f) {
        float q = 1.0f - t * 1.3333334f;
        q = q * q;
        sx = sc.x * Cos(q * q * g_fe_56FB90);
    }
    float sy = sc.y;
    if ((bits & 4) && t < 0.6f) {
        float d = 1.0f - t * 1.6666666f;
        float w = Cos(d * 9.424778f) * d * d * 0.8f + 1.0f;
        sx = sx * w;
        sy = sy * w;
        if (t < 0.2f)
            col1.w = t * 5.0f * col1.w;
    }
    if ((bits & 8) && t < 0.5f) {
        float m = t * 4.0f - 1.0f;
        float k = (1.0f - m * m) * (1.0f - m * m) * 0.5f + 1.0f;
        sx = k * sx;
        sy = sy * k;
    }
    if ((bits & 0x10) && fx->number != 0 && t < 1.0f) {
        float t2 = t * t;
        float lit2 = 1.0f - t2;
        float y = (t2 * -1.0f - 0.3f) * spr->size.y + off.y;
        textOn = true;
        lit = lit2;
        off.y = y;
    }
    if ((bits & 0x20) && t < 0.4f) {
        float k = 4.0f - t * 2.5f * 3.0f;
        ringSz.x = ringSz.x * k;
        ringSz.y = ringSz.y * k;
        if (t < 0.3f)
            col2.w = t * 3.3333333f * col2.w;
    }
    if (bits & 0x40) {
        if (t < 1.0f) {
            float k = 1.0f - t;
            col2.w = col2.w * k;
            col1.w = col1.w * k;
        } else {
            ringOn = false;
            col1.w = 0.0f;
        }
    }

    CTexture *tex = fx->texture;
    SDrawRect rc;
    rc.lo.x = ctr.x - sx;
    rc.lo.y = ctr.y - sy;
    rc.hi.x = ctr.x + sx;
    rc.hi.y = ctr.y + sy;
    SDrawRect uv;
    uv.lo = CVec2(0.0f, 0.0f);
    uv.hi = CVec2(1.0f, 1.0f);
    Set2DTexture(tex);
    if (col1.w > 0.0f)
        Draw2DRects((const C2DColour *)&col1, &spr->pos, &rc.lo, 1, &uv.lo);
    if (glowOn) {
        rc.lo.x = ctr.x - glowSz.x;
        rc.lo.y = ctr.y - glowSz.y;
        rc.hi.x = ctr.x + glowSz.x;
        rc.hi.y = ctr.y + glowSz.y;
        Set2DMode(1);
        Draw2DRects((const C2DColour *)&col3, &spr->pos, &rc.lo, 1, &uv.lo);
        Set2DMode(0);
    }
    if (ringOn) {
        CTexture *strike = g_hudTextures->Find("HUD_Strikeout");
        rc.lo.x = ctr.x - ringSz.x;
        rc.lo.y = ctr.y - ringSz.y;
        rc.hi.x = ctr.x + ringSz.x;
        rc.hi.y = ctr.y + ringSz.y;
        Set2DTexture(strike);
        Draw2DRects((const C2DColour *)&col2, &spr->pos, &rc.lo, 1, &uv.lo);
    }
    if (!textOn)
        return;

    UTF16 buf[4] = { '1', '/', '2', 0 };
    int number = fx->number;
    if (number != -1)
        IntToWStr(buf, number, 1, 0);
    const SFontView *font = (const SFontView *)g_font;
    CVec2 gl = font->texSize * spr->size;
    gl = gl * 0.7f;
    CVec2 *cp = g_2dCorners;
    CVec2 *up = g_2dUVs;
    float pen = 0.0f;
    int n = 0;
    const UTF16 *p = buf;
    unsigned c = buf[0];
    const SFontGlyph *g = font->Find((unsigned short)c);
    for (;;) {
        if (!(g->uv.x < 0.0f)) {
            CVec2 a = g->offset * gl;
            CVec2 pos(a.x + pen, a.y);
            cp[0] = pos;
            up[0] = g->uv;
            CVec2 b = g->uvSize * gl;
            cp[1] = b + pos;
            CVec2 uv1(g->uv.x + g->uvSize.x, g->uvSize.y + g->uv.y);
            up[1] = uv1;
            cp += 2;
            up += 2;
            n++;
        }
        p++;
        c = *p;
        if (c == 0)
            break;
        pen = g->advance * gl.x + pen;
        g = font->Find((unsigned short)c);
    }
    float mid = (cp[-1].x + g_2dCorners[0].x) * 0.5f;
    float h35 = spr->size.y * 0.35f;
    float ox = off.x + spr->pos.x;
    float oy = spr->pos.y + off.y;
    off = CVec2(ox - mid, oy - h35);
    // The game reuses the glow colour's slot for the shadow and the sprite rectangles' slots for the text colour.
    CVec4 &mainCol = col1;
    mainCol = spr->colour;
    mainCol.w = spr->colour.w * lit;
    CVec4 &shadow = col3;
    shadow.v = _mm_setzero_ps();
    shadow.w = mainCol.w * lit;
    ringSz = CVec2(spr->size.x * g_fe_56FC3C, spr->size.y * g_fe_56FC3C);
    Set2DTexture(((const SFontView *)g_font)->texture);
    for (int i = 0; i < 4; i++) {
        CVec2 at(ringSz.x + off.x, ringSz.y + off.y);
        Draw2DRects((const C2DColour *)&shadow, &at, g_2dCorners, n, g_2dUVs);
        if (i & 1)
            ringSz.x = 0.0f - ringSz.x;
        else
            ringSz.y = 0.0f - ringSz.y;
    }
    Draw2DRects((const C2DColour *)&mainCol, &off, g_2dCorners, n, g_2dUVs);
}

// FUNCTION: 0x000b79a0 (NONMATCHING the game's Init has an `and esp,-8` frame with no local: esc5 (R7b) its only caller 0xB5770 realigns for itself and gives it no aligned entry; the harness reproduces the frame with an address-taken caller (no aligned helpers) plus field-wise zero stores and a deleted CVec2 (score 16), but then m_layerA/m_layerB are stored after the float zeroes; tried: named CVec2 local (spills, sub esp,0xc), field-wise copies from a named local, dead CVec2 local, aligned caller helpers in the driver (one and two))
void CFeTallyObj::Init(CFeTexDict *dict, int layerA, int layerB)
{
    m_0c = 0;
    for (int i = 0; i < 2; i++) {
        m_sprite[i] = 0;
        m_extra[i] = 0;
        m_b50[i] = 0;
        m_b52[i] = 0;
        m_b54[i] = 0;
    }
    m_dict = dict;
    m_layerA = layerA;
    m_layerB = layerB;
    m_v[0][0] = CVec2(0.0f, 0.0f);
    m_v[1][0] = CVec2(0.0f, 0.0f);
    m_v[0][1] = CVec2(0.0f, 0.0f);
    m_v[1][1] = CVec2(0.0f, 0.0f);
    m_4c = -1.0f;
    m_b56 = 0;
    m_b57 = 0;
    m_b58 = 0;
}

// Prompt text on the tally's own sprite (m_0c): centred at the top, `style` picks the layout.
static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pos(0.0f, 0.0f);
    CVec2 pivot(0.5f, 0.0f);
    ((CHudSprite *)t->m_0c)->SetPromptText(g_font, text, &pos, &pivot, colour, style, 0, 0, 52.0f, 0, FLT_MAX);
}

// Records row `i`'s rest rect (pos, size) and starts its pop-in clock.
static __forceinline void TallyCapture(CFeTallyObj *t, int i, const wchar_t *text)
{
    CFeSpriteDef *s = t->m_sprite[i];
    t->m_v[0][i] = s->pos;
    t->m_v[1][i] = s->size;
    ((const wchar_t **)((char *)t + 0x40))[i] = text;
    t->m_4c = g_audioTime;
    t->m_b50[i] = 1;
    t->m_b52[i] = 0;
    t->m_b54[i] = 0;
}

// FUNCTION: 0x000b7a30 ?FeTallySetMode@@YGXPBGPAUCFeTallyObj@@H0HHH@Z (NONMATCHING the game has text=EAX (copied to EBX) and t=ECX, ours puts text on the stack and t in EAX, so every offset and the prologue differ; the case bodies and jump table follow the original (14 cases, tail-merged prompt calls not checked); tried: member function, free __stdcall (text, t, ...))
// Sets the tally's prompt state: `mode` selects the prompt style / the row-slide set-up (0-13).
void __stdcall FeTallySetMode(const wchar_t *text, CFeTallyObj *t, int parent, const wchar_t *text2, int mode, int inv, int inv2)
{
    *(int *)((char *)t + 0x48) = parent;
    if (!t->m_0c)
        t->m_0c = t->m_dict->Alloc(parent, t->m_layerA);
    switch (mode) {
    case 0:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 1, &g_feColourOne);
        break;
    case 1:
        t->FreeSprites();
        ShowPrompt(t, text, 4, &g_feColourOne);
        break;
    case 2:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 1, &g_feColourOne);
        break;
    case 3:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 2, &g_feColourOne);
        break;
    case 4:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 3, &g_feColourOne);
        break;
    case 5:
        if (!t->m_sprite[0] && text)
            t->ShowCentre(parent, false, text);
        TallyCapture(t, 0, text);
        t->m_b56 = 1;
        break;
    case 6:
        for (int i = 0; i < 2; i++) {
            if (!t->m_sprite[i]) {
                if (i == 0) {
                    if (!text)
                        continue;
                    t->ShowLeft(parent, false, text);
                } else {
                    if (!text2)
                        continue;
                    t->ShowRight(parent, false, text2);
                }
            }
            TallyCapture(t, i, i == 0 ? text : text2);
            t->m_b56 = 0;
        }
        break;
    case 7:
        t->FreeSprites();
        t->Rebuild(parent, inv);
        break;
    case 8:
        t->FreeSprites();
        t->RebuildPair(inv, parent, inv2);
        break;
    case 9:
        for (int i = 0; i < 2; i++) {
            if (t->m_extra[i]) {
                t->m_extra[i]->mode = 1;
                *(float *)&t->m_extra[i]->m_28 = 0.0f;
            }
        }
        break;
    case 10:
        t->m_b57 = 1;
        break;
    case 11:
        if (inv) {
            for (int i = 0; i < 2; i++) {
                if (t->m_extra[i]) {
                    t->m_extra[i]->mode = 1;
                    *(float *)&t->m_extra[i]->m_28 = 0.0f;
                }
            }
        } else {
            for (int i = 0; i < 2; i++) {
                if (t->m_extra[i]) {
                    t->m_extra[i]->mode = 0x21;
                    t->m_extra[i]->kind |= 1;
                    *(float *)&t->m_extra[i]->m_28 = 0.0f;
                }
            }
        }
        break;
    case 12:
        t->FreeSprites();
        t->FreeAll();
        t->Rebuild(parent, inv);
        ShowPrompt(t, text, 5, &g_hudWhite);
        break;
    case 13:
        t->m_b58 = 1;
        break;
    }
}

// Tally timing constants: dynamic .data initialisers, plain globals (the game reloads them after calls).
float g_fe_56FB98 = 0.336f;     // 0x0056FB98 show delay, first cue
float g_fe_56FBC4 = 0.4f;       // 0x0056FBC4 growth peak
float g_fe_56FBE8 = 200.0f;     // 0x0056FBE8 slide distance
float g_fe_56FC40 = 0.496f;     // 0x0056FC40 show delay, second cue
float g_fe_56FB90 = 0.0f;       // 0x0056FB90 squash strength of DrawTallySprite (0.0 in the image: set by an initialiser, value NOT read yet)
float g_fe_56FC3C = 0.0f;       // 0x0056FC3C shadow offset scale of DrawTallySprite (same)

// FUNCTION: 0x000b7e60 ?Update@CFeTally@@QAEXM@Z (NONMATCHING structure agrees, registers differ: game keeps elapsed in XMM3 and reuses temp slots (frame 0x28 vs ours 0x38), extra[0] addressed via a cached &m_extra[0] in EDI; tried: cached parent local, static vs extern timing globals, operand order of grow/pos sums, named vs temporary CVec2, pointer-walk over m_extra)
// Per-frame update of the tally's prompt rows: pops the row sprites in over time, then slides the
// two extra sprites (m_extra) off screen.
void CFeTally::Update(float dt)
{
    CFeTallyObj *t = (CFeTallyObj *)this;
#define TALLY_TEXT(i) (((const wchar_t **)((char *)t + 0x40))[i])
#define TALLY_PARENT (*(int *)((char *)t + 0x48))
    float elapsed = g_audioTime - t->m_4c;
    for (int i = 0; i < 2; i++) {
        if (!t->m_b50[i] || !t->m_sprite[i])
            continue;
        if (elapsed > 0.8f) {
            t->m_b50[i] = 0;
            t->m_sprite[i]->size = t->m_v[1][i];
            t->m_sprite[i]->pos = t->m_v[0][i];
            continue;
        }
        if (TALLY_TEXT(i)) {
            if (!t->m_b52[i] && elapsed > g_fe_56FB98) {
                if (i == 0) {
                    if (t->m_b56)
                        t->ShowCentre(TALLY_PARENT, true, TALLY_TEXT(0));
                    else
                        t->ShowLeft(TALLY_PARENT, true, TALLY_TEXT(0));
                } else {
                    t->ShowRight(TALLY_PARENT, true, TALLY_TEXT(i));
                }
                t->m_b52[i] = 1;
            }
            if (!t->m_b54[i] && elapsed > g_fe_56FC40) {
                if (i == 0) {
                    if (t->m_b56)
                        t->ShowCentre(TALLY_PARENT, false, TALLY_TEXT(0));
                    else
                        t->ShowLeft(TALLY_PARENT, false, TALLY_TEXT(0));
                } else {
                    t->ShowRight(TALLY_PARENT, false, TALLY_TEXT(i));
                }
                t->m_b54[i] = 1;
            }
        }
        float f = elapsed;
        if (elapsed > g_fe_56FBC4)
            f = g_fe_56FBC4 - (elapsed - g_fe_56FBC4);
        f = f * 0.5f;
        CVec2 grow = t->m_v[1][i] * f;
        t->m_sprite[i]->size = grow + t->m_v[1][i];
        t->m_sprite[i]->pos = grow * -0.5f + t->m_v[0][i];
    }
    for (int i = 0; i < 2; i++) {
        if (t->m_extra[i])
            *(float *)&t->m_extra[i]->m_28 += dt;
    }
    if (t->m_b58) {
        CFeSpriteDef *s = t->m_extra[0];
        CVec2 p = s->pos;
        if (p.y >= 255.0f) {
            p.y = 255.0f;
            s->pos = p;
            char *tail = (char *)t->m_extra[0] + 0x20;
            *(tail + 0xc) = 2;
            *(float *)(tail + 8) = 0.0f;
            t->m_b58 = 0;
        } else {
            p.y = p.y + g_fe_56FBE8 / (1.0f / dt);
            s->pos = p;
        }
    }
    if (t->m_b57) {
        CFeSpriteDef *s = t->m_extra[0];
        if (s) {
            CVec2 q = s->pos + s->size * CVec2(0.5f, 0.0f);
            if (q.x >= 0.0f) {
                s->pos = CVec2(0.0f, q.y) - s->size * CVec2(0.5f, 0.0f);
                t->m_b57 = 0;
                if (t->m_extra[1]) {
                    t->m_dict->Free(t->m_layerB, t->m_extra[1]);
                    t->m_extra[1] = 0;
                }
            } else {
                s->pos = CVec2(q.x + 120.0f / (0.8f / dt), q.y) - s->size * CVec2(0.5f, 0.0f);
            }
        }
        s = t->m_extra[1];
        if (s && t->m_b57) {
            CVec2 q = s->size * CVec2(0.5f, 0.0f) + s->pos;
            if (q.x <= 0.0f) {
                s->pos = CVec2(0.0f, q.y) - s->size * CVec2(0.5f, 0.0f);
                t->m_b57 = 0;
                if (t->m_extra[0]) {
                    t->m_dict->Free(t->m_layerB, t->m_extra[0]);
                    t->m_extra[0] = 0;
                }
            } else {
                s->pos = CVec2(q.x - 120.0f / (0.8f / dt), q.y) - s->size * CVec2(0.5f, 0.0f);
            }
        }
    }
}
#undef TALLY_TEXT
#undef TALLY_PARENT

// FUNCTION: 0x000b8360
// Returns the two row sprites to the heap.
void CFeTallyObj::FreeSprites()
{
    for (int i = 0; i < 2; i++) {
        if (m_sprite[i]) {
            m_dict->FreeInline(m_sprite[i], m_layerA);
            m_sprite[i] = 0;
        }
    }
}

// FUNCTION: 0x000b84c0
void CFeTallyObj::ShowCentre(int parent, bool second, const wchar_t *text)
{
    int style = (second != 0) + 1;
    if (!m_sprite[0])
        m_sprite[0] = m_dict->Alloc(parent, m_layerA);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 pos(0.0f, 55.0f);
    ((CHudSprite *)m_sprite[0])->SetPromptText(g_font, text, &pos, &pivot, &g_feColourOne, style, 1, 0,
                                               42.0f, 0, FLT_MAX);
}

// FUNCTION: 0x000b8550
void CFeTallyObj::ShowLeft(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_sprite[0])
            m_sprite[0] = m_dict->Alloc(parent, m_layerA);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(-120.0f, 55.0f);
        ((CHudSprite *)m_sprite[0])->SetPromptText(g_font, text, &pos, &pivot, &g_feColourOne, style, 1,
                                                   0, 42.0f, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b85f0
void CFeTallyObj::ShowRight(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_sprite[1])
            m_sprite[1] = m_dict->Alloc(parent, m_layerA);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(120.0f, 55.0f);
        ((CHudSprite *)m_sprite[1])->SetPromptText(g_font, text, &pos, &pivot, &g_feColourOne, style, 1,
                                                   0, 42.0f, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b8690 (NONMATCHING only the Free call: the game reloads m_extra[0] after pushing m_dict, ours reuses the tested EAX; tried: volatile on the test or the argument (gives the reload but swaps parent/inv ECX/EDX and the constant schedule, score 19; with pivot,size,anchor order 9 diff lines), a copy local, slot pointer (plain/volatile), dict local, int-cast test, CVec2s after Alloc (55), block scope; suspect: the test or argument goes through an inline helper not yet found; best score 8. Setup's this=EAX came from the SetupTallySprite esc44 wrapper)
void CFeTallyObj::Rebuild(int parent, int inv)
{
    if (m_extra[0]) {
        m_dict->Free(m_layerB, m_extra[0]);
        m_extra[0] = 0;
    }
    CVec2 size(70.0f, 70.0f);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 anchor(0.0f, 55.0f);
    m_extra[0] = m_dict->Alloc(parent, m_layerB);
    SetupTallySprite(m_extra[0], &anchor, &pivot, &size, inv, 0);
    char *tail = (char *)m_extra[0] + 0x20;
    *(tail + 0xc) = 2;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b8730 ?RebuildPair@CFeTallyObj@@QAEXHHH@Z (NONMATCHING only the call into 0xB6ED0: the game has this=EAX (the new sprite), ours (this-on-stack NONMATCHING Setup in this TU) pushes it; frame, constants, slots and Free/Alloc set-up otherwise agree; tried: size/pivot/anchor declaration order (size,pivot,anchor is right), volatile m_extra[0] check on the first half only)
// Rebuilds the two extra sprites (m_extra[0] left of centre, m_extra[1] right of it) of the
// tally when their inverse size word (`invLeft` / `invRight`) is non-zero.
void CFeTallyObj::RebuildPair(int invLeft, int parent, int invRight)
{
    if (invLeft) {
        if (*(CFeSpriteDef * volatile *)&m_extra[0]) {
            m_dict->Free(m_layerB, m_extra[0]);
            m_extra[0] = 0;
        }
        CVec2 size(70.0f, 70.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(-120.0f, 55.0f);
        m_extra[0] = m_dict->Alloc(parent, m_layerB);
        SetupTallySprite(m_extra[0], &anchor, &pivot, &size, invLeft, 0);
        char *tail = (char *)m_extra[0] + 0x20;
        *(tail + 0xc) = 2;
        *(float *)(tail + 8) = 0.0f;
    }
    if (invRight) {
        if (m_extra[1]) {
            m_dict->Free(m_layerB, m_extra[1]);
            m_extra[1] = 0;
        }
        CVec2 size(70.0f, 70.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(120.0f, 55.0f);
        m_extra[1] = m_dict->Alloc(parent, m_layerB);
        SetupTallySprite(m_extra[1], &anchor, &pivot, &size, invRight, 0);
        char *tail = (char *)m_extra[1] + 0x20;
        *(tail + 0xc) = 2;
        *(float *)(tail + 8) = 0.0f;
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_56FD58;
float g_fe_56FD58;                                       // 0x0056fd58
// ==== end datadefs ====
