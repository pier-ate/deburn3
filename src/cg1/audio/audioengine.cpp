// The audio engine under the game's sound manager: sound banks, the voices of single sounds (CSoundPlayer, CVoice),
// the voices of streamed files (CVoicePool, CStreamVoice), the listeners, and bringing all of it up.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <new>
#include <xtl.h>
#include "app/feloadtask.h"
#include "cg1/audiostream.h"
#include "cg1/cgsid.h"
#include "cg1/memstream.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "rw/rwcore.h"
#include "cg1/spheretree.h"
#include "camera/emitterspec.h"
#include "camera/enginedsp.h"

extern void *(*g_onlineAlloc)(int size, int flags);   // 0x007593D4

extern void (*g_onlineFree)(void *mem);                // 0x007593D8
extern CFeStreamBuffer *g_memHookOwner;                 // 0x004A1ED8

#include "core/random.h"

// ---- CSoundBankList::Init (0x1C9B30) -----------------------------------------------------------------------
#include "cg1/spheretree.h"     // CPool



// FUNCTION: 0x001c9600
void CFeStreamBuffer::Release()
{
    if (this == g_memHookOwner) {
        *GetOnlineMemHooks() = g_defaultMemHooks;
        g_memHookOwner = 0;
    }
    if (m_buf) {
        g_onlineFree(m_buf);
        m_buf = 0;
    }
    m_base = 0;
    m_end = 0;
    m_cur = 0;
    m_used = 0;
}

// The bank loader's owner (the sound-bank list's first dword): RenderWare-side loader state.
struct SBankOwner
{
    void *list;                         // +0x00 the loaded RenderWare sound list
    char  pad04[0x2C - 0x04];
    int   status;                       // +0x2C 1 = failed, 2 = done
};
extern "C" void RwBankOpen(const char *name, void *handle, int size, int a, int b, int c, int flags, SBankOwner *owner);   // 0x001F6D40 (cdecl, outside LTCG)
extern "C" int  RwBankPoll(SBankOwner *owner);                   // 0x001F70C0
extern "C" void RwBankFinish(SBankOwner *owner);                 // 0x001F6890

// The bank object (SBankNode::bank) as 0x1C9C80 / 0x1C9660 sees it.
struct SBankRaw
{
    char          pad000[0x370];
    char          name[0x28];           // +0x370 path, backslash separators
    void         *list;                 // +0x398 (CSoundBank::m_list)
    void         *handle;               // +0x39C (CSoundBank::m_slotHandle) slot handle
    int           size;                 // +0x3A0 the size argument
    int           state;                // +0x3A4 (0x100 = just built / a load is pending)
    unsigned char refs;                 // +0x3A8
    char          pad3a9;
    char          flag;                 // +0x3AA the load flags argument
    bool          loaded;               // +0x3AB
};

// FUNCTION: 0x001c9660
// Reads the bank file `name` into the slot that CBankSlots::Mark gave.
bool __stdcall BankRead(const char *name, int slot, SBankOwner *owner, SBankRaw *bank, int size)
{
    switch (bank->state) {
    case 1:
        bank->size = size;
        bank->loaded = false;
        if (!bank->handle)
            bank->handle = (void *)slot;
        // fall through
    case 2:
    {
        RwBankOpen(name, bank->handle, bank->size, 0, 0, 0, 0x20000, owner);
        const char *s = name;
        char *d = bank->name;
        while ((*d++ = *s++) != 0)
            ;
        if (owner->status == 2) {
            bank->state = 2;
            return false;
        }
        if (owner->status != 1) {
            bank->state = 0x10;
            return false;
        }
        break;
    }
    case 0x10:
        switch (RwBankPoll(owner)) {
        case 0x30:
        case 0x50:
        case 0x70:
            break;
        case 0x100:
            bank->state = 0x100;
            // fall through
        default:
            bank->list = owner->list;
            ((CSoundBank *)bank)->BuildEntries();
            RwBankFinish(owner);
            return true;
        }
        break;
    case 0x100:
        return true;
    default:
        return false;
    }
    return false;
}

// FUNCTION: 0x001c9840
// Fills the bank's table of sounds from the loaded list and sorts it by id.
void CSoundBank::BuildEntries()
{
    CONV_STACK_THIS();
    unsigned count = RwListCount(m_list);
    unsigned i = 0;
    if (0 < count) {
        CBankEntry *e = entries;
        do {
            e->sound = RwListGet(m_list, i);
            e->id = CgsIDFromString(((const char **)e->sound)[1]);
            i++;
            e++;
        } while (i < count);
    }
    m_count = (signed char)count;
    SortEntries();
}

// FUNCTION: 0x001c98a0
// Empties the table of sounds and frees the loaded list.
void CSoundBank::Unload()
{
    if (m_list) {
        int i = 0;
        if (0 < m_count) {
            CBankEntry *e = entries;
            do {
                e->sound = 0;
                e->id = 0;
                i++;
                e++;
            } while (i < m_count);
        }
        RwListFree(m_list);
        m_list = 0;
    }
    m_slotHandle = 0;
    m_state = 1;
}

// FUNCTION: 0x001c9900
// Sorts the table of sounds by id (bubble sort); FindBankSound relies on it.
void CSoundBank::SortEntries()
{
    CONV_STACK_THIS();
    if (0 < m_count) {
        bool sorted;
        do {
            sorted = true;
            for (int i = 0; i < m_count - 1; i++) {
                if (entries[i].id > entries[i + 1].id) {
                    CBankEntry t = entries[i];
                    entries[i] = entries[i + 1];
                    entries[i + 1] = t;
                    sorted = false;
                }
            }
        } while (!sorted);
    }
}

// The id with its variant number (the last two base-40 characters) removed.
static __forceinline CgsID VariantBaseId(CgsID id)
{
    return id - id % 1600;
}
extern CRandom g_soundRandom;            // 0x004A1BE0
bool HexDigitValue(char c, unsigned char *out);

// FUNCTION: 0x001c99d0
// Looks a sound up in a bank. Entries are 16 bytes (CgsID first) sorted by id with the variant
// number (id % 1600) removed; the count is the signed byte at +0x3A9. With `flags` set the
// trimmed name's last characters (hex digits) give a variant count and a base, and a random
// variant is picked.
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags)
{
    CSoundBank *index = (CSoundBank *)bank;
    CgsID key = VariantBaseId(*id);
    if (!*id || !index->m_count)
        return 0;
    int hi = index->m_count - 1;
    int lo = 0;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        CgsID ekey = VariantBaseId(index->entries[mid].id);
        if (key < ekey)
            hi = mid - 1;
        else if (key > ekey)
            lo = mid + 1;
        else {
            if ((unsigned char)flags) {
                char name[16];
                unsigned char base;
                CgsIDToTrimmedString(index->entries[mid].id, name);
                if (HexDigitValue(name[11], (unsigned char *)&flags) && HexDigitValue(name[10], &base)) {
                    unsigned char variants = (unsigned char)flags;
                    mid += (g_soundRandom.Int() + variants) % variants - base + 1;
                }
            }
            return (CSound *)&index->entries[mid];
        }
    }
    return 0;
}

struct SBankNode { SBankNode *next; SBankNode *prev; CSoundBank bank; };
struct SBankFree { char pad[0x10]; SBankNode *head; };
extern int g_soundBankMonitorId;                                    // 0x003F7B80 (-1 until the first bank node is set up)
extern "C" void *RwaWaveDictReadCreate(void *arg);         // 0x001F6C40 (RenderWare audio: returns the owner object)

// Takes the first free bank node onto the used list; 0 when none is free (the game's `xor eax,eax` path).
static inline SBankNode *BankNodeTake(CBankSlots *list)
{
    SBankNode *node = list->m_free->head;
    if (!node)
        return 0;
    list->m_free->head = node->next;
    if (node->next)
        node->next->prev = 0;
    SBankNode *head = list->m_used;
    if (!head) {
        node->next = 0;
    } else {
        node->next = head;
        head->prev = node;
    }
    list->m_used = node;
    return node;
}

// FUNCTION: 0x001c9b30
// Sets up the bank list: a pool of `count` 0x3B0-byte bank
// nodes, each taken once to reset its state and then all returned to the free list; the owner from RW.
void CSoundBankList::Init(void *effects, int count, const void *table)
{
    CBankSlots *self = (CBankSlots *)this;
    CBankSlots *list = (CBankSlots *)this;
    self->m_count = count;
    self->m_effects = effects;
    self->m_slots = (CBankSlot *)table;
    int bytes = count * 0x3C0 + 0x20;
    self->m_poolSize = bytes;
    void *mem = g_onlineAlloc(bytes, 0);
    self->m_poolMemory = mem;
    CPool *pool = (CPool *)self->m_pool;
    pool->Init(0x3B0, 16, self->m_count, 0, mem, bytes);
    int i = 0;
    SBankFree **fl = &list->m_free;     // both must be stored through a pointer of their own: this keeps the stores above
    fl[0] = (SBankFree *)pool;          // the count load of the loop guard (plain list-> stores sink below it)
    fl[1] = 0;
    for (; i < self->m_count; i++) {
        SBankNode *node = BankNodeTake(list);
        SBankRaw *bank = (SBankRaw *)&node->bank;
        bank->handle = 0;
        if (g_soundBankMonitorId == -1)
            g_soundBankMonitorId = 0;
        bank->list = 0;
        bank->pad3a9 = 0;
        bank->refs = 0;
        bank->state = 1;
        bank->loaded = false;
    }
    SBankNode *first = list->m_used;
    if (first) {
        SBankNode *tail = first;
        while (tail->next)
            tail = tail->next;
        SBankNode *old = list->m_free->head;
        tail->next = old;
        if (old)
            old->prev = tail;
        list->m_free->head = first;
        list->m_used = 0;
    }
    self->m_loader = RwaWaveDictReadCreate(0);
}

// Unlink from the loaded list, push onto the free list.
static __forceinline void BankNodeMove(CBankSlots *list, SBankNode *node)
{
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev) {
        node->prev->next = node->next;
        node->prev = 0;
    } else {
        list->m_used = node->next;
    }
    SBankNode *old = list->m_free->head;
    node->next = old;
    if (old)
        old->prev = node;
    list->m_free->head = node;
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

// FUNCTION: 0x001ca220
void CListenerSet::Release()
{
    for (unsigned i = 0; i < 2; i++) {
        CListenerRef *l = (CListenerRef *)m_listeners[i];
        if (l) {
            if (l->m_data) {
                RwAudioFree(l->m_data, 0, 0);
                l->m_data = 0;
            }
            m_listeners[i] = 0;
        }
    }
    CSoundListener *&mixer = m_mixer;
    RwAudioFree(mixer, 0, 0);
    mixer = 0;
}

// FUNCTION: 0x001ca270 ?Find@CListenerSet@@QAEPAUCListenerRef@@PBM@Z
// Picks the listener nearest to pos from the set (the set is at g_soundMgr+0x520). Must stay `inline`; the one
// vector `d` for both listeners and the order of the sums (y, x, z) must stay too.
inline CListenerRef *CListenerSet::Find(const float *pos)
{
    CListenerRef *best = (CListenerRef *)m_listeners[0];
    unsigned count = m_count;
    CListenerRef *other = (CListenerRef *)m_listeners[1];
    float px = pos[0], py = pos[1], pz = pos[2];
    if (count > 1) {
        CVec3f d = best->m_data->m_pos;
        const CVec3f *otherPos = &other->m_data->m_pos;
        d.x -= px;
        d.y -= py;
        d.z -= pz;
        float da = d.y * d.y;
        da += d.x * d.x;
        da += d.z * d.z;
        d = *otherPos;
        d.x -= px;
        d.y -= py;
        d.z -= pz;
        float db = d.y * d.y;
        db += d.x * d.x;
        db += d.z * d.z;
        if (da > db)
            best = other;
    }
    return best;
}

