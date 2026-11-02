// Stand-ins for the callees of DrawBoostFlames (0x4AE40): its sub-draws 0x48C00..0x4A740, the 2D state
// setters, IsShowingReplay and the data it reads.
#include "render/boostwidget.h"
#include "game/raceobj.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/align.h"
#include "common/xmmparam.h"

static void (*volatile g_fl_fp)();
static void *volatile g_fl_esc;
static int g_fl_sink;
static float g_fl_fa, g_fl_fb;

CB3Game g_game;
void *volatile harness_escape_flames[] = {&g_game};
int (*volatile g_flReplaySlot)(void *mode);
bool CB3Game::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3GameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_flReplaySlot(m) == 6)
        return true;
    if (g_flReplaySlot(m) == 3)
        return true;
    if (g_flReplaySlot(m) == 4)
        return true;
    if (g_flReplaySlot(m) == 5)
        return true;
    return false;
}

C2DTexture *g_boostFlameTex;
float g_boostFlameParamsA[16], g_boostFlameParamsB[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_boostFlameTex
void *volatile g_flameEsc[] = { g_boostFlameParamsA, g_boostFlameParamsB };

// 0x1C8470 Set2DStateA (index=ESI)
void Set2DStateA(int index) { g_fl_sink = index; g_fl_fp(); g_fl_sink += index; }
// 0x1C82E0 Set2DMode (mode=ESI)
void Set2DMode(int mode) { g_fl_sink = mode; g_fl_fp(); g_fl_sink -= mode; }   // esc330: not Set2DStateA's body (ICF fold)

// 0x48C00 BoostFlameEdge is real source now (src/render/C_vt_003AB368.cpp); its data and callee follow.
CVec4 g_boostFlameTint;                                 // 0x3FCAB0
float g_bfEdge408 = 0.5f, g_bfEdge410 = 1.0f, g_bfEdge414 = 0.1f, g_bfEdge41C = 0.3f, g_bfEdge494 = 0.2f, g_bfEdge4B0 = 0.9f;
// 0x1C81C0: tris=EAX, colour=ECX, origin/pts/uvs on the stack (caller-pop)
void Draw2DTriangles(int tris, const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(pts); CONV_STACK(uvs);
    ALIGN_NEED();
    g_fl_sink = tris << (int)colour;
    g_fl_esc = (void *)colour; g_fl_esc = (void *)origin; g_fl_esc = (void *)pts; g_fl_esc = (void *)uvs;
    g_fl_fp();
}
// 0x4A740 BoostFlameDrawA: the real body now (src, p564; all on the stack via CONV_STACK).
// 0x488A0 BoostFlameFrame is real source now (p554); its data:
float g_bf47C = 0.25f;                  // 0x54F47C
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf47C
void *volatile harness_escape_frame[] = { 0  };
// 0x496E0 BoostFlameSide0 is real source now (p555); its data (0x54F3B0/424/460, rows 0x3AB038, colours 0x3FCAC0/D0):
float g_bf3B0 = 0.1f, g_bf424 = 0.2f, g_bf460 = 0.8f;
extern const float g_boostSideRows[][6];
extern const float g_boostSideRows[20][6] = {
    { 0.3f, 0.63f, 0.95f, 0.2f, 0.3f, 0.2f }, { 0.25f, 0.62f, 1.0f, 0.2f, 1.0f, 0.0f },
    { 0.32f, 0.7f, 0.97f, 0.0f, 0.2f, 0.9f }, { 0.28f, 0.6f, 0.99f, 0.3f, 0.0f, 0.4f },
    { 0.15f, 0.5f, 0.95f, 1.0f, 0.0f, 0.1f }, { 0.08f, 0.6f, 0.94f, 0.2f, 0.8f, 0.0f },
    { 0.02f, 0.48f, 1.0f, 0.0f }
};
CVec4 g_boostSideColA, g_boostSideColB;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf460, g_bf3B0, g_bf424
void *volatile harness_escape_side0[] = { 0  };   // esc284: g_boostSideColA/B unescaped (game W0 A0)
// 0x49AD0 BoostFlameSide1 is real source now (p554); its data (0x54F3E4..0x54F4B4, tile textures and tint):
float g_bf3E4 = 1.25f, g_bf3F0 = 0.5f, g_bf418 = 0.75f, g_bf44C = 0.3f, g_bf450 = 0.1f, g_bf4B4 = 0.2f;
C2DTexture *g_boostTileTex[30];         // 0x004607C8
extern const CVec4 g_boostTileTint;     // 0x003FCAF0 (.rdata)
const CVec4 g_boostTileTint(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f));
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf44C, g_bf418, g_bf4B4, g_bf3E4, g_bf450, g_bf3F0
void *volatile harness_escape_side1[] = { g_boostTileTex };
// BoostFlameSide3 (0x4A470) is real now (src); its data and its draw call:
float g_bf430 = 1.5f, g_bf458 = 2.5f, g_bf470 = 3.5f, g_bf4AC = 4.5f, g_bf4B8 = 5.5f;   // 0x54F430..0x54F4B8
C2DTexture *g_boostGlowTex[20];         // 0x00460770
CVec4 g_boostGlowTint;                  // 0x003FCB00
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf470, g_bf4AC, g_bf458, g_bf430, g_bf4B8
void *volatile harness_escape_side3[] = { g_boostGlowTex };   // m30: &g_boostGlowTint (0x3FCB00) is never written by the game (standinaudit)
// 0x1C7960 Draw2DColouredVerts: pts=EAX, the rest on the stack (caller-pop).
static volatile int g_fl_dcv;
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs); CONV_STACK(colours);
    ALIGN_NEED();
    g_fl_dcv = (int)pts;
    g_fl_fp();
    g_fl_dcv = (int)origin + (int)uvs + count + (int)colours;
}

