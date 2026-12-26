// Front-end widgets, second group (config/tu_split.csv tu 283, 0xB5D80-0xB8850, .CRT$XCU segment
// 268: headers H1 H2 H3 H5 H4 H6). The tally widget C_vt_003AB488's helpers. (p13_fe)
#include "core/inobject.h"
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
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "vehicle/netsnapshot.h"        // g_session
#include "debug/entitymgr.h"            // g_worldTime
#include "frontend/fetext.h"            // FormatMoney
#include "frontend/loadscreen.h"        // FormatWithText
#include "frontend/C_vt_003AB4C0.h"
#include "gamemodes/modec.h"            // g_73B938
#include "core/rdataconst.h"            // g_k3B1684
#include "render/graphicsmgr.h"

#define g_feWidget550C38 IN_OBJECT(g_widgetMgr, 0xd08, CB3HelpBarComponent *)  // 0x00550C38 = g_widgetMgr.m_w0D08 (TODO(merge): use the member)
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// The tally's sprite state bytes as the row play-out writes them (TODO(merge): CFeSprite +0x2C/+0x2D are padding).
// The animation block at +0x20 (case 4 of TallyStartRow addresses it through its own pointer, `add edi,0x20`).
struct STallyAnim
{
    char          pad00[8];
    float         time;                 // +0x28 of the sprite
    unsigned char state;                // +0x2C
    unsigned char flags : 1;            // +0x2D bit 0 (the game sets it with a load/or/store: a bitfield)
};
struct STallySpriteState
{
    char          pad00[0x20];
    STallyAnim    anim;                 // +0x20
};
typedef char CheckOffset_STallyAnim_state[sizeof(STallySpriteState) == 0x30 ? 1 : -1];
// The same +0x20 block as CFeTallySprite::Setup 0xB6ED0 fills it: the two words of the caller, then STallyAnim's
// time / state / flag byte (written whole there).
struct STallyData
{
    int           x;                    // +0x20
    int           y;                    // +0x24
    float         time;                 // +0x28
    unsigned char state;                // +0x2C
    unsigned char flags;                // +0x2D
};

extern const char kStrikeTexture[] = "HUD_Strikeout";    // 0x00395580 (p5x: a constant array in the game)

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
        s->anim.state = state;
        s->anim.time = 0.0f;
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

static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour);

// The tally sub-object of the widget (+0x10); TallyLayer(w) is its m_layerW (w+0x70), which the game
// re-reads through w at every FeTallySetMode call.
static __forceinline CFeTallyObj *TallyOf(C_vt_003AB488 *w) { return (CFeTallyObj *)&w->m_tally; }
static __forceinline int TallyLayer(C_vt_003AB488 *w) { return TallyOf(w)->m_layerW; }

// The tally's sprites go under `parent`; its own sprite is allocated on first use.
static __forceinline void TallySetParent(CFeTallyObj *t, int parent)
{
    t->m_parent = parent;
    if (!t->m_0c)
        t->m_0c = t->m_dict->Alloc(parent, t->m_layerA);
}

// The centre row shows `text` (FeTallySetMode mode 5).
static __forceinline void TallyShowCentre(CFeTallyObj *t, int parent, const wchar_t *text)
{
    if (!t->m_sprite[0] && text)
        t->ShowCentre(parent, false, text);
    CopyRects(t, 0, t->m_sprite[0]);
    t->m_text[0] = text;
    t->m_4c = g_audioTime;
    t->m_b50[0] = 1;
    t->m_b52[0] = 0;
    t->m_b54[0] = 0;
    t->m_b56 = 1;
}

// The left and right rows show `text` and `text2` (FeTallySetMode mode 6).
static __forceinline void TallyShowPair(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2)
{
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
        CopyRects(t, i, t->m_sprite[i]);
        if (i == 0)
            t->m_text[i] = text;
        else
            t->m_text[i] = text2;
        t->m_4c = g_audioTime;
        t->m_b50[i] = 1;
        t->m_b52[i] = 0;
        t->m_b54[i] = 0;
        t->m_b56 = 0;
    }
}

struct STallySide { int row, player; };     // case 6's loop position; row is not used there

// Type 8's prompt. l2x: a helper of its own, so its text is read before its parent as in the game (39 -> 36).
static __forceinline void TallyShowPrompt(CFeTallyObj *t, int parent, const wchar_t *text)
{
    TallySetParent(t, parent);
    t->FreeSprites();
    ShowPrompt(t, text, 4, &g_feColourOne);
}

// Types 19 and 20: the points total in the centre row. l2x: expanded in both cases, not shared after the switch (36 -> 1): VC
// joins the two copies, but only after they have advanced the EAX / ECX / EDX rotation.
static __forceinline void TallyShowPoints(C_vt_003AB488 *w, int points)
{
    unsigned short *s = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    FormatMoney(s, points);
    FeTallySetMode(TallyOf(w), TallyLayer(w), s, 0, 5, 0, 0);
    g_sfx.Func_141F90(1.0f, 1.0f);
    g_sfx.PlayCashBonus();
}

