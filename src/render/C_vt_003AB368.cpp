// C_vt_003AB368 (config/tu_split.csv tu 90, 0x48680-0x4DA90, .CRT$XCU segment 84).
// A HUD widget (include/render/boostwidget.h) and the 2D library's sprite-pool helpers it uses.
// The range is probably several files (the HUD bar draw callbacks and the tuning tables of segment
// 84; docs/research/file-split.md). CRandom::Float (0x48760) reads this TU's own copy of H1's 1/2^32
// (0x54F46C, XCU segment 84), so it was compiled here (consolidation4 moved it from core/random.cpp).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/boostwidget.h"
#include "core/random.h"
#include "core/conv.h"

// FUNCTION: 0x00048680
// sin and cos of an angle in x and y (z and w are left unset). Called from 0x4CCCC and the HUD
// (0x5AD53).
CVec4 SinCosVec(float angle)
{
    CVec4 r;
    r.x = Sin(angle);
    r.y = Cos(angle);
    return r;
}

// FUNCTION: 0x000486e0
// sin/cos of two angles: (sin a, cos a, sin b, cos b). Callers 0x5644E, 0x10302F, 0x189D06.
CVec4 SinCosVec2(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}

// FUNCTION: 0x00048760
// CRandom (include/core/random.h): next value in [0,1). this in EAX, result on x87; 37 call sites
// across the game.
float CRandom::Float()
{
    return (float)Int() * kRandScale;
}

// FUNCTION: 0x00048800  (NONMATCHING: the store of pos.x is scheduled one instruction later; pivot*size via the CVec2 component product)
// The flame strip: `pivot` (0..1) of the strip's size is placed at `pos`.
void CBoostSprite::InitFlame(const CVec2 &at, const CVec2 &pivot, const CVec4 &tint, CBoostFlames *flames)
{
    pos = at - pivot * g_boostFlameSize;
    size = g_boostFlameSize;
    colour = tint;
    draw = DrawBoostFlames;
    *(CBoostFlames **)&u = flames;
}

// The intrusive list links in front of each pooled sprite (CHudView::AllocSprite returns node+8).
struct CSpriteLink
{
    CSpriteLink *next;
    CSpriteLink *prev;
};

// The part of a pool record (CHudPoolRec) the lists use.
struct CSpritePoolList
{
    int          _pad0;
    CSpriteLink *head;                  // record +0x08
};

// FUNCTION: 0x000487a0
// Unlinks a sprite from one pool's list and pushes it onto the front of another's.
void CHudView::MoveSprite(CHudSprite *spr, int fromPool, int toPool)
{
    CSpriteLink *link = (CSpriteLink *)((char *)spr - 8);
    CSpritePoolList *from = (CSpritePoolList *)&pools[fromPool].pad04[0];
    CSpritePoolList *to = (CSpritePoolList *)&pools[toPool].pad04[0];
    if (link->next != NULL)
        link->next->prev = link->prev;
    if (link->prev != NULL)
        link->prev->next = link->next;
    else
        from->head = link->next;
    CSpriteLink *head = to->head;
    if (head == NULL) {
        link->next = NULL;
        link->prev = NULL;
        to->head = link;
    } else {
        link->next = head;
        head->prev = link;
        link->prev = NULL;
        to->head = link;
    }
}

// Globals 0x4D130 reads (placeholder names; .data floats of the tuning block at 0x54F3xx).
extern float g_boostMsgX;               // 0x0054F3D0 glow x
extern float g_boostMsgSlide;           // 0x0054F400 slide speed of the third message
extern float g_boostMsgRise;            // 0x0054F428 slide speed of the others
extern float g_boostMsgDrop;            // 0x0054F49C y offset of a new message
extern float g_boostMsgRange;           // 0x003F73D0 (5.0)