extern int g_soundEngineMonitorId1;                              // 0x003F7B84 (-1 = unset)
extern int g_soundEngineMonitorId2;                              // 0x003F7B88
extern int g_soundEngineMonitorId3;                              // 0x003F7B8C

// FUNCTION: 0x001ca350 ?InitEngine@CSoundMgr@@QAEXPBUSSoundConfig@@@Z
// Brings the engine core up from the config block built by CSoundMgr::Init. The listener head must be cleared through
// `head`, not through `ls`.
void CSoundMgr::InitEngine(const SSoundConfig *config)
{
    CONV_STACK(config);
    CListenerSet *ls = &m_listeners;
    void *fx = m_effects;
    ls->m_mixer = (CSoundListener *)AudioCreateListenerObj(4, 0, 0);
    CAudioListener **head = m_listeners.m_listeners;
    head[0] = 0;
    head[1] = 0;
    AudioAttachEffects(fx, (SListenerObj *)ls->m_mixer);
    ((SListenerObj *)ls->m_mixer)->m_gain = 0.01f;
    ((SListenerObj *)ls->m_mixer)->m_flags |= 0x10;
    AudioSetListenerMode(3);
    ls->m_effects = fx;
    SSoundConfig *cfg = (SSoundConfig *)config;     // the words of the player's set-up must be written as fields of the config
    cfg->m_effects = (int)m_effects;
    cfg->m_listeners = (int)ls;
    m_player.Init((SPlayerInit *)&cfg->m_effects);
    m_banks.Init(m_effects, config->m_numBankSlots, config->m_bankSlotSizes);
    m_voicePool.Init(config->m_numStreamVoices, m_effects, config->m_streamPieces);
    m_streams.Init(config->m_streamMemorySize, config->m_numStreams, config->m_fileDevice, (BYTE *)config->m_streamMemory);
    SYSTEMTIME st;
    GetSystemTime(&st);
    unsigned seed = ((st.wDay * 60 + st.wHour) * 60 + st.wMinute) * 60 + st.wSecond;
    g_soundRandom.b = seed;
    g_soundRandom.a = ~seed;
    m_openState = 1;
    m_pad2E05[0] = 0;
    if (g_soundEngineMonitorId1 == -1) g_soundEngineMonitorId1 = 0;
    if (g_soundEngineMonitorId2 == -1) g_soundEngineMonitorId2 = 0;
    if (g_soundEngineMonitorId3 == -1) g_soundEngineMonitorId3 = 0;
}

// FUNCTION: 0x001ca4a0
// Lays out the engine's bank slots and voice slots; the stages follow m_openState (1 or 0x18: start,
// 2: banks done, 0x17: ready). `c` is unused.
bool CSoundMgr::OpenEngine(int a, int b, int c, int d)
{
    CONV_STACK(c);
    switch (m_openState) {
    case 1:
    case 0x18:
        if (!((CBankSlots *)&m_banks)->Layout(a))
            break;
        m_openState = 2;
    case 2:
        if (!((CSlotTable *)&m_voicePool)->Layout(b, d))
            break;
        m_openState = 0x17;
    case 0x17:
        return true;
    }
    return false;
}

// A CVoiceNode with the voice behind its links.
struct SStreamVoiceNode { SStreamVoiceNode *next, *prev; CStreamVoice voice; };

// FUNCTION: 0x001ca530
void CSoundMgr::UpdateEngine(float sfxVolume, float b, float time, float d)
{
    CListenerSet *listeners = &m_listeners;
    for (unsigned i = 0; i < listeners->m_count; i++)
        listeners->m_listeners[i]->Update();
    for (CVoiceNode *n = ((CVoiceList *)&m_voicePool)->m_head; n; n = n->m_next)
        ((SStreamVoiceNode *)n)->voice.Update();
    ((CAudioStreamPool *)&m_streams)->Update();
    m_player.Update(b, sfxVolume, time, d);
}

// FUNCTION: 0x001ca5a0 ?IsIdle@CSoundMgr@@QAE_NXZ
bool CSoundMgr::IsIdle()
{
    m_player.StopAll();
    CBankSlots *banks = (CBankSlots *)&m_banks;
    for (int i = 0; i < banks->m_count; i++) {
        banks->m_slots[i].m_address = 0;
        banks->m_slots[i].m_loaded = false;
    }
    banks->m_base = 0;
    CSlotTable *voices = (CSlotTable *)&m_voicePool;
    memset(voices->m_entries, 0, voices->m_count * 8);
    m_listeners.m_count = 0;
    m_openState = 0x18;
    return true;
}

// FUNCTION: 0x001ca620
void CSoundMgr::ReleaseEngine()
{
    CONV_STACK_THIS();
    m_listeners.Release();
    for (void **n = (void **)((CBankSlots *)&m_banks)->m_used; n; n = (void **)*n) {
    }
    RwListDestroy(((CBankSlots *)&m_banks)->m_loader);
    for (CVoiceNode *n = ((CVoiceList *)&m_voicePool)->m_head; n; n = n->m_next)
        ((SStreamVoiceNode *)n)->voice.Release();
    ((CAudioStreamPool *)&m_streams)->Shutdown();
}

// FUNCTION: 0x001ca680
// The engine base's own virtual 0 (CAudioMgrBase in audio/soundmgr.h): pauses the voices, the streams and the pool.
void CAudioMgrBase::Pause()
{
    CSoundMgr *m = (CSoundMgr *)this;
    ((CVoiceSlotPool *)&m->m_player)->SetPaused(true);
    struct Node { Node *next; int pad; CStreamVoice voice; };
    for (Node *n = (Node *)((CVoiceList *)&m->m_voicePool)->m_head; n; n = n->next) {
        if (n->voice.state > 2 && !n->voice.m_paused) {
            if (RwStreamGetState(n->voice.handle) == 6)
                n->voice.m_wasPlaying = 1;
            RwStreamSetState(n->voice.handle, 3);
            n->voice.state = 8;
            n->voice.m_paused = 1;
        }
    }
    ((CAudioStreamPool *)&m->m_streams)->SetPaused(true);
    m->m_pad2E05[0] = 1;
}

// FUNCTION: 0x001ca710
// The engine base's own virtual 1: the reverse of Pause.
void CAudioMgrBase::Resume()
{
    CSoundMgr *m = (CSoundMgr *)this;
    ((CVoiceSlotPool *)&m->m_player)->SetPaused(false);
    struct Node { Node *next; int pad; CStreamVoice voice; };
    for (Node *n = (Node *)((CVoiceList *)&m->m_voicePool)->m_head; n; n = n->next) {
        if (n->voice.state > 2 && n->voice.m_wasPlaying == 1) {
            RwStreamSetState(n->voice.handle, 2);
            n->voice.state = 6;
            n->voice.m_paused = 0;
        }
    }
    ((CAudioStreamPool *)&m->m_streams)->SetPaused(false);
    m->m_pad2E05[0] = 0;
}

// FUNCTION: 0x001ca780 ?IsPaused@CSoundMgr@@
// Returns the flag byte at +0x2E05.
bool CSoundMgr::IsPaused()
{
    return *((bool *)this + 0x2E05);
}
void LoadChannelLayer(void **handle, int *a, const unsigned char *obj, int *b, char *c, int p);

// FUNCTION: 0x001ca790
// Resets a one-shot channel and loads its first layer (and the second one for mode 2).
void CPlayerChannel::Init(int p, const unsigned char *obj, int mode)
{
    gain = 1.0f;
    sound = 0;
    state = 0;
    serial = 0;
    position = 0;
    fadeStep = 0;
    group = 0;
    flags = 0;
    pitch = 22000.0f;
    LoadChannelLayer(&handleA, &levelsA, obj, &streamA, &countA, p);
    const unsigned char *second = obj + 8;
    if (mode == 2) {
        LoadChannelLayer(&handleB, &levelsB, second, &streamB, &countB, p);
        return;
    }
    handleB = 0;
    levelsB = 0;
    countB = 0;
}

// RenderWare audio (cdecl, outside LTCG; placeholder names).
extern "C" void RwVoiceSetChannelLevel(void *voice, int channel, float level);   // 0x001F5A10

// FUNCTION: 0x001ca820
// Reads one layer of a sound object (two dwords: kind, parameter) into the channel's out-fields:
// opens it, wires the six channel levels (the sixth only when the kind is non-zero) and hands back the
// handle, the voice, the stream object and the extra level.
void LoadChannelLayer(void **handle, int *a, const unsigned char *obj, int *b, char *c, int p)
{
    struct SLayerParams { unsigned int flags; unsigned int param; int m08; const SVoiceMixBins *mixBins; float scale; };
    const unsigned int *o = (const unsigned int *)obj;
    SLayerParams params;
    RwaClassInitParams(RwaClassFindByUUID(0, kRwGuid36EA4C, 0), &params.flags);
    unsigned int kind = o[0];
    params.flags |= 0x1400000;
    params.scale = 0.5f;
    params.mixBins = &g_voiceMixBins;
    params.param = o[1];
    int h = RwaVoiceCreate(p, &params, 0, 0, 0);
    int stream;
    if (kind)
        stream = RwaMixDescCreate(1, 6);
    else
        stream = RwaMixDescCreate(1, 5);
    int r1 = RwaMixDescAddEntry(stream, 0, 1);
    int r2 = RwaMixDescAddEntry(stream, 0, 2);
    int r3 = RwaMixDescAddEntry(stream, 0, 3);
    int r4 = RwaMixDescAddEntry(stream, 0, 4);
    int r5 = RwaMixDescAddEntry(stream, 0, 5);
    char extraLevel;
    if (kind)
        extraLevel = (char)RwaMixDescAddEntry(stream, 0, kind);
    int voice = RwaMixLevelsCreate(stream);
    RwVoiceSetChannelLevel((void *)voice, r1, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r2, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r3, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r4, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r5, 1.0f);
    if (kind)
        RwVoiceSetChannelLevel((void *)voice, (unsigned char)extraLevel, 0.0f);
    RwaVoiceSetMixLevels((void *)h, voice);
    *handle = (void *)h;
    *a = voice;
    *b = stream;
    *c = extraLevel;
}

// A one-shot channel as PlaceVoice / StartChannel see it: CPlayerChannel with other types for some members.
struct SChannelRaw
{
    CSound       *sound;                // +0x00
    int           serial;               // +0x04
    int           position;             // +0x08
    float         gain;                 // +0x0C
    float         pitch;                // +0x10
    int           handleA;              // +0x14
    int           levelsA;              // +0x18
    int           streamA;              // +0x1C
    int           handleB;              // +0x20
    int           levelsB;              // +0x24
    int           streamB;              // +0x28
    unsigned char countA;               // +0x2C
    unsigned char countB;               // +0x2D
    unsigned char state;                // +0x2E
    char          fadeStep;             // +0x2F
    unsigned char group;                // +0x30
    unsigned char flags;                // +0x31
    char          pad32;
    unsigned char ignoreVolume;         // +0x33
};
typedef char CheckSize_SChannelRaw[sizeof(SChannelRaw) == 0x34 ? 1 : -1];

