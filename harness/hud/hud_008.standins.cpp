// Callee and global stand-ins for src/hud/hud_008.cpp's 0x521F0 (UpdateRaceTimeView, NONMATCHING draft): just enough to link.
#include "hud/timewidget.h"
#include "common/conv.h"
#include "audio/sfxplayer.h"
#include "game/racers.h"
#include "game/savegame.h"
#include "assets/events.h"

static void (*volatile g_fp521)();
static volatile int g_sink521;

CSfxPlayer g_sfx;
CRaceState g_raceState;
SGameProgress g_progress;
CTextBank *g_textBank;
CB3HUDManager g_hudManager;
float g_hudSmall, g_hudHeight;

void CSfxPlayer::PlayCountdownTick5(float left) { g_sink521 = (int)left; g_fp521(); }
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade) { g_sink521 = channel + (int)id; g_fp521(); }
int FindTrackIndex(CgsID id) { g_sink521 = (int)id; return g_sink521; }
// esc230: CHudSprite::SetText/SetImage are __forceinline views of the CFeSprite members (hud/hudwidget.h).
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height, float scale,
                        unsigned char flags, float maxWidth, const CVec2 *pivot, const wchar_t *text)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(colour);
    CONV_STACK(colour2);
    CONV_STACK(height);
    CONV_STACK(scale);
    CONV_STACK(flags);
    CONV_STACK(maxWidth);
    // 0x0F68E0: text=EAX, pivot=ECX (shift count), everything else on the stack (the game sets text/pivot up last).
    g_sink521 = (int)text << (int)pivot;
    g_sink521 += (int)pos + (int)colour + (int)colour2 + flags;
    g_fp521();
}
void CFeSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                         struct CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    g_sink521 = (int)pos + (int)pivot + (int)size + (int)colour + (int)texture + (int)uv0 + (int)uv1 + flags;
    g_fp521();
}

// ---- stand-ins for CTimeWidget::Init (0x51C70)
#include "common/conv.h"

float g_hudGridRight, g_hudGridLeft;
int g_strikePipLayers[17];
void HudDrawBar(CHudSprite *spr, void *ctx) { spr->u = *(float *)ctx; }

static volatile float g_initF008;
static volatile int g_initI008;
// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nTexts);
    CONV_STACK(anchor);
    CONV_STACK(flags);
    g_initI008 <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    Register(player, m_owner, nPools, nSprites, nTexts + 1);
    g_initF008 = 1.0f;
    return true;
}
int g_hudMaxPools, g_hudMaxSprites, g_hudMaxTexts;
static inline int Max008(int a, int b) { return a > b ? a : b; }
void CB3HUDComponent::Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nTexts)
{
    char *v = (char *)&owner->players[player];
    m_poolId = *(short *)(v + 0x58);
    *(int *)(v + 0x58) += nPools;
    *(int *)(v + 0x5C) += nSprites;
    *(int *)(v + 0x60) += nTexts;
    m_next = *(CB3HUDComponent **)(v + 0x68);
    *(CB3HUDComponent **)(v + 0x68) = this;
    g_hudMaxTexts = Max008(*(int *)(v + 0x60), g_hudMaxTexts);
    g_hudMaxSprites = Max008(*(int *)(v + 0x5C), g_hudMaxSprites);
    g_hudMaxPools = Max008(*(int *)(v + 0x58), g_hudMaxPools);
}

// 0x1C6850 CFeTexDict::Alloc: this=ECX, pool=EAX, parent on the stack (ret 4).
struct CPoolNode008 { CPoolNode008 *next, *prev; CHudSprite spr; };
struct CPoolHeader008 { char pad[0x10]; CPoolNode008 *freeList; };
struct CPoolRec008 { int id; CPoolHeader008 *hdr; CPoolNode008 *used; int pad; };
CFeSpriteDef *CFeTexDict::Alloc(int parentId, int pool)
{
    CHudSprite *parent = (CHudSprite *)parentId;
    CPoolRec008 *rec = &((CPoolRec008 *)((CHudView *)this)->pools)[pool];
    CPoolNode008 *n = rec->hdr->freeList;
    if (n) {
        rec->hdr->freeList = n->next;
        if (n->next)
            n->next->prev = 0;
        n->next = rec->used;
        if (rec->used)
            rec->used->prev = n;
        rec->used = n;
    }
    n->spr.parent = parent;
    return (CFeSpriteDef *)&n->spr;
}