// FUNCTION: 0x0004d130 ?UpdateBoostMessage@CBoostBarWidget@@QAE_NHPBUSBoostMsgSrc@@MM@Z (NONMATCHING the game has an EBP frame (frame pad for InitGlow's realign) with idx in EAX, had in BL and the glow args in EAX/EDX/ECX+ESI; with named CVec2 at/pivot locals the frame and body match closely (idx EAX, had BL, all branches) but InitGlow loses its third scratch register (R11) and no longer matches; with float[2] arrays (used) InitGlow keeps its convention but our frame is ESP-based with idx in EBP; tried: copy-local forms of had/idx, declaration orders, StartMsgGlow inline helper, float arrays)
// Advances one pop-up message: `level` is the highest level of its source record still showing
// (levels never go down), its glow decays towards 1 and it slides/fades with the source; the glow
// sprite is allocated and linked into the live list the first time. Returns true when the sprite
// was just created. this in EDI, idx in EAX, src in EDX, `now` on the stack, dt in XMM3.
bool CBoostBarWidget::UpdateBoostMessage(int idx, const SBoostMsgSrc *src, float now, float dt)
{
    bool active = false;
    bool created = false;
    signed char level = -1;
    SBoostMsg *m = &m_msgs[idx];
    CBoostSprite *old = m->spr;
    bool had = old != 0;
    if (src->kind) {
        if (src->t0 >= now) {
            level = src->levelA;
            active = true;
            if (m->level > level)
                m->level = -1;
            goto update;
        }
    } else if (src->t1 >= now) {
        level = src->levelB;
    }
    if (!had)
        return false;
update:
    if (level > -1 && level > m->level) {
        m->level = level;
        m->m_1C = 2.0f;
        m->m_20 = 0.0f;
    }
    m->m_1C = m->m_1C - dt * 5.0f;
    if (m->m_1C < 1.0f)
        m->m_1C = 1.0f;
    if (level == src->count - 1) {
        m->m_24 = 0.0f;
    } else if (active) {
        if (idx == 2) {
            m->m_20 = (1.0f - (m_ref->v - src->y) / g_boostMsgRange) * g_boostMsgSlide * dt + m->m_20;
            m->m_24 = 1.0f;
        } else {
            m->m_20 = g_boostMsgRise * dt + m->m_20;
            m->m_24 = 1.0f;
        }
    } else {
        m->m_24 = m->m_24 - dt * 5.0f;
    }
    if (!m->spr) {
        CHudView *view = &m_owner->players[m_player].view;
        m->spr = (CBoostSprite *)view->AllocSprite(m_poolId, m_root);
        m->y = m_baseY - g_boostMsgDrop;
        m->next = m_msgList;
        m_msgList = m;
        float at[2] = { g_boostMsgX, m->y };
        float pivot[2] = { 0.0f, 0.0f };
        m->spr->InitGlow(*(const CVec2 *)at, *(const CVec2 *)pivot, (CBoostFlames *)m);
        created = true;
    }
    if (active)
        m->m_08 = 0.85f;
    m->m_0C = m->m_08;
    return created;
}

// FUNCTION: 0x0004d800  (NONMATCHING: the game has an `and esp,-8` frame here with no visible local)
void CBoostBarWidget::Update(float dt)
{
    Animate(dt);
    if (m_glow)
        UpdateGlow(dt);
}

// FUNCTION: 0x0004d830
void CBoostBarWidget::SetFade(float t, bool fadeIn, int a, int b)
{
    m_full = fadeIn && t == 1.0f;
    if (a == 3) {
        if (t == 1.0f)
            AttachToPartner();
    } else if (m_full || !fadeIn) {
        AttachToSelf();
    }
    CHudWidget::SetFade(t, fadeIn, a, b);
}

// The slide-in start: `from` moved 150 units down. An inline helper, not open-coded in its caller: a
// CVec2 local written in the caller's own body would limit MoveSprite (and every other callee below
// it) to two scratch-register parameters (ltcg-conventions.md R11), while the game keeps three.
static inline void SetSlideStart(CHudSprite *root, const CVec2 &from)
{
    CVec2 pos = from;
    pos.y += 150.0f;
    root->pos = pos;
}

// FUNCTION: 0x0004d8b0
// Moves the flame into the partner widget's pool, parents it to the partner's root and starts the
// slide-in from 150 units below.
void CBoostBarWidget::AttachToPartner()
{
    int pool = m_partner->m_poolId + 1;
    m_owner->players[m_player].view.MoveSprite(m_flame, m_flamePool, pool);
    m_flamePool = pool;
    m_flame->parent = m_partnerRoot;
    m_slideTime = 0.0f;
    SetSlideStart(m_partnerRoot, m_slidePos);
}

// FUNCTION: 0x0004d940  (NONMATCHING: follows MoveSprite's convention)
void CBoostBarWidget::AttachToSelf()
{
    int pool = m_poolId + 1;
    m_owner->players[m_player].view.MoveSprite(m_flame, m_flamePool, pool);
    m_flamePool = pool;
    m_flame->parent = m_root;
    m_slideTime = -1.0f;
}

// FUNCTION: 0x0004bf10
void CBoostFlames::Reset()
{
    for (int i = 0; i < 20; i++) {
        front[i].time = -9999.0f;
        back[i].time = -9999.0f;
    }
    m_500[0] = 0.0f;
    m_500[1] = 0.0f;
    m_500[2] = 0.0f;
    m_500[3] = 0.0f;
    m_500[4] = 0.0f;
    m_500[5] = 0.0f;
    m_518[0] = false;
    m_518[1] = false;
    m_518[2] = false;
    m_518[3] = false;
    m_51c = 0.0f;
    m_time = 0.0f;
    m_level = 0.0f;
    m_528 = 0;
    m_52c = 0;
}

