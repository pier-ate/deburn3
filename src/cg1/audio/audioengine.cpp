// Audio engine core (config/tu_split.csv tu 559, 0x1C9500-0x1CE050): the small helpers.
#include "cg1/audioengine.h"
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include <stdio.h>

// FUNCTION: 0x001c9e50 ?FindSound@CSoundBankList@@QAEPAUCSound@@PB_KH@Z (NONMATCHING register choice: original keeps loaded flag in CL and bank pointer in EAX, we swap; tried: bank local hoisted, while loop, continue form, loaded-as-char, ok-local, sound-local break form)
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    CONV_STACK(flags);
    struct Node
    {
        Node *next;
        char  pad04[4];
        char  bank[0x3B2 - 8];
        bool  loaded;
    };
    for (Node *node = *(Node **)&m_pad[0x34]; node; node = node->next) {
        if (node->loaded) {
            CSound *sound = FindBankSound(id, node->bank, flags);
            if (sound)
                return sound;
        }
    }
    return 0;
}

// FUNCTION: 0x001c9e90
int CBankSlots::Mark(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_slots[i].m_id == id && !m_slots[i].m_loaded) {
            m_slots[i].m_loaded = true;
            return m_slots[i].m_handle;
        }
    }
    return 0;
}

// FUNCTION: 0x001c9ed0
void CBankSlots::Unmark(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_slots[i].m_handle == id && m_slots[i].m_loaded) {
            m_slots[i].m_loaded = false;
            return;
        }
    }
}

// FUNCTION: 0x001ca1e0
bool CListenerSet::SetCount(unsigned count)
{
    m_count = count;
    for (unsigned i = 0; i < count; i++)
        m_listeners[i]->Init(i);
    if (m_count == 1)
        AudioSetListenerMode(2);
    else
        AudioSetListenerMode(3);
    return true;
}

// FUNCTION: 0x001cb1c0
void CSoundHandle::Stop()
{
    struct Raw { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char type; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    RwSoundStopHandle(r->h, 0);
    RwSoundDetachHandle(r->h, 0);
    if (r->h2) {
        RwSoundStopHandle(r->h2, 0);
        RwSoundDetachHandle(r->h2, 0);
    }
    r->type = 0;
    r->flags &= 1;
}

// FUNCTION: 0x001cb210
bool CSoundHandle::IsActive()
{
    struct Raw { char pad[0x14]; void *h; char pad18[0x16]; unsigned char type; char pad2f[2]; unsigned char f0 : 3, active : 1, f4 : 4; };
    Raw *r = (Raw *)this;
    switch (r->type) {
    case 0:
    case 1:
    case 3:
        return RwSoundHandleBusy(r->h) != 0;
    case 2:
        return r->active;
    default:
        return false;
    }
}

// FUNCTION: 0x001cb9e0
void CChannelLevels::SetLevel(int channel, float level)
{
    if (channel == -1) {
        m_level[0] = level;
        m_level[1] = level;
        return;
    }
    m_level[channel] = level;
}

// FUNCTION: 0x001cbf00
bool CSlotTable::Layout(int base, int stride)
{
    m_base = base;
    m_stride = stride;
    for (int i = 0; i < m_count; i++) {
        m_entries[i].m_offset = base;
        base += stride;
        m_entries[i].m_used = false;
    }
    return true;
}

// FUNCTION: 0x001cc110
int CVoiceList::CountKind1()
{
    int n = 0;
    for (CVoiceNode *v = m_head; v; v = v->m_next) {
        if (v->m_kind == 1)
            n++;
    }
    return n;
}

// FUNCTION: 0x001cc230
bool HexDigitValue(char c, unsigned char *out)
{
    if (c >= 'A' && c <= 'Z') {
        *out = c - 'A' + 10;
        return true;
    }
    if (c >= 'a' && c <= 'z') {
        *out = c - 'a' + 10;
        return true;
    }
    if (c >= '0' && c <= '9') {
        *out = c - '0';
        return true;
    }
    return false;
}

// FUNCTION: 0x001ccda0
void CVoice::Stop()
{
    struct Raw { char pad[0xC]; RwSound *sound; char pad10[0x20]; float level; bool active; char pad35[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    RwSoundStop(r->sound, 0);
    RwSoundSetCallback(r->sound, 0);
    r->active = false;
    r->level = 0.0f;
    r->flags &= 1;
}

// FUNCTION: 0x001c9c30
bool CBankSlots::Layout(int base)
{
    CONV_STACK(base);
    int &origin = *(int *)&m_pad00[8];
    if (!origin)
        origin = base;
    int offset = origin;
    for (int i = 0; i < m_count; i++) {
        m_slots[i].m_loaded = false;
        m_slots[i].m_handle = offset;
        offset += m_slots[i].m_id;
    }
    return true;
}

// FUNCTION: 0x001ca220
void CListenerSet::Release()
{
    struct Raw { void *vtbl; char pad[4]; void *handle; };
    for (unsigned i = 0; i < 2; i++) {
        Raw *l = (Raw *)m_listeners[i];
        if (l) {
            if (l->handle) {
                RwAudioFree(l->handle, 0, 0);
                l->handle = 0;
            }
            m_listeners[i] = 0;
        }
    }
    void *&last = *(void **)((char *)this + 0x10);
    RwAudioFree(last, 0, 0);
    last = 0;
}

// FUNCTION: 0x001cd880
CPoolVoice *CVoiceSlotPool::Alloc()
{
    if (m_freeCount > 0) {
        m_freeCount--;
        CPoolVoice *v = &m_voices[m_free[m_freeCount]];
        v->m_flags |= 1;
        return &m_voices[m_free[m_freeCount]];
    }
    return 0;
}

// FUNCTION: 0x001cdb70
void CVoiceSlotPool::SetPaused(bool paused)
{
    CONV_STACK_THIS();
    for (int i = 0; i < 0x8C; i++)
        PoolVoiceSetPaused(&m_voices[i], paused);
    for (int i = 0; i < 16; i++)
        PoolStreamSetPaused(&m_streams[i], paused);
}

// FUNCTION: 0x001ce000
int CSoundFormatHolder::FormatTime()
{
    CSoundFormat f = *(CSoundFormat *)(m_src + 0x10);
    return (int)((float)f.m_size * (8.0f / f.m_bits));
}

// FUNCTION: 0x001cba10
void FadeOutStream(CStreamVoice *voice, int unused, bool flag)
{
    if (voice->state == 6) {
        voice->m_195 = 0;
        return;
    }
    RwStreamCmd_1F9310(voice->handle, flag != 0);
    RwStreamSetState(voice->handle, 2);
    voice->state = 6;
    voice->Func_1CBA60();
    voice->m_195 = 0;
}

// FUNCTION: 0x001cc0c0
void CVoicePool::StopAll()
{
    struct Raw { Raw *next; char pad[0x174 - 4]; int handle; int state; char pad17c[0x19e - 0x17c]; char flag; };
    for (Raw *v = *(Raw **)&m_pad[0x18 - 0]; v; v = v->next) {
        if (v->state != 5 && v->state != 4) {
            v->state = 5;
            RwStreamSetState(v->handle, 1);
        }
        v->flag = 0;
    }
}

// FUNCTION: 0x001cc260
void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int p4)
{
    char lang[0x100];
    BuildLangDir(lang, g_audioLangA, g_audioLangB, name, p4);
    sprintf(out, "%s%s%s", dir, lang, ext);
}
