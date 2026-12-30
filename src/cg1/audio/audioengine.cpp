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
#include "audio/engineemitter.h"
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
    // How far reading a bank is: RenderWare Audio's rwaWAVEDICTREAD.. states.
    enum
    {
        READ_IDLE           = 1,
        READ_WAITS_FOR_FILE = 2,
        READ_HEADER         = 0x30,
        READ_SOUND_LIST     = 0x50,
        READ_SAMPLES        = 0x70,
        READ_DONE           = 0x100
    };
    void *list;                         // +0x00 the loaded RenderWare sound list
    char  pad04[0x2C - 0x04];
    int   status;                       // +0x2C READ_
};
// RenderWare Audio's own names (src/renderware/audio/core/rwawavedictread.c): RwaWaveDictReadBegin, RwaWaveDictReadPoll and
// RwaWaveDictReadInitialize.
extern "C" void RwBankOpen(const char *name, void *handle, int size, int a, int b, int c, int flags, SBankOwner *owner);   // 0x001F6D40 (cdecl, outside LTCG)
extern "C" int  RwBankPoll(SBankOwner *owner);                   // 0x001F70C0
extern "C" void RwBankFinish(SBankOwner *owner);                 // 0x001F6890

// The bank object (SBankNode::bank) as 0x1C9C80 / 0x1C9660 sees it.
struct SBankRaw
{
    char          pad000[0x370];
    char          name[0x28];           // +0x370 path, backslash separators
    void         *list;                 // +0x398 (CSoundBank::m_list)
    void         *slotAddress;               // +0x39C (CSoundBank::m_slotAddress) no handle: the address of its slot in audio memory
    int           size;                 // +0x3A0 the size argument
    int           state;                // +0x3A4 EBankState
    unsigned char refs;                 // +0x3A8
    char          pad3a9;
    char          searched;                 // +0x3AA the load flags argument: not 0 = FindSound looks into this bank
    bool          loaded;               // +0x3AB
};

// FUNCTION: 0x001c9660
// One step of reading the bank file `name` into the slot that CBankSlots::Mark gave; true once the bank is loaded.
bool __stdcall BankRead(const char *name, int slot, SBankOwner *owner, SBankRaw *bank, int size)
{
    switch (bank->state) {
    case BANKSTATE_EMPTY:
        bank->size = size;
        bank->loaded = false;
        if (!bank->slotAddress)
            bank->slotAddress = (void *)slot;
        // fall through
    case BANKSTATE_WAITING:
    {
        RwBankOpen(name, bank->slotAddress, bank->size, 0, 0, 0, 0x20000, owner);
        const char *s = name;
        char *d = bank->name;
        while ((*d++ = *s++) != 0)
            ;
        if (owner->status == SBankOwner::READ_WAITS_FOR_FILE) {
            bank->state = BANKSTATE_WAITING;
            return false;
        }
        if (owner->status != SBankOwner::READ_IDLE) {
            bank->state = BANKSTATE_READING;
            return false;
        }
        break;
    }
    case BANKSTATE_READING:
        switch (RwBankPoll(owner)) {
        case SBankOwner::READ_HEADER:
        case SBankOwner::READ_SOUND_LIST:
        case SBankOwner::READ_SAMPLES:
            break;
        case SBankOwner::READ_DONE:
            bank->state = BANKSTATE_LOADED;
            // fall through
        default:
            bank->list = owner->list;
            ((CSoundBank *)bank)->BuildEntries();
            RwBankFinish(owner);
            return true;
        }
        break;
    case BANKSTATE_LOADED:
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
    m_slotAddress = 0;
    m_state = BANKSTATE_EMPTY;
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
                    CBankEntry swapped = entries[i];
                    entries[i] = entries[i + 1];
                    entries[i + 1] = swapped;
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
bool Base36DigitValue(char c, unsigned char *out);

// FUNCTION: 0x001c99d0
// Looks a sound up in a bank by its id without the variant number (the last two characters of the name): any variant will do.
// With `flags` set a random variant is picked: character 10 of the name found is its own number, from 1 on, and character 11
// the number of variants (0-9, A-Z = 0 to 35); the variants stand one after the other.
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
                if (Base36DigitValue(name[11], (unsigned char *)&flags) && Base36DigitValue(name[10], &base)) {
                    unsigned char variants = (unsigned char)flags;
                    mid += (g_soundRandom.Int() + variants) % variants - base + 1;
                }
            }
            return (CSound *)&index->entries[mid];
        }
    }
    return 0;
}

// A bank in the list of the loaded ones (CBankSlots::m_used).
struct SBankNode { SBankNode *next; SBankNode *prev; CSoundBank bank; };
// The pool the nodes come from (CPool, cg1/spheretree.h), of which only the first free node is read.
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
    SBankFree **lists = &list->m_free;  // both must be stored through a pointer of their own: this keeps the stores above
    lists[0] = (SBankFree *)pool;       // the count load of the loop guard (plain list-> stores sink below it)
    lists[1] = 0;                       // m_used
    for (; i < self->m_count; i++) {
        SBankNode *node = BankNodeTake(list);
        SBankRaw *bank = (SBankRaw *)&node->bank;
        bank->slotAddress = 0;
        if (g_soundBankMonitorId == -1)
            g_soundBankMonitorId = 0;
        bank->list = 0;
        bank->pad3a9 = 0;
        bank->refs = 0;
        bank->state = BANKSTATE_EMPTY;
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
    CSoundListener *&mixer = m_physListener;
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

extern int g_soundEngineMonitorId1;                              // 0x003F7B84 (-1 = unset); nothing reads the three but InitEngine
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
    ls->m_physListener = (CSoundListener *)AudioCreateListenerObj(4, 0, 0);
    CAudioListener **head = m_listeners.m_listeners;
    head[0] = 0;
    head[1] = 0;
    AudioAttachEffects(fx, (SListenerObj *)ls->m_physListener);
    ((SListenerObj *)ls->m_physListener)->m_rolloffFactor = 0.01f;
    ((SListenerObj *)ls->m_physListener)->m_flags |= 0x10;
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
    m_openState = LOADSTEP_BEGIN;
    m_pad2E05[0] = 0;
    if (g_soundEngineMonitorId1 == -1) g_soundEngineMonitorId1 = 0;
    if (g_soundEngineMonitorId2 == -1) g_soundEngineMonitorId2 = 0;
    if (g_soundEngineMonitorId3 == -1) g_soundEngineMonitorId3 = 0;
}

// FUNCTION: 0x001ca4a0
// Lays out the engine's bank slots and voice slots, a step at a time (m_openState). a = start of the banks' memory, b = start of
// the stream voices' memory, d = bytes for each voice; `c` is unused.
bool CSoundMgr::OpenEngine(int a, int b, int c, int d)
{
    enum { OPEN_VOICES = 2 };
    CONV_STACK(c);
    switch (m_openState) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        if (!((CBankSlots *)&m_banks)->Layout(a))
            break;
        m_openState = OPEN_VOICES;
    case OPEN_VOICES:
        if (!((CSlotTable *)&m_voicePool)->Layout(b, d))
            break;
        m_openState = LOADSTEP_READY;
    case LOADSTEP_READY:
        return true;
    }
    return false;
}

// A CVoiceNode with the voice behind its links.
struct SStreamVoiceNode { SStreamVoiceNode *next, *prev; CStreamVoice voice; };

// FUNCTION: 0x001ca530
// The engine's work of one frame (CSoundMgr::Service). b = the factor for every pitch in slow motion, d = the seconds passed.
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

// Despite its name: undoes OpenEngine (stops everything, empties the bank and voice slots) and is always true.
// FUNCTION: 0x001ca5a0 ?ReleaseSlots@CSoundMgr@@QAE_NXZ
bool CSoundMgr::ReleaseSlots()
{
    m_player.StopAll();
    CBankSlots *banks = (CBankSlots *)&m_banks;
    for (int i = 0; i < banks->m_count; i++) {
        banks->m_slots[i].m_address = 0;
        banks->m_slots[i].m_used = false;
    }
    banks->m_base = 0;
    CSlotTable *voices = (CSlotTable *)&m_voicePool;
    memset(voices->m_entries, 0, voices->m_count * 8);
    m_listeners.m_count = 0;
    m_openState = LOADSTEP_RELEASED;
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
        if (n->voice.state > STREAMVOICE_READY && !n->voice.m_paused) {
            if (RwStreamGetState(n->voice.handle) == RWSTREAMSTATE_PLAYING)
                n->voice.m_wasPlaying = 1;
            RwStreamSetState(n->voice.handle, RWSTREAM_PAUSE);
            n->voice.state = STREAMVOICE_PAUSING;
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
        if (n->voice.state > STREAMVOICE_READY && n->voice.m_wasPlaying == 1) {
            RwStreamSetState(n->voice.handle, RWSTREAM_PLAY);
            n->voice.state = STREAMVOICE_PLAYING;
            n->voice.m_paused = 0;
        }
    }
    ((CAudioStreamPool *)&m->m_streams)->SetPaused(false);
    m->m_pad2E05[0] = 0;
}

// FUNCTION: 0x001ca780 ?IsPaused@CSoundMgr@@
// The flag byte at +0x2E05, which Pause sets and Resume clears.
bool CSoundMgr::IsPaused()
{
    return *((bool *)this + 0x2E05);
}
void CreateChannelVoice(void **handle, int *a, const unsigned char *obj, int *b, char *c, int p);

