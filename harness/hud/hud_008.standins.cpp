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

// esc357: 0x141950 the real body (audio_004.cpp; this=EDI, left on the stack, ret 4) over the esc355 Play
// stand-in (0x141010: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18). Was this on the stack /
// Play ret 8.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sink521 = channel;
    g_fp521();
    g_sink521 = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
void CSfxPlayer::PlayCountdownTick5(float left)
{
    int second = (int)left;
    bool counting = second >= 0 && second < 5;
    if (!counting) {
        m_lastTick = 999;
        return;
    }
    if (second < m_lastTick) {
        Play(m_channelA, 0xBD69B91E81C00000ui64, 0.75f, 1.0f, false, 0.0f);   // "TIMER"
        m_lastTick = second;
    }
}
// esc357: reading both id halves (audit DIFF:stack?, game stack[+4,+8]) was neutral (0x521F0 269).
// esc416: the game's 0x158640 writes eax,ecx,edx; this body wrote EAX only and 0x521F0 kept EDX across it
// (xmmclobber --gp FEWER-live edx): CLOB_ECX/CLOB_EDX give it the game's set.
#include "common/leafclob.h"
int FindTrackIndex(CgsID id) { g_sink521 = (int)id + (int)(id >> 32); CLOB_ECX(); CLOB_EDX(); return g_sink521; }   // w49r: both id halves (the game's stack[+4,+8])
// esc230: CHudSprite::SetText/SetImage are __forceinline views of the CFeSprite members (hud/hudwidget.h).
// esc691: the real body (hud_008.settext.cpp includes src/frontend/render/render_004.cpp) replaces the stand-in.
#define H8_SETTEXT_REAL
#ifndef H8_SETTEXT_REAL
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
#endif
// esc357: 0x1C19A0 the real body (this on the stack, size=ECX, pivot=EDI, uv1=EDX, ret 0x18; the sink form was
// EAX/ECX/EDX, ret 0x14) + Draw2DSprite 0x1C1930.
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sink521 = (int)spr + (int)ctx; }
#include "frontend/widgets/fe_setimage.h"

// ---- stand-ins for CTimeWidget::Init (0x51C70)
#include "common/conv.h"

float g_hudGridRight, g_hudGridLeft;
int g_strikePipLayers[17];
void DrawSplitBar(CHudSprite *spr, void *ctx) { spr->u = *(float *)ctx; }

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
    // w49r tried: the real body's form (src/hud/hud_010.cpp, p->nPools ...): convention still eax/ecx + 4 stack args
    // (ret 0x10, game: owner=EDX, 3 stack ints, ret 0xC); the only caller (CTimeWidget::Init 0x51C70) MATCHes anyway.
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