// RenderWare sound-handle calls of the channel set-up (cdecl, outside LTCG; placeholder names).
extern "C" void RwSoundSetVelocity(int handle, const float *v);    // 0x0020BC20
extern "C" void RwaVoiceSetMinDistance(int handle, float value);                 // 0x0020BC40
extern "C" void RwaVoiceSetMaxDistance(int handle, float value);                 // 0x0020BC60
extern "C" void RwSoundSetPan(int handle, float pan);              // 0x0020C290
extern "C" void RwSoundSetLooped(int handle, int looped);          // 0x0020BDC0
extern int g_channelSerial;                                        // 0x004A1EE8 (start counter)
// Next start serial (inlined into StartChannel 0x1CAE30 and StartVoice 0x1CC910).
static inline int NextChannelSerial() { return g_channelSerial++; }

// FUNCTION: 0x001ca9a0
// Re-places a playing channel from the cue's parameters: pitch, velocity, start offset, pan, channel
// levels and gain on both handles (a stereo cue has a second one). (voice and place are the channel and its
// CSoundParams; the declaration is the emitter code's view of the same two blocks.)
void __stdcall PlaceVoice(SVoice *voice, const SEmitterPlace *place)
{
    SChannelRaw *ch = (SChannelRaw *)voice;
    const CSoundParams *p = (const CSoundParams *)place;
    bool gainSet = false;
    float groupVol = g_streamGroupLevels[ch->group].volume;
    float level = g_streamGroupLevels[ch->group].master;
    if (p->m_frequency >= 0.0f)
        ch->pitch = p->m_frequency;
    float f;
    if (!(ch->flags & 0x10))
        f = ch->pitch * g_streamBasePitch * level;
    else
        f = ch->pitch * level;
    RwSoundSetFrequency(ch->handleA, f);
    if (p->m_vx != FLT_MIN || p->m_vy != FLT_MIN || p->m_vz != FLT_MIN)
        RwSoundSetVelocity(ch->handleA, &p->m_vx);
    if (p->m_voice != 0xFFFFFFFF) {
        CSoundFormat fmt = p->m_sound->m_data->m_format;
        unsigned int length = (unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (p->m_voice < length)
            RwSoundSetPosition((void *)ch->handleA, p->m_voice);
    }
    if (p->m_pan != FLT_MIN)
        RwSoundSetPan(ch->handleA, p->m_pan);
    if (ch->handleB) {
        RwSoundSetFrequency(ch->handleB, f);
        if (p->m_vx != FLT_MIN || p->m_vy != FLT_MIN || p->m_vz != FLT_MIN)
            RwSoundSetVelocity(ch->handleB, &p->m_vx);
        if (p->m_voice != 0xFFFFFFFF && p->m_voice < ((CSoundFormatHolder *)p->m_sound)->FormatTime())
            RwSoundSetPosition((void *)ch->handleB, p->m_voice);
        if (p->m_pan != FLT_MIN)
            RwSoundSetPan(ch->handleB, p->m_pan);
    }
    if (p->m_channelPan != FLT_MIN) {
        float a = Sin((p->m_channelPan + 3.0f) * 0.785398185f);
        float b = Sin((p->m_channelPan + 1.0f) * 0.785398185f);
        RwVoiceSetChannelLevel((void *)ch->levelsA, ch->countA, a);
        if (ch->handleB)
            RwVoiceSetChannelLevel((void *)ch->levelsB, ch->countB, b);
    }
    float v;
    if (p->m_gain >= 0.0f) {
        ch->gain = p->m_gain;
        gainSet = true;
    }
    {
        if (!ch->ignoreVolume)
            v = ch->gain * g_engineVolumeScale * groupVol;
        else
            v = ch->gain * groupVol;
        if (v < 0.0f)
            v = 0.0f;
        else if (v > 1.0f)
            v = 1.0f;
        v *= 0.375f;
        RwDspSetValueF(ch->handleA, v);
        if (ch->handleB)
            RwDspSetValueF(ch->handleB, v);
    }
    if (p->m_volume >= 0.0f && !gainSet)
        ch->gain = p->m_volume;
    if (!gainSet) {
        if (!ch->ignoreVolume)
            v = ch->gain * g_engineVolumeScale * groupVol;
        else
            v = ch->gain * groupVol;
        if (v < 0.0f)
            v = 0.0f;
        else if (v > 1.0f)
            v = 1.0f;
        RwDspSetValueF(ch->handleA, v);
        if (ch->handleB)
            RwDspSetValueF(ch->handleB, v);
    }
}
void PoolStreamUpdate(CPoolStream *stream);

// FUNCTION: 0x001cad10
void CPlayerChannel::Update()
{
    if (state != 2) {
        unsigned char grp = (unsigned char)group;
        float vol = g_streamGroupLevels[grp].volume;
        float master = g_streamGroupLevels[grp].master;
        if (flags & 0x10) {
            RwSoundSetFrequency((int)handleA, master * pitch);
            if (handleB)
                RwSoundSetFrequency((int)handleB, master * pitch);
        } else {
            RwSoundSetFrequency((int)handleA, g_streamBasePitch * master * pitch);
            if (handleB)
                RwSoundSetFrequency((int)handleB, g_streamBasePitch * master * pitch);
        }
        float g = gain;
        if (!ignoreVolume)
            g = gain * g_engineVolumeScale;
        g = g * vol;
        if (g < 0.0f)
            g = 0.0f;
        else if (g > 1.0f)
            g = 1.0f;
        RwDspSetValueF((int)handleA, g);
        if (handleB)
            RwDspSetValueF((int)handleB, g);
    }
    PoolStreamUpdate((CPoolStream *)this);
}

// FUNCTION: 0x001cae30
// Starts the cue `params` on the channel: detaches what the handles played, sets the pitch, gain, ranges,
// velocity and start offset on both handles (a stereo cue has a second one) and leaves the channel idle.
void __stdcall StartChannel(CPlayerChannel *channel, const CSoundParams *params, int unused)
{
    SChannelRaw *ch = (SChannelRaw *)channel;
    ch->serial = NextChannelSerial();
    ch->group = params->m_priority;
    unsigned char kept = ch->flags & 1;
    ch->flags = kept;
    CSound *sound = params->m_sound;
    ch->sound = sound;
    RwSoundDetachHandle((void *)ch->handleA, (int)sound->m_data);
    if (ch->handleB)
        RwSoundDetachHandle((void *)ch->handleB, (int)sound->m_data);
    float level = g_streamGroupLevels[ch->group].master;
    float groupVol = g_streamGroupLevels[ch->group].volume;
    RwSoundSetLooped(ch->handleA, params->m_looped);
    if (ch->handleB)
        RwSoundSetLooped(ch->handleB, params->m_looped);
    if (params->m_frequency >= 0.0f)
        ch->pitch = params->m_frequency;
    else
        ch->pitch = (float)ch->sound->m_data->m_sampleRate;
    float f = g_streamBasePitch * ch->pitch * level;
    RwSoundSetFrequency(ch->handleA, f);
    if (ch->handleB)
        RwSoundSetFrequency(ch->handleB, f);
    if (params->m_volume >= 0.0f)
        ch->gain = params->m_volume;
    else
        ch->gain = 0.0f;
    ch->ignoreVolume = params->m_ignoreVolumeOption;
    float v;
    if (ch->ignoreVolume)
        v = groupVol;
    else
        v = g_engineVolumeScale * groupVol;
    v *= ch->gain;
    float clamped;
    if (v < 0.0f) {
        clamped = 0.0f;
    } else {
        clamped = kUnity;
        if (!(v > clamped))
            clamped = v;
    }
    RwDspSetValueF(ch->handleA, clamped);
    if (ch->handleB)
        RwDspSetValueF(ch->handleB, clamped);
    if (params->m_minDistance == FLT_MIN) {
        RwaVoiceSetMinDistance(ch->handleA, 10.0f);
        if (ch->handleB)
            RwaVoiceSetMinDistance(ch->handleB, 10.0f);
    } else {
        RwaVoiceSetMinDistance(ch->handleA, params->m_minDistance);
        if (ch->handleB)
            RwaVoiceSetMinDistance(ch->handleB, params->m_minDistance);
    }
    if (params->m_maxDistance == FLT_MIN) {
        RwaVoiceSetMaxDistance(ch->handleA, 50.0f);
        if (ch->handleB)
            RwaVoiceSetMaxDistance(ch->handleB, 50.0f);
    } else {
        RwaVoiceSetMaxDistance(ch->handleA, params->m_maxDistance);
        if (ch->handleB)
            RwaVoiceSetMaxDistance(ch->handleB, params->m_maxDistance);
    }
    if (params->m_vx != FLT_MIN || params->m_vy != FLT_MIN || params->m_vz != FLT_MIN) {
        RwSoundSetVelocity(ch->handleA, &params->m_vx);
        if (ch->handleB)
            RwSoundSetVelocity(ch->handleB, &params->m_vx);
    } else {
        float zero[3] = { 0.0f, 0.0f, 0.0f };
        RwSoundSetVelocity(ch->handleA, zero);
        int handleB = ch->handleB;
        if (handleB)
            RwSoundSetVelocity(handleB, zero);
    }
    if (params->m_voice != 0xFFFFFFFF) {
        CSoundFormat fmt = params->m_sound->m_data->m_format;
        unsigned int length =(unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (params->m_voice < length) {
            RwSoundSetPosition((void *)ch->handleA, params->m_voice);
            if (ch->handleB)
                RwSoundSetPosition((void *)ch->handleB, params->m_voice);
        }
    }
    RwDspSetPosition(ch->handleA, (const CVec3f *)params);
    RwSoundSetPan(ch->handleA, 0.0f);
    RwSoundStopHandle((void *)ch->handleA, 1);
    if (ch->handleB) {
        RwDspSetPosition(ch->handleB, (const CVec3f *)params);
        RwSoundSetPan(ch->handleB, 0.0f);
        RwSoundStopHandle((void *)ch->handleB, 1);
    }
    ch->state = 0;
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
void PoolStreamUpdate(CPoolStream *stream);

// FUNCTION: 0x001cb250
void PoolStreamSetPaused(CPoolStream *stream, bool paused)
{
    struct Raw { char pad[0x2E]; unsigned char state; unsigned char phase; };
    Raw *r = (Raw *)stream;
    switch (r->state) {
    case 2:
        if (!paused) {
            r->state = 3;
            PoolStreamUpdate(stream);
            return;
        }
        break;
    case 0:
        if (paused == 1) {
            r->state = 1;
            PoolStreamUpdate(stream);
            return;
        }
        break;
    case 3:
        if (paused) {
            r->phase = 5 - r->phase;
            r->state = 1;
            PoolStreamUpdate(stream);
            return;
        }
        break;
    case 1:
        if (paused != 1) {
            r->phase = 5 - r->phase;
            r->state = 3;
        }
        break;
    }
    PoolStreamUpdate(stream);
}

// Pause state machine of a pool slot: state 0 idle/playing, 1 pausing, 2 paused, 3 resuming
// (the byte after it counts the fade phase).
// FUNCTION: 0x001cb2d0
// Per-tick state machine of a one-shot channel's fade: state 1 fades out over five ticks (then
// remembers the playback position and stops the handles), state 3 fades back in.
void PoolStreamUpdate(CPoolStream *stream)
{
    CPlayerChannel *c = (CPlayerChannel *)stream;
    switch (c->state) {
    case 3:
        if (!(c->flags & 8)) {
            c->state = 0;
            return;
        }
        if (c->fadeStep == 0) {
            RwSoundStopHandle(c->handleA, 1);
            RwSoundSetPosition(c->handleA, c->position);
            if (c->handleB) {
                RwSoundStopHandle(c->handleB, 1);
                RwSoundSetPosition(c->handleB, c->position);
            }
        }
        if ((unsigned char)c->fadeStep < 5 && ((CSoundHandle *)c)->IsActive()) {
            float g = RwSoundGetGain(c->handleA);
            float fade = (float)(unsigned char)c->fadeStep * kFifth;
            float v = fade * g;
            RwDspSetValueF((int)c->handleA, v);
            if (c->handleB)
                RwDspSetValueF((int)c->handleB, v);
            c->fadeStep++;
            return;
        }
        c->state = 0;
        c->fadeStep = 0;
        return;
    case 1:
        if ((unsigned char)c->fadeStep < 5) {
            if (RwSoundHandleBusy(c->handleA)) {
                float g = RwSoundGetGain(c->handleA);
                float v = (1.0f - (float)(unsigned char)c->fadeStep * kFifth) * g;
                RwDspSetValueF((int)c->handleA, v);
                if (c->handleB)
                    RwDspSetValueF((int)c->handleB, v);
                c->fadeStep++;
                return;
            }
            c->fadeStep = 0;
            RwSoundStopHandle(c->handleA, 0);
            if (c->handleB)
                RwSoundStopHandle(c->handleB, 0);
            unsigned char f = c->flags & ~8;
            c->state = 2;
            c->flags = f;
            return;
        }
        c->flags |= 8;
        c->position = RwSoundGetPosition(c->handleA);
        RwSoundStopHandle(c->handleA, 0);
        if (c->handleB)
            RwSoundStopHandle(c->handleB, 0);
        c->state = 2;
        c->fadeStep = 0;
        return;
    }
}

// A voice-pool element (0x198 bytes, placeholder names; the pool node's payload).
struct SPoolElem
{
    char  m_pad00[0x130];
    void *m_table;                      // +0x130 onlineAlloc(count * 0x38)
    int   m_slotId, m_memorySize;
    int   m_count;                      // +0x13C
    int   m_numVoices;
    int   m_handle[2];                  // +0x144
    int   m_info[2];                    // +0x14C
    char  m_pad154[8];
    float m_levels[2];                  // +0x15C volumes of the stream's voices
    int   m_164;
    char  m_pad168[4];
    int   m_stream;                        // +0x16C RwaStreamCreate result
    int   m_state;
    int   m_part[6];                    // +0x174 RwaMixDescAddEntry results
    char  m_pad18c[8];
    bool  m_open, m_paused, m_wasPlaying;
};

struct SZeroPair
{
    int a, b;
    SZeroPair() { a = 0; b = 0; }
};
static inline void ZeroPair(int *pair) { SZeroPair z; *(SZeroPair *)pair = z; }

// FUNCTION: 0x001cb480 PoolElemInit
// Initialises a voice-pool element: effects block, tables and the two RenderWare handles. m_stream must be stored
// through a pointer local.
void PoolElemInit(int effects, int scaled, SPoolElem *elem)
{
    int *effectsOut = &elem->m_stream;
    *effectsOut = RwaStreamCreate(effects, 0, 0, 0, 0);
    elem->m_levels[0] = 0.0f;
    elem->m_levels[1] = 0.0f;
    elem->m_table = g_onlineAlloc(0x38 * scaled, 0);
    elem->m_count = scaled;
    elem->m_open = false;
    elem->m_state = 0;
    elem->m_paused = false;
    elem->m_wasPlaying = false;
    elem->m_slotId = 0;
    elem->m_memorySize = 0;
    elem->m_numVoices = 0;
    elem->m_164 = 0;
    memset(elem->m_info, 0, sizeof(elem->m_info));
    memset(elem->m_handle, 0, sizeof(elem->m_handle));
    for (int i = 0; i < 2; i++) {
        int h = RwaMixDescCreate(1, 6);
        elem->m_handle[i] = h;
        elem->m_part[0] = RwaMixDescAddEntry(h, 0, 1);
        elem->m_part[1] = RwaMixDescAddEntry(h, 0, 2);
        elem->m_part[2] = RwaMixDescAddEntry(h, 0, 3);
        elem->m_part[3] = RwaMixDescAddEntry(h, 0, 4);
        elem->m_part[4] = RwaMixDescAddEntry(h, 0, 5);
        elem->m_part[5] = RwaMixDescAddEntry(h, 0, 6);
        elem->m_info[i] = RwaMixLevelsCreate(h);
    }
}

// The stream voice as 0x1CB5B0 / 0x1CB6C0 / 0x1CB7E0 see it.
struct SStreamVoiceFile
{
    char path[0x100];                   // +0x000 file name (path separators as backslashes)
    void *self;                         // +0x100
    int  m104, m108, m10c, m110, m114, m118, m11c, m120, m124, m128, m12c;
    int  m130, m134, m138;
    char pad13c[0x164 - 0x13C];
    struct SOwner { char pad00[0x54]; float level; } *owner;   // +0x164
    float fade;                         // +0x168
    int  handle;                        // +0x16C
    int  state;                         // +0x170
    char pad174[0x190 - 0x174];
    int  m190;                          // +0x190
    char m194;                          // +0x194 stream opened
    char m195;
    char m196;
};


// FUNCTION: 0x001cb5b0
// Opens the file `path` for the stream once its RenderWare stream is free; true when it is ready to play.
bool CStreamVoice::OpenFile(const char *path, int b)
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    m_paused = 0;
    m_wasPlaying = 0;
    m_streamGroup = 0;
    flags18D = 0;
    int st = RwStreamGetState(handle);
    if (!v->m194) {
        if (st != 9)
            return false;
        strncpy(v->path, path, 0x100);
        for (char *p = v->path; *p; p++) {
            if (*p == '/')
                *p = '\\';
        }
        int c138 = v->m138;
        int c134 = v->m134;
        int c130 = v->m130;
        v->m114 = c134;
        v->m11c = c138;
        v->m104 = 1;
        v->m10c = 0;
        v->m110 = 0;
        v->m108 = 0;
        v->m118 = c130;
        v->m120 = 0;
        v->m128 = b;
        v->m12c = 0;
        v->m124 = 1;
        // The self link must be stored inside the argument expression.
        RwaStreamOpen(handle, (*(int *)&v->self = (int)v, (int)&v->self));
        state = 1;
        v->m194 = 1;
    }
    return st == 3;
}

// FUNCTION: 0x001cb6c0
// Opens the file and reads its beginning so that it can start at once: called every frame until it returns true.
bool CFeStreamVoice::Open(const char *path, int a, int b, int c)
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    m_paused = 0;
    m_wasPlaying = 0;
    v->fade = -1.0f;
    if (!v->m194) {
        OpenFile(path, b);
        return false;
    }
    switch (RwStreamGetState(handle)) {
    case 6:
        RwStreamSetState(handle, 1);
        state = 1;
        return false;
    case 5: {
        SRwStreamQuery q;
        state = 2;
        GetPlayingInfo((float *)&a, &b);
        q.value = 0;
        q.mode = 3;
        q.flag = 1;
        RwStreamQuery(handle, &q);
        v->m190 = q.count;
        AttachVoices(c);
        return true;
    }
    case 3:
        state = 1;
        RequestData(a, c);
        RwStreamSetState(handle, 3);
        break;
    }
    return false;
}

// FUNCTION: 0x001cb7e0
void CStreamVoice::Update()
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    if (!v->m194)
        return;
    int st = RwStreamGetState(handle);
    if (st == 9 || st == 2 || st == 0)
        return;
    switch (state) {
    case 1:
        v->fade = -1.0f;
        if (st == 5) {
            state = 2;
            ApplyVolume();
            return;
        }
        break;
    case 8:
        if (st == 5) {
            state = 7;
            ApplyVolume();
            return;
        }
        break;
    case 6:
        if (v->owner) {
            SRwStreamInfo info;
            info.mode = 3;
            info.flag = 1;
            RwStreamGetInfo(handle, &info);
            v->owner->level = info.level;
        }
    case 5:
        if (st == 3)
            state = 4;
        break;
    }
    ApplyVolume();
}