// FUNCTION: 0x0004b1c0
// The glow sprite, untinted.
void CBoostSprite::InitGlow(const CVec2 &at, const CVec2 &pivot, CBoostFlames *flames)
{
    *(CBoostFlames **)&u = flames;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    pos = at - pivot * g_boostGlowSize;
    size = g_boostGlowSize;
    colour = white;
    draw = DrawBoostGlow;
}

// Globals this function reads (placeholder names; 0x4607C4 is a texture pointer in .data, 0x3FCAE0 a CVec4 in .data).
extern C2DTexture *g_boostSpriteTex;    // 0x004607C4
extern CVec4       g_boostSpriteTint;   // 0x003FCAE0
extern float       g_spriteTuneA;       // 0x0054F444
extern float       g_spriteTuneB;       // 0x0054F45C
extern float       g_spriteTuneC;       // 0x0054F3D8

// FUNCTION: 0x00049e40 (NONMATCHING only the frame layout and scheduling: the game keeps the colour vector at [esp+0x30] and the two corners at [esp+0x20] (ours swaps them) and loads the 0.0039/0.06/0.94 constants into xmm4-6 first; tried: declaration order of c/corners/uvs, compute order, CVec4 rect for the corners, align(16) corners, per-step temporaries for the constant folding)
// Draws one textured rectangle for a HUD sprite: the sprite's colour is scaled by a brightness derived from
// `shade` (nibbles swapped) and `alpha` (alpha itself is kept), the rectangle spans two scaled corners of
// the sprite's size, at the sprite's position. spr in ESI, shade in AL, alpha on the stack.
void DrawBoostSprite(const CHudSprite *spr, unsigned char shade, float alpha)
{
    CONV_STACK(alpha);
    CVec2 uvs[2];
    CVec2 corners[2];
    CVec4 c = g_boostSpriteTint * spr->colour;
    float a = c.w;
    float t = (float)((shade >> 4) | (shade << 4)) * 0.00392157f;
    t = t * 0.06f;
    t = t + 0.94f;
    c *= (t * alpha);
    float k = alpha * 0.5f + 0.5f;
    float g = (float)shade * 0.00392157f;
    g = g * 0.06f;
    g = g + 0.94f;
    float grow = g * k;
    grow = grow * (0.22f - g_spriteTuneA) + g_spriteTuneA;
    corners[0].x = spr->size.x * g_spriteTuneA;
    corners[0].y = spr->size.y * g_spriteTuneB;
    corners[1].x = spr->size.x * grow;
    corners[1].y = spr->size.y * g_spriteTuneC;
    uvs[0].x = 0.0f;
    uvs[0].y = 0.0f;
    uvs[1].x = 1.0f;
    uvs[1].y = 1.0f;
    c.w = a;
    Set2DTexture(g_boostSpriteTex);
    Draw2DRects(corners, (const C2DColour *)&c, &spr->pos, 1, uvs);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec2 g_boostFlameSize;                                  // 0x003fcaa0  TODO: initialised data at 0x003fcaa0 (type CVec2); add its initialiser
extern float g_breakerRandScale;
float g_breakerRandScale;                                // 0x0054f46c
// ==== end datadefs ====

// FUNCTION: 0x0004d990 (NONMATCHING convention/ret/copy match but the original has an `and esp,-8` esp-based frame with CVec2 temporaries stored via [esp+4]/[esp+8], mine is an EBP frame with the whole struct built in locals and ECX/EDX swapped onto topLeft/size; tried: plain fields, named CVec2 a/c/e locals, a+c, three parameter orders)
// UV rectangle from texel coordinates: uv0 = topLeft / texSize, uv1 = uv0 + size / texSize, uv2/uv3 the
// other two corners (the 2D library's corner order). Returned through the hidden slot.
CUVRect MakeUVRect(const CVec2 &texSize, const CVec2 &size, const CVec2 &topLeft)
{
    float sx = 1.0f / texSize.x;
    float sy = 1.0f / texSize.y;
    CVec2 a(topLeft.x * sx, topLeft.y * sy);
    CVec2 c(size.x * sx, size.y * sy);
    CVec2 e = a + c;
    CUVRect r;
    r.uv0 = a;
    r.uv1 = e;
    r.uv2 = CVec2(e.x, a.y);
    r.uv3 = CVec2(a.x, e.y);
    return r;
}
