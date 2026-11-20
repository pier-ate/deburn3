// HUD view anchors, state changes, widget registration and the race position widget
// (provisional; config/tu_split.csv tu 103, 0x53BE0-0x54610, .CRT$XCU seg 97).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/positionwidget.h"
#include "audio/sfxplayer.h"

#include <float.h>
#include "core/conv.h"

// FUNCTION: 0x00053be0
CVec2 CB3HUD::GetAlignPos(int anchor)
{
    if (anchor == 8)
        return CVec2(0.0f, 0.0f);
    CVec2 size = rectMax - rectMin;
    CVec2 offset = g_hudAnchors[anchor] * size;
    return rectMin + offset;
}

// FUNCTION: 0x00053c90
CVec2 CB3HUD::PivotPos(const CVec2 &pivot)
{
    CVec2 size = rectMax - rectMin;
    CVec2 offset = pivot * size;
    return rectMin + offset;
}

// FUNCTION: 0x00053d20
void CB3HUD::SetState(int newState)
{
    if (state == newState)
        return;
    if (fade > 0.0f) {
        pending = newState;
        return;
    }
    if (newState != 4) {
        CRacer *racer = &g_raceState.racerPool[player];
        if (racer && g_raceState.racerPool[player].progress.state == 3)
            return;
    }
    prevState = state;
    state = newState;
    pending = 6;
    if (newState != 2 && prevState != 2)
        fade = 0.4f;
    else
        fade = 0.0f;
    int mask = g_hudStateMasks[newState];
    for (CB3HUDComponent *w = widgets; w; w = w->m_next) {
        bool on = (w->m_flags & mask) != 0;
        w->Slot2(on, state, prevState);
        w->UpdateTransition(0.0f, on, state, prevState);
    }
}

// FUNCTION: 0x00053de0
void CB3HUDComponent::Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nTexts)
{
    CB3HUD *p = &owner->players[player];
    m_poolId = (short)p->nPools;
    p->nPools += nPools;
    p->nSprites += nSprites;
    p->nTexts += nTexts;
    m_next = p->widgets;
    p->widgets = this;
    g_hudMaxTexts = MaxInt(p->nTexts, g_hudMaxTexts);
    g_hudMaxSprites = MaxInt(p->nSprites, g_hudMaxSprites);
    g_hudMaxPools = MaxInt(p->nPools, g_hudMaxPools);
}

