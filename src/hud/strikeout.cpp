// In-race award widget (V079, vtable 0x3AB38C; config/tu_split.csv tu 105, 0x54610-0x57040).
// Only the small members are decompiled so far; the 0x54700 refresh and the rest of the TU are not.
#include <xmmintrin.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/strikeout.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "core/conv.h"
#include "frontend/feicons.h"

// TU-local constants (the 9 TU-local .CRT$XCU initialisers 0x267540+, after the H1-H5 blocks); the names carry the
// last digits of the .bss address 0x54fbXX.
static float kStrike_64 = 0.0625f;
static float kStrike_74 = 3.769911527633667f;
static float kStrike_8c = 0.525f;
static float kStrike_90 = 1.5f;
static float kStrike_4c = 0.25f;
static float kStrike_80 = 0.5f;
static float kStrike_84 = kStrike_80 + 0.25f;
static float kStrike_48 = 0.231f;       // end of the pop-in
static float kStrike_50 = 0.75f;        // end of the slide-in

// FUNCTION: 0x00054610
int CStrikeIcon::IsDone()
{
    if (duration <= time)
        return 1;
    return 0;
}

// FUNCTION: 0x00056550
bool StrikeIconRunning(CStrikeIcon *icon)
{
    if (icon->duration <= icon->time)
        return false;
    return true;
}

// FUNCTION: 0x00054b20 ?Update@CStrikeWidget@@UAEXM@Z
void CStrikeWidget::Update(float dt)
{
    Tick(dt);
    Refresh();
    m_icon.Advance(dt);
}

// FUNCTION: 0x00054c30 ?SetFade@CStrikeWidget@@UAEXM_NHH@Z
void CStrikeWidget::SetFade(float t, bool fadeIn, int a, int b)
{
    if (t == 1.0f && m_icon.tex0)
        m_icon.Free();
}

// FUNCTION: 0x00054bf0 ?FindAward@CStrikeWidget@@QAEPBUSAwardRow@@XZ (NONMATCHING: the game decrements the row counter before the compare and loops on jne; ours compares first and ends on jg; tried: for/do-while, 0- and 1-based table, unsigned counter, pointer temp)
const SAwardRow *CStrikeWidget::FindAward()
{
    CStrikeProgress *p = m_progress;
    if (p->Combo()->m_showAward) {
        unsigned award = p->Combo()->m_award;
        if (award) {
            for (int i = NUM_AWARD_ROWS; i > 0; i--)
                if (g_awardRows[i].award == award)
                    return &g_awardRows[i];
        }
    }
    return 0;
}

// FUNCTION: 0x00054c60 ?Slot2@CStrikeWidget@@UAEX_NHH@Z
void CStrikeWidget::Slot2(bool on, int state, int prevState)
{
    if (m_icon.tex0 && m_icon.duration > m_icon.time)
        m_icon.time = m_icon.duration;
    if (state == 2) {
        m_timer = 0.5f;
        m_award = 0;
    }
}

// FUNCTION: 0x000561a0 ?Free@CStrikeIcon@@QAEXXZ
void CStrikeIcon::Free()
{
    if (tex0) {
        dict->Free(tex0, layerA);
        tex0 = 0;
    }
    if (tex1) {
        dict->Free(tex1, layerA);
        tex1 = 0;
    }
    if (tex2) {
        dict->Free(tex2, layerB);
        tex2 = 0;
    }
    state = 3;
}

// FUNCTION: 0x00056120 ?Advance@CStrikeIcon@@QAEXM@Z
void CStrikeIcon::Advance(float dt)
{
    if (state == 3)
        return;
    time = dt + time;
    switch (state) {
    case 0:
        if (stage[0](this))
            return;
        state = 1;
    case 1:
        if (stage[1](this))
            return;
        state = 2;
    case 2:
        if (stage[2](this))
            return;
        state = 3;
        Free();
    }
}