// FUNCTION: 0x000b5d80 ?TallyStartRow@@
// l2x 39 -> MATCH: the two helpers above, and cases 5 and 17 share `textL` (the slot case 17 reads unset). History:
// k2x 59 -> 39: case 17's mode has no first value (945 insns as the game); k1x 175 -> 59: case 6's counter is a struct
// member, see there; the notes on `imul i,0x27E0` below are answered by that.
// i4x 191 -> 175 (case 6's idx set first, replaced under the flag); before: score 279 (w51h: the whole remaining diff is case 6 and what follows it (945 vs 944 insns, so every later jump / jump-table operand is shifted by 2: ~78 of the rows are only that); the cause is the game's EBX zero register, created before the loop (`xor ebx,ebx; xor esi,esi`, then `cmp esi,ebx`, `cmp ecx,ebx`, and after the loop `cmp eax,ebx`, `mov [edi+0x50],ebx`): with EBX taken, ESI = i has no free partner for a pointer IV, hence the `imul i,0x27E0`; ours has no zero register until after the loop (`test`, then `xor edx,edx`) and so strength-reduces; nothing in the source (index, accessor, row reference) changes that, see ltcg-matching esc50/esc192 on when a zero register exists); (f26a, was 340: FeTallySetMode declared (t, parent, text, ..): the game evaluates the text before the layer at all 9 sites), was 1525 before esc255's port of ddc's body (the 0x3B1684 pivot load in ShowPrompt, the case 4 `add edi,0x20` anim pointer, faithful sfx bodies + an aligned provider chain in the harness): entry convention, frame, case layout and the shared 19/20 tail follow the game; left: case 6 strength-reduces racerPool[i] into a pointer IV (game keeps `imul` and EBX=0 as a zero register; f26a: for-loop, an inline accessor, explicit `i * 0x27e0`, a copied index are all neutral), case 17 homes mode in EBX/text in [ebp+8] (game the reverse: mode stays in extra's home [ebp+8], text in EBX and read from [ebp-0x10] on the unset path; f26a: writing `extra` in place 406, a function-level text shared with case 5 / 18 neutral, mode declared at the top 411, mode before text neutral, a default arm 289), the register copies `mov ecx,esi; mov eax,ebx` at the last FeTallySetMode site are swapped ((parent, .., t) 371 and (parent, t, text) 314 do not fix it), register-allocation ties in cases 4, 9-11, 13)
// i3x 279 -> 191: case 17's mode exposed (CONV_EXPOSE), case 18 with one text variable. Left: case 6's
// `imul i,0x27E0` (~100 rows with the shifted jumps). ~75 more loop forms tried (goto, while, break, unsigned, enum,
// index copies, two increments, __int64 / struct / pointer copies, folded arithmetic): all are strength-reduced. An
// index VC cannot reduce proves the cause: with `racerPool[i & 1]` the whole case follows the game but for the extra
// `and eax,1` and the function scores 92; not used, the game has no `and`.
// Starts a tally row of type `type` on the tally widget w: stamps the row clock (+0xD4 time, +0xD8 duration)
// and then, per type, sets the prompt text and sprites of the tally (FeTallySetMode / Rebuild / RebuildPair)
// and plays the cue. arg and extra are the two counts/modes the caller (0x72FE0) reads from its row queue.
// Declared (type, w, arg, extra): see frontend/C_vt_003AB488.h. Case 17's default arm passes an unset text
// (the game reads an uninitialised local, [ebp-0x10]).
void __stdcall TallyStartRow(int type, C_vt_003AB488 *w, int arg, int extra)
{
    bool breakerFlag = (&g_breakerState.m_4fa)[1];         // 0x73A15B (TODO(merge): CBreakerState +0x4FB is unnamed)
#if defined(_M_IX86) && _MSC_VER < 1400
    const wchar_t *textL;                                   // cases 5 and 17; case 17 passes it unset for some awards
#else
    const wchar_t *textL = 0;
#endif

    *(float *)&w->m_a4[0xd4 - 0xa4] = g_audioTime;          // +0xD4 start time
    *(float *)&w->m_a4[0xd8 - 0xa4] = s_rowDuration[type];  // +0xD8 duration
    switch (type) {
    case 0:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0x229c / 4], 0, 0, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 3:
        FeTallyAwardRows(arg, extra, w);
        return;
    case 4: {
        const wchar_t *text = (const wchar_t *)g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        FormatMoney((UTF16 *)text, w->AddPoints(arg, 0));
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        TallyShowCentre(t, parent, text);
        int row = ++*(int *)&w->m_a4[0xdc - 0xa4];
        STallyAnim *anim = &((STallySpriteState *)w->m_rows[0][row])->anim;   // no null test here in the game
        anim->state = 0x18;
        anim->time = 0.0f;
        g_sfx.PlayCashBonus();
        return;
    }
    case 5: {
        int *score = (int *)&w->m_a4[0xcc - 0xa4];
        const wchar_t *textR;
        if (arg || score[0] > 0) {
            textL = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            FormatMoney((UTF16 *)textL, w->AddPoints(arg, 0));
        } else {
            textL = 0;
        }
        if (extra || score[1] > 0) {
            textR = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            FormatMoney((UTF16 *)textR, w->AddPoints(extra, 1));
        } else {
            textR = 0;
        }
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        TallyShowPair(t, parent, textL, textR);
        int &rowIdx = *(int *)&w->m_a4[0xdc - 0xa4];
        rowIdx++;
        for (int k = 0; k < 10; k += 5)
            RestartSprite(w->m_rows[0][rowIdx + k], 0x18);
        g_sfx.PlayCashBonus();
        return;
    }
    case 6: {
        // matching (k1x 175 -> 59): the player counter is the second member of a pair. VC does not strength-reduce an
        // index built from a struct member (at an offset other than 0), so racerPool[i] stays `imul i,0x27E0`.
        STallySide side;
        for (side.player = 0; side.player < 2; side.player++) {
            int idx = breakerFlag ? side.player == 0 : side.player;
            int count = ((int *)&w->m_a4[0xcc - 0xa4])[idx];
            if (count > 0)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[side.player] + 0x1754) + count, idx == 1);
        }
        CFeTallyObj *t = TallyOf(w);
        if (g_session && (void *)g_session == (void *)&g_game.crashSetup2P) {
            int parent = t->m_layerW;
            TallySetParent(t, parent);
            TallyShowPair(t, parent, 0, 0);
            return;
        }
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        TallyShowCentre(t, parent, 0);
        g_sfx.PlayCashBonus();
        return;
    }
    case 7:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0x22a0 / 4], 0, 0, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 8:
        TallyShowPrompt(TallyOf(w), TallyLayer(w), g_textBank->strings[0x22a4 / 4]);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 9: {
        int n = w->GetCount(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        t->FreeSprites();
        t->Rebuild(parent, n);
        PlayModeCue(arg);
        return;
    }
    case 10: {
        int a = w->GetCount(extra);
        int b = w->GetCount(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        t->FreeSprites();
        t->RebuildPair(b, parent, a);
        PlayModeCue(arg);
        PlayModeCue(extra);
        return;
    }
    case 11: {
        int a = w->GetCount(extra);
        int b = w->GetCount(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        t->FreeSprites();
        t->RebuildPair(b, parent, a);
        TallySetParent(t, TallyLayer(w));
        t->m_b57 = 1;
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    }
    case 12: {
        CFeTallyObj *t = TallyOf(w);
        if (arg == extra && arg && extra) {
            int n = w->GetCount(arg);
            TallySetParent(t, t->m_layerW);
            int i = 0;
            if (n) {
                do {
                    RestartSprite((CFeSprite *)t->m_extra[i], 1);
                } while (++i < 2);
            } else {
                do {
                    STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
                    if (s) {
                        s->anim.state = 0x21;
                        s->anim.flags = 1;
                        s->anim.time = 0.0f;
                    }
                } while (++i < 2);
            }
            g_sfx.PlayCount();
        } else {
            TallySetParent(t, t->m_layerW);
            int i = 0;
            do {
                STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
                if (s) {
                    s->anim.state = 0x21;
                    s->anim.flags = 1;
                    s->anim.time = 0.0f;
                }
            } while (++i < 2);
            g_sfx.PlayNMulti();
        }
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
            if (g_game.Is390() && extra)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), true);
        }
        CFeTallyObj *t = TallyOf(w);
        TallySetParent(t, t->m_layerW);
        int i = 0;
        do {
            RestartSprite((CFeSprite *)t->m_extra[i], 1);
        } while (++i < 2);
        int &rowIdx = *(int *)&w->m_a4[0xdc - 0xa4];
        rowIdx++;
        for (int k = 0; k < 10; k += 5)
            RestartSprite(w->m_rows[0][rowIdx + k], 0x18);
        return;
    }
    case 14:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0x261c / 4], 0, 0xc,
                       *(int *)&w->m_a4[0xc0 - 0xa4], 0);
        g_sfx.PlaySteal();
        return;
    case 15:
        FeTallySetMode(TallyOf(w), TallyLayer(w), 0, 0, 0xd, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 16:
        g_feWidget550C38.UpdateBounds();
        g_sfx.Func_141F90(1.0f, 1.0f);
        g_sfx.PlaySteal();
        return;
    case 17: {
#if defined(_M_IX86) && _MSC_VER < 1400
        int mode;                               // k2x: unset for other awards too (59 -> 39): it lives in extra's stack
                                                // slot, so the game passes extra there
#else
        int mode = extra;
#endif
        switch (arg) {                          // textL is left unset for other awards, as in the game
        case 13:
            textL = g_textBank->strings[0x99c / 4];
            mode = 2;
            g_engineDuckTime = g_worldTime + 0.25f;
            g_sfx.Play(g_sfx.m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);
            g_sfx.Play(g_sfx.m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
            break;
        case 12:
            textL = g_textBank->strings[0x998 / 4];
            mode = 3;
            g_sfx.PlayMedal(1, false);
            break;
        case 11:
            textL = g_textBank->strings[0x994 / 4];
            mode = 4;
            g_sfx.PlayMedal(2, false);
            break;
        }
        FeTallySetMode(TallyOf(w), TallyLayer(w), textL, 0, mode, 0, 0);
        return;
    }
    case 18: {
        const wchar_t *text;                    // i3x: one variable for all three arms (ESI), no buffer local
        if (arg == 10) {
            text = g_textBank->strings[0x2824 / 4];
        } else if (arg == 8) {
            text = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            const UTF16 *fmt = g_textBank->strings[0xbc0 / 4];
            CUniText name((const UTF16 *)((char *)&g_raceState.racerPool[0] + 0x1984));
            FormatWithText((UTF16 *)text, fmt, name);
        } else {
            text = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            const UTF16 *fmt = g_textBank->strings[0xbc0 / 4];
            CUniText name((const UTF16 *)((char *)&g_raceState.racerPool[1] + 0x1984));
            FormatWithText((UTF16 *)text, fmt, name);
        }
        FeTallySetMode(TallyOf(w), TallyLayer(w), text, 0, 0, 0, 0);
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    }
    case 19:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0xb78 / 4], 0, 0, 0, 0);
        TallyShowPoints(w, g_73B938);
        return;
    case 20:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0xbbc / 4], 0, 0, 0, 0);
        TallyShowPoints(w, g_73B938 + *(int *)((char *)&g_raceState.racerPool[1] + 0x1768));
        return;
    default:
        return;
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
    FreeBlockAt(g_feFade.m_texDict.m_layers, slot, layer);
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