// FUNCTION: 0x001ca790
// Resets a channel of the player and makes its first voice (and the second one for mode 2).
void CPlayerChannel::Init(int p, const unsigned char *obj, int mode)
{
    gain = 1.0f;
    sound = 0;
    state = VOICESTATE_PLAYING;
    serial = 0;
    position = 0;
    fadeStep = 0;
    group = 0;
    flags = 0;
    pitch = 22000.0f;
    CreateChannelVoice(&handleA, &levelsA, obj, &mixDescA, &extraA, p);
    const unsigned char *second = obj + 8;
    if (mode == 2) {
        CreateChannelVoice(&handleB, &levelsB, second, &mixDescB, &extraB, p);
        return;
    }
    handleB = 0;
    levelsB = 0;
    extraB = 0;
}

// RenderWare audio (cdecl, outside LTCG); its own name there is RwaMixLevelsSet.
extern "C" void RwMixLevelsSet(void *voice, int channel, float level);   // 0x001F5A10

// FUNCTION: 0x001ca820
// Makes one of a channel's voices from two dwords, the extra loudspeaker (`kind`, 0 = none) and a parameter: hands back the
// voice (`handle`), its mix levels, their description (`stream`) and the number of the extra loudspeaker's level.
void CreateChannelVoice(void **handle, int *levels, const unsigned char *obj, int *stream, char *extraLevel, int effects)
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
    int newVoice = RwaVoiceCreate(effects, &params, 0, 0, 0);
    // The loudspeakers it goes to: five, and one more for a layer with a kind.
    int mixDesc;
    if (kind)
        mixDesc = RwaMixDescCreate(1, 6);
    else
        mixDesc = RwaMixDescCreate(1, 5);
    int entry1 = RwaMixDescAddEntry(mixDesc, 0, 1);
    int entry2 = RwaMixDescAddEntry(mixDesc, 0, 2);
    int entry3 = RwaMixDescAddEntry(mixDesc, 0, 3);
    int entry4 = RwaMixDescAddEntry(mixDesc, 0, 4);
    int entry5 = RwaMixDescAddEntry(mixDesc, 0, 5);
    char extraEntry;
    if (kind)
        extraEntry = (char)RwaMixDescAddEntry(mixDesc, 0, kind);
    // Full volume in the five, silence in the extra one.
    int newLevels = RwaMixLevelsCreate(mixDesc);
    RwMixLevelsSet((void *)newLevels, entry1, 1.0f);
    RwMixLevelsSet((void *)newLevels, entry2, 1.0f);
    RwMixLevelsSet((void *)newLevels, entry3, 1.0f);
    RwMixLevelsSet((void *)newLevels, entry4, 1.0f);
    RwMixLevelsSet((void *)newLevels, entry5, 1.0f);
    if (kind)
        RwMixLevelsSet((void *)newLevels, (unsigned char)extraEntry, 0.0f);
    RwaVoiceSetMixLevels((void *)newVoice, newLevels);
    *handle = (void *)newVoice;
    *levels = newLevels;
    *stream = mixDesc;
    *extraLevel = extraEntry;
}

// A channel of the player as PlaceVoice / StartChannel see it: CPlayerChannel with other types for some members.
struct SChannelRaw
{
    CSound       *sound;                // +0x00
    int           serial;               // +0x04
    int           position;             // +0x08
    float         gain;                 // +0x0C
    float         pitch;                // +0x10
    int           handleA;              // +0x14
    int           levelsA;              // +0x18
    int           mixDescA;              // +0x1C
    int           handleB;              // +0x20
    int           levelsB;              // +0x24
    int           mixDescB;              // +0x28
    unsigned char extraA;               // +0x2C
    unsigned char extraB;               // +0x2D
    unsigned char state;                // +0x2E
    char          fadeStep;             // +0x2F
    unsigned char group;                // +0x30
    unsigned char flags;                // +0x31
    char          pad32;
    unsigned char ignoreVolume;         // +0x33
};
typedef char CheckSize_SChannelRaw[sizeof(SChannelRaw) == 0x34 ? 1 : -1];

// RenderWare Audio's calls on a voice (cdecl, outside LTCG; src/renderware/audio/xbox/rwavoice.c). There the first and the last two
// are called RwaVoiceSetVelocity, RwaVoiceSetPan and RwaVoiceSetLooped.
extern "C" void RwSoundSetVelocity(int handle, const float *v);    // 0x0020BC20
extern "C" void RwaVoiceSetMinDistance(int handle, float value);                 // 0x0020BC40
extern "C" void RwaVoiceSetMaxDistance(int handle, float value);                 // 0x0020BC60
extern "C" void RwSoundSetPan(int handle, float pan);              // 0x0020C290
extern "C" void RwSoundSetLooped(int handle, int looped);          // 0x0020BDC0
extern int g_channelSerial;                                        // 0x004A1EE8 (start counter)
// Next start serial (inlined into StartChannel 0x1CAE30 and StartVoice 0x1CC910).
static inline int NextChannelSerial() { return g_channelSerial++; }