// The game calls the header inline CScoreCombo::Post (0x199350) out of line from here.
#pragma inline_depth(0)
// FUNCTION: 0x00054b50 ?Tick@CStrikeWidget@@QAEXM@Z
void CStrikeWidget::Tick(float dt)
{
    CStrikeProgress *p = m_progress;
    if (p->car->m_18fa && m_owner->players[m_player].state == 2) {
        m_timer = m_timer - dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            int msg;
            if (p->m_5bf)
                msg = 0x81;
            else
                msg = (p->m_506 ? 1 : 0) + 0x7F;
            if (msg > m_award && !g_race.IsShowingReplay()) {
                m_award = msg;
                ((CScoreCombo *)m_progress->combo)->Post(msg, 0, -1, false);
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00056cf0
bool StrikeIconFadeOut(CStrikeIcon *icon)
{
    CStrikeSprite *spr = (CStrikeSprite *)icon->tex0;
    float t = icon->time - icon->duration;
    if (spr->mode != 3) {
        spr->mode = 3;
        spr->alpha = 1.0f;
        __m128 keep = _mm_load_ps(&spr->colour.x);      // a self-copy of the colour: only an explicit load/store
        _mm_store_ps(&spr->colour.x, keep);             // keeps its place after the stores above
        spr->draw = StrikeSpriteDraw;
    }
    spr->alpha = 1.0f - t;
    CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
    if (back && t > 0.25f) {
        if (t < 0.65f) {
            CVec4 c;
            c = back->colour;
            c.w = (0.65f - t) * 2.5f;
            back->colour = c;
        } else {
            icon->dict->Free(icon->tex2, icon->layerB);
            icon->tex2 = 0;
        }
    }
    if (t >= 1.0f)
        return false;
    return true;
}

// FUNCTION: 0x00054630 ?Init@CStrikeWidget@@QAE_NHHHH@Z (NONMATCHING prologue and call set-up match; the game's store order differs (0x2C/0x38/0x30/0x34 then the icon zeroes, then 0x48, 0x18C, 0x40, 0x44; the view address is computed late); tried: 5 store orders, view local)
bool CStrikeWidget::Init(int player, int anchor, int flags, int arg)
{
    CHudWidget::Init(2, player, 3, 0, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    SetPoolLayers();
    m_player = player;
    m_arg = arg;
    m_progress = (CStrikeProgress *)&g_raceState.racerPool[player].progress;
    m_2c = 0;
    m_award = 0;
    m_30 = -1;
    m_timer = 0.0f;
    m_icon.tex0 = 0;
    m_icon.tex2 = 0;
    m_icon.tex1 = 0;
    m_icon.stage[0] = 0;
    m_icon.stage[1] = 0;
    m_icon.stage[2] = 0;
    m_icon.state = 3;
    m_icon.layerB = m_poolId;
    m_icon.layerA = m_poolId + 1;
    m_icon.dict = (CFeTexDict *)&m_owner->players[CHudWidget::m_player].view;
    return true;
}

// FUNCTION: 0x00054cb0 ?Setup@CStrikePip@@QAEXPBUCVec2@@HH_N@Z (NONMATCHING locals/frame/prologue match; the game stores count (0x28) before the count>0 test and keeps the callback in ECX (we use EDX); tried: temp vs named half, copied half, 3 store orders)
void CStrikePip::Setup(const CVec2 *origin, int n, int a, bool b)
{
    CVec2 box(72.0f, 72.0f);
    m_20 = a;
    m_24 = 0.0f;
    count = n;
    flag = b;
    HudDrawFn fn = StrikePipDrawFar;
    if (n > 0)
        fn = StrikePipDrawNear;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 half(36.0f, 36.0f);
    CVec2 h2 = half;
    pos = *origin - h2;
    size = box;
    colour = white;
    draw = fn;
}

// FUNCTION: 0x00056200 ?CreateScoreObject@CStrikeIcon@@QAEXH@Z (NONMATCHING digit loop, this-on-stack and call set-up match; the game loads tex0 early but derefs ->parent late (after the anchor copy), we hoist the whole parent load; the XMM4 zero register is reproduced since esc11 (the SetupFontText stand-in now clobbers XMM0-3 like 0x1C1B20, R8); tried: parent as int/sprite local, before/after the anchor)
void CStrikeIcon::CreateScoreObject(int score)
{
    CONV_STACK_THIS();
    wchar_t *out = text;
    int      div = 10;
    if (score >= div) {
        do
            div = div * 10;
        while (div <= score);
    }
    do {
        div = div / 10;
        int digit = score / div;
        *out++ = (wchar_t)(L'0' + digit);
        score -= digit * div;
    } while (div > 1);
    *out = 0;
    int parent = (int)((CHudSprite *)tex0)->parent;
    CVec2 anchor = base;
    anchor.x = width * 0.5f + anchor.x + 12.0f;
    CHudSprite *spr = (CHudSprite *)dict->Alloc(layerA, parent);
    tex1 = spr;
    CVec2 pivot(0.0f, 0.5f);
    // 0x1C1B20: the 2D library's SetupFontText (the same sprite type as CHudSprite).
    ((CFeSpriteDef *)spr)->SetupFontText(g_font, &anchor, &pivot, &g_hudTextColour, (const unsigned short *)text,
                                         (PFN_FeSpriteDraw)StrikeScoreDraw, 32.0f);
    CStrikeText *t = (CStrikeText *)spr;
    t->timer = 0.0f;
    t->scale = 1.0f;
}

CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/C_vt_003AB368.cpp)

// FUNCTION: 0x00056300 ?StrikeIconSpinIn@@YA_NPAUCStrikeIcon@@@Z (NONMATCHING all instructions match except the EAX/ECX/EDX rotation of the CVec2 temporaries (game: half copy via ECX/EDX, pos via EAX/ECX, tex0 store via EAX; ours one step rotated) and the order of the 0.5f / t reloads after SinCosVec2; tried: float locals vs CVec2 half local vs one-expression, CVec4 d vs in-place sc, ge/lt return form; untried: a top-of-function `CVec2 half;` assigned later, which fixed the temp-copy slots in 0x568A0)
// First stage of the icon: the back plate drops in while the icon spirals in (sin/cos of two
// angles), and the score text fades in from half a second on. Runs until 1.5 s.
bool StrikeIconSpinIn(CStrikeIcon *icon)
{
    float t = icon->time;
    CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
    float rise = 0.0f;
    if (t < 0.25f)
        rise = kStrike_74 * 4.0f * (0.25f - t);
    front->alpha = rise;
    float fade = 1.0f;
    if (t < 0.2f)
        fade = t * 5.0f;
    CVec4 c;
    front = (CStrikeSprite *)icon->tex0;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
    if (back) {
        float scale = 1.0f;
        if (t < 1.5f)
            scale = t * 0.6666667f;
        back->m_24 = scale;
    }
    CVec2 pos = icon->base - *(CVec2 *)&icon->width * 0.5f;       // width, height
    if (t < 0.7f) {
        CVec4 sc;
        sc = SinCosVec2(t * 53.4071f, t * 59.6903f);
        float k = (0.7f - t) * 14.285714f;
        sc = sc * k;
        pos.x += sc.x;
        pos.y += sc.z;
    }
    ((CStrikeSprite *)icon->tex0)->pos = pos;
    if (icon->score && t > 0.5f) {
        if (!icon->tex1)
            icon->CreateScoreObject(icon->score);
        float f = 1.0f;
        if (t < 0.75f)
            f = (t - 0.5f) * 4.0f;
        CStrikeSprite *text = (CStrikeSprite *)icon->tex1;
        c = text->colour;
        c.w = f;
        text->colour = c;
    }
    if (icon->time >= kStrike_90)
        return false;
    return true;
}

// FUNCTION: 0x000568a0
// Burst-out stage: from half a second after the icon's duration the plate and back plate grow a
// quarter while fading out; the score text pops and is freed at half a second.
bool StrikeIconBurstOut(CStrikeIcon *icon)
{
    CVec4 c;
    CVec2 size;
    float d = icon->time - icon->duration;
    if (d > kStrike_80) {
        float u = (d - kStrike_80) * 4.0f;
        float u2 = u * u;
        float scale = u2 * 0.25f + 1.0f;
        float fade = 1.0f - u2;
        size = *(CVec2 *)&icon->width * scale;
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->base - half;
        ((CStrikeSprite *)icon->tex0)->pos = pos;
        ((CStrikeSprite *)icon->tex0)->size = size;
        CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
        c = front->colour;
        c.w = fade;
        front->colour = c;
        if (icon->tex2) {
            size = icon->extent * scale;
            CVec2 half2 = size * 0.5f;
            CVec2 pos2 = icon->center - half2;
            ((CStrikeSprite *)icon->tex2)->pos = pos2;
            ((CStrikeSprite *)icon->tex2)->size = size;
            CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
            c = back->colour;
            c.w = fade;
            back->colour = c;
        }
    }
    if (icon->tex1) {
        float a, b;
        if (d > 0.25f) {
            a = 0.0f;
            b = 1.0f;
        } else {
            float q = d * 4.0f;
            a = 1.0f - q;
            b = q * 2.0f + 1.0f;
        }
        CStrikeText *text = (CStrikeText *)icon->tex1;
        text->scale = b;
        text->timer = a;
        if (d > kStrike_4c) {
            float end = kStrike_4c + 0.25f;
            if (end > d) {
                CStrikeSprite *spr = (CStrikeSprite *)icon->tex1;
                c = spr->colour;
                c.w = (end - d) * 4.0f;
                spr->colour = c;
            } else {
                icon->dict->Free(icon->tex1, icon->layerA);
                icon->tex1 = 0;
            }
        }
    }
    if (d >= kStrike_84)
        return false;
    return true;
}

// FUNCTION: 0x00056b30
bool StrikeIconSlideIn(CStrikeIcon *icon)
{
    CVec4 c;
    float t = icon->time;
    if (icon->tex2) {
        CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
        back->m_24 = 1.0f;
        float alpha = 1.0f;
        float scale = 1.0f;
        if (t < 0.33f) {
            alpha = t * 3.0303030f;
            if (t < kStrike_48)
                scale = (1.5f / kStrike_48) * t;
            else {
                float slope = -0.5f / (0.33f - kStrike_48);
                scale = slope * (t - kStrike_48) + 1.5f;
            }
        }
        back = (CStrikeSprite *)icon->tex2;
        c = back->colour;
        c.w = alpha;
        back->colour = c;
        CVec2 size = icon->extent * scale;
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->center - half;
        ((CStrikeSprite *)icon->tex2)->pos = pos;
        ((CStrikeSprite *)icon->tex2)->size = size;
    }
    float fade = 1.0f;
    if (t < 0.05f)
        fade = t * 20.0f;
    CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    float grow = 1.0f;
    if (t < 0.75f)
        grow = t * 1.3333334f;
    ((CStrikeSprite *)icon->tex0)->alpha = grow;
    if (t >= kStrike_50)
        return false;
    return true;
}
