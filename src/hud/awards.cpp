// Award counter widget and the empty widget's set-up (provisional; config/tu_split.csv tu 109,
// 0x59D20-0x5A3F0, .CRT$XCU seg 103).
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
#include "hud/awardswidget.h"

#include <float.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"               // WStrCopy 0x1B2DF0 (plain copy, R6e)
#include "core/conv.h"
#include "core/rdataconst.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 116 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krTakedownCountGap       = 8.0f;
const float krTakedownNextRowGap     = 20.0f;
const float krTakedownNextInset      = 10.0f;
const float krTakedownBarWidth       = 188.0f;
const float krTakedownNarrowBarWidth = 64.0f;
extern const float g_k38994C = 2.2369363f;               // 0x0038994C m/s to mph (q35x: from score/score.cpp; the constant's one copy lies in front of this file's table)
extern const int g_awardNames[3] = { 0x883, 0x884, 0x885 };

const float krTakedownCountHeight = krHudIconHeight;                    // 0x0054FD08 56
const CVec4F kBronzeColour(0.85f, 0.52f, 0.27f, 1.0f);                  // 0x003FF7D0
const CVec4F kSilverColour(0.6f, 0.6f, 0.6f, 1.0f);                     // 0x003FF7E0
const CVec4F kGoldColour(1.0f, 0.8f, 0.14f, 1.0f);                      // 0x003FF7F0
const CVec4F kMedalTints[3] = { kBronzeColour, kSilverColour, kGoldColour }; // 0x0054FD10 0.85 0.52 0.27 1 0.6 0.6 0.6 1 1 0.8 0.14 1

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants116(float r) { return r * krTakedownNextRowGap + r * krTakedownNextInset + r * krHudShade; }


// FUNCTION: 0x00059d20  (k1p 18 -> MATCH: `pool + 1` in a local of its own, set next to `pool` (0x4F020); in the link too once g_hudWideBar escapes, config/data_cppescape.csv, else 8. Older: esc616 87 -> 49: bar u/v through `float *uv = &bar->u` (hud_007's esc107 form);
// left: player EDI/view EBX swapped (17 regalloc rows), the label pivot/pos stores (the game stores pivot.y before the
// pushes and pos.y last; esc590's split member order gives other rows, 49). Older: player/pool web EDI vs view EBX swapped, ours EBX/EDI; bar u store scheduled late and v store after size; tried: Place helper for the bar, u before size, u/v after Place, pool/view order swap, m_progress first, bar pivot local, v before u, view decl after m_progress (98), icons-first (110); suspect: the game computes m_progress (imul edi,player*0x27e0) before the view lea (ebx), but moving the view decl after m_progress scores worse; the old score-56 build used separate g_hudBarColour/g_hudWhite globals, retired (esc130), so it no longer reproduces; compare look-alike hud_010 0x53ED0; best score 73 with the old shared SetText stand-in (this=EBX, ret 0x1c: unfaithful); esc457: score 115 with esc425's faithful SetText (this + 7 on the stack, ret 0x20), the same source; the frame is then 0x28 where the game has 0x18 (16 bytes more locals), the lead to follow; esc507 115 -> 87: the bar's locals and SetText's pivot/pos each in a `{ }` block share the game's slots (frame 0x18); left: player EDI/view EBX swapped, bar u/v stores scheduled after pos/size, view-after-m_progress 112;
// f38j (score 18 = 17 regalloc rows, the swap only): every position of the view and pool declarations among the five
// member stores (41 orders) 24-55, none below 18 (view after two stores gives player EDI but then view reuses EDI and
// pool takes EBX unspilled, 43); a `CB3HUD *hud` local with hud->view.AllocSprite 56-64; the progress pointer or a
// CRacer * as a named local, at the top or after pool: 18, same code)
bool CB3HUDTakedowns::Init(int player, int anchor, int flags, bool alt)
{
    CB3HUDComponent::Init(2, player, 5, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    int frontPool = pool + 1;           // named next to pool, not written at each use (18 -> MATCH)
    m_pulse = 0.0f;
    m_progress = (CAwardProgress *)&g_raceState.racerPool[player].progress;
    m_icons = false;
    m_alt = alt;
    m_shownThresholds = 0;
    m_label = view->AllocSprite(pool, m_root);
    m_count = view->AllocSprite(pool, m_root);
    if (m_icons) {
        m_next = view->AllocSprite(frontPool, m_root);
        m_nextCount = view->AllocSprite(frontPool, m_root);
    } else {
        m_next = 0;
        m_nextCount = 0;
    }
    m_bar = view->AllocSprite(pool, m_root);

    float width;
    int text;
    if (g_graphicsManager.m_hudWideBar) {
        width = krTakedownNarrowBarWidth;
        text = 0x7E6;
    } else {
        width = krTakedownBarWidth;
        text = 0x7E5;
    }
    {
        CHudSprite *bar = m_bar;
        CVec2 size(width, krHudPanelGap);
        float texScale = 19.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
        float *uv = &bar->u;
        uv[0] = 0.0f;
        uv[1] = texScale / size.x * size.y;
        bar->pos = CVec2(-30.0f, 14.0f) - size * CVec2(0.0f, 0.5f);
        bar->size = size;
        bar->colour = g_hudManager.barColour;
        bar->draw = DrawSplitBar;
    }
    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, krHudTextTop - 22.0f);
        m_label->SetText(&pos, &pivot, &g_hudManager.white, &g_hudManager.white, krOverscanMarginY, 1.0f, g_textBank->strings[text], 9, FLT_MAX);
    }
    Refresh();
    return true;
}