// FUNCTION: 0x00053ed0
// f11b 70 -> MATCH: `totalPivot.x = 0` and the `number` sprite read are written in EACH arm of the m_compact test.
// With one `totalPivot.x = 0.0f;` before the `if`, totalPivot was live in the block that holds the bar code, so
// the bar's operator temporaries could not share its slot and took a slot of their own (frame 0x58 for 0x48, 58
// stack-slot rows). VC merges the two stores back in front of the branch after the frame is packed, so the code is
// the same and only the slots move (70 -> 7); `number` loaded per arm frees AL for the m_compact byte (7 -> 0).
// History (esc668 71 -> 70: the label's pivot/pos in a block closed after SetText and a
// second `CVec2 pos` beside totalPivot: the two pairs now cross as in the game (game: label pivot 0x20 / pos 0x28,
// total pos 0x20 / pivot 0x28), but every slot is still 0x10 (CVec2s) or 0xc (dwords) higher: the game keeps
// `size` in an 8-byte slot of its own at 0x10 (shared later with the `*lp = CVec2(..)` temporary and Lerp's pb)
// next to pool/view at 8/0xc, ours puts size.x in view's dword (0x18), size.y at 0x1c and the lp temporary in a
// further slot (0x20). No change (70): the bar section in a block from width / bar / size on, size alone in a
// block, a named CVec2 for the lp value; pos declared before or after totalPivot (same code); pos before pivot
// in the label block 78; only pivot in the block 79. Before: esc616 98 -> 71: bar u/v through `float *uv = &bar->u` (hud_007's esc107 form,
// 76) and the label's pos through a named CVec2 pointer (71); left: the 0x10-larger frame (58 stack-slot rows); no
// effect: totalPivot as a reference to pivot (the game's slots suggest one variable), the HUD Place inline for the bar.
// Older: esc228declaration orders (player, flashLead, useSlot, compact, anchor, flags) and 3 others all 206: this stays on the stack (game this=EBX); esc422: the cause was the driver (R7d): HarnessEntry's CVec2 PivotPos result aligned its frame; with that call in a noinline helper this=EBX as in the game (206 -> 185), and pos written per member in both compact arms (no CVec2 temporary) 185 -> 106; left: the frame is 0x10 larger (pool/view spilled to [esp+0x10]/[esp+0x18], game [esp+8]/[esp+0xc], every slot above shifted 0x10), g_textBank loaded before the text stores, bar->u/v stored after pos/size (game between); best score 106. esc506: the driver escapes g_textBank (the game loads it after the m_totalText stores) 106 -> 98; escaping g_hudGridRight/Left too 131; left: the frame (0x58 vs 0x48: ours bins view/pool/Lerp's pb,t,pa into 8-byte slots shared with CVec2 temporaries, the game packs them as consecutive dwords at 8/c/0x10) and the bar u/v store order; tried esc506: no width local (117), texScale inlined (131), no pool local (169), pivot/pos declared first (198), pool before view (122), view/pool assigned after declaration (98))
bool CB3HUDPos::Init(int player, int anchor, int flags, bool flashLead, bool useSlot,
                           bool compact)
{
    CB3HUDComponent::Init(1, player, 4, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    m_pulse = 0.0f;
    m_flashLead = flashLead;
    m_leadFlash = 0.0f;
    m_useSlot = useSlot;
    m_compact = compact;
    for (int i = NUM_SPRITES - 1; i >= 0; i--) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    m_totalText[0] = '/';
    m_totalText[2] = 0;
    m_posText[1] = 0;

    {
        // esc668 (esc667 rule 1): the label's pivot/pos live in their own block; the game reuses their slots
        // for the later operator temporaries and for the total's pos/pivot (crossed: pivot's slot = pos).
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, kHudTop - 22.0f);
        // esc347: CFeSprite::SetText called directly, not through CHudSprite's forceinline view (esc230's view
        // cost 206 -> 276 here; one direct call of the two is enough)
        ((CFeSprite *)m_sprites[LABEL])->SetText(&pos, &g_hudManager.white, &g_hudManager.white, kSafeMarginY,
                                                 1.0f, 9, FLT_MAX, &pivot,
                                                 (const unsigned short *)g_textBank->strings[TEXT_POSITION]);
    }

    float width;
    if (m_compact)
        width = 148.0f;
    else
        width = 125.0f;
    CHudSprite *bar = m_sprites[BAR];
    CVec2 size(width, 27.0f);
    float texScale = 19.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    float *uv = &bar->u;
    uv[0] = 0.0f;
    uv[1] = texScale / size.x * size.y;
    bar->pos = CVec2(-30.0f, 14.0f) - size * CVec2(0.0f, 0.5f);
    bar->size = size;
    bar->colour = g_hudManager.barColour;
    bar->draw = DrawSplitBar;
    Refresh();

    CVec2 totalPivot;
    CVec2 pos;
    // esc422: pos written per member (the game stores both halves straight into pos, no temporary)
    if (m_compact) {
        CHudSprite *number = m_sprites[POSITION];
        totalPivot.x = 0.0f;
        totalPivot.y = 0.0f;
        pos.x = number->size.x + number->pos.x + 1.0f;
        pos.y = m_sprites[LABEL]->pos.y;
    } else {
        CHudSprite *number = m_sprites[POSITION];
        totalPivot.x = 0.0f;
        totalPivot.y = g_hudFont->baseline;
        pos.x = number->size.x + number->pos.x + 1.0f;
        pos.y = number->size.y * totalPivot.y + number->pos.y;
        CVec2 *lp = &m_sprites[LABEL]->pos;
        *lp = CVec2(pos.x, m_sprites[LABEL]->pos.y);
    }
    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
    m_sprites[TOTAL]->SetText(&pos, &colour, &g_hudManager.colourHi, kHudTextHeight, 1.5f, 1, FLT_MAX,
                              &totalPivot, m_totalText);
    return true;
}