// FUNCTION: 0x001cb900
bool CStreamVoice::Close()
{
    struct Raw { char active; char pad01[0x13F]; int count; char pad144[0x10]; void *items[1]; };
    Raw *r = (Raw *)this;
    for (int i = 0; i < r->count; i++)
        RwaVoiceSetMixLevels(r->items[i], 0);
    r->count = 0;
    RwStreamSetState(handle, 1);
    RwaStreamOpen(handle, 0);
    m_open = false;
    state = 0;
    m_wasPlaying = 0;
    r->active = 0;
    return true;
}

// FUNCTION: 0x001cb970
void CStreamVoice::Release()
{
    RwAudioFree((void *)handle, 0, 0);
    int *p = m_voices;                  // p[-2] is the voice's entry of m_mixers
    int n = 2;
    do {
        RwHandleRelease(*p);
        *p = 0;
        p[-2] = 0;
        p++;
        n--;
    } while (n);
    m_slotId = 0;
    handle = 0;
    m_open = false;
    state = 0;
    g_onlineFree(m_table);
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

// FUNCTION: 0x001cba10
// Does not fade anything, in spite of its name: starts the open stream, or lets a paused one go on. `flag`: it repeats.
void FadeOutStream(CStreamVoice *voice, int unused, bool flag)
{
    if (voice->state == 6) {
        voice->m_paused = 0;
        return;
    }
    RwaStreamSetLooped(voice->handle, flag != 0);
    RwStreamSetState(voice->handle, 2);
    voice->state = 6;
    voice->ApplyVolume();
    voice->m_paused = 0;
}

// FUNCTION: 0x001cba60
// Sends the volume of each voice (its own times its group's) and of the whole stream to RenderWare Audio.
void CStreamVoice::ApplyVolume()
{
    if (RwStreamGetState(handle) == 6 || RwStreamGetState(handle) == 5) {
        float base = (flags18D & 0x10) ? 1.0f : g_streamBasePitch;
        float groupVol = g_streamGroupLevels[m_streamGroup].volume;
        float master = g_streamGroupLevels[m_streamGroup].master;
        for (unsigned i = 0; i < (unsigned)m_numLevels; i++) {
            SRwVoiceLevel q;
            q.index = i;
            q.level = m_levels[i] * groupVol;
            RwStreamSetVoiceLevel(handle, &q);
        }
        RwStreamSetVolume(handle, master * base);
    }
}

// FUNCTION: 0x001cbb50
bool CStreamVoice::GetPlayingInfo(float *level, int *value)
{
    int s = RwStreamGetState(handle);
    if (s >= 5 && s <= 6) {
        SRwStreamInfo info;
        info.mode = 3;
        info.flag = 1;
        RwStreamGetInfo(handle, &info);
        *level = info.level;
        *value = info.value;
        return true;
    }
    return false;
}

// FUNCTION: 0x001cbbc0
void CStreamVoice::RequestData(unsigned remaining, int value)
{
    SRwStreamQuery q;
    struct { int value, mode, count, flag; } r;      // the request block is the query without its output
    SRwVoiceQuery vq;
    SRwStreamRequest req;
    q.value = value;
    q.mode = 3;
    q.flag = 2;
    RwStreamQuery(handle, &q);
    while ((unsigned)q.pad08 <= remaining) {
        vq.zero = 0;
        vq.index = 0;
        RwStreamGetVoice(handle, &vq);
        int dst = RwaVoiceGetWave(vq.voice);
        int chunk = m_memorySize / m_numPieces;
        remaining -= RwaWaveGetSamplesFromBytes(dst + 0x10, chunk - chunk % 0x24);
    }
    req.query = (SRwStreamQuery *)&r;
    req.one = 1;
    r.mode = 3;
    r.value = value;
    r.flag = 2;
    r.count = remaining;
    RwStreamRequest(handle, &req);
}

// The stream voice as 0x1CBCA0 / 0x1CBD50 see it.
struct SStreamVoiceRaw
{
    char pad000[0x140];
    int  count;                         // +0x140 voices of the stream
    char pad144[8];
    int  voices[2];                     // +0x14C RenderWare voice handles
    int  outs[2];                       // +0x154
    char pad15c[0x16C - 0x15C];
    int  handle;                        // +0x16C
    int  state;                         // +0x170
    int  channel[6];                    // +0x174 channel ids (levels: b b c c d e)
    int  m_pad190;
};

// FUNCTION: 0x001cbca0
// How loud voice `a` (-1: every voice) is in the front, rear, centre and low-frequency loudspeakers.
void CStreamVoice::SetMixLevels(int a, float b, float c, float d, float e)
{
    SStreamVoiceRaw *v = (SStreamVoiceRaw *)this;
    int end;
    if (a == -1) {
        end = v->count;
        a = 0;
    } else {
        end = a + 1;
    }
    for (; a < end; a++) {
        int voice = v->voices[a];
        RwVoiceSetChannelLevel((void *)voice, v->channel[0], b);
        RwVoiceSetChannelLevel((void *)voice, v->channel[1], b);
        RwVoiceSetChannelLevel((void *)voice, v->channel[2], c);
        RwVoiceSetChannelLevel((void *)voice, v->channel[3], c);
        RwVoiceSetChannelLevel((void *)voice, v->channel[4], d);
        RwVoiceSetChannelLevel((void *)voice, v->channel[5], e);
    }
}

// FUNCTION: 0x001cbd50
void CStreamVoice::AttachVoices(int a)
{
    SStreamVoiceRaw *v = (SStreamVoiceRaw *)this;
    SRwStreamQuery q;
    q.value = a;
    q.mode = 3;
    q.flag = 2;
    RwStreamQuery(v->handle, &q);
    v->count = q.count;
    for (int i = 0; i < v->count; i++) {
        SRwVoiceQuery vq;
        vq.zero = 0;
        vq.index = i;
        RwStreamGetVoice(v->handle, &vq);
        v->outs[i] = vq.voice;
        RwaVoiceSetMixLevels((void *)vq.voice, v->voices[i]);
    }
    SetMixLevels(-1, 1.0f, 0.708f, 0.0f, 0.125f);
}

// Raw view of the voice pool the init below fills (CSoundMgr+0x2DC4, 0x38 bytes).
struct SVoicePoolView
{
    CPool       nodes;                  // +0x00 the node pool
    CPool      *m_nodes;                // +0x14 (= &nodes)
    SPoolNode  *m_active;               // +0x18 nodes handed out
    int         m_count;                // +0x1C
    int         m_sliceSize;
    void       *m_table;                // +0x24 count * 8 bytes
    int         m_wholeSlotId;
    void       *m_mem;                  // +0x2C node storage
    int         m_soleVoice;
};

// FUNCTION: 0x001cbe00
// Creates the pool of `count` voices for streamed files: every voice is taken once to set it up, then all go back to
// the free list.
void CVoicePool::Init(int count, void *effects, int unitScale)
{
    CONV_STACK_THIS();
    SVoicePoolView *v = (SVoicePoolView *)this;
    int bytes = count * 0x1a0 + 0x10;
    void *mem = g_onlineAlloc(bytes, 0);
    v->m_mem = mem;
    v->nodes.Init(0x198, 0x10, count, 0, mem, bytes);
    v->m_nodes = &v->nodes;
    v->m_active = 0;
    for (int i = count; i > 0; i--) {
        SPoolNode *node = v->m_nodes->m_free;
        if (node) {
            v->m_nodes->m_free = node->m_next;
            if (node->m_next)
                node->m_next->m_prev = 0;
            SPoolNode *act = v->m_active;
            if (!act) {
                node->m_next = 0;
            } else {
                node->m_next = act;
                act->m_prev = node;
            }
            v->m_active = node;
        }
        PoolElemInit((int)effects, count * unitScale, (SPoolElem *)(node + 1));
    }
    v->m_count = count;
    int size = v->m_count << 3;         // must be read from the member, into a local of its own
    v->m_table = g_onlineAlloc(size, 0);
    memset(v->m_table, 0, v->m_count << 3);
    SPoolNode *&active = v->m_active;   // must stay a reference
    SPoolNode *head = active;
    if (head) {
        SPoolNode *tail = head;
        while (tail->m_next)
            tail = tail->m_next;
        SPoolNode *free = v->m_nodes->m_free;
        tail->m_next = free;
        if (free)
            free->m_prev = tail;
        v->m_nodes->m_free = head;
        v->m_active = 0;
    }
    v->m_soleVoice = 0;
}

// A pooled voice as the pool's Release sees it: the list node starts 8 bytes before it.
struct SVoiceNode { SVoiceNode *next; SVoiceNode *prev; };
struct SVoiceRaw { char pad00[0x134]; int slotId; int memorySize; };      // +0x134 slot in the pool's table
struct SVoiceFree { char pad[0x10]; SVoiceNode *head; };
struct SPoolSlot { int id; bool used; char pad05[3]; };
struct SPoolRaw
{
    char        pad00[0x14];
    SVoiceFree *free;                   // +0x14
    SVoiceNode *head;                   // +0x18
    int         count;                  // +0x1C
    int         sliceSize;                   // +0x20 per-slot size (Acquire)
    SPoolSlot  *slots;                  // +0x24
    int         wholeSlotId;                   // +0x28
    char        pad2c[4];
    int         soleVoice;                   // +0x30 nonzero: every slot is released together
};

// FUNCTION: 0x001cc010
// Gives a stream voice back: its slot in the table is free again and its node goes to the free list.
void CVoicePool::Release(CStreamVoice *voice)
{
    SPoolRaw *p = (SPoolRaw *)this;
    SVoiceRaw *v = (SVoiceRaw *)voice;
    if (p->soleVoice) {
        for (int i = 0; i < p->count; i++)
            p->slots[i].used = false;
        p->soleVoice = 0;
    } else {
        int id = v->slotId;
        for (int i = 0; i < p->count; i++) {
            if (p->slots[i].id == id) {
                p->slots[i].used = false;
                break;
            }
        }
    }
    v->slotId = 0;
    v->memorySize = 0;
    SVoiceNode *node = (SVoiceNode *)((char *)voice - 8);
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev) {
        node->prev->next = node->next;
        node->prev = 0;
    } else {
        p->head = node->next;
    }
    SVoiceNode *old = p->free->head;
    node->next = old;
    if (old)
        old->prev = node;
    p->free->head = node;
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

// The same as HexDigitValue 0x1CC230, for BuildLangDir, which must expand it.
static __forceinline bool HexDigitValueInline(char c, unsigned char *out)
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

// FUNCTION: 0x001cc130
// Copies `name` to `buf` and replaces its character at index `a` (a base-36 digit d) by a variant
// digit: the count is the digit at index `b` (0 counts as 1); mode 1 = (d + 1) % count, mode 2 = a
// random variant (g_soundRandom) % count, else d. d > count forces mode 0. An invalid digit at `a`
// writes `a` itself; an invalid one at `b` keeps d. Digits >= 36 leave the character as it is.
void BuildLangDir(char *buf, unsigned char a, unsigned char b, const char *name, int p4)
{
    CONV_STACK(buf); CONV_STACK(a); CONV_STACK(b);
    unsigned char d;
    if (HexDigitValueInline(name[a], &d)) {
        unsigned char c;
        if (HexDigitValueInline(name[b], &c)) {
            if (c == 0)
                c = 1;
            if (d > c)
                p4 = 0;
            switch (p4) {
            case 1:
                d = (unsigned char)((d + 1) % c);
                break;
            case 2:
                d = (unsigned char)((unsigned)g_soundRandom.Int() % c);
                break;
            }
        }
    } else {
        // MATCH_VOLATILE: the game reads the parameter again here.
        d = *(MATCH_VOLATILE unsigned char *)&a;
    }
    // strcpy(buf, name), written out. matching: the equal arms are one more use of name inside the loop (no
    // instruction), which gives name ESI and p4 EBX
    const char *s = name;
    char *t = buf;
    char ch;
    do {
        ch = name ? *s : *s;
        *t = ch;
        s++;
        t++;
    } while (ch);
    if (d >= 10 && d < 36)
        buf[a] = (char)(d + 'A' - 10);
    else if (d <= 10)
        buf[a] = (char)(d + '0');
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

// FUNCTION: 0x001cc260
void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int p4)
{
    char lang[0x100];
    BuildLangDir(lang, g_audioLangA, g_audioLangB, name, p4);
    sprintf(out, "%s%s%s", dir, lang, ext);
}

// FUNCTION: 0x001cc2c0
// The zero store is written before the 1.0 store, after the int/byte stores; the scheduler still emits 1.0 first.
void InitPoolVoice(CPoolVoice *voice, const SVoiceInitCfg *cfg)
{
    struct SRaw
    {
        char  b00;
        char  pad01[3];
        int   h04, h08, h0c, m10, m14, m18;
        float f1c, f20, f24, f28;
        char  pad2c[0x30 - 0x2C];
        float f30;
        char  b34, b35, b36, b37, b38, b39, b3a, b3b, b3c, b3d;
    };
    SRaw *v = (SRaw *)voice;
    v->m10 = 0;
    v->b34 = 0;
    v->m14 = 0;
    v->m18 = 0;
    v->b35 = 0;
    v->b36 = 0;
    v->f30 = 0.0f;
    v->f1c = 1.0f;
    v->f20 = 22000.0f;
    v->f24 = 0.0f;
    v->f28 = 0.0f;
    v->b37 = 0;
    v->h0c = RwaSoundCreate(0, 0, 0, 0, 0);
    v->h04 = RwaMixDescCreate(1, 7);
    v->b38 = (char)RwaMixDescAddEntry(v->h04, 0, cfg->m_bin10);
    v->b39 = (char)RwaMixDescAddEntry(v->h04, 0, cfg->m_bin14);
    v->b3a = (char)RwaMixDescAddEntry(v->h04, 0, cfg->m_bin20);
    v->b3b = (char)RwaMixDescAddEntry(v->h04, 0, cfg->m_bin24);
    v->b3c = (char)RwaMixDescAddEntry(v->h04, 0, cfg->m_bin18);
    v->b3d = (char)RwaMixDescAddEntry(v->h04, 0, cfg->m_bin1c);
    RwaMixDescAddEntry(v->h04, 0, 8);
    v->h08 = RwaMixLevelsCreate(v->h04);
    if (cfg->m_surround)
        RwaSoundSetMixLevels(v->h0c, v->h08);
    ((CVoice *)voice)->SetMixLevels(1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0);
    v->b00 = 0;
}

// RenderWare sound-object parameter calls (cdecl, outside LTCG; placeholder names).
extern "C" void RwSoundSetParam(void *handle, int param, int flag, float value);   // 0x001FBB40

// The pooled voice as 0x1CCED0 sees it.
struct SPoolSoundRaw
{
    char          pad00[0x60];
    void         *handle;               // +0x60
    int           mix;                  // +0x64 its mix levels, 0 = none
    char          pad68[4];
    int           value;                // +0x6C
    char          pad70[8];
    float         frequency;                 // +0x78
    char          pad7C[0x85 - 0x7C];
    unsigned char volume;               // +0x85
    char          pad86[0x8A - 0x86];
    unsigned char flags;                // +0x8A bit 1: fading voice
};

// A voice as 0x1CC700 sees it (CVoice placeholder fields).
struct SVoiceUpd
{
    char           pad00[0x0C];
    SPoolSoundRaw *sound;               // +0x0C
    char           pad10[0x1C - 0x10];
    float          volume;                // +0x1C
    float          frequency;                // +0x20
    float          releaseLeft;                // +0x24 release time left
    float          releaseTime;                // +0x28 release time
    char           pad2C[4];
    float          fade;                // +0x30 fade-out time left
    unsigned char  state;               // +0x34
    char           pad35;
    unsigned char  group;               // +0x36 stream group
    unsigned char  flags;               // +0x37
    char           pad38[0x3F - 0x38];
    unsigned char  b3f;                 // +0x3F
};

// RenderWare sound-object vector parameter (cdecl, outside LTCG; placeholder name).
extern "C" void RwSoundSetVec(void *handle, int param, int flag, const float *v);   // 0x001FBAE0

// The playing voice and its sound object as 0x1CC3E0 sees them.
struct SSetSoundRaw
{
    char          pad00[0x30];
    CVec3f        pos;                  // +0x30
    CVec3f        vel;                  // +0x3C
    char          pad48[0x60 - 0x48];
    void         *handle;               // +0x60
    char          pad64[8];
    int           value;                // +0x6C
    char          pad70[8];
    float         frequency;                 // +0x78
    float         m_minDist;            // +0x7C
    float         m_maxDist;            // +0x80
    char          pad84;
    unsigned char volume;               // +0x85
};
struct SSetVoiceRaw
{
    char           started;             // +0x00
    char           pad01[0x0B];
    SSetSoundRaw  *sound;               // +0x0C
    char           pad10[0x0C];
    float          volume;              // +0x1C
    float          frequency;                // +0x20
    char           pad24[8];
    float          maxDistance;                // +0x2C
    char           pad30[6];
    unsigned char  group;               // +0x36
    unsigned char  flags;               // +0x37 bit 4: owned by a cue, bit 5: updated, bit 7: restart
    char           pad38[6];
    unsigned char  priority;            // +0x3E
    unsigned char  noScale;             // +0x3F
};
void PoolVoiceUpdate(CPoolVoice *voice);

// FUNCTION: 0x001cc3e0 ?SetParams@CVoice@@QAEXPBUCSoundParams@@@Z
// Gives a playing voice new parameters: pitch, volume, distances, velocity and position; the ones that are not set in
// `params` stay as they are. `out` must stay one variable for all values that go to the handle.
void CVoice::SetParams(const CSoundParams *params)
{
    SSetVoiceRaw *v = (SSetVoiceRaw *)this;
    float groupVol = g_streamGroupLevels[v->group].volume;
    float level = g_streamGroupLevels[v->group].master;
    if (IsPlaying()) {
        if (v->priority < g_audioLangC)
            v->priority++;
        if (params->m_minDistance != FLT_MIN) {
            v->sound->m_minDist = params->m_minDistance;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, 4, 1, params->m_minDistance);
        }
        if (params->m_maxDistance != FLT_MIN) {
            v->sound->m_maxDist = params->m_maxDistance;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, 5, 1, params->m_maxDistance);
            v->maxDistance = params->m_maxDistance;
        }
        if (params->m_frequency >= 0.0f)
            v->frequency = params->m_frequency;
        float out;
        void *handle;
        if (0x10 & v->flags) {
            v->sound->frequency = v->frequency * level;
            handle = v->sound->handle;
            if (handle) {
                out = v->frequency * level;
                RwSoundSetParam(handle, 6, 1, out);
            }
        } else {
            float base = g_streamBasePitch;
            v->sound->frequency = level * (v->frequency * base);
            handle = v->sound->handle;
            if (handle) {
                out = level * (v->frequency * base);
                RwSoundSetParam(handle, 6, 1, out);
            }
        }
        if (params->m_volume >= 0.0f) {
            float requested = params->m_volume;
            v->volume = requested;
            v->volume = requested < 0.0f ? 0.0f : (requested > 1.0f ? 1.0f : requested);
        }
        if (!v->noScale)
            out = v->volume * g_engineVolumeScale;
        else
            out = v->volume;
        out *= groupVol;
        if (out < 0.0f)
            out = 0.0f;
        else if (out > 1.0f)
            out = 1.0f;
        v->sound->volume = (unsigned char)(unsigned)(out * 255.0f);
        handle = v->sound->handle;
        if (handle)
            RwSoundSetParam(handle, 7, 1, out);
        if (params->m_vx != FLT_MIN || params->m_vy != FLT_MIN || params->m_vz != FLT_MIN) {
            v->sound->vel = *(const CVec3f *)&params->m_vx;
            if (v->sound->handle)
                RwSoundSetVec(v->sound->handle, 1, 1, &params->m_vx);
        }
        if (params->m_x != FLT_MIN || params->m_y != FLT_MIN || params->m_z != FLT_MIN) {
            v->sound->pos = params->m_pos;
            if (v->sound->handle)
                RwSoundSetVec(v->sound->handle, 0, 1, &params->m_x);
        }
        if (params->m_voice != 0xFFFFFFFF && params->m_voice < ((CSoundFormatHolder *)params->m_sound)->FormatTime()) {
            v->sound->value = params->m_voice;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, 9, 1, *(const float *)&params->m_voice);
        }
        v->started = 0;
    } else if (v->flags & 0x80) {
        v->started = 1;
        v->flags &= 0x7F;
    }
    PoolVoiceUpdate((CPoolVoice *)this);
    v->flags |= 0x20;
}
void PoolVoiceUpdate(CPoolVoice *voice);