// FUNCTION: 0x00059f80
// (formerly not matching: formerly not matching: only through the tail jumps into Refresh)
void CB3HUDTakedowns::Update(float dt)
{
    int awards = m_alt ? m_progress->awards : m_progress->awards;
    CAwardProgress *progress = m_progress;
    if (m_icons && m_shownLevel != progress->level) {
        if (progress->time > 0.0f)
            m_pulse = g_k3A69C4;
        Refresh();
        return;
    }
    if (m_pulse > 0.0f) {
        m_pulse -= dt;
        Refresh();
        return;
    }
    if (m_shownAwards != awards || m_shownThresholds != progress->thresholds)
        Refresh();
}

// FUNCTION: 0x0005a010  (l1s 12 -> MATCH: the height computed before the literal's copy; the older notes tried that with the harness
// still at fault. h16d: 14, the same rows in the link (was 40 / 205). The harness's Utf8ToUnicode ended in asm
// clobbers, which hid its reads and writes from this caller; with the real body the old text scored 212 and VC read the
// threshold after the call. The end of the copy in a local before FormatInt gives 46, `at` initialised before the height 39;
// g_graphicsManager.m_font, g_textBank and g_hudFontTextDraw escaping in the harness, as in the link, 14. Left: a scheduling tie, the first
// height product and at[8]'s store one place early (~60 forms, a statement sweep). Older notes, wrong harness: h5h 64 -> 40:m_next re-read into a local for nx (the game's EAX; m_nextCount then gets EBX and
// is copied to ESI for the call), the first scale stored through a pointer, height before the literal's copy. Left, all
// scheduling: the colour copy one push early in the SetText set-up, the last two float steps of height, the bank's strings load,
// g_hudFontTextDraw before the textScale.y store. No gain (60 forms): text + scale helpers, param locals, name / threshold
// locals, colour through a pointer / const / second copy. Older: the copy is the plain WStrCopy 0x1B2DF0 (esc41); esc425 221 -> 92: the height constants are .rdata objects g_k3A7F34/g_k3A7950 (game keeps 10.0 in XMM1 and multiplies twice; harness/hud/awards.consts.nogl.cpp), each SetupFontText call gets its own zero/pos CVec2 pair in a block (the game re-stores the zero and rebuilds pos with y kept in XMM5), the label's pos.x/size.x read into float locals first, the second x computed before `spr = m_nextCount`, and SetText's stand-in given the game's convention (this + 7 on the stack, awards.standins.cpp); left: stack-slot packing of the first block (game: Lerp temp at +0x30, ours +0x50; pos/pivot declared before colour: 195, worse); esc536 (92): game Lerp temp 0x30 reused for pos, colour 0x40, pivot 0x28; colour assigned / at the top (92) / before lx (186), pos+pivot in a nested block (112), a cnt local (92) or no local (153) for m_nextCount; f10b (64 now): the game keeps m_nextCount in EBX (over `this`) and copies it to ESI for the call, with m_next in EAX for nx; ours has it in ESI and m_next in EBX; a separate `count` local used after the second SetupFontText is copy-propagated away (64, no change))