// FUNCTION: 0x000b6bb0
// (esc123: matched by fixing the callee 0xB6D00's body, which now takes this=ECX, first=AL.)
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

// FUNCTION: 0x000b6d00
// (esc123: this=ECX/first=AL once `this` is last used by the slot address, after the layer read:
// layer local after parent, slot after the CVec2s (48 -> 12); col before sign in each arm (-> MATCH).
// The convention fix also matches the caller 0xB6BB0.)
// Adds a row sprite to the first or second tally column (the column's counter steps up).
void C_vt_003AB488::AddTallyRow(bool first, int count, int points)
{
    C_vt_003AB488 *const self = this;
    int n, col, sign;
    if (first) {
        n = *(int *)((char *)self + 0xc4);
        col = 0;
        sign = n;
        *(int *)((char *)self + 0xc4) = n + 1;
    } else {
        n = *(int *)((char *)self + 0xc8);
        col = 1;
        sign = -n;
        *(int *)((char *)self + 0xc8) = n + 1;
    }
    int parent = *(int *)((char *)self + 0x74 + col * 4);
    int layer = *(short *)((char *)self + 8);
    CVec2 size(38.0f, 38.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor((float)sign * 40.0f, 0.0f);
    CFeSprite **slot = &self->m_rows[col][n];
    CFeTexDict *dict = &g_feFade.m_texDict;
    CFeSpriteDef *spr = dict->Alloc(parent, layer);
    *slot = (CFeSprite *)spr;
    SetupTallySprite(spr, &anchor, &pivot, &size, count, points);
    char *tail = (char *)*slot + 0x20;
    *(tail + 0xc) = 6;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b6ed0
// f3b 6 -> MATCH: all five tail stores (x, y, time, state, flags) go through ONE pointer to the sprite's +0x20 block
// typed as its own struct (STallyData); with the pair pointer for x/y only and the sprite's own m_28/mode/kind
// members the invX store came before `xor cl,cl`. 120 permutations of the five tail statements on the old form: none
// below 6. History (NONMATCHING esc573 8 -> 6: invX/invY through one int-pair pointer local (colour, then draw)
// puts the draw store after the xorps like the game; left: the invX store before `xor cl,cl` (game after); tried
// esc573: three separate pointer locals (11), with draw after colour (7) / last (12), y first (9), m_28 pointer only
// (8), pair + m_28 pointer / pair at the top (6), pair y-first (9), pair by value (8), `mode = kind = 0` (8), mode/kind
// first (21) / between the pair stores (20), m_28 between (10); permuter 600 s on the old form: 8. Before: score 8,
// only the draw (+0x3C) store's slot differs: the game stores it after xorps, before invY; draw after colour puts it after invY, draw before colour (current) puts it before the colour movaps; sv46: also tried draw first/last, after invX/invY, after m_28, invY before invX (all worse, 3-7 lines vs 2); esc274: SetupScaledRect's shape (pos local + fn local, 8), no CONV_STACK (8), m_28 before draw / invY first (worse), the real SetupRect body linked for cross-file inlining (29); suspect: the store run is the inlined sprite-init shape of another helper, scheduler tie; esc324: not re-tried (class: scheduler tie; game order colour, xorps, draw, invY, invX, m_28); best score 8. Earlier notes: this arrived on the stack once (ret 0xc), now EAX/ret 8 OK; esc81: +0x28 is stored as a float (xorps; was an int 0); tried: ALIGNED_FRAME callers for AddTallyRow/Rebuild in the driver (no change), draw/m_28 stores first or last, CONV_STACK on invX/invY on and off, named white vs c.x=c.y=.., static vs extern draw callback)
// w20c (still 6): the twin 0x4B1C0 InitGlow has no inverse-size/byte stores, so nothing to port; also tried x stored
// last (21), pair around m_28 (19), int[] pair with mode between (17); stmtsweep 0xB6ED0: 39 variants, none below 6
// (8-9 worse). Only the xor cl,cl row vs the invX store differs (game: invY, xor, invX).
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
    colour = white;
    draw = DrawTallySprite;
    // matching (f3b): the whole +0x20 block through one typed pointer (see the note above)
    STallyData *d = (STallyData *)&invSize;
    d->x = invX;
    d->y = invY;
    d->time = 0.0f;
    d->state = 0;
    d->flags = 0;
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

// esc602: IntToWStr through an inline candidate. DrawTallySprite's direct call took IntToWStr 0x1B2EF0's dst out of
// EAX for the whole program (keep-ddmin round 2 named this object, stubbing named this function). esc600's rule.
static __forceinline void TallyDigits(UTF16 *p, int n)
{
    IntToWStr(p, n, 1, 0);
}

// Scales a value in place (the x / y halves of the tally sprite's half size).
static __forceinline void ScaleRef(float &v, float s)
{
    v *= s;
}

// The digits' size on screen: a returned value, which gives the text part the game's slots (m19w).
static __forceinline CVec2 GlyphScale(const CVec2 &texSize, const CVec2 &size)
{
    CVec2 s = texSize * size;
    s = CVec2(s.x * 0.7f, s.y * 0.7f);
    return s;
}

// The sum of two vectors that are both in memory, the first one loaded first, as the game does (m21w, 0xB6F90).
static __forceinline CVec2 AddFirst(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = *(MATCH_VOLATILE const float *)&a.x + b.x;
    r.y = *(MATCH_VOLATILE const float *)&a.y + b.y;
    return r;
}

// FUNCTION: 0x000b6f90 (MATCH m21w 147 -> 0, 39 builds: g_font read volatile at the glyph loop and at the last texture, there as `tf ? tf : tf`, which takes it out of the EAX / ECX / EDX
// rotation; `(sc.x * one)` in the cos and the bit-4 products; the ring fade's store after col1's; AddFirst; the glyph offset as `gl * offset`; `step` declared early. m19w: the glyph scale from an inlined helper.
// History, all of it before the match: m10w 196 -> 190, 40 builds: glowOn is set before the two glow sizes. No change: the 2.5 product as a statement
// of its own, ScaleRef for the fades; half / centre / offset / rect / uv locals split 190-458. m4x 199 -> 196: 2.5 read from g_k3A2D50. m2x 217 -> 199, ~135 builds: the first character read in each arm, the glyph scale as ts, product,
// product * 0.7 component by component, `step + off`. Left: (1) slots: the game has `off` at [40] sharing with the head's `size * 0.5f`
// temporary and ctr at [58], ours the other way round plus one slot more; its text buffer lies behind all 16-byte vectors; gl shares
// sc's slot; (2) g_graphicsManager.m_font is loaded only where it is used in the game, ours hoists the loads of the glyph loop and of the texture onto the
// loop's edges (both read through a volatile pointer: 194, not kept); the loop as an inlined TallyRects helper 429-527;
// (3) sc.x * k and the two fades of bit 0x40. k3x 241 -> 217: the character is a plain local (no CONV_STACK), the text pointer set after the glyph scale, the font re-read per glyph; i7x 282 -> 241, ~620 forms: the text's drop as a named CVec2 before the sum, Cos through ScaleRef, a local font for the first glyph; i6x 691 -> 282 (missing / extra rows with slots masked: 265 -> 47): text part in a block
// with its own locals, whole CVec2 expressions, sc scaled through ScaleRef; a named CVec2 for each intermediate value (half,
// adv, pos) gives the game's slots (374 -> 282). Left: mostly slots, g_graphicsManager.m_font hoisted out of the glyph loop. Older: w48k: the harness CTexDict::Find stand-in had this=EDI (conv DIFF(regs); the game's is ESI, ret 4): now the real track_006.cpp body + widgets_002.stricmp.nogl.cpp (conv SAME), which scores 819 against the old source (the source had been tuned against EDI; w45b/t10 saw the same 761 -> 819); then cp / up declared BEFORE the text buffer (the game loads `mov esi, 0x49fad0; mov edi, 0x4a0ab0` right after the `cmp number, -1`) and the buffer written only in the `number == -1` arm (`"1/2"` stores) with the digits in the else arm (the game's two arms, no buffer init before the branch): 819 -> 766. Tried: `float ux = g->uv.x; if (!(ux < 0))` (the game compares a register copy of uv.x with the zero in XMM3: 768, reverted). With the faithful Find the remaining gap is spr = EBX in the game (ours EDI), the ring flag in a stack byte, ts.x * size.x operand order; the old 761 note follows. w45b re-measured 761 (insns 577, game 593), no change: the text part's gap is the allocation, the game keeps cp / up in ESI / EDI (`mov esi,0x49fad0; mov edi,0x4a0ab0` before the first glyph), n in [esp+0x2c], the text pointer in [esp+0x4c], reads ctx again from [ebp+0xc] for `number` and re-reads g_graphicsManager.m_font ([0x4d6180]) at every Find in the glyph loop; ours hoists font into EDI (cp in ECX, up in ESI) and fx into EDI before it; tried: `font` as a macro over g_graphicsManager.m_font at every use, `number` read through `(STallyFx *)ctx` (both 761: VC CSEs the global / the param load); left: those homes (the 16 insns ours lacks are the game's per-glyph reloads), the head 0.5 constant in XMM5; earlier w44b 946 -> 761 (insns 562 -> 577, game 593): every rectangle is built as `rc.lo = ctr - ring/glow/CVec2(sx, sy); rc.hi = ctr + ..` (CVec2 operators: the game's movss to a temp slot + dword copies; the scalar x/y form had none of them: 946 -> 850 -> 813 with the main rect, 892 when the uv rect stayed CVec2(0,0)/(1,1) temporaries: the game stores uv.lo/hi as four scalar movss, so uv is written field by field); `float sy; if (bits & 4 ..) { sy = sc.y * w } else sy = sc.y;` (the game loads sy after computing w: 813 -> 810); the strip loop writes `*cp++ = pos; *up++ = g->uv; *cp++ = b + pos; *up++ = uv1` (two pointer increments as BuildFeTextRects: 810 -> 770); `CVec2 ts = font->texSize; gl = ts * spr->size` (ts.x * size.x operand order: 770 -> 761); tried and reverted: a named `CVec2 anchor(ox, oy); off = anchor - CVec2(mid, h35)` (the game keeps the sum in memory slots [0x60]/[0x64], ours stays in registers: +8), g_graphicsManager.m_font re-read at every use instead of a `font` local (+4, the load stays hoisted); left: bit 1 / bit 2 / bit 4 arm register homes (game 0.5 in XMM5, spr=EBX ctx=ESI; ours 0.5 in XMM7, ctx=EDI), frame 0xc4 vs 0xb4)
// i3x 766 -> 691 (~200 climb builds, build/agent_i3x/b6h.py): sc scaled in place instead of sx / sy locals (the
// largest step), glowSz exposed, the text pass with locals of its own. Left: spr in EDI because the ring flag takes BL
// (game: spr = EBX, the flag in a stack byte; CONV_EXPOSE(ringOn) moves the flag but not spr: 714-736), frame 0xA4 vs 0xC4.
// Faithful transcription of the 593 instructions (harness window now spans the whole function). Differs in
// register allocation (game: ebx=spr, esi=ctx, constants 0.5/1.0 in xmm5/xmm2; ours xmm7/xmm2, spr in edi) and the
// frame (game 0xc4, ours 0xd4: the game shares the rect/uv/text-colour slots more). g_fe_56FB90 and g_fe_56FC3C are
// set by initialisers (0.0 in the image): their real values are not read yet.
// Tried: dword-copied half-size locals vs scalars, movaps colour copies, reusing col1/col3 for the text colours.
void DrawTallySprite(CFeSpriteDef *spr, void *ctx)
{
    const STallyFx *fx = (const STallyFx *)ctx;
    CONV_EXPOSE(ctx);                   // the game reads ctx again from the stack for the number
    float t = fx->t;
    bool glowOn = false;
    bool ringOn = fx->ring & 1;
    bool textOn = false;
    unsigned char bits = fx->bits;
    CVec2 half = spr->size * 0.5f;
    CVec2 ctr = half;
    CVec2 sc = ctr;
    CVec4 col1;
    col1 = spr->colour;
    CVec2 ringSz = ctr;
    CVec4 col2;
    col2 = spr->colour;
    CVec2 glowSz = ctr;
    CVec4 col3;
    col3 = spr->colour;
    CVec2 off = ctr;
    float lit = 1.0f;
    float one = 1.0f;                   // `* one` picks the factor a product is formed in; no instruction (m19w)

    if ((bits & 1) && t < 0.5f) {
        float u = t * 2.0f;
        float g = u + 1.0f;
        glowOn = true;                  // m10w: before the two sizes (196 -> 190)
        glowSz.x = glowSz.x * g;
        glowSz.y = glowSz.y * g;
        col3.w *= 1.0f - u;
    }
    if ((bits & 2) && t < 0.75f) {
        float q = 1.0f - t * 1.3333334f;
        q = q * q;
        float q4 = q * q;
        q4 *= g_fe_56FB90;
        sc.x = (sc.x * one) * Cos(q4);  // i3x: the half extents are scaled in place
    }
    if ((bits & 4) && t < 0.6f) {
        float d = 1.0f - t * 1.6666666f;
        float w = Cos(d * 9.424778f);
        w *= d;
        w *= d;
        w *= 0.8f;
        w += 1.0f;
        sc.x = (sc.x * one) * w;
        ScaleRef(sc.y, w);
        if (t < 0.2f) {
            float a = t;
            a *= 5.0f;
            a *= col1.w;
            col1.w = a;
        }
    }
    if ((bits & 8) && t < 0.5f) {
        float m = t * 4.0f - 1.0f;
        float e = 1.0f - m * m;
        float k = e * e * 0.5f + 1.0f;
        sc.x = (k * one) * sc.x;
        ScaleRef(sc.y, k);
    }
    if ((bits & 0x10) && fx->number != 0 && t < 1.0f) {
        float t2 = t * t;
        textOn = true;
        lit = 1.0f - t2;
        off.y += (t2 * (0.3f - 1.3f) - 0.3f) * spr->size.y;     // folded 0xBF7FFFFF at 0x3B1FB0, not -1.0f
    }
    if ((bits & 0x20) && t < 0.4f) {
        float t25 = (t * one) * g_k3A2D50;     // the game reads the shared constant (m3b, m4x 199 -> 196)
        float k = 4.0f - t25 * 3.0f;
        ringSz.x = ringSz.x * k;
        ringSz.y = ringSz.y * k;
        if (t < 0.3f) {
            float a = t * 3.3333333f;
            col2.w = a * col2.w;
        }
    }
    if (bits & 0x40) {
        if (t < 1.0f) {
            float k = 1.0f - t;
            col1.w = (col1.w * one) * k;
            col2.w = (col2.w * one) * k;
        } else {
            ringOn = false;
            col1.w = 0.0f;
        }
    }

    CTexture *tex = fx->texture;
    SDrawRect rc;
    rc.lo = ctr - sc;
    rc.hi = ctr + sc;
    SDrawRect uv;
    uv.lo.x = 0.0f;
    uv.lo.y = 0.0f;
    uv.hi.x = 1.0f;
    uv.hi.y = 1.0f;
    Set2DTexture(tex);
    if (col1.w > 0.0f)
        Draw2DRects((const C2DColour *)&col1, &spr->pos, &rc.lo, 1, &uv.lo);
    if (glowOn) {
        rc.lo = ctr - glowSz;
        rc.hi = ctr + glowSz;
        Set2DMode(1);
        Draw2DRects((const C2DColour *)&col3, &spr->pos, &rc.lo, 1, &uv.lo);
        Set2DMode(0);
    }
    if (ringOn) {
        CTexture *strike = g_hudTextures->Find(kStrikeTexture);
        rc.lo = ctr - ringSz;
        rc.hi = ctr + ringSz;
        Set2DTexture(strike);
        Draw2DRects((const C2DColour *)&col2, &spr->pos, &rc.lo, 1, &uv.lo);
    }
    // i6x: the number is drawn inside a block with locals of its own; the ring flag then leaves EBX to `spr`
    if (textOn) {
        UTF16 buf[10];                  // the game's size: it ends the frame
        CONV_EXPOSE(buf);
        CVec2 *cp = g_2dCorners;
        int number = ((const STallyFx *)ctx)->number;
        CVec2 *up = g_2dUVs;
        UTF16 c;
        if (number == -1) {
            buf[0] = '1';
            buf[1] = '/';
            buf[2] = '2';
            buf[3] = 0;
        } else {
            TallyDigits(buf, number);
        }

        float pen = 0.0f;
        CVec2 ts = ((const SFontView *)g_graphicsManager.m_font)->texSize;
        CVec2 gl = GlyphScale(ts, spr->size);
        const UTF16 *p = buf;           // k3x: after the glyph scale, as the game (0xB75F5)
        const SFontView *font = ((const SFontView *)g_graphicsManager.m_font);
        const SFontGlyph *g = font->Find(buf[0]);
        int n = 0;
        CVec2 tl;
        do {
            if (g->uv.x >= 0.0f) {
                CVec2 a = gl * g->offset;
                CVec2 adv(pen, 0.0f);
                tl = CVec2(a.x + adv.x, a.y);
                *cp++ = tl;
                *up++ = g->uv;
                CVec2 ext = g->uvSize * gl;
                *cp++ = tl + ext;
                *up++ = g->uv + g->uvSize;
                n++;
            }
            p++;
            c = *p;
            if (!c)
                break;
            pen = g->advance * gl.x + pen;
            font = (*(const SFontView *MATCH_VOLATILE *)&g_graphicsManager.m_font);   // read again per glyph, not hoisted out of the loop
            g = font->Find(c);
        } while (true);

        float mid = (cp[-1].x + g_2dCorners[0].x) * 0.5f;
        CVec2 drop(mid, spr->size.y * 0.35f);
        CVec2 step;
        CVec2 pos = off + spr->pos;
        CVec2 org = pos - drop;
        CVec4 mainCol;
        mainCol = spr->colour;
        mainCol.w = lit * spr->colour.w;
        CVec4 shadow, zero;
        zero.v = _mm_setzero_ps();
        shadow = zero;
        shadow.w = mainCol.w * lit;
        step = spr->size * g_fe_56FC3C;
        const SFontView *tf = (*(const SFontView *MATCH_VOLATILE *)&g_graphicsManager.m_font);
        Set2DTexture((tf ? tf : tf)->texture);      // equal arms: tf leaves the scratch register rotation
        for (int i = 0; i < 4; i++) {
            CVec2 at = AddFirst(step, org);
            Draw2DRects((const C2DColour *)&shadow, &at, g_2dCorners, n, g_2dUVs);
            if (i & 1)
                step.x = 0.0f - step.x;
            else
                step.y = 0.0f - step.y;
        }
        Draw2DRects((const C2DColour *)&mainCol, &org, g_2dCorners, n, g_2dUVs);
    }
}

// Copies a CVec2 field by field.
static inline void SetVec2(CVec2 &dst, const CVec2 &v)
{
    dst.x = v.x;
    dst.y = v.y;
}

// FUNCTION: 0x000b79a0
// esc307 MATCH: the m_v zeroes as a `for (j < 2)` loop over the two columns (the layer stores no longer sink past
// them: 25 -> 9) and the driver's untrusted call moved out of the aligned HarnessEntry (R7c: the address-take
// there made Init AE, so it got an EBP frame instead of `and esp,-8`).
// f38x (whole-program MATCH): the zero is a CVec2 TEMPORARY passed to an inline setter, not a named local. Both
// give the `and esp,-8` frame with no local here, but a named CVec2 also makes Init a callee its callers align
// for, and in the link Open 0xB5770 (aligned through C_vt_003AC0A4::Slot0 0x72CC0) then gave it an aligned entry:
// no `and esp` (score 9). With temporaries in both, Open and Init realign for themselves as in the game.
// History: (the game's Init has an `and esp,-8` frame with no local: esc5 (R7b) its only caller 0xB5770 realigns for itself and gives it no aligned entry; the harness reproduces the frame with an address-taken caller (no aligned helpers) plus field-wise zero stores and a deleted CVec2 (score 16), but then m_layerA/m_layerB are stored after the float zeroes; tried: named CVec2 local (spills, sub esp,0xc), field-wise copies from a named local, dead CVec2 local, aligned caller helpers in the driver (one and two); esc254 from ddc 101 -> 25: driver reaches Init through ALIGN_UNTRUSTED_CALL with layers from m_layerW (registers) + `CVec2 zero` with component copies; left: no `and esp` and the m_layerA/m_layerB stores sink after the zeroes (= ddc 25))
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
    for (int j = 0; j < 2; j++) {
        SetVec2(m_v[0][j], CVec2(0.0f, 0.0f));
        SetVec2(m_v[1][j], CVec2(0.0f, 0.0f));
    }
    m_4c = -1.0f;
    m_b56 = 0;
    m_b57 = 0;
    m_b58 = 0;
}

// Prompt text on the tally's own sprite (m_0c): centred at the top, `style` picks the layout.
static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pivot(g_k3B1684, 0.0f);           // the game loads its 0.5 from 0x3B1684 (esc255 from ddc)
    CVec2 pos(0.0f, 0.0f);
    ((CHudSprite *)t->m_0c)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, colour, style, 0, 0, 52.0f, text, 0, FLT_MAX);
}