// FUNCTION: 0x001cc700 ?Update@CVoice@@
// Per frame: sends pitch and volume of the voice to its sound object and runs its fade-out (d = seconds passed).
void CVoice::Update(float d)
{
    SVoiceUpd *v = (SVoiceUpd *)this;
    v->flags &= 0xDF;
    if (v->state == 0) {
        float volume = g_streamGroupLevels[v->group].volume;
        float master;
        float f;
        void *h;
        master = g_streamGroupLevels[v->group].master;
        if (v->flags & 0x10) {
            v->sound->frequency = v->frequency * master;
            h = v->sound->handle;
            if (h) {
                f = v->frequency * master;
                RwSoundSetParam(h, 6, 1, f);
            }
        } else {
            float base = g_streamBasePitch;
            v->sound->frequency = master * (v->frequency * base);
            h = v->sound->handle;
            if (h) {
                f = master * (v->frequency * base);
                RwSoundSetParam(h, 6, 1, f);
            }
        }
        if (!v->b3f)
            f = v->volume * g_engineVolumeScale;
        else
            f = v->volume;
        f *= volume;
        if (f < 0.0f)
            f = 0.0f;
        else if (f > 1.0f)
            f = 1.0f;
        v->sound->volume = (unsigned char)(unsigned)(f * 255.0f);
        h = v->sound->handle;
        if (h)
            RwSoundSetParam(h, 7, 1, f);
        if (v->flags & 2) {
            v->fade -= d;
            if (v->fade < 0.0f) {
                RwSoundStop((RwSound *)v->sound, 1);
                v->flags &= 0xFC;
            }
        } else if (v->flags & 4) {
            if (v->releaseLeft > 0.0f) {
                SPoolSoundRaw *snd = v->sound;
                if (snd->flags & 2) {
                    f = (v->releaseLeft / v->releaseTime) * ((float)snd->volume * (1.0f / 255.0f));
                    snd->volume = (unsigned char)(unsigned)(f * 255.0f);
                    h = v->sound->handle;
                    if (h)
                        RwSoundSetParam(h, 7, 1, f);
                    v->releaseLeft -= d;
                } else {
                    v->flags &= 0xFB;
                }
            } else {
                Stop();
                v->flags &= 0xFB;
            }
        }
    }
    if (!IsPlaying()) {
        if (v->flags & 0x80)
            v->flags &= 0x7F;
    }
    PoolVoiceUpdate((CPoolVoice *)this);
}



