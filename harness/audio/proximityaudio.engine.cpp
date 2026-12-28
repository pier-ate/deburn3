// Stand-ins for the audio engine core, shaped like the originals' register usage
// (same shapes as harness/audio/soundcore.standins.h).
#include "common/conv.h"
#include "audio/soundparams.h"

static void (*volatile g_coreFp)();
static volatile int g_coreSink;

// 0x1C99D0: id=EAX, bank and flags on the stack, ret 8.
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    g_coreSink = (int)*id;
    g_coreFp();
    return (CSound *)((char *)bank + flags);
}

// 0x1C9E50: this=EAX, id=EBX, flags on the stack, ret 4.
struct CSoundBankNode
{
    CSoundBankNode *next;
    char            pad04[4];
    char            bank[0x3B2 - 8];    // +0x08 handed to FindBankSound
    bool            loaded;             // +0x3B2
};
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    // esc314: audio/trackaudio's shape (CONV_STACK(flags) + a copy of flags made before the walk + id used
    // after the loop) keeps id in a register, but EDI (game EBX): 39 -> 41, so not kept.
    // esc502: the real body (src/cg1/audio/audioengine.cpp, MATCH there: the bank as a typed sub-object).
    CONV_STACK(flags);
    struct Bank { char pad[0x3AA]; bool loaded; };
    struct Node { Node *next; Node *prev; Bank bank; };
    for (Node *node = *(Node **)&m_pad[0x34]; node; node = node->next) {
        Bank *b = &node->bank;
        if (b->loaded) {
            CSound *sound = FindBankSound(b, id, flags);
            if (sound)
                return sound;
        }
    }
    return 0;
}

// 0x1CD8D0: this=ESI, params=EDI (both preserved); params escape (handed to 0x1CC910).
static const CSoundParams *volatile g_coreEscape;
static CVoice *PlayImpl(const CSoundParams *params, const CSoundPlayer *player)
{
    g_coreFp();
    g_coreEscape = params;
    g_coreSink = params->m_startSample + player->m_pad[1];
    g_coreFp();
    g_coreSink = player->m_pad[4] + player->m_pad[5];
    g_coreFp();
    g_coreSink = params->m_priority + player->m_pad[2];
    return (CVoice *)(params->m_sound + player->m_pad[3]);
}
CVoice *CSoundPlayer::Play(const CSoundParams *params)
{
    return PlayImpl(params, this);
}