void CB3HUDTakedowns::Refresh()
{
    CONV_STACK_THIS();
    int awards = m_alt ? m_progress->awards : m_progress->awards;
    m_shownAwards = awards;
    FormatInt(m_countText, awards);
    m_shownThresholds = m_progress->thresholds;
    float lx = m_label->pos.x;
    float lw = m_label->size.x;
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
        CVec2 pivot(0.0f, g_graphicsManager.m_font->baseline);
        CVec2 pos(lw + lx + krTakedownCountGap, krHudPanelHeight);
        m_count->SetText(&pos, &pivot, &g_hudManager.colourLo, &colour, krTakedownCountHeight, krHudScaleA, m_countText, 1, FLT_MAX);
    }
    if (!m_icons)
        return;

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 1;
    int level = m_progress->level;
    int next;
    if (level == 4)
        next = 0;
    else if (level == 2)
        next = 4;
    else
        next = level + 1;
    m_shownLevel = level;
    if (next == 4 || !m_shownThresholds) {
        ((CHudPoolRec *)view->pools)[pool].flags |= 1;
        return;
    }

    const wchar_t *name = g_textBank->strings[g_awardNames[next]];
    int threshold = m_progress->thresholds[next];
    float height = m_pulse * g_k3A7F34;                 // two statements: in one, VC folds 10 * 10 (q19x)
    height = height * g_k3A7F34 + g_k3A7950;
    char at[13] = " AWARDED AT ";
    wchar_t wideAt[16];
    Utf8ToUnicode(at, wideAt, 15);
    wchar_t *end = (wchar_t *)WStrCopy((UTF16 *)m_nextText, (const UTF16 *)wideAt);
    FormatInt(end, threshold);

    float y = m_label->size.y + m_label->pos.y + 2.0f;
    CHudSprite *spr = m_next;
    // 0x1C1B20: the 2D library's SetupFontText (CHudSprite is the same sprite as CFeSpriteDef).
    {
        CVec2 zero(0.0f, 0.0f);
        CVec2 pos(0.0f, y);
        ((CFeSpriteDef *)spr)->SetupFontText(height, (CFont *)g_graphicsManager.m_font, &pos, &zero, &g_hudManager.textColour, (const unsigned short *)name, (PFN_FeSpriteDraw)g_hudFontTextDraw);
    }
    CVec2 *textScale = &spr->textScale;
    *textScale = CVec2(2.0f / spr->size.x, 2.0f / spr->size.y);
    CHudSprite *label = m_next;
    float nx = (float)(int)(label->size.x + label->pos.x);
    spr = m_nextCount;
    {
        CVec2 zero(0.0f, 0.0f);
        CVec2 pos(nx, y);
        ((CFeSpriteDef *)spr)->SetupFontText(height, (CFont *)g_graphicsManager.m_font, &pos, &zero, &g_hudManager.textColour, (const unsigned short *)m_nextText, (PFN_FeSpriteDraw)g_hudFontTextDraw);
    }
    spr->textScale = CVec2(2.0f / spr->size.x, 2.0f / spr->size.y);
    ((CHudPoolRec *)view->pools)[pool].flags &= ~1;
}