// Mix-bin selector remap of the player init block (inlined six times by 0x1CD200).
// ORIGINAL BUG: there is no default case, so an unknown selector returns an uninitialised r. The game's
// code reads it from a dead stack slot (the spent loop counter, 0 in practice); a port should return 0.
static __forceinline int RemapMixBin(int v)
{
    int r;
    switch (v) {
    case 0: case 1:
        r = v + 1;
        break;
    case 2: case 3:
        r = v + 3;
        break;
    case 4: case 5:
        r = v - 1;
        break;
    case 10:
        return 7;
    case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30:
        r = v - 3;
        break;
    }
    return r;
}

// The sound object of a voice as 0x1CC910 sees it (SSetSoundRaw with the +0x8A flags).
struct SStartSoundRaw
{
    char          pad00[0x30];
    CVec3f        pos;                  // +0x30
    CVec3f        vel;                  // +0x3C
    char          pad48[0x60 - 0x48];
    void         *handle;               // +0x60
    char          pad64[8];
    unsigned int  value;                // +0x6C start offset
    char          pad70[8];
    float         freq;                 // +0x78
    float         minDist;              // +0x7C
    float         maxDist;              // +0x80
    char          pad84;
    unsigned char volume;               // +0x85
    char          pad86[4];
    unsigned char flags8a;              // +0x8A bit 2: looped
};

// The voice as 0x1CC910 sees it (SSetVoiceRaw with the cue, serial and fade time).
struct SStartVoiceRaw
{
    char            pad00[0x0C];
    SStartSoundRaw *sound;              // +0x0C
    CSound         *cue;                // +0x10
    int             serial;             // +0x14
    char            pad18[4];
    float           volume;             // +0x1C
    float           frequency;          // +0x20
    char            pad24[8];
    float           maxDistance;               // +0x2C
    float           fade;               // +0x30 fade-out time
    unsigned char   state;              // +0x34
    char            pad35;
    unsigned char   group;              // +0x36
    unsigned char   flags;              // +0x37
    char            pad38[6];
    unsigned char   priority;           // +0x3E
    unsigned char   noScale;            // +0x3F
};

// `v` limited to lo..hi; each arm writes the result (the shape of StartVoice's output clamp).
static __forceinline float ClampLevel(float v, float lo, float hi)
{
    float r;
    if (v < lo) {
        r = lo;
    } else {
        r = hi;
        if (!(v > hi))
            r = v;
    }
    return r;
}

// Stores a 0..1 volume in the voice's RenderWare sound as a byte and sends it to the device.
static __forceinline void SetSoundVolume(SStartVoiceRaw *v, float volume)
{
    v->sound->volume = (unsigned char)(unsigned)(volume * 255.0f);
    if (v->sound->handle)
        RwSoundSetParam(v->sound->handle, 7, 1, volume);
}