// FUNCTION: 0x000b7a30 ?FeTallySetMode@@
// h11w MATCH (394 -> 0): the cases stand in the order of the game's jump-table arms (9, 12, 13, 10, 11) and every one
// ends in `return` (cases 2-4, 11 and 12 decide it: they pick which arm keeps the merged prompt tail).
// Sets the tally's prompt state: `mode` selects the prompt style / the row-slide set-up (0-13).
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int inv, int inv2)
{
    TallySetParent(t, parent);
    switch (mode) {
    case 0:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 1, &g_feColourOne);
        return;
    case 1:
        t->FreeSprites();
        ShowPrompt(t, text, 4, &g_feColourOne);
        return;
    case 2:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 1, &g_feColourOne);
        return;
    case 3:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 2, &g_feColourOne);
        return;
    case 4:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 3, &g_feColourOne);
        return;
    case 5:
        TallyShowCentre(t, parent, text);
        return;
    case 6:
        TallyShowPair(t, parent, text, text2);
        return;
    case 7:
        t->FreeSprites();
        t->Rebuild(parent, inv);
        return;
    case 8:
        t->FreeSprites();
        t->RebuildPair(inv, parent, inv2);
        return;
    case 9: {
        int i = 0;
        do {
            RestartSprite((CFeSprite *)t->m_extra[i], 1);
        } while (++i < 2);
        return;
    }
    case 12:
        t->FreeSprites();
        t->FreeAll();
        t->Rebuild(parent, inv);
        ShowPrompt(t, text, 5, &g_hudManager.white);
        return;
    case 13:
        t->m_b58 = 1;
        return;
    case 10:
        t->m_b57 = 1;
        return;
    case 11: {
        int i = 0;
        if (inv) {
            do {
                RestartSprite((CFeSprite *)t->m_extra[i], 1);
            } while (++i < 2);
        } else {
            do {
                STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
                if (s) {
                    s->anim.state = 0x21;
                    s->anim.flags = 1;
                    s->anim.time = 0.0f;
                }
            } while (++i < 2);
        }
        return;
    }
    }
}

