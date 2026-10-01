// Stand-ins for the audio engine core, shaped like the originals' register usage.
#include "audio/soundparams.h"

struct CSoundBank
{
    CSoundBank *m_next;
    int         m_pad;
    char        m_name[0x3B2 - 8];
    bool        m_loaded;               // +0x3B2
};

CSound *__stdcall LookupSound(const CgsID *id, CSoundBank *bank, int flags);   // 0x1C99D0 (id EAX)

CSound g_found;
CgsID  g_hashMod = 1600;
CgsID ReduceId(CgsID a, CgsID b);       // stands in for the CRT 64-bit helper 0x244A20 (cdecl)
CgsID (*g_reduce)(CgsID, CgsID) = ReduceId;
CgsID ReduceId(CgsID a, CgsID b) { return a - b; }

// 0x1C99D0: id dereferenced at entry (EAX); bank and flags on the stack.
CSound *__stdcall LookupSound(const CgsID *id, CSoundBank *bank, int flags)
{
    CgsID key = *id;
    CgsID slot = key - g_reduce(key, g_hashMod);
    if (key == 0 || !bank->m_name[0x3A9 - 8])
        return 0;
    int last = bank->m_name[0x3A9 - 8] - 1;
    for (int i = 0; i <= last; i++) {
        if (*(CgsID *)&bank->m_name[i * 8] == slot && (flags || i == last))
            return &g_found;
    }
    return 0;
}

CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    const CgsID *key = id;
    for (CSoundBank *b = *(CSoundBank **)(m_pad + 0x34); b; b = b->m_next) {
        if (b->m_loaded) {
            CSound *s = LookupSound(key, (CSoundBank *)&b->m_name, flags);
            if (s)
                return s;
        }
    }
    return 0;
}

// 0x1CD8D0: params in EDI, this in ESI; 16-byte aligned locals, calls helpers that clobber the
// scratch registers.
struct CListener;
CListener *FindListener(const float *pos, int id);               // 0x1CA270 (ECX, EDX)
void       StartVoice(CSoundPlayer *player, const CSoundParams *params, int slot);  // 0x1CC910
void (*g_playHook)(const CSoundParams *);
CListener *FindListener(const float *pos, int id)
{
    g_playHook(0);
    return (CListener *)(pos + id);
}
void StartVoice(CSoundPlayer *player, const CSoundParams *params, int slot)
{
    g_playHook(params);
    player->m_pad[slot] = 1;
}

void CSoundPlayer::Play(const CSoundParams *params)
{
    if (!params->m_looped) {
        if (params->m_volume != 0.0f && (*(int *)((char *)params->m_sound->m_data + 0x54) & 2)) {
            __declspec(align(16)) float pos[4];
            pos[0] = params->m_x;
            pos[1] = params->m_y;
            pos[2] = params->m_z;
            CListener *l = FindListener(pos, *(int *)(m_pad + 0x2880));
            if (l)
                return;
        }
    }
    int slot = *(int *)(m_pad + 0x2884);
    *(int *)(m_pad + 0x2884) = slot + 1;
    StartVoice(this, params, (unsigned char)m_pad[0x2784 + slot]);
}