// FUNCTION: 0x001cc910
// Starts the voice `voice` for the cue of `params`: pitch, volume, ranges, velocity, position and
// start offset go to the voice and its RenderWare sound object; then the channel mix is reset.
void __stdcall StartVoice(CVoice *voice, const CSoundParams *params)
{
    SStartVoiceRaw *v = (SStartVoiceRaw *)voice;
    v->flags &= 0xEB;
    v->flags |= 0x80;
    v->serial = NextChannelSerial();
    v->group = params->m_priority;
    CSound *snd = params->m_sound;
    v->cue = snd;
    RwSoundSetCallback((RwSound *)v->sound, (void *)snd->m_data);
    float groupVol = g_streamGroupLevels[v->group].volume;
    float level = g_streamGroupLevels[v->group].master;
    int looped = params->m_looped != 0;
    if (looped)
        v->sound->flags8a |= 4;
    else
        v->sound->flags8a &= 0xFB;
    if (v->sound->handle)
        RwSoundSetParam(v->sound->handle, 10, 1, *(float *)&looped);
    if (looped)
        v->flags |= 0x40;
    else
        v->flags &= 0xBF;
    if (params->m_frequency >= 0.0f)
        v->frequency = params->m_frequency;
    else
        v->frequency = (float)v->cue->m_data->m_sampleRate;
    level = g_streamBasePitch * level;
    level = level * v->frequency;
    if (level <= 1000.0f)
        level = 1000.0f;
    v->sound->freq = level;
    if (v->sound->handle)
        RwSoundSetParam(v->sound->handle, 6, 1, level);
    if (0.0f <= params->m_volume) {
        float vol = params->m_volume;
        v->volume = vol;
        if (vol < 0.0f)
            vol = 0.0f;
        else if (vol > 1.0f)
            vol = 1.0f;
        v->volume = vol;
    } else {
        // ONLY-MATCHING: the arms are equal and make no code of their own; the registers of the constants depend on them.
        if (v != (const void *)params)
            v->volume = 0.0f;
        else if (looped)
            v->volume = 0.0f;
        else if (v != (void *)looped)
            v->volume = 0.0f;
        else
            v->volume = 0.0f;
    }
    float out = v->noScale ? groupVol * v->volume : g_engineVolumeScale * groupVol * v->volume;
    SetSoundVolume(v, ClampLevel(out, 0.0f, 1.0f));
    if (params->m_minDistance == FLT_MIN) {
        v->sound->minDist = 10.0f;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, 4, 1, 10.0f);
    } else {
        v->sound->minDist = params->m_minDistance;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, 4, 1, params->m_minDistance);
    }
    if (params->m_maxDistance == FLT_MIN) {
        v->sound->maxDist = 50.0f;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, 5, 1, 50.0f);
        v->maxDistance = 50.0f;
    } else {
        v->sound->maxDist = params->m_maxDistance;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, 5, 1, params->m_maxDistance);
        v->maxDistance = params->m_maxDistance;
    }
    if (params->m_vx == FLT_MIN && params->m_vy == FLT_MIN && params->m_vz == FLT_MIN) {
        CVec3f zero = {0.0f, 0.0f, 0.0f};
        v->sound->vel = zero;
        if (v->sound->handle)
            RwSoundSetVec(v->sound->handle, 1, 1, &zero.x);
    } else {
        v->sound->vel = *(const CVec3f *)&params->m_vx;
        if (v->sound->handle)
            RwSoundSetVec(v->sound->handle, 1, 1, &params->m_vx);
    }
    v->sound->pos = params->m_pos;
    if (v->sound->handle)
        RwSoundSetVec(v->sound->handle, 0, 1, &params->m_x);
    unsigned int start = params->m_voice;
    if (start != 0xFFFFFFFF) {
        CSoundFormat fmt = params->m_sound->m_data->m_format;
        unsigned int length = (unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (start < length) {
            v->sound->value = start;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, 9, 1, *(const float *)&params->m_voice);
        }
    }
    if (params->m_fadeTime > 0.0f) {
        v->fade = params->m_fadeTime;
        v->flags |= 3;
    } else {
        v->fade = 0.0f;
        v->flags &= 0xFD;
    }
    v->state = 0;
    if (!(v->flags & 2))
        RwSoundStop((RwSound *)v->sound, 1);
    voice->SetMixLevels(1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0);
    v->priority = 0;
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