// Tally timing constants: dynamic .data initialisers, plain globals (the game reloads them after calls).
float g_fe_56FB98 = 0.336f;     // 0x0056FB98 show delay, first cue
float g_fe_56FBC4 = 0.4f;       // 0x0056FBC4 growth peak
float g_fe_56FBE8 = 200.0f;     // 0x0056FBE8 slide distance
float g_fe_56FC40 = 0.496000022f;     // 0x0056FC40 show delay, second cue
float g_fe_56FB90 = 15.7079639f;      // 0x0056FB90 squash strength of DrawTallySprite (5 pi; initialiser 0x2A1A60, was 0 here)
float g_fe_56FC3C = 0.0350000001f;    // 0x0056FC3C shadow offset scale of DrawTallySprite (initialiser 0x2A1A80, was 0 here)

// Frees a sprite and forgets it.
static __forceinline void FreeTallySprite(CFeTexDict *dict, int layer, CFeSpriteDef *&s)
{
    dict->Free(layer, s);
    s = 0;
}

// FUNCTION: 0x000b7e60 ?Update@CFeTally@@QAEXM@Z
// h11w MATCH (210 -> 0): each new centre is a named CVec2 the half size is taken from, the free of the other sprite goes
// through a helper with the slot by reference (the game reads the slot again after the test), the growth is scaled by -0.5
// in place, and the first slide's half vector is a function-level local (with a temporary at all six places: 9).
// Per-frame update of the tally's prompt rows: pops the row sprites in over time, then slides the
// two extra sprites (m_extra) off screen.
void CFeTally::Update(float dt)
{
    CFeTallyObj *t = (CFeTallyObj *)this;
#define TALLY_TEXT(i) (t->m_text[i])
#define TALLY_PARENT (t->m_parent)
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
            if (!t->m_b52[i]) {
                if (elapsed > g_fe_56FB98) {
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
        float f;
        if (elapsed > g_fe_56FBC4)
            f = g_fe_56FBC4 - (elapsed - g_fe_56FBC4);
        else
            f = elapsed;
        float half = f * 0.5f;
        const CVec2 &pos = t->m_v[0][i];
        CVec2 grow = t->m_v[1][i] * half;
        CVec2 size = CVec2(grow.x + t->m_v[1][i].x, grow.y + t->m_v[1][i].y);
        t->m_sprite[i]->size = size;
        // the growth itself becomes the offset (a product inside the sum folds the sign of -0.5 away)
        grow.x *= -0.5f;
        grow.y *= -0.5f;
        t->m_sprite[i]->pos = grow + pos;
    }
    for (short i = 0; i < 2; i++) {
        STallySpriteState *e = (STallySpriteState *)t->m_extra[i];
        if (e)
            e->anim.time += dt;
    }
    if (t->m_b58) {
        CFeSpriteDef *s = t->m_extra[0];
        CVec2 p = s->pos;
        if (p.y >= 255.0f) {
            p.y = 255.0f;
            s->pos = p;
            STallyAnim *tail = &((STallySpriteState *)t->m_extra[0])->anim;
            tail->state = 2;
            tail->time = 0.0f;
            t->m_b58 = 0;
        } else {
            p.y += g_fe_56FBE8 / (1.0f / dt);
            s->pos = p;
        }
    }
    CVec2 half(0.5f, 0.0f);
    if (t->m_b57) {
        CFeSpriteDef *s = t->m_extra[0];
        if (s) {
            CVec2 q;
            q = s->pos + s->size * half;
            if (q.x >= 0.0f) {
                CVec2 c(0.0f, q.y);
                s->pos = c - s->size * CVec2(0.5f, 0.0f);
                t->m_b57 = 0;
                if (t->m_extra[1])
                    FreeTallySprite(t->m_dict, t->m_layerB, t->m_extra[1]);
            } else {
                CVec2 c(q.x + 120.0f / (0.8f / dt), q.y);
                s->pos = c - s->size * CVec2(0.5f, 0.0f);
            }
        }
        s = t->m_extra[1];
        if (s) {
            if (t->m_b57) {
                CVec2 q;
                q = s->pos + s->size * CVec2(0.5f, 0.0f);
                if (q.x <= 0.0f) {
                    s->pos = CVec2(0.0f, q.y) - s->size * CVec2(0.5f, 0.0f);
                    t->m_b57 = 0;
                    if (t->m_extra[0])
                        FreeTallySprite(t->m_dict, t->m_layerB, t->m_extra[0]);
                } else {
                    CVec2 c(q.x - 120.0f / (0.8f / dt), q.y);
                    s->pos = c - s->size * CVec2(0.5f, 0.0f);
                }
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
    ((CHudSprite *)m_sprite[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feColourOne, style, 1, 0, 42.0f, text, 0, FLT_MAX);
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
        ((CHudSprite *)m_sprite[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feColourOne, style, 1, 0, 42.0f, text, 0, FLT_MAX);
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
        ((CHudSprite *)m_sprite[1])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feColourOne, style, 1, 0, 42.0f, text, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b8690 ?Rebuild@CFeTallyObj@@QAEXHH@Z
void CFeTallyObj::Rebuild(int parent, int inv)
{
    if (*(CFeSpriteDef * MATCH_VOLATILE *)&m_extra[0]) {   // MATCH_VOLATILE: the game reloads m_extra[0] for the Free call, as in RebuildPair
        m_dict->Free(m_layerB, m_extra[0]);
        m_extra[0] = 0;
    }
    CVec2 size(70.0f, 70.0f);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 anchor(0.0f, 55.0f);
    int layer = m_layerB;
    CFeTexDict *dict = m_dict;
    m_extra[0] = dict->Alloc(parent, layer);
    SetupTallySprite(m_extra[0], &anchor, &pivot, &size, inv, 0);
    char *tail = (char *)m_extra[0] + 0x20;
    *(tail + 0xc) = 2;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b8730 ?RebuildPair@CFeTallyObj@@QAEXHHH@Z
// (formerly not matching:  only the call into 0xB6ED0: the game has this=EAX (the new sprite), ours (this-on-stack  Setup in this TU) pushes it; frame, constants, slots and Free/Alloc set-up otherwise agree; tried: size/pivot/anchor declaration order (size,pivot,anchor is right), volatile m_extra[0] check on the first half only)
// Rebuilds the two extra sprites (m_extra[0] left of centre, m_extra[1] right of it) of the
// tally when their inverse size word (`invLeft` / `invRight`) is non-zero.
void CFeTallyObj::RebuildPair(int invLeft, int parent, int invRight)
{
    CONV_STACK_ASM(parent);     // esc693: the game reads it from [ebp+8]; the whole-program link passed it in EBX
    if (invLeft) {
        if (*(CFeSpriteDef * MATCH_VOLATILE *)&m_extra[0]) {   // MATCH_VOLATILE: the game reloads m_extra[0] for the Free call; only form found (plain loses 0xB8730)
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
float g_fe_56FD58 = 640.0f;                              // 0x0056fd58 (initialiser 0x2A2340)
// ==== end datadefs ====