// ---- CB3HUDBoostBar::Init (0x4BFC0) callees
#include "core/textbank.h"
static int volatile g_bwSink;

// 0x53DE0 CB3HUDComponent::Register: this=ECX, owner=EDX, player=EAX, 3 ints on the stack (ret 0xC)
void CB3HUDComponent::Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nTexts)
{
    CONV_STACK(nPools); CONV_STACK(nSprites); CONV_STACK(nTexts);
    g_bwSink = player;
    g_fl_esc = owner;
    g_bwSink <<= (int)this;
    g_fl_fp();
    g_bwSink += nPools + nSprites + nTexts;
}
// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nTexts);
    CONV_STACK(anchor);
    CONV_STACK(flags);
    g_bwSink <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    Register(player, m_owner, nPools, nSprites, nTexts + 1);
    ALIGN_NEED();
    return true;
}
// 0x4E360 (this=EAX)
void CB3HUDComponent::AdjustScalingForSplitScreen() { g_bwSink = m_poolId; g_fl_fp(); }

// 0x1C15A0 as the HUD's CSpriteLayer::CreateNode: this=EDX, pos=EDI, scale=ESI, colour on the stack (ret 4).
struct CPoolNode { CPoolNode *next; CPoolNode *prev; CHudSprite spr; };
struct CPoolHeader { char pad[0x10]; CPoolNode *freeList; };
// esc230: CSpriteLayer::CreateNode is a __forceinline view of CGt2dFrame::AddChildAt (hud/hudwidget.h).
CGt2dFrame *CGt2dFrame::AddChildAt(const CVec2 *posP, const CVec2 *scaleP, const CVec4 *colourP)
{
    const CVec2 &pos = *posP;
    const CVec2 &scale = *scaleP;
    const CVec4 &colour = *colourP;
    CSpriteLayer *self = (CSpriteLayer *)this;
    CPoolHeader *p = self->pool;
    CPoolNode *n = p->freeList;
    if (n) {
        p->freeList = n->next;
        if (n->next)
            n->next->prev = 0;
        CPoolNode *u = self->used;
        if (u) {
            n->next = u;
            u->prev = n;
        } else {
            n->next = u;
        }
        self->used = n;
    }
    CHudSprite *s = (CHudSprite *)((char *)n + 8);
    *(CSpriteLayer **)((char *)s + 0x48) = self;
    s->pos = pos;
    s->size = scale;
    s->colour = colour;
    ALIGN_NEED();
    return (CGt2dFrame *)s;
}
CTextBank *g_textBank;
CRaceState g_raceState;
void *volatile g_bwEsc[] = { &g_textBank, &g_raceState };