// FUNCTION: 0x001ca9a0
// Gives a playing channel new parameters: pitch, velocity, place in the recording, pan, the levels of the extra loudspeakers
// and the volume, for both voices (the second one exists only in mode 2). m_gain is a volume of which 0.375 is played, and goes
// before m_volume.
void __stdcall PlaceVoice(CPlayerChannel *channel, const CSoundParams *params)
{
    SChannelRaw *ch = (SChannelRaw *)channel;
    const CSoundParams *p = params;
    bool gainSet = false;
    float groupVol = g_streamGroupLevels[ch->group].volume;
    float groupPitch = g_streamGroupLevels[ch->group].frequencyScale;
    if (p->m_frequency >= 0.0f)
        ch->pitch = p->m_frequency;
    float frequency;
    // Pitch, velocity, place in the recording and pan, for the first handle and then the second.
    if (!(ch->flags & VOICEF_NO_SLOWDOWN))
        frequency = ch->pitch * g_streamBasePitch * groupPitch;
    else
        frequency = ch->pitch * groupPitch;
    RwSoundSetFrequency(ch->handleA, frequency);
    if (p->m_vx != FLT_MIN || p->m_vy != FLT_MIN || p->m_vz != FLT_MIN)
        RwSoundSetVelocity(ch->handleA, &p->m_vx);
    if (p->m_startSample != 0xFFFFFFFF) {
        CSoundFormat fmt = p->m_sound->m_data->m_format;
        unsigned int length = (unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (p->m_startSample < length)
            RwSoundSetPosition((void *)ch->handleA, p->m_startSample);
    }
    if (p->m_pan != FLT_MIN)
        RwSoundSetPan(ch->handleA, p->m_pan);
    if (ch->handleB) {
        RwSoundSetFrequency(ch->handleB, frequency);
        if (p->m_vx != FLT_MIN || p->m_vy != FLT_MIN || p->m_vz != FLT_MIN)
            RwSoundSetVelocity(ch->handleB, &p->m_vx);
        if (p->m_startSample != 0xFFFFFFFF && p->m_startSample < ((CSoundFormatHolder *)p->m_sound)->NumSamples())
            RwSoundSetPosition((void *)ch->handleB, p->m_startSample);
        if (p->m_pan != FLT_MIN)
            RwSoundSetPan(ch->handleB, p->m_pan);
    }
    // The extra loudspeakers of the two voices, -1 = only the first, 1 = only the second; by the sine, so that the sum stays
    // equally loud.
    if (p->m_channelPan != FLT_MIN) {
        float left = Sin((p->m_channelPan + 3.0f) * 0.785398185f);
        float right = Sin((p->m_channelPan + 1.0f) * 0.785398185f);
        RwMixLevelsSet((void *)ch->levelsA, ch->extraA, left);
        if (ch->handleB)
            RwMixLevelsSet((void *)ch->levelsB, ch->extraB, right);
    }
    // The volume.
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
        v *= kThreeEighths;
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
    if (state != VOICESTATE_PAUSED) {
        unsigned char groupIndex = (unsigned char)group;
        float groupVol = g_streamGroupLevels[groupIndex].volume;
        float groupPitch = g_streamGroupLevels[groupIndex].frequencyScale;
        if (flags & VOICEF_NO_SLOWDOWN) {
            RwSoundSetFrequency((int)handleA, groupPitch * pitch);
            if (handleB)
                RwSoundSetFrequency((int)handleB, groupPitch * pitch);
        } else {
            RwSoundSetFrequency((int)handleA, g_streamBasePitch * groupPitch * pitch);
            if (handleB)
                RwSoundSetFrequency((int)handleB, g_streamBasePitch * groupPitch * pitch);
        }
        float volume = gain;
        if (!ignoreVolume)
            volume = gain * g_engineVolumeScale;
        volume = volume * groupVol;
        if (volume < 0.0f)
            volume = 0.0f;
        else if (volume > 1.0f)
            volume = 1.0f;
        RwDspSetValueF((int)handleA, volume);
        if (handleB)
            RwDspSetValueF((int)handleB, volume);
    }
    PoolStreamUpdate((CPoolStream *)this);
}

// FUNCTION: 0x001cae30
// Starts the sound of `params` on the channel: gives both voices (the second one exists only in mode 2) the same recording, its
// loop, pitch, volume, ranges, velocity, start offset and position, and plays them.
void __stdcall StartChannel(CPlayerChannel *channel, const CSoundParams *params, int unused)
{
    SChannelRaw *ch = (SChannelRaw *)channel;
    ch->serial = NextChannelSerial();
    ch->group = params->m_group;
    unsigned char kept = ch->flags & VOICEF_TAKEN;
    ch->flags = kept;
    CSound *sound = params->m_sound;
    ch->sound = sound;
    RwVoiceSetWave((void *)ch->handleA, (int)sound->m_data);
    if (ch->handleB)
        RwVoiceSetWave((void *)ch->handleB, (int)sound->m_data);
    float groupPitch = g_streamGroupLevels[ch->group].frequencyScale;
    float groupVol = g_streamGroupLevels[ch->group].volume;
    RwSoundSetLooped(ch->handleA, params->m_looped);
    if (ch->handleB)
        RwSoundSetLooped(ch->handleB, params->m_looped);
    if (params->m_frequency >= 0.0f)
        ch->pitch = params->m_frequency;
    else
        ch->pitch = (float)ch->sound->m_data->m_sampleRate;
    float frequency = g_streamBasePitch * ch->pitch * groupPitch;
    RwSoundSetFrequency(ch->handleA, frequency);
    if (ch->handleB)
        RwSoundSetFrequency(ch->handleB, frequency);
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
    if (params->m_startSample != 0xFFFFFFFF) {
        CSoundFormat fmt = params->m_sound->m_data->m_format;
        unsigned int length = (unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (params->m_startSample < length) {
            RwSoundSetPosition((void *)ch->handleA, params->m_startSample);
            if (ch->handleB)
                RwSoundSetPosition((void *)ch->handleB, params->m_startSample);
        }
    }
    RwDspSetPosition(ch->handleA, (const CVec3f *)params);
    RwSoundSetPan(ch->handleA, 0.0f);
    RwVoicePlay((void *)ch->handleA, 1);
    if (ch->handleB) {
        RwDspSetPosition(ch->handleB, (const CVec3f *)params);
        RwSoundSetPan(ch->handleB, 0.0f);
        RwVoicePlay((void *)ch->handleB, 1);
    }
    ch->state = VOICESTATE_PLAYING;
}

// FUNCTION: 0x001cb1c0
void CSoundHandle::Stop()
{
    struct Raw { char pad[0x14]; void *h; char pad18[8]; void *h2; char pad24[10]; unsigned char state; char pad2f[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    RwVoicePlay(r->h, 0);
    RwVoiceSetWave(r->h, 0);
    if (r->h2) {
        RwVoicePlay(r->h2, 0);
        RwVoiceSetWave(r->h2, 0);
    }
    r->state = VOICESTATE_PLAYING;      // that is, silent
    r->flags &= VOICEF_TAKEN;
}

// FUNCTION: 0x001cb210
bool CSoundHandle::IsActive()
{
    struct Raw { char pad[0x14]; void *h; char pad18[0x16]; unsigned char state; char pad2f[2]; unsigned char f0 : 3, held : 1, f4 : 4; };
    Raw *r = (Raw *)this;
    switch (r->state) {
    case VOICESTATE_PLAYING:
    case VOICESTATE_FADE_OUT:
    case VOICESTATE_FADE_IN:
        return RwVoiceIsPlaying(r->h) != 0;
    case VOICESTATE_PAUSED:
        return r->held;                 // VOICEF_HELD
    default:
        return false;
    }
}
void PoolStreamUpdate(CPoolStream *stream);

// FUNCTION: 0x001cb250
void PoolStreamSetPaused(CPoolStream *stream, bool paused)
{
    struct Raw { char pad[0x2E]; unsigned char state; unsigned char fadeStep; };
    Raw *r = (Raw *)stream;
    switch (r->state) {
    case VOICESTATE_PAUSED:
        if (!paused) {
            r->state = VOICESTATE_FADE_IN;
            PoolStreamUpdate(stream);
            return;
        }
        break;
    case VOICESTATE_PLAYING:
        if (paused == 1) {
            r->state = VOICESTATE_FADE_OUT;
            PoolStreamUpdate(stream);
            return;
        }
        break;
    case VOICESTATE_FADE_IN:            // turn round in the middle of a fade
        if (paused) {
            r->fadeStep = 5 - r->fadeStep;
            r->state = VOICESTATE_FADE_OUT;
            PoolStreamUpdate(stream);
            return;
        }
        break;
    case VOICESTATE_FADE_OUT:
        if (paused != 1) {
            r->fadeStep = 5 - r->fadeStep;
            r->state = VOICESTATE_FADE_IN;
        }
        break;
    }
    PoolStreamUpdate(stream);
}

// FUNCTION: 0x001cb2d0
// One frame of a channel's fade before or after a pause: out over five frames, then it remembers the place in the
// recording and stops the handles; and back in from there.
void PoolStreamUpdate(CPoolStream *stream)
{
    CPlayerChannel *c = (CPlayerChannel *)stream;
    switch (c->state) {
    case VOICESTATE_FADE_IN:
        // It was silent when the pause began.
        if (!(c->flags & VOICEF_HELD)) {
            c->state = VOICESTATE_PLAYING;
            return;
        }
        // The first frame: start again where it stopped.
        if (c->fadeStep == 0) {
            RwVoicePlay(c->handleA, 1);
            RwSoundSetPosition(c->handleA, c->position);
            if (c->handleB) {
                RwVoicePlay(c->handleB, 1);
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
        c->state = VOICESTATE_PLAYING;
        c->fadeStep = 0;
        return;
    case VOICESTATE_FADE_OUT:
        if ((unsigned char)c->fadeStep < 5) {
            if (RwVoiceIsPlaying(c->handleA)) {
                float g = RwSoundGetGain(c->handleA);
                float v = (1.0f - (float)(unsigned char)c->fadeStep * kFifth) * g;
                RwDspSetValueF((int)c->handleA, v);
                if (c->handleB)
                    RwDspSetValueF((int)c->handleB, v);
                c->fadeStep++;
                return;
            }
            // It has come to its end, or was silent: nothing to go on with after the pause.
            c->fadeStep = 0;
            RwVoicePlay(c->handleA, 0);
            if (c->handleB)
                RwVoicePlay(c->handleB, 0);
            unsigned char f = c->flags & ~VOICEF_HELD;
            c->state = VOICESTATE_PAUSED;
            c->flags = f;
            return;
        }
        // Faded out: remember where it was.
        c->flags |= VOICEF_HELD;
        c->position = RwSoundGetPosition(c->handleA);
        RwVoicePlay(c->handleA, 0);
        if (c->handleB)
            RwVoicePlay(c->handleB, 0);
        c->state = VOICESTATE_PAUSED;
        c->fadeStep = 0;
        return;
    }
}

// A CStreamVoice (0x198 bytes; audio/trackaudio.h) as PoolElemInit sees it: m_handle and m_info are its m_mixDescs and m_voices,
// that is the descriptions of the mix and its levels.
struct SPoolElem
{
    char  m_pad00[0x130];
    void *m_table;                      // +0x130 onlineAlloc(count * 0x38)
    int   m_memory, m_memorySize;
    int   m_count;                      // +0x13C
    int   m_numVoices;
    int   m_handle[2];                  // +0x144
    int   m_info[2];                    // +0x14C
    char  m_pad154[8];
    float m_levels[2];                  // +0x15C volumes of the stream's voices
    int   m_owner;                        // +0x164 SStreamVoiceFile::owner
    char  m_pad168[4];
    int   m_stream;                        // +0x16C RwaStreamCreate result
    int   m_state;
    int   m_part[6];                    // +0x174 RwaMixDescAddEntry results
    char  m_pad18c[8];
    bool  m_open, m_paused, m_wasPlaying;
};

// Two fields that the game clears together.
struct SZeroPair
{
    int a, b;
    SZeroPair() { a = 0; b = 0; }
};
static inline void ZeroPair(int *pair) { SZeroPair z; *(SZeroPair *)pair = z; }

// FUNCTION: 0x001cb480 PoolElemInit
// Sets a stream voice up: its RenderWare stream, the records of the `numPieces` pieces of its memory, and for each of its two
// voices the levels of six loudspeakers. m_stream must be stored through a pointer local.
void PoolElemInit(int effects, int numPieces, SPoolElem *elem)
{
    int *streamOut = &elem->m_stream;
    *streamOut = RwaStreamCreate(effects, 0, 0, 0, 0);
    elem->m_levels[0] = 0.0f;
    elem->m_levels[1] = 0.0f;
    elem->m_table = g_onlineAlloc(0x38 * numPieces, 0);
    elem->m_count = numPieces;
    elem->m_open = false;
    elem->m_state = STREAMVOICE_CLOSED;
    elem->m_paused = false;
    elem->m_wasPlaying = false;
    elem->m_memory = 0;
    elem->m_memorySize = 0;
    elem->m_numVoices = 0;
    elem->m_owner = 0;
    memset(elem->m_info, 0, sizeof(elem->m_info));
    memset(elem->m_handle, 0, sizeof(elem->m_handle));
    for (int i = 0; i < 2; i++) {
        int mixDesc = RwaMixDescCreate(1, 6);
        elem->m_handle[i] = mixDesc;
        elem->m_part[0] = RwaMixDescAddEntry(mixDesc, 0, 1);
        elem->m_part[1] = RwaMixDescAddEntry(mixDesc, 0, 2);
        elem->m_part[2] = RwaMixDescAddEntry(mixDesc, 0, 3);
        elem->m_part[3] = RwaMixDescAddEntry(mixDesc, 0, 4);
        elem->m_part[4] = RwaMixDescAddEntry(mixDesc, 0, 5);
        elem->m_part[5] = RwaMixDescAddEntry(mixDesc, 0, 6);
        elem->m_info[i] = RwaMixLevelsCreate(mixDesc);
    }
}

// The stream voice as 0x1CB5B0 / 0x1CB6C0 / 0x1CB7E0 see it.
struct SStreamVoiceFile
{
    char path[0x100];                   // +0x000 file name (path separators as backslashes)
    // RenderWare Audio's RwaStreamFile (renderware/audio/rwastream.h), what to open: `self` is the name, +0x104 what kind of name,
    // +0x114, +0x118 and +0x11C the memory, the records of its pieces and its size, +0x124 the kind of memory, +0x128 the number
    // of buffers.
    void *self;                         // +0x100
    int  m104, m108, m10c, m110, m114, m118, m11c, m120, m124, m128, m12c;
    int  m130, m134, m138;              // +0x130 CStreamVoice's m_table, m_memory (the memory's address) and m_memorySize
    char pad13c[0x164 - 0x13C];
    struct SOwner { char pad00[0x54]; float level; } *owner;   // +0x164 `level`: the seconds played so far. Nobody sets `owner`
    float fade;                         // +0x168 written -1 here, no reader found
    int  handle;                        // +0x16C
    int  state;                         // +0x170
    char pad174[0x190 - 0x174];
    int  m190;                          // +0x190
    char m194;                          // +0x194 stream opened
    char m195;
    char m196;
};


// FUNCTION: 0x001cb5b0
// Opens the file `path` for the stream once its RenderWare stream is free, with room for `numBuffers` pieces waiting to be
// played; true when the file is open and the stream stands at its beginning.
bool CStreamVoice::OpenFile(const char *path, int numBuffers)
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    m_paused = 0;
    m_wasPlaying = 0;
    m_streamGroup = 0;
    flags18D = 0;
    int st = RwStreamGetState(handle);
    if (!v->m194) {
        if (st != RWSTREAMSTATE_NO_FILE)
            return false;
        strncpy(v->path, path, 0x100);
        for (char *p = v->path; *p; p++) {
            if (*p == '/')
                *p = '\\';
        }
        int memorySize = v->m138;
        int memory = v->m134;
        int records = v->m130;
        v->m114 = memory;
        v->m11c = memorySize;
        v->m104 = 1;
        v->m10c = 0;
        v->m110 = 0;
        v->m108 = 0;
        v->m118 = records;
        v->m120 = 0;
        v->m128 = numBuffers;
        v->m12c = 0;
        v->m124 = 1;
        // The self link must be stored inside the argument expression.
        RwaStreamOpen(handle, (*(int *)&v->self = (int)v, (int)&v->self));
        state = STREAMVOICE_OPENING;
        v->m194 = 1;
    }
    return st == RWSTREAMSTATE_STOPPED;
}

// FUNCTION: 0x001cb6c0
// Opens the file and reads it from sample `startSample` of its segment `segment` on, so that it can start at once: called every
// frame until it returns true. The other parameter is the number of buffers.
bool CFeStreamVoice::Open(const char *path, int startSample, int numBuffers, int segment)
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    m_paused = 0;
    m_wasPlaying = 0;
    v->fade = -1.0f;
    if (!v->m194) {
        OpenFile(path, numBuffers);
        return false;
    }
    switch (RwStreamGetState(handle)) {
    case RWSTREAMSTATE_PLAYING:
        RwStreamSetState(handle, RWSTREAM_STOP);
        state = STREAMVOICE_OPENING;
        return false;
    case RWSTREAMSTATE_PAUSED: {
        SRwStreamQuery q;
        state = STREAMVOICE_READY;
        GetPlayingInfo((float *)&startSample, &numBuffers);     // the answers are not used
        q.value = 0;
        q.mode = 3;
        q.flag = 1;
        RwStreamQuery(handle, &q);
        v->m190 = q.count;
        AttachVoices(segment);
        return true;
    }
    case RWSTREAMSTATE_STOPPED:
        state = STREAMVOICE_OPENING;
        RequestData(startSample, segment);
        RwStreamSetState(handle, RWSTREAM_PAUSE);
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
    if (st == RWSTREAMSTATE_NO_FILE || st == RWSTREAMSTATE_OPENING || st == 0)
        return;
    switch (state) {
    case STREAMVOICE_OPENING:
        v->fade = -1.0f;
        if (st == RWSTREAMSTATE_PAUSED) {
            state = STREAMVOICE_READY;
            ApplyVolume();
            return;
        }
        break;
    case STREAMVOICE_PAUSING:
        if (st == RWSTREAMSTATE_PAUSED) {
            state = STREAMVOICE_PAUSED;
            ApplyVolume();
            return;
        }
        break;
    case STREAMVOICE_PLAYING:
        if (v->owner) {
            SRwStreamInfo info;
            info.mode = 3;
            info.flag = 1;
            RwStreamGetInfo(handle, &info);
            v->owner->level = info.seconds;
        }
        // no break: a playing one can come to its end too
    case STREAMVOICE_STOPPING:
        if (st == RWSTREAMSTATE_STOPPED)
            state = STREAMVOICE_ENDED;
        break;
    }
    ApplyVolume();
}

// FUNCTION: 0x001cb900
bool CStreamVoice::Close()
{
    struct Raw { char path0; char pad01[0x13F]; int numVoices; char pad144[0x10]; void *voices[1]; };
    Raw *r = (Raw *)this;
    for (int i = 0; i < r->numVoices; i++)
        RwaVoiceSetMixLevels(r->voices[i], 0);
    r->numVoices = 0;
    RwStreamSetState(handle, RWSTREAM_STOP);
    RwaStreamOpen(handle, 0);
    m_open = false;
    state = STREAMVOICE_CLOSED;
    m_wasPlaying = 0;
    r->path0 = 0;                       // no file
    return true;
}

// FUNCTION: 0x001cb970
void CStreamVoice::Release()
{
    RwAudioFree((void *)handle, 0, 0);
    int *levels = m_voices;             // levels[-2] is the voice's entry of m_mixDescs: RwMixLevelsDestroy frees that one too
    int left = 2;
    do {
        RwMixLevelsDestroy(*levels);
        *levels = 0;
        levels[-2] = 0;
        levels++;
        left--;
    } while (left);
    m_memory = 0;
    handle = 0;
    m_open = false;
    state = STREAMVOICE_CLOSED;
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
// Starts the open stream, or lets a paused one go on. `flag`: it repeats.
void PlayStream(CStreamVoice *voice, int unused, bool flag)
{
    if (voice->state == STREAMVOICE_PLAYING) {
        voice->m_paused = 0;
        return;
    }
    RwaStreamSetLooped(voice->handle, flag != 0);
    RwStreamSetState(voice->handle, RWSTREAM_PLAY);
    voice->state = STREAMVOICE_PLAYING;
    voice->ApplyVolume();
    voice->m_paused = 0;
}

// FUNCTION: 0x001cba60
// Sends the volume of each voice (its own times its group's) and the pitch of the whole stream to RenderWare Audio.
void CStreamVoice::ApplyVolume()
{
    if (RwStreamGetState(handle) == RWSTREAMSTATE_PLAYING || RwStreamGetState(handle) == RWSTREAMSTATE_PAUSED) {
        float slowMotionPitch = (flags18D & VOICEF_NO_SLOWDOWN) ? 1.0f : g_streamBasePitch;
        float groupVol = g_streamGroupLevels[m_streamGroup].volume;
        float groupPitch = g_streamGroupLevels[m_streamGroup].frequencyScale;
        for (unsigned i = 0; i < (unsigned)m_numLevels; i++) {
            SRwVoiceLevel q;
            q.index = i;
            q.level = m_levels[i] * groupVol;
            RwStreamSetVoiceLevel(handle, &q);
        }
        RwStreamSetPitch(handle, groupPitch * slowMotionPitch);    // RwaStreamSetPitch
    }
}

// FUNCTION: 0x001cbb50
// Where the stream has got to: seconds into a segment. False when it neither plays nor waits.
bool CStreamVoice::GetPlayingInfo(float *seconds, int *segment)
{
    int s = RwStreamGetState(handle);
    if (s >= RWSTREAMSTATE_PAUSED && s <= RWSTREAMSTATE_PLAYING) {
        SRwStreamInfo info;
        info.mode = 3;
        info.flag = 1;
        RwStreamGetInfo(handle, &info);
        *seconds = info.seconds;
        *segment = info.segment;
        return true;
    }
    return false;
}

// FUNCTION: 0x001cbbc0
// Has the stream read on from sample `remaining` of the segment `segment`. A place behind the end of the segment is moved back
// piece by piece until it is inside.
void CStreamVoice::RequestData(unsigned remaining, int segment)
{
    SRwStreamQuery q;
    struct { int value, mode, count, flag; } r;      // the request block is the query without its output; `count` = the sample
    SRwVoiceQuery vq;
    SRwStreamRequest req;
    q.value = segment;
    q.mode = 3;
    q.flag = 2;
    RwStreamQuery(handle, &q);
    while ((unsigned)q.pad08 <= remaining) {
        vq.zero = 0;
        vq.index = 0;
        RwStreamGetVoice(handle, &vq);
        int wave = RwaVoiceGetWave(vq.voice);           // +0x10 its format
        int pieceSize = m_memorySize / m_numPieces;     // whole blocks of 36 bytes
        remaining -= RwaWaveGetSamplesFromBytes(wave + 0x10, pieceSize - pieceSize % 0x24);
    }
    req.query = (SRwStreamQuery *)&r;
    req.flush = 1;
    r.mode = 3;
    r.value = segment;
    r.flag = 2;
    r.count = remaining;
    RwStreamSetPosition(handle, &req);
}

// The stream voice as 0x1CBCA0 / 0x1CBD50 see it.
struct SStreamVoiceRaw
{
    char pad000[0x140];
    int  count;                         // +0x140 voices of the stream
    char pad144[8];
    int  voices[2];                     // +0x14C the levels of their loudspeakers
    int  outs[2];                       // +0x154 RenderWare Audio's voices
    char pad15c[0x16C - 0x15C];
    int  handle;                        // +0x16C
    int  state;                         // +0x170
    int  channel[6];                    // +0x174 indices of the levels: two in front, two behind, centre, low frequency
    int  m_pad190;
};

// FUNCTION: 0x001cbca0
// How loud voice `index` (-1: every voice) is in the front, rear, centre and low-frequency loudspeakers.
void CStreamVoice::SetMixLevels(int index, float front, float rear, float centre, float low)
{
    SStreamVoiceRaw *v = (SStreamVoiceRaw *)this;
    int end;
    if (index == -1) {
        end = v->count;
        index = 0;
    } else {
        end = index + 1;
    }
    for (; index < end; index++) {
        int levels = v->voices[index];
        RwMixLevelsSet((void *)levels, v->channel[0], front);
        RwMixLevelsSet((void *)levels, v->channel[1], front);
        RwMixLevelsSet((void *)levels, v->channel[2], rear);
        RwMixLevelsSet((void *)levels, v->channel[3], rear);
        RwMixLevelsSet((void *)levels, v->channel[4], centre);
        RwMixLevelsSet((void *)levels, v->channel[5], low);
    }
}

// FUNCTION: 0x001cbd50
// Gives the voices of the open stream (stereo has two) their loudspeakers.
void CStreamVoice::AttachVoices(int segment)
{
    SStreamVoiceRaw *v = (SStreamVoiceRaw *)this;
    SRwStreamQuery q;
    q.value = segment;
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

// FUNCTION: 0x001cbe00
// Creates the pool of `count` voices for streamed files: every voice is taken once to set it up, then all go back to
// the free list. The memory of a voice is read into in count * unitScale pieces.
void CVoicePool::Init(int count, void *effects, int unitScale)
{
    CONV_STACK_THIS();
    CVoicePool *v = this;
    int bytes = count * 0x1a0 + 0x10;
    void *mem = g_onlineAlloc(bytes, 0);
    v->m_memory = mem;
    v->m_nodes.Init(0x198, 0x10, count, 0, mem, bytes);
    v->m_pool = &v->m_nodes;
    v->m_active = 0;
    for (int i = count; i > 0; i--) {
        SPoolNode *node = v->m_pool->m_free;
        if (node) {
            v->m_pool->m_free = node->m_next;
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
    v->m_slots = (CSlotEntry *)g_onlineAlloc(size, 0);
    memset(v->m_slots, 0, v->m_count << 3);
    SPoolNode *&active = v->m_active;   // must stay a reference
    SPoolNode *head = active;
    if (head) {
        SPoolNode *tail = head;
        while (tail->m_next)
            tail = tail->m_next;
        SPoolNode *free = v->m_pool->m_free;
        tail->m_next = free;
        if (free)
            free->m_prev = tail;
        v->m_pool->m_free = head;
        v->m_active = 0;
    }
    v->m_soleVoice = 0;
}

struct SVoiceRaw { char pad00[0x134]; int memoryAddress; int memorySize; };      // +0x134 slot in the pool's table

// FUNCTION: 0x001cc010
// Gives a stream voice back: its slot in the table is free again and its node, which stands in front of it, goes to the free list.
void CVoicePool::Release(CStreamVoice *voice)
{
    CVoicePool *p = this;
    SVoiceRaw *v = (SVoiceRaw *)voice;
    if (p->m_soleVoice) {
        for (int i = 0; i < p->m_count; i++)
            p->m_slots[i].m_used = false;
        p->m_soleVoice = 0;
    } else {
        int id = v->memoryAddress;
        for (int i = 0; i < p->m_count; i++) {
            if (p->m_slots[i].m_offset == id) {
                p->m_slots[i].m_used = false;
                break;
            }
        }
    }
    v->memoryAddress = 0;
    v->memorySize = 0;
    SPoolNode *node = (SPoolNode *)((char *)voice - 8);
    if (node->m_next)
        node->m_next->m_prev = node->m_prev;
    if (node->m_prev) {
        node->m_prev->m_next = node->m_next;
        node->m_prev = 0;
    } else {
        p->m_active = node->m_next;
    }
    SPoolNode *old = p->m_pool->m_free;
    node->m_next = old;
    if (old)
        old->m_prev = node;
    p->m_pool->m_free = node;
}

// FUNCTION: 0x001cc0c0
void CVoicePool::StopAll()
{
    struct Raw { Raw *next; char pad[0x174 - 4]; int handle; int state; char pad17c[0x19e - 0x17c]; char wasPlaying; };
    for (Raw *v = (Raw *)m_active; v; v = v->next) {
        if (v->state != STREAMVOICE_STOPPING && v->state != STREAMVOICE_ENDED) {
            v->state = STREAMVOICE_STOPPING;
            RwStreamSetState(v->handle, RWSTREAM_STOP);
        }
        v->wasPlaying = 0;              // Resume must not start it
    }
}

// FUNCTION: 0x001cc110
// How many streamed files are being opened.
int CVoiceList::CountOpening()
{
    int n = 0;
    for (CVoiceNode *v = m_head; v; v = v->m_next) {
        if (v->m_state == STREAMVOICE_OPENING)
            n++;
    }
    return n;
}

// The same as Base36DigitValue 0x1CC230 (base 36 too, not hexadecimal), for CopyVariantName, which must expand it.
static __forceinline bool Base36DigitValueInline(char c, unsigned char *out)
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
// Copies the name of a recording that exists in several variants, and takes another variant if `mode` (ESoundVariant) says so.
// The variant is the base-36 digit at `digitAt`; the digit at `countAt` says how many there are (0 counts as 1). A
// variant above the count stays. Without a digit at `digitAt` the number `digitAt` itself is written there; without one
// at `countAt` the variant stays. A digit of 36 or more leaves the character as it is.
void CopyVariantName(char *buf, unsigned char digitAt, unsigned char countAt, const char *name, int mode)
{
    CONV_STACK(buf); CONV_STACK(digitAt); CONV_STACK(countAt);
    unsigned char digit;
    if (Base36DigitValueInline(name[digitAt], &digit)) {
        unsigned char count;
        if (Base36DigitValueInline(name[countAt], &count)) {
            if (count == 0)
                count = 1;
            if (digit > count)
                mode = SOUNDVARIANT_AS_NAMED;
            switch (mode) {
            case SOUNDVARIANT_NEXT:
                digit = (unsigned char)((digit + 1) % count);
                break;
            case SOUNDVARIANT_RANDOM:
                digit = (unsigned char)((unsigned)g_soundRandom.Int() % count);
                break;
            }
        }
    } else {
        // MATCH_VOLATILE: the game reads the parameter again here.
        digit = *(MATCH_VOLATILE unsigned char *)&digitAt;
    }
    // strcpy(buf, name), written out. matching: the equal arms are one more use of name inside the loop (no
    // instruction), which gives name ESI and mode EBX
    const char *from = name;
    char *to = buf;
    char ch;
    do {
        ch = name ? *from : *from;
        *to = ch;
        from++;
        to++;
    } while (ch);
    if (digit >= 10 && digit < 36)
        buf[digitAt] = (char)(digit + 'A' - 10);
    else if (digit <= 10)
        buf[digitAt] = (char)(digit + '0');
}

// FUNCTION: 0x001cc230
bool Base36DigitValue(char c, unsigned char *out)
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
void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int variant)
{
    char variantName[0x100];
    CopyVariantName(variantName, g_variantDigitAt, g_variantCountAt, name, variant);
    sprintf(out, "%s%s%s", dir, variantName, ext);
}

// FUNCTION: 0x001cc2c0
// Sets one of the player's voices up: its sound, and in surround the levels of the six loudspeakers and the reverb.
// The zero store is written before the 1.0 store, after the int/byte stores; the scheduler still emits 1.0 first.
void InitPoolVoice(CPoolVoice *voice, const SVoiceInitCfg *cfg)
{
    // The voice by offsets. The other views of it in this file have the names.
    struct SRaw
    {
        char  b00;
        char  pad01[3];
        int   h04, h08, h0c, m10, m14, m18;     // mix description, its levels, RenderWare's sound; recording, start serial, position
        float f1c, f20, f24, f28;               // volume, frequency, release time left, release time
        char  pad2c[0x30 - 0x2C];
        float f30;                              // start delay
        char  b34, b35, b36, b37, b38, b39, b3a, b3b, b3c, b3d; // state, fade step, group, flags, the numbers of the six levels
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

// Sets a number of a RenderWare sound (cdecl, outside LTCG); its own name there is RwaObjectRefSetReal.
extern "C" void RwSoundSetParam(void *handle, int param, int flag, float value);   // 0x001FBB40

// The pooled voice as 0x1CCED0 sees it.
struct SPoolSoundRaw
{
    char          pad00[0x60];
    void         *handle;               // +0x60
    int           wave;                  // +0x64 the recording (RwaSoundSource::wave, not the mix levels behind it), 0 = none
    char          pad68[4];
    int           position;                // +0x6C the place in the recording, in samples
    char          pad70[8];
    float         frequency;                 // +0x78
    char          pad7C[0x85 - 0x7C];
    unsigned char volume;               // +0x85
    char          pad86[0x8A - 0x86];
    unsigned char flags;                // +0x8A bit 1: it plays (rwaSOUNDFLAGPLAYING)
};

// A voice (CVoice) as 0x1CC700 sees it.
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
    float          startDelay;                // +0x30 seconds left before a delayed sound starts
    unsigned char  state;               // +0x34
    char           pad35;
    unsigned char  group;               // +0x36 stream group
    unsigned char  flags;               // +0x37
    char           pad38[0x3F - 0x38];
    unsigned char  ignoreVolume;                 // +0x3F the effects volume does not apply
};

// Sets a vector of a RenderWare sound (cdecl, outside LTCG); its own name there is RwaObjectRefSet.
extern "C" void RwSoundSetVec(void *handle, int param, int flag, const float *v);   // 0x001FBAE0

// The sound object of a playing voice as 0x1CC3E0 sees it: what has been handed to RenderWare Audio.
struct SSetSoundRaw
{
    char          pad00[0x30];
    CVec3f        pos;                  // +0x30
    CVec3f        vel;                  // +0x3C
    char          pad48[0x60 - 0x48];
    void         *handle;               // +0x60
    char          pad64[8];
    int           position;                // +0x6C the place in the recording, in samples
    char          pad70[8];
    float         frequency;                 // +0x78
    float         m_minDist;            // +0x7C
    float         m_maxDist;            // +0x80
    char          pad84;
    unsigned char volume;               // +0x85
};
// The playing voice (CVoice) itself: what the game asked for.
struct SSetVoiceRaw
{
    char           stopped;             // +0x00 the opposite: a looped sound that should play does not. Nobody reads it
    char           pad01[0x0B];
    SSetSoundRaw  *sound;               // +0x0C
    char           pad10[0x0C];
    float          volume;              // +0x1C
    float          frequency;                // +0x20
    char           pad24[8];
    float          maxDistance;                // +0x2C
    char           pad30[6];
    unsigned char  group;               // +0x36
    unsigned char  flags;               // +0x37 VOICEF_*; 0x20: got parameters since the last Update, 0x40: looped,
                                        // 0x80: StartVoice has started it, until Update or SetParams finds it silent
    char           pad38[6];
    unsigned char  settingsCount;            // +0x3E how often it got parameters since its start, up to g_minSettingsHeard
    unsigned char  ignoreVolume;             // +0x3F the effects volume does not apply
};
void PoolVoiceUpdate(CPoolVoice *voice);

// FUNCTION: 0x001cc3e0 ?SetParams@CVoice@@QAEXPBUCSoundParams@@@Z
// Gives a playing voice new parameters: distances, frequency, volume, velocity, position and the sample to go on from; the
// ones that are not set in `params` stay as they are. `out` must stay one variable for all values that go to the handle.
void CVoice::SetParams(const CSoundParams *params)
{
    SSetVoiceRaw *v = (SSetVoiceRaw *)this;
    float groupVol = g_streamGroupLevels[v->group].volume;
    float groupPitch = g_streamGroupLevels[v->group].frequencyScale;
    if (IsPlaying()) {
        if (v->settingsCount < g_minSettingsHeard)
            v->settingsCount++;
        if (params->m_minDistance != FLT_MIN) {
            v->sound->m_minDist = params->m_minDistance;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, RWSOUND_MIN_DISTANCE, 1, params->m_minDistance);
        }
        if (params->m_maxDistance != FLT_MIN) {
            v->sound->m_maxDist = params->m_maxDistance;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, RWSOUND_MAX_DISTANCE, 1, params->m_maxDistance);
            v->maxDistance = params->m_maxDistance;
        }
        if (params->m_frequency >= 0.0f)
            v->frequency = params->m_frequency;
        float out;
        void *handle;
        if (VOICEF_NO_SLOWDOWN & v->flags) {
            v->sound->frequency = v->frequency * groupPitch;
            handle = v->sound->handle;
            if (handle) {
                out = v->frequency * groupPitch;
                RwSoundSetParam(handle, RWSOUND_FREQUENCY, 1, out);
            }
        } else {
            float slowMotionPitch = g_streamBasePitch;
            v->sound->frequency = groupPitch * (v->frequency * slowMotionPitch);
            handle = v->sound->handle;
            if (handle) {
                out = groupPitch * (v->frequency * slowMotionPitch);
                RwSoundSetParam(handle, RWSOUND_FREQUENCY, 1, out);
            }
        }
        if (params->m_volume >= 0.0f) {
            float requested = params->m_volume;
            v->volume = requested;
            v->volume = requested < 0.0f ? 0.0f : (requested > 1.0f ? 1.0f : requested);
        }
        if (!v->ignoreVolume)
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
            RwSoundSetParam(handle, RWSOUND_VOLUME, 1, out);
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
        if (params->m_startSample != 0xFFFFFFFF && params->m_startSample < ((CSoundFormatHolder *)params->m_sound)->NumSamples()) {
            v->sound->position = params->m_startSample;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, RWSOUND_POSITION, 1, *(const float *)&params->m_startSample);
        }
        v->stopped = 0;
    } else if (v->flags & 0x80) {
        v->stopped = 1;
        v->flags &= 0x7F;
    }
    PoolVoiceUpdate((CPoolVoice *)this);
    v->flags |= 0x20;
}
void PoolVoiceUpdate(CPoolVoice *voice);

// FUNCTION: 0x001cc700 ?Update@CVoice@@
// Per frame (d = seconds passed): sends pitch and volume of the voice to its sound object, starts it when its delay is over,
// and runs its release and its fades around a pause.
void CVoice::Update(float d)
{
    SVoiceUpd *v = (SVoiceUpd *)this;
    v->flags &= 0xDF;
    if (v->state == VOICESTATE_PLAYING) {
        // The pitch, lower in slow motion.
        float groupVol = g_streamGroupLevels[v->group].volume;
        float groupPitch;
        float out;                      // whatever goes to RenderWare Audio next: a frequency or a volume
        void *handle;
        groupPitch = g_streamGroupLevels[v->group].frequencyScale;
        if (v->flags & VOICEF_NO_SLOWDOWN) {
            v->sound->frequency = v->frequency * groupPitch;
            handle = v->sound->handle;
            if (handle) {
                out = v->frequency * groupPitch;
                RwSoundSetParam(handle, RWSOUND_FREQUENCY, 1, out);
            }
        } else {
            float slowMotionPitch = g_streamBasePitch;
            v->sound->frequency = groupPitch * (v->frequency * slowMotionPitch);
            handle = v->sound->handle;
            if (handle) {
                out = groupPitch * (v->frequency * slowMotionPitch);
                RwSoundSetParam(handle, RWSOUND_FREQUENCY, 1, out);
            }
        }
        // The volume: its own, the effects volume of the options and its group's.
        if (!v->ignoreVolume)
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
            RwSoundSetParam(handle, RWSOUND_VOLUME, 1, out);
        // Start a sound whose delay is over, or fade out one that was released.
        if (v->flags & VOICEF_DELAYED) {
            v->startDelay -= d;
            if (v->startDelay < 0.0f) {
                RwSoundPlay((RwSound *)v->sound, 1);
                v->flags &= 0xFC;
            }
        } else if (v->flags & VOICEF_RELEASE) {
            if (v->releaseLeft > 0.0f) {
                SPoolSoundRaw *snd = v->sound;
                if (snd->flags & 2) {
                    out = (v->releaseLeft / v->releaseTime) * ((float)snd->volume * (1.0f / 255.0f));
                    snd->volume = (unsigned char)(unsigned)(out * 255.0f);
                    handle = v->sound->handle;
                    if (handle)
                        RwSoundSetParam(handle, RWSOUND_VOLUME, 1, out);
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



// The output of a mix description (RwaMixEntry::output, renderware/audio/rwamix.h) for a DirectSound mix bin
// (DSMIXBIN_; the reverb is DSMIXBIN_I3DL2). (Inlined six times by 0x1CD200.)
// ORIGINAL BUG: there is no default case, so an unknown selector returns an uninitialised r. The game's
// code reads it from a dead stack slot (the spent loop counter, 0 in practice); a port should return 0.
static __forceinline int RemapMixBin(int v)
{
    int r;
    switch (v) {
    case DSMIXBIN_FRONT_LEFT: case DSMIXBIN_FRONT_RIGHT:
        r = v + 1;
        break;
    case DSMIXBIN_FRONT_CENTER: case DSMIXBIN_LOW_FREQUENCY:
        r = v + 3;
        break;
    case DSMIXBIN_BACK_LEFT: case DSMIXBIN_BACK_RIGHT:
        r = v - 1;
        break;
    case DSMIXBIN_I3DL2:
        return 7;
    case DSMIXBIN_FXSEND_0:  case DSMIXBIN_FXSEND_1:  case DSMIXBIN_FXSEND_2:  case DSMIXBIN_FXSEND_3:
    case DSMIXBIN_FXSEND_4:  case DSMIXBIN_FXSEND_5:  case DSMIXBIN_FXSEND_6:  case DSMIXBIN_FXSEND_7:
    case DSMIXBIN_FXSEND_8:  case DSMIXBIN_FXSEND_9:  case DSMIXBIN_FXSEND_10: case DSMIXBIN_FXSEND_11:
    case DSMIXBIN_FXSEND_12: case DSMIXBIN_FXSEND_13: case DSMIXBIN_FXSEND_14: case DSMIXBIN_FXSEND_15:
    case DSMIXBIN_FXSEND_16: case DSMIXBIN_FXSEND_17: case DSMIXBIN_FXSEND_18: case DSMIXBIN_FXSEND_19:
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

// The voice as 0x1CC910 sees it (SSetVoiceRaw with the cue, serial and start delay).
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
    float           startDelay;               // +0x30 seconds left before the sound starts
    unsigned char   state;              // +0x34
    char            pad35;
    unsigned char   group;              // +0x36
    unsigned char   flags;              // +0x37
    char            pad38[6];
    unsigned char   settingsCount;           // +0x3E
    unsigned char   ignoreVolume;            // +0x3F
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
        RwSoundSetParam(v->sound->handle, RWSOUND_VOLUME, 1, volume);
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
    v->group = params->m_group;
    CSound *snd = params->m_sound;
    v->cue = snd;
    RwSoundSetWave((RwSound *)v->sound, (void *)snd->m_data);
    float groupVol = g_streamGroupLevels[v->group].volume;
    float frequency = g_streamGroupLevels[v->group].frequencyScale;     // the group's pitch first, then times the others
    int looped = params->m_looped != 0;
    if (looped)
        v->sound->flags8a |= 4;
    else
        v->sound->flags8a &= 0xFB;
    if (v->sound->handle)
        RwSoundSetParam(v->sound->handle, RWSOUND_LOOPED, 1, *(float *)&looped);
    if (looped)
        v->flags |= 0x40;
    else
        v->flags &= 0xBF;
    if (params->m_frequency >= 0.0f)
        v->frequency = params->m_frequency;
    else
        v->frequency = (float)v->cue->m_data->m_sampleRate;
    frequency = g_streamBasePitch * frequency;
    frequency = frequency * v->frequency;
    if (frequency <= 1000.0f)
        frequency = 1000.0f;
    v->sound->freq = frequency;
    if (v->sound->handle)
        RwSoundSetParam(v->sound->handle, RWSOUND_FREQUENCY, 1, frequency);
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
    float out = v->ignoreVolume ? groupVol * v->volume : g_engineVolumeScale * groupVol * v->volume;
    SetSoundVolume(v, ClampLevel(out, 0.0f, 1.0f));
    if (params->m_minDistance == FLT_MIN) {
        v->sound->minDist = 10.0f;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, RWSOUND_MIN_DISTANCE, 1, 10.0f);
    } else {
        v->sound->minDist = params->m_minDistance;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, RWSOUND_MIN_DISTANCE, 1, params->m_minDistance);
    }
    if (params->m_maxDistance == FLT_MIN) {
        v->sound->maxDist = 50.0f;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, RWSOUND_MAX_DISTANCE, 1, 50.0f);
        v->maxDistance = 50.0f;
    } else {
        v->sound->maxDist = params->m_maxDistance;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, RWSOUND_MAX_DISTANCE, 1, params->m_maxDistance);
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
    unsigned int start = params->m_startSample;
    if (start != 0xFFFFFFFF) {
        CSoundFormat fmt = params->m_sound->m_data->m_format;
        unsigned int length = (unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (start < length) {
            v->sound->value = start;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, RWSOUND_POSITION, 1, *(const float *)&params->m_startSample);
        }
    }
    if (params->m_startDelay > 0.0f) {
        v->startDelay = params->m_startDelay;
        v->flags |= VOICEF_TAKEN | VOICEF_DELAYED;
    } else {
        v->startDelay = 0.0f;
        v->flags &= 0xFD;
    }
    v->state = VOICESTATE_PLAYING;
    if (!(v->flags & VOICEF_DELAYED))
        RwSoundPlay((RwSound *)v->sound, 1);
    voice->SetMixLevels(1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0);
    v->settingsCount = 0;
}

// FUNCTION: 0x001ccda0
void CVoice::Stop()
{
    struct Raw { char pad[0xC]; RwSound *sound; char pad10[0x20]; float startDelay; bool state; char pad35[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    RwSoundPlay(r->sound, 0);
    RwSoundSetWave(r->sound, 0);
    r->state = false;                   // VOICESTATE_PLAYING, that is, silent
    r->startDelay = 0.0f;
    r->flags &= VOICEF_TAKEN;
}

// FUNCTION: 0x001ccdd0 ?IsPlaying@CVoice@@QAE_NXZ (same code as CSound3D::IsPlaying)
// A looped sound (flag 0x40) counts as playing as long as nobody has found it silent (0x80), any other while RenderWare Audio
// plays it, a paused one when it will go on after the pause.
bool CVoice::IsPlaying()
{
    struct RwaSoundRaw { char pad[0x8A]; unsigned char flags; };        // bit 1: it plays
    struct Raw { char stopped; char pad01[0xB]; RwaSoundRaw *sound; char pad10[0x24]; unsigned char state; char pad35[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    switch (r->state) {
    case VOICESTATE_PLAYING:
    case VOICESTATE_FADE_OUT:
    case VOICESTATE_FADE_IN: {
        unsigned char fl = r->flags;
        if (fl & 0x40) {
            fl &= 0x80;
            if (fl) {
                if (!(r->sound->flags & 2) && r->state == VOICESTATE_PLAYING)
                    r->stopped = 1;
            }
            return fl > 0;
        }
        return (r->sound->flags >> 1) & 1;
    }
    case VOICESTATE_PAUSED:
        return (r->flags & VOICEF_HELD) > 0;
    }
    return false;
}

// FUNCTION: 0x001cce50
void PoolVoiceSetPaused(CPoolVoice *voice, bool paused)
{
    struct Raw { char pad[0x34]; unsigned char state; unsigned char fadeStep; };
    Raw *r = (Raw *)voice;
    switch (r->state) {
    case VOICESTATE_PAUSED:
        if (!paused) {
            r->state = VOICESTATE_FADE_IN;
            PoolVoiceUpdate(voice);
            return;
        }
        break;
    case VOICESTATE_PLAYING:
        if (paused) {
            r->state = VOICESTATE_FADE_OUT;
            PoolVoiceUpdate(voice);
            return;
        }
        break;
    case VOICESTATE_FADE_IN:            // turn round in the middle of a fade
        if (paused) {
            r->fadeStep = 5 - r->fadeStep;
            r->state = VOICESTATE_FADE_OUT;
            PoolVoiceUpdate(voice);
            return;
        }
        break;
    case VOICESTATE_FADE_OUT:
        if (paused != 1) {
            r->fadeStep = 5 - r->fadeStep;
            r->state = VOICESTATE_FADE_IN;
        }
        break;
    }
    PoolVoiceUpdate(voice);
}
extern "C" int  RwSoundGetParam(void *handle, int param, int flag, int arg);     // 0x001FBBB0
// The same voice with the fields for fading it in and out around a pause.
struct SPoolVoiceRaw
{
    char           pad00[0x0C];
    SPoolSoundRaw *sound;               // +0x0C
    char           pad10[8];
    int            position;               // +0x18 where the sound goes on after a pause, in samples
    char           pad1c[0x34 - 0x1C];
    unsigned char  state;               // +0x34 EVoiceState
    unsigned char  step;                // +0x35 fade step
    char           pad36;
    unsigned char  flags;               // +0x37
    char           pad38[0x3E - 0x38];
    unsigned char  settingsCount;            // +0x3E as in SSetVoiceRaw: a voice that is newer than g_minSettingsHeard settings stays silent
};

// FUNCTION: 0x001cced0 ?PoolVoiceUpdate@@
// One frame of a voice's fade before or after a pause: out over five frames, then it remembers the place in the
// recording and stops; and back in from there. `snd` must stay one local of the whole function.
void PoolVoiceUpdate(CPoolVoice *voice)
{
    SPoolVoiceRaw *v = (SPoolVoiceRaw *)voice;
    SPoolSoundRaw *snd;
    bool spill;                // the game keeps this byte on the stack ([esp+7]) and never reads it back
    CONV_EXPOSE_BYTE(spill);
    float volume;
    void *handle;
    switch (v->state) {
    case VOICESTATE_FADE_IN:
        // It was silent when the pause began.
        if (!(v->flags & VOICEF_HELD)) {
            v->state = VOICESTATE_PLAYING;
            return;
        }
        // The first frame: start again where it stopped.
        if (v->step == 0) {
            RwSoundPlay((RwSound *)v->sound, 1);
            v->sound->position = v->position;
            handle = v->sound->handle;
            if (handle)
                RwSoundSetParam(handle, RWSOUND_POSITION, 1, *(float *)&v->position);
        }
        if (v->step < 5 && ((CVoice *)v)->IsPlaying()) {
            snd = v->sound;
            volume = ((float)snd->volume * (1.0f / 255.0f)) * ((float)v->step * kFifth);
            if (v->settingsCount < g_minSettingsHeard)
                volume = 0.0f;
            snd->volume = (unsigned char)(unsigned)(volume * 255.0f);
            handle = v->sound->handle;
            break;
        }
        v->state = VOICESTATE_PLAYING;
        v->step = 0;
        return;
    case VOICESTATE_FADE_OUT:
        if (v->step < 5) {
            // It has come to its end, or was silent: nothing to go on with after the pause.
            unsigned char fl = v->flags;
            if (fl & 0x40) {
                if (!(fl & 0x80)) {
                    v->flags = fl & ~VOICEF_HELD;
                    v->state = VOICESTATE_PAUSED;
                    v->step = 0;
                    return;
                }
            } else {
                spill = (v->sound->flags >> 1) & 1;
                if (!spill) {
                    v->flags = fl & ~VOICEF_HELD;
                    v->state = VOICESTATE_PAUSED;
                    v->step = 0;
                    return;
                }
            }
            snd = v->sound;
            volume = (1.0f - (float)v->step * kFifth) * ((float)snd->volume * (1.0f / 255.0f));
            if (v->settingsCount < g_minSettingsHeard)
                volume = 0.0f;
            snd->volume = (unsigned char)(unsigned)(volume * 255.0f);
            handle = v->sound->handle;
            break;
        }
        // Faded out: remember where it was.
        {
            SPoolSoundRaw *done = v->sound;
            int position;
            if (done->wave) {
                v->flags |= VOICEF_HELD;
                if (done->handle && (done->flags & 2))
                    position = RwSoundGetParam(done->handle, RWSOUND_POSITION, 2, 0);
                else
                    position = done->position;
                v->sound->position = position;
                v->position = position;
                RwSoundPlay((RwSound *)v->sound, 0);
            }
            v->state = VOICESTATE_PAUSED;
            v->step = 0;
            return;
        }
    default:
        return;
    }
    if (handle)
        RwSoundSetParam(handle, RWSOUND_VOLUME, 1, volume);
    v->step++;
}
extern "C" void RwVoiceSetMixFlag(void *handle, int flag);                       // 0x001FACB0

// FUNCTION: 0x001cd0d0
// How loud the voice is in each of the six loudspeakers. `flag` goes to the recording (RwaWaveSetFlag80, meaning unknown).
void CVoice::SetMixLevels(float frontLeft, float frontRight, float centre, float low, float rearLeft, float rearRight, int flag)
{
    struct Raw { char pad00[8]; void *mixLevels; struct Snd { char pad[0x64]; void *wave; } *snd; char pad10[0x28]; unsigned char ch[6]; };
    Raw *r = (Raw *)this;
    RwMixLevelsSet(r->mixLevels, r->ch[0], frontLeft);
    RwMixLevelsSet(r->mixLevels, r->ch[1], frontRight);
    RwMixLevelsSet(r->mixLevels, r->ch[2], centre);
    RwMixLevelsSet(r->mixLevels, r->ch[3], low);
    RwMixLevelsSet(r->mixLevels, r->ch[4], rearLeft);
    RwMixLevelsSet(r->mixLevels, r->ch[5], rearRight);
    void *wave = r->snd->wave;
    if (wave) {
        if ((char)flag)
            RwVoiceSetMixFlag(wave, 1);
        else
            RwVoiceSetMixFlag(wave, 0);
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
    m_startDelay = 0.0f;
    m_maxDistance = 50.0f;
    m_minDistance = 15.0f;
    m_startSample = -1;
    m_group = 0;
    m_looped = false;
    m_ignoreVolumeOption = false;
}

// FUNCTION: 0x001cd200
// Brings the player up: the 16 channels, the 24 hardware voices that RenderWare Audio shares out among the sounds, and the 140
// voices of the game. (The array of mix items has 9 places, of which the game fills 7.)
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
    int *handle = self->m_hardwareVoices;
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
    RwaSoundManagerSetVoices(init->m_effects, self->m_hardwareVoices, 24);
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
        g_streamGroupLevels[i].volume = g_streamGroupLevels[i].frequencyScale = 1.0f;
    Update(1.0f, 1.0f, 0.0f, 0.0f);
}

static __forceinline bool HandleBusy(void *handle) { return RwVoiceIsPlaying(handle) != 0; }

// FUNCTION: 0x001cd620
// Per-frame update of the player: updates all channels and voices, puts the finished ones that nobody has taken on their stacks of
// free ones, then runs the fades of the groups. `slowMotionPitch` lowers the pitch of everything without VOICEF_NO_SLOWDOWN,
// `d` = seconds passed. Both loops must index, not step a pointer.
void CSoundPlayer::Update(float slowMotionPitch, float sfxVolume, float time, float d)
{
    CONV_STACK(time);               // unused, but the original keeps the stack slot (ret 0xC)
    CVoiceSlotPool *self = (CVoiceSlotPool *)m_pad;
    g_streamBasePitch = slowMotionPitch;
    g_engineVolumeScale = sfxVolume;
    self->m_freeStreamCount = 0;
    for (unsigned char i = 0; i < 16; i++) {
        CPlayerChannel *channel = (CPlayerChannel *)self->m_streams + i;
        channel->Update();
        bool active = false;
        switch (channel->state) {
        case VOICESTATE_PLAYING:
        case VOICESTATE_FADE_OUT:
        case VOICESTATE_FADE_IN:
            active = RwVoiceIsPlaying(channel->handleA) != 0;
            break;
        case VOICESTATE_PAUSED:
            if (channel->flags & VOICEF_HELD)
                continue;
            break;
        }
        if (active || (channel->flags & VOICEF_TAKEN) > 0)
            continue;
        RwVoicePlay(channel->handleA, 0);
        RwVoiceSetWave(channel->handleA, 0);
        if (channel->handleB) {
            RwVoicePlay(channel->handleB, 0);
            RwVoiceSetWave(channel->handleB, 0);
        }
        channel->state = VOICESTATE_PLAYING;
        channel->flags &= VOICEF_TAKEN;
        self->m_freeStreams[self->m_freeStreamCount] = i;
        ++self->m_freeStreamCount;
    }
    self->m_freeCount = 0;
    for (unsigned char i = 0; i < 0x8C; i++) {
        CVoice *voice = (CVoice *)&self->m_voices[i];
        voice->Update(d);
        if (!voice->IsPlaying() && !((voice->flags37 & VOICEF_TAKEN) > 0)) {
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
        RwVoicePlay(channel->handleA, 0);
        RwVoiceSetWave(channel->handleA, 0);
        if (channel->handleB) {
            RwVoicePlay(channel->handleB, 0);
            RwVoiceSetWave(channel->handleB, 0);
        }
        channel->state = VOICESTATE_PLAYING;
        channel->flags &= VOICEF_TAKEN;
    }
    CPoolVoice *voice = ((CVoiceSlotPool *)m_pad)->m_voices;
    for (int i = 0; i < 140; i++, voice++) {
        CSfxVoice *v = (CSfxVoice *)voice;
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= VOICEF_TAKEN;
    }
}

// FUNCTION: 0x001cd800
// Reserves a channel that neither plays nor is taken; 0 when there is none. The compare `<= 0` must stay.
CPoolStream *CVoiceSlotPool::AllocStream()
{
    struct Raw { char pad00[0x14]; void *handle; char pad18[0x16]; unsigned char state; char pad2f[2]; unsigned char used : 1, f1 : 1, f2 : 1, held : 1; };
    for (unsigned i = 0; i < 16; i++) {
        Raw *s = (Raw *)&m_streams[i];
        bool busy = false;
        switch (s->state) {
        case VOICESTATE_PLAYING:
        case VOICESTATE_FADE_OUT:
        case VOICESTATE_FADE_IN:
            busy = RwVoiceIsPlaying(s->handle) != 0;
            break;
        case VOICESTATE_PAUSED:
            if (s->held)                // it goes on after the pause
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
        v->m_flags |= VOICEF_TAKEN;
        return &m_voices[m_free[m_freeCount]];
    }
    return 0;
}

// ---- CSoundPlayer::Play (0x1CD8D0) ----

#pragma inline_depth(0)     // LengthSq is called out of line here
// FUNCTION: 0x001cd8d0
// Starts a sound on a free voice from the player's stack and returns the voice (0 if none). Of the sounds that don't
// repeat, silent ones and those with the distance flag that are further than their maximum distance from the
// listener are dropped.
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
// Starts a sound, looped or not, on one of the player's 16 channels (free ones on the byte stack at +0x2870). Of the sounds
// that don't repeat, silent ones and those with the distance flag further than 50 units from the listener are dropped. The
// loudspeakers before the extra one are set to full volume for the first voice and to silence for the second.
CVoice *CSoundPlayer::PlayOnStream(const CSoundParams *params)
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
        void *levelsA = (void *)channel->levelsA;
        unsigned char extraA = channel->extraA;
        for (int i = 0; i < extraA; i++)
            RwMixLevelsSet(levelsA, i, 1.0f);
        unsigned char extraB = channel->extraB;
        void *levelsB = (void *)channel->levelsB;
        for (int i = 0; i < extraB; i++)
            RwMixLevelsSet(levelsB, i, 0.0f);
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
unsigned char g_variantDigitAt = 6;                          // 0x003F7BD4 where a file's name has the digit of its variant
unsigned char g_variantCountAt = 7;                          // 0x003F7BD5 where it has the number of variants
unsigned char g_minSettingsHeard = 10;                         // 0x003F7BD6 the largest SSetVoiceRaw::settingsCount
SOnlineMemHooks g_defaultMemHooks;                       // 0x004A1BC0
CRandom g_soundRandom;                                    // 0x004A1BE0
// 16 groups, as CSoundPlayer::Init sets them (0x1CD490). Group 13 is the music's (g_musicVolumeScale,
// include/audio/musicstream.h).
SStreamGroupLevel g_streamGroupLevels[16];               // 0x004A1BE8
char g_unknown4A1BD0[0x10];                              // 0x004A1BD0 nothing touches these two; they stand between and behind this
char g_unknown4A1C68[8];                                 // 0x004A1C68 file's variables, so they are its own
CFeStreamBuffer *g_memHookOwner = 0;                     // 0x004A1ED8
int g_unknown4A1EDC[3] = { 0 };                          // 0x004A1EDC nothing touches it
int g_channelSerial = 0;                                 // 0x004A1EE8
float g_streamBasePitch = 0.0f;                         // 0x004A1EEC
float g_engineVolumeScale = 0.0f;                              // 0x004A1EF0
// ==== end of data ====