// FUNCTION: 0x00054240
// esc252 (ddc's form): countChanged as a flag set by an if, the two position tests and the flag each
// `goto changed`, the pulse decay then `goto done` (was 88 with the bool-expression / else-if form).
void CB3HUDPos::Update(float dt)
{
    bool countChanged = false;
    if (m_shownCount != g_raceState.numHumanRacers)
        countChanged = true;
    if (m_useSlot) {
        if (m_shownPos != *(int *)((char *)m_progress + 4))
            goto changed;
    } else {
        if (m_shownPos != m_progress->rank)
            goto changed;
    }
    if (countChanged)
        goto changed;
    if (m_pulse > 0.0f) {
        m_pulse -= dt;
        if (m_pulse < 0.0f)
            m_pulse = 0.0f;
    }
    goto done;
changed:
    if (m_progress->time > 0.0f)
        m_pulse = 0.1f;
done:
    Refresh();
}

// esc683: the lead-flash tick through an inline candidate. Refresh is an aligned frame; its direct call took
// FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void LeadFlashTick()
{
    g_sfx.PlayTimerTick(0.9f);
}

// FUNCTION: 0x000542d0
// (esc616 23 -> MATCH: the closing pos/size stores through named CVec2 pointers `ps`/`sz` (17, 9), and m_progress read
// in both m_useSlot arms with the `progress` local after the test (the game tests the bool, then loads m_progress).
// Older: esc428 231 -> 23:the lead-flash test is `if (lf <= 0) t = 1; else {..}` (the game's fall-through arm is t = 1), pos/pivot are written half by half in the game's store order (no CVec2 temporaries), m_posText before m_totalText, and the closing pos/size update reads m_sprites[POSITION] at every use (the game reloads it after the pos store). Left: the colour2 dword-copy store order and the pos store scheduled late; a `bool useSlot` local changed nothing. Permuter candidate.)
void CB3HUDPos::Refresh()
{
    CONV_STACK_THIS();
    float scale = m_pulse * 2.5f;
    CVec4 colour;
    colour = g_hudManager.colourLo;
    CVec4 colour2 = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    if (m_useSlot)
        m_shownPos = *(int *)((char *)m_progress + 4);
    else
        m_shownPos = m_progress->rank;
    CRaceProgress *progress = m_progress;
    m_shownCount = g_raceState.numHumanRacers;
    if (m_flashLead && progress->rank == g_raceState.numHumanRacers) {
        float f = 0.0f;
        float t;
        if (m_leadFlash <= 0.0f) {
            t = 1.0f;
        } else {
            if (m_leadFlash <= 0.5f) {
                f = m_leadFlash * 2.0f;
                if (f > 0.95f)
                    LeadFlashTick();
            }
            t = m_leadFlash - g_frameTime;
        }
        m_leadFlash = t;
        scale = f * f * 0.25f;
        colour = LerpCall(colour, g_hudManager.colourHi, f);
        colour2 = LerpCall(colour2, g_hudManager.colourMid, f);
    }
    m_posText[0] = (wchar_t)(m_shownPos + '0');
    m_totalText[1] = (wchar_t)(m_shownCount + '0');

    CVec2 pos, pivot;
    float height;
    if (m_compact) {
        CHudSprite *label = m_sprites[LABEL];
        pos.x = label->size.x + label->pos.x + 4.0f;
        pos.y = label->pos.y;
        pivot.x = 0.0f;
        pivot.y = 0.06f;
        height = 40.0f;
    } else {
        pos.x = 0.0f;
        pos.y = 47.0f;
        pivot.x = 0.0f;
        pivot.y = g_hudFont->baseline;
        height = 56.0f;
    }
    m_sprites[POSITION]->SetText(&pos, &colour, &colour2, height, 1.5f, 0x41, FLT_MAX, &pivot,
                                 m_posText);

    CVec2 *ps = &m_sprites[POSITION]->pos;
    *ps = m_sprites[POSITION]->pos -m_sprites[POSITION]->size * scale * 0.5f;
    CVec2 *sz = &m_sprites[POSITION]->size;
    *sz = m_sprites[POSITION]->size * (scale + 1.0f);
}