// FUNCTION: 0x001ccdd0 ?IsPlaying@CVoice@@QAE_NXZ (same code as CSound3D::IsPlaying)
bool CVoice::IsPlaying()
{
    struct Owner { char pad[0x8A]; unsigned char flags; };
    struct Raw { char started; char pad01[0xB]; Owner *owner; char pad10[0x24]; unsigned char type; char pad35[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    switch (r->type) {
    case 0:
    case 1:
    case 3: {
        unsigned char fl = r->flags;
        if (fl & 0x40) {
            fl &= 0x80;
            if (fl) {
                if (!(r->owner->flags & 2) && r->type == 0)
                    r->started = 1;
            }
            return fl > 0;
        }
        return (r->owner->flags >> 1) & 1;
    }
    case 2:
        return (r->flags & 8) > 0;
    }
    return false;
}

// FUNCTION: 0x001cce50
void PoolVoiceSetPaused(CPoolVoice *voice, bool paused)
{
    struct Raw { char pad[0x34]; unsigned char state; unsigned char phase; };
    Raw *r = (Raw *)voice;
    switch (r->state) {
    case 2:
        if (!paused) {
            r->state = 3;
            PoolVoiceUpdate(voice);
            return;
        }
        break;
    case 0:
        if (paused) {
            r->state = 1;
            PoolVoiceUpdate(voice);
            return;
        }
        break;
    case 3:
        if (paused) {
            r->phase = 5 - r->phase;
            r->state = 1;
            PoolVoiceUpdate(voice);
            return;
        }
        break;
    case 1:
        if (paused != 1) {
            r->phase = 5 - r->phase;
            r->state = 3;
        }
        break;
    }
    PoolVoiceUpdate(voice);
}
extern "C" int  RwSoundGetParam(void *handle, int param, int flag, int arg);     // 0x001FBBB0
struct SPoolVoiceRaw
{
    char           pad00[0x0C];
    SPoolSoundRaw *sound;               // +0x0C
    char           pad10[8];
    int            value;               // +0x18
    char           pad1c[0x34 - 0x1C];
    unsigned char  state;               // +0x34 1 = fade out, 3 = fade in
    unsigned char  step;                // +0x35 fade step
    char           pad36;
    unsigned char  flags;               // +0x37
    char           pad38[0x3E - 0x38];
    unsigned char  priority;            // +0x3E
};


// FUNCTION: 0x001cced0 ?PoolVoiceUpdate@@
// Per-frame fade of a pooled voice: state 1 fades out over five steps, state 3 back in. `snd` must stay one local of
// the whole function.
void PoolVoiceUpdate(CPoolVoice *voice)
{
    SPoolVoiceRaw *v = (SPoolVoiceRaw *)voice;
    SPoolSoundRaw *snd;
    bool spill;                // the game keeps this byte on the stack ([esp+7]) and never reads it back
    CONV_EXPOSE_BYTE(spill);
    float f;
    void *h;
    switch (v->state) {
    case 3:
        if (!(v->flags & 8)) {
            v->state = 0;
            return;
        }
        if (v->step == 0) {
            RwSoundStop((RwSound *)v->sound, 1);
            v->sound->value = v->value;
            h = v->sound->handle;
            if (h)
                RwSoundSetParam(h, 9, 1, *(float *)&v->value);
        }
        if (v->step < 5 && ((CVoice *)v)->IsPlaying()) {
            snd = v->sound;
            f = ((float)snd->volume * (1.0f / 255.0f)) * ((float)v->step * kFifth);
            if (v->priority < g_audioLangC)
                f = 0.0f;
            snd->volume = (unsigned char)(unsigned)(f * 255.0f);
            h = v->sound->handle;
            break;
        }
        v->state = 0;
        v->step = 0;
        return;
    case 1:
        if (v->step < 5) {
            unsigned char fl = v->flags;
            if (fl & 0x40) {
                if (!(fl & 0x80)) {
                    v->flags = fl & ~8;
                    v->state = 2;
                    v->step = 0;
                    return;
                }
            } else {
                spill = (v->sound->flags >> 1) & 1;
                if (!spill) {
                    v->flags = fl & ~8;
                    v->state = 2;
                    v->step = 0;
                    return;
                }
            }
            snd = v->sound;
            f = (1.0f -(float)v->step * kFifth) * ((float)snd->volume * (1.0f / 255.0f));
            if (v->priority < g_audioLangC)
                f = 0.0f;
            snd->volume = (unsigned char)(unsigned)(f * 255.0f);
            h = v->sound->handle;
            break;
        }
        {
            SPoolSoundRaw *done = v->sound;
            int value;
            if (done->mix) {
                v->flags |= 8;
                if (done->handle && (done->flags & 2))
                    value = RwSoundGetParam(done->handle, 9, 2, 0);
                else
                    value = done->value;
                v->sound->value = value;
                v->value = value;
                RwSoundStop((RwSound *)v->sound, 0);
            }
            v->state = 2;
            v->step = 0;
            return;
        }
    default:
        return;
    }
    if (h)
        RwSoundSetParam(h, 7, 1, f);
    v->step++;
}
extern "C" void RwVoiceSetMixFlag(void *handle, int flag);                       // 0x001FACB0

// FUNCTION: 0x001cd0d0
void CVoice::SetMixLevels(float a, float b, float c, float d, float e, float f, int flag)
{
    struct Raw { char pad00[8]; void *voice; struct Snd { char pad[0x64]; void *mix; } *snd; char pad10[0x28]; unsigned char ch[6]; };
    Raw *r = (Raw *)this;
    RwVoiceSetChannelLevel(r->voice, r->ch[0], a);
    RwVoiceSetChannelLevel(r->voice, r->ch[1], b);
    RwVoiceSetChannelLevel(r->voice, r->ch[2], c);
    RwVoiceSetChannelLevel(r->voice, r->ch[3], d);
    RwVoiceSetChannelLevel(r->voice, r->ch[4], e);
    RwVoiceSetChannelLevel(r->voice, r->ch[5], f);
    void *mix = r->snd->mix;
    if (mix) {
        if ((char)flag)
            RwVoiceSetMixFlag(mix, 1);
        else
            RwVoiceSetMixFlag(mix, 0);
    }
}

// FUNCTION: 0x001cd180 ??0CgsSoundParams@@QAE@XZ
// The audio engine's plain constructor (include/audio/soundparams.h CgsSoundParams); the inline
// CSoundParams() expands the same stores in place.
CgsSoundParams::CgsSoundParams() : CSoundParams(NoInit())
{
    m_z = m_y = m_x = 1.175494351e-38f;
    m_vx = 0.0f;
    m_vy = 0.0f;
    m_vz = 0.0f;
    m_sound = 0;
    m_volume = -1.0f;
    m_pitch = -1.0f;
    m_frequency = -1.0f;
    m_pan = 1.175494351e-38f;
    m_fadeTime = 0.0f;
    m_maxDistance = 50.0f;
    m_minDistance = 15.0f;
    m_voice = -1;
    m_priority = 0;
    m_looped = false;
    m_ignoreVolumeOption = false;
}

// FUNCTION: 0x001cd200
// Brings the player up: the 16 one-shot channels, 24 effect handles, the 140 pool voices. (The array of mix items
// has 9 places, of which the game fills 7.)
void CSoundPlayer::Init(SPlayerInit *init)
{
    CONV_STACK_THIS();
    CVec4 aligned;                      // dead: the original frame is `and esp,-16`
    CVoiceSlotPool *self = (CVoiceSlotPool *)this;
    self->m_effects = init->m_effects;
    self->m_listeners = (CListenerSet *)init->m_listeners;
    CPlayerChannel *channel = (CPlayerChannel *)self->m_streams;
    for (int i = 0; i < 16; i++, channel++)
        channel->Init((int)init->m_effects, init->m_obj, init->m_mode);
    int *handle = self->m_effectHandles;
    for (int i = 0; i < 24; i++, handle++) {
        struct SDspDesc { unsigned flags; int pad04, pad08; int *items; } desc;
        RwaClassInitParams(RwaClassFindByUUID(0, kRwGuid36EA4C, 0), &desc.flags);
        struct SMixItem { int a, b; } items[9];
        if (init->m_surround) {
            items[0].a = 7;
            items[0].b = init->m_mix10;
            items[1].b = init->m_mix14;
            items[2].b = init->m_mix20;
            items[3].b = init->m_mix24;
            items[4].b = init->m_mix18;
            items[5].b = init->m_mix1c;
            items[6].b = 0xb;
            desc.items = (int *)items;
        }
        desc.flags |= 0x1000000;
        *handle = RwaVoiceCreate((int)init->m_effects, &desc, 2, 0, 0);
    }
    SVoiceInitCfg cfg;
    RwaSoundManagerSetVoices(init->m_effects, self->m_effectHandles, 24);
    cfg.m_effects = (int)init->m_effects;
    cfg.m_surround = init->m_surround;
    cfg.m_bin10 = RemapMixBin(init->m_mix10);
    cfg.m_bin14 = RemapMixBin(init->m_mix14);
    cfg.m_bin20 = RemapMixBin(init->m_mix20);
    cfg.m_bin24 = RemapMixBin(init->m_mix24);
    cfg.m_bin18 = RemapMixBin(init->m_mix18);
    cfg.m_bin1c = RemapMixBin(init->m_mix1c);
    CPoolVoice *voice = self->m_voices;
    for (int i = 0; i < 140; i++, voice++)
        InitPoolVoice(voice, &cfg);
    for (unsigned long i = 0; i < 16; i++)
        g_streamGroupLevels[i].volume = g_streamGroupLevels[i].master = 1.0f;
    Update(1.0f, 1.0f, 0.0f, 0.0f);
}

static __forceinline bool HandleBusy(void *handle) { return RwSoundHandleBusy(handle) != 0; }

// FUNCTION: 0x001cd620
// Per-frame update of the one-shot player: refreshes the stream volumes, recycles finished
// channels and voices onto their free stacks, then runs the 3D update. Both loops must index, not step a pointer.
void CSoundPlayer::Update(float b, float sfxVolume, float time, float d)
{
    CONV_STACK(time);               // unused, but the original keeps the stack slot (ret 0xC)
    CVoiceSlotPool *self = (CVoiceSlotPool *)m_pad;
    g_streamBasePitch = b;
    g_engineVolumeScale = sfxVolume;
    self->m_freeStreamCount = 0;
    for (unsigned char i = 0; i < 16; i++) {
        CPlayerChannel *channel = (CPlayerChannel *)self->m_streams + i;
        channel->Update();
        bool active = false;
        switch (channel->state) {
        case 0:
        case 1:
        case 3:
            active = RwSoundHandleBusy(channel->handleA) != 0;
            break;
        case 2:
            if (channel->flags & 8)
                continue;
            break;
        }
        if (active || (channel->flags & 1) > 0)
            continue;
        RwSoundStopHandle(channel->handleA, 0);
        RwSoundDetachHandle(channel->handleA, 0);
        if (channel->handleB) {
            RwSoundStopHandle(channel->handleB, 0);
            RwSoundDetachHandle(channel->handleB, 0);
        }
        channel->state = 0;
        channel->flags &= 1;
        self->m_freeStreams[self->m_freeStreamCount] = i;
        ++self->m_freeStreamCount;
    }
    self->m_freeCount = 0;
    for (unsigned char i = 0; i < 0x8C; i++) {
        CVoice *voice = (CVoice *)&self->m_voices[i];
        voice->Update(d);
        if (!voice->IsPlaying() && !((voice->flags37 & 1) > 0)) {
            self->m_free[self->m_freeCount] = i;
            ++self->m_freeCount;
        }
    }
    UpdateGroupFades(d);
}

// FUNCTION: 0x001cd760
// Stops all 16 channels and all 140 voices at once.
void CSoundPlayer::StopAll()
{
    CPlayerChannel *channel = (CPlayerChannel *)((CVoiceSlotPool *)m_pad)->m_streams;
    for (int i = 0; i < 16; i++, channel++) {
        RwSoundStopHandle(channel->handleA, 0);
        RwSoundDetachHandle(channel->handleA, 0);
        if (channel->handleB) {
            RwSoundStopHandle(channel->handleB, 0);
            RwSoundDetachHandle(channel->handleB, 0);
        }
        channel->state = 0;
        channel->flags &= 1;
    }
    CPoolVoice *voice = ((CVoiceSlotPool *)m_pad)->m_voices;
    for (int i = 0; i < 140; i++, voice++) {
        CSfxVoice *v = (CSfxVoice *)voice;
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
    }
}

// FUNCTION: 0x001cd800
// Reserves a channel that neither plays nor is taken; 0 when there is none. The compare `<= 0` must stay.
CPoolStream *CVoiceSlotPool::AllocStream()
{
    struct Raw { char pad00[0x14]; void *handle; char pad18[0x16]; unsigned char state; char pad2f[2]; unsigned char used : 1, f1 : 1, f2 : 1, paused : 1; };
    for (unsigned i = 0; i < 16; i++) {
        Raw *s = (Raw *)&m_streams[i];
        bool busy = false;
        switch (s->state) {
        case 0:
        case 1:
        case 3:
            busy = RwSoundHandleBusy(s->handle) != 0;
            break;
        case 2:
            if (s->paused)
                continue;
            break;
        }
        if (!busy && s->used <= 0) {
            CPoolStream *r = &m_streams[i];
            ((Raw *)r)->used = 1;
            return r;
        }
    }
    return 0;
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

// ---- CSoundPlayer::Play (0x1CD8D0) ----

#pragma inline_depth(0)     // LengthSq is called out of line here
// FUNCTION: 0x001cd8d0
// Starts a one-shot voice: sounds with the distance flag that are further than their maximum
// distance from the listener (and are not UI cues) are dropped; otherwise a free voice is popped
// from the player's stack and started. Returns the voice (0 if none).
CVoice *CSoundPlayer::Play(const CSoundParams *params)
{
    CVoiceSlotPool *self = (CVoiceSlotPool *)this;
    if (!params->m_looped) {
        if (params->m_volume == 0.0f)
            return 0;
        if (params->m_sound->m_data->m_flags & 2) {
            CVec4 p;
            p.x = params->m_x;
            p.y = params->m_y;
            p.z = params->m_z;
            CListenerRef *l = self->m_listeners->Find(&p.x);
            CVec3f lp = l->m_data->m_pos;
            CVec4 q;
            q.x = lp.x;
            q.y = lp.y;
            q.z = lp.z;
            p.v = _mm_sub_ps(p.v, q.v);
            float maxDist = params->m_maxDistance;
            if (LengthSq(p) > maxDist * maxDist)
                return 0;
        }
    }
    CVoice *voice = 0;
    unsigned int &count = self->m_freeCount;
    if (count > 0) {
        count--;
        voice = (CVoice *)&self->m_voices[self->m_free[count]];
        StartVoice(voice, params);
    }
    return voice;
}
#pragma inline_depth()

#pragma inline_depth(0)
// FUNCTION: 0x001cd9f0
// Starts a looped/streamed voice on one of the player's channels (16 at +0x2304, free ones on the
// byte stack at +0x2870): sounds with the distance flag further than 50 units from the listener
// are dropped; the channel's levels are set to full on the first handle, silent on the second.
CVoice *CSoundPlayer::PlayLooped(const CSoundParams *params)
{
    CONV_STACK(params);
    CVoiceSlotPool *self = (CVoiceSlotPool *)this;
    if (!params->m_looped) {
        if (params->m_volume == 0.0f)
            return 0;
        if (params->m_sound->m_data->m_flags & 2) {
            CVec4 p;
            p.x = params->m_x;
            p.y = params->m_y;
            p.z = params->m_z;
            CListenerRef *l = self->m_listeners->Find(&p.x);
            CVec3f lp = l->m_data->m_pos;
            CVec4 q;
            q.x = lp.x;
            q.y = lp.y;
            q.z = lp.z;
            p.v = _mm_sub_ps(p.v, q.v);
            if (LengthSq(p) > 2500.0f)      // 50 squared; 0x395D58, a constant of carstatbars.cpp
                return 0;
        }
    }
    CPlayerChannel *channel = 0;
    unsigned int &count = self->m_freeStreamCount;
    if (count > 0) {
        count--;
        channel = (CPlayerChannel *)&self->m_streams[self->m_freeStreams[count]];
        void *handleA = (void *)channel->levelsA;
        unsigned char countA = channel->countA;
        for (int i = 0; i < countA; i++)
            RwVoiceSetChannelLevel(handleA, i, 1.0f);
        unsigned char countB = channel->countB;
        void *handleB = (void *)channel->levelsB;
        for (int i = 0; i < countB; i++)
            RwVoiceSetChannelLevel(handleB, i, 0.0f);
        StartChannel(channel, params, 0);
    }
    return (CVoice *)channel;
}

#pragma inline_depth()

// FUNCTION: 0x001cdb70
void CVoiceSlotPool::SetPaused(bool paused)
{
    CONV_STACK_THIS();
    for (int i = 0; i < 0x8C; i++)
        PoolVoiceSetPaused(&m_voices[i], paused);
    for (int i = 0; i < 16; i++)
        PoolStreamSetPaused(&m_streams[i], paused);
}

// ==== data this file owns (values and order from the XBE) ====
int g_unusedSoundMonitorId = -1;                                 // 0x003F7B7C (one more of them, which nothing reads)
int g_soundBankMonitorId = -1;                                       // 0x003F7B80
int g_soundEngineMonitorId1 = -1;                                  // 0x003F7B84
int g_soundEngineMonitorId2 = -1;                                  // 0x003F7B88
int g_soundEngineMonitorId3 = -1;                                  // 0x003F7B8C
SVoiceMixBins g_voiceMixBins = {                         // 0x003F7B90 count, then { mix bin, level }
    8, { { 0, 0.0f }, { 1, 0.0f }, { 2, 0.0f }, { 3, 0.0f }, { 4, 0.0f }, { 5, 0.0f }, { 0x11, 1.0f }, { 0x12, 1.0f } },
};
unsigned char g_audioLangA = 6;                          // 0x003F7BD4
unsigned char g_audioLangB = 7;                          // 0x003F7BD5
unsigned char g_audioLangC = 10;                         // 0x003F7BD6
SOnlineMemHooks g_defaultMemHooks;                       // 0x004A1BC0
CRandom g_soundRandom;                                    // 0x004A1BE0
// 16 groups, as CSoundPlayer::Init sets them (0x1CD490). Group 13 is the music's (g_musicVolumeScale,
// include/audio/musicstream.h).
SStreamGroupLevel g_streamGroupLevels[16];               // 0x004A1BE8
CFeStreamBuffer *g_memHookOwner = 0;                     // 0x004A1ED8
int g_channelSerial = 0;                                 // 0x004A1EE8
float g_streamBasePitch = 0.0f;                         // 0x004A1EEC
float g_engineVolumeScale = 0.0f;                              // 0x004A1EF0
// ==== end of data ====
