// Audio engine core (config/tu_split.csv tu 559, 0x1C9500-0x1CE050): the small helpers.
#include "cg1/audioengine.h"
#include "core/rdataconst.h"            // g_k3A69B4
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

// FUNCTION: 0x001c9e50 ?FindSound@CSoundBankList@@QAEPAUCSound@@PB_KH@Z
// esc87: the bank is a typed sub-object pointer taken first and the flag is read THROUGH it (`b->loaded`):
// that gives the game's bank=EAX (lea above the je) and flag=CL. `node->loaded` + `node->bank` (array
// decay) put the flag in AL and the bank lea in ECX after the branch.
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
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

// The orientation block behind CListenerRef::m_data (placeholder).
struct SListenerFrame
{
    char     pad00[0x48];
    CVec3f   m_front;                   // +0x48
    CVec3f   m_up;                      // +0x54
    CVec3f   m_right;                   // +0x60 up x front
    unsigned m_dirty;                   // +0x6C bit 2 = up changed, bit 3 = front changed
};

#define LISTENER_FRAME(r) ((SListenerFrame *)(r)->m_data)
static __forceinline void UpdateRight(CListenerRef *r)
{
    LISTENER_FRAME(r)->m_right.x = LISTENER_FRAME(r)->m_up.z * LISTENER_FRAME(r)->m_front.y - LISTENER_FRAME(r)->m_up.y * LISTENER_FRAME(r)->m_front.z;
    LISTENER_FRAME(r)->m_right.y = LISTENER_FRAME(r)->m_up.x * LISTENER_FRAME(r)->m_front.z - LISTENER_FRAME(r)->m_up.z * LISTENER_FRAME(r)->m_front.x;
    LISTENER_FRAME(r)->m_right.z = LISTENER_FRAME(r)->m_up.y * LISTENER_FRAME(r)->m_front.x - LISTENER_FRAME(r)->m_up.x * LISTENER_FRAME(r)->m_front.y;
}

// Position / velocity / change flags of the listener data behind CListenerRef::m_data (placeholder).
struct SListenerKin
{
    char     pad00[0x30];
    CVec3f   m_pos;                     // +0x30
    CVec3f   m_vel;                     // +0x3C
    char     pad48[0x6C - 0x48];
    unsigned m_dirty;                   // +0x6C bit 0 = position, bit 1 = velocity
};

// FUNCTION: 0x001c9f10 ?Update@CListenerRef@@QAEXPBUCVec3f@@M@Z
// Derives the velocity from the position change; a jump of more than 100 units/s in velocity is ignored.
void CListenerRef::Update(const CVec3f *pos, float time)
{
    float *lastTime = (float *)((char *)this + 4);
    CVec3f p = {pos->x, pos->y, pos->z};
    CVec3f prev = ((SListenerKin *)m_data)->m_pos;
    float dt = time - *lastTime;
    float adt = Abs(dt);
    if (!(adt <= g_k384208)) {
        float inv = 1.0f / dt;
        CVec3f v = {(p.x - prev.x) * inv, (p.y - prev.y) * inv, (p.z - prev.z) * inv};
        CVec3f old = ((SListenerKin *)m_data)->m_vel;
        CVec3f d = {v.x - old.x, v.y - old.y, v.z - old.z};
        if (RwV3dLength((const RwV3d *)&d) > 100.0f)
            v = old;
        ((SListenerKin *)m_data)->m_vel = v;
        ((SListenerKin *)m_data)->m_dirty |= 2;
    }
    ((SListenerKin *)m_data)->m_pos = p;
    ((SListenerKin *)m_data)->m_dirty |= 1;
    *lastTime = time;
}

// FUNCTION: 0x001ca080
void CListenerRef::SetUp(const CVec3f *up)
{
    SListenerFrame *f = (SListenerFrame *)m_data;
    CVec3f v = {up->x, up->y, up->z};
    f->m_up = v;
    UpdateRight(this);
    ((SListenerFrame *)m_data)->m_dirty |= 4;
}

// FUNCTION: 0x001ca130
void CListenerRef::SetFront(const CVec3f *front)
{
    SListenerFrame *f = (SListenerFrame *)m_data;
    CVec3f v = {front->x, front->y, front->z};
    f->m_front = v;
    UpdateRight(this);
    ((SListenerFrame *)m_data)->m_dirty |= 8;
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

// A voice-pool element (0x198 bytes, placeholder names; the pool node's payload).
struct SPoolElem
{
    char  m_pad00[0x130];
    void *m_table;                      // +0x130 onlineAlloc(count * 0x38)
    int   m_134, m_138;
    int   m_count;                      // +0x13C
    int   m_140;
    int   m_handle[2];                  // +0x144
    int   m_info[2];                    // +0x14C
    char  m_pad154[8];
    float m_15c, m_160;
    int   m_164;
    char  m_pad168[4];
    int   m_16c;                        // +0x16C Rw1F9050 result
    int   m_170;
    int   m_part[6];                    // +0x174 Rw1F63B0 results
    char  m_pad18c[8];
    bool  m_194, m_195, m_196;
};

struct SZeroPair
{
    int a, b;
    SZeroPair() { a = 0; b = 0; }
};
static inline void ZeroPair(int *pair) { SZeroPair z; *(SZeroPair *)pair = z; }

// FUNCTION: 0x001cb480 PoolElemInit
// memset on the two pairs gives the zeroing (mov eax,ebp = memset's return); the m_16c store goes
// through a pointer local, which keeps it above the alloc's pushes (esc138).
// Initialises a voice-pool element: effects block, tables and the two RenderWare handles.
// effects=EAX, scaled=ECX, elem=ESI.
void PoolElemInit(int effects, int scaled, SPoolElem *elem)
{
    int *effectsOut = &elem->m_16c;
    *effectsOut = Rw1F9050(effects, 0, 0, 0, 0);
    elem->m_15c = 0.0f;
    elem->m_160 = 0.0f;
    elem->m_table = g_onlineAlloc(0x38 * scaled, 0);
    elem->m_count = scaled;
    elem->m_194 = false;
    elem->m_170 = 0;
    elem->m_195 = false;
    elem->m_196 = false;
    elem->m_134 = 0;
    elem->m_138 = 0;
    elem->m_140 = 0;
    elem->m_164 = 0;
    memset(elem->m_info, 0, sizeof(elem->m_info));
    memset(elem->m_handle, 0, sizeof(elem->m_handle));
    for (int i = 0; i < 2; i++) {
        int h = Rw1F6370(1, 6);
        elem->m_handle[i] = h;
        elem->m_part[0] = Rw1F63B0(h, 0, 1);
        elem->m_part[1] = Rw1F63B0(h, 0, 2);
        elem->m_part[2] = Rw1F63B0(h, 0, 3);
        elem->m_part[3] = Rw1F63B0(h, 0, 4);
        elem->m_part[4] = Rw1F63B0(h, 0, 5);
        elem->m_part[5] = Rw1F63B0(h, 0, 6);
        elem->m_info[i] = Rw1F5AA0(h);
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

// The id with its variant number (the last two base-40 characters) removed.
static __forceinline CgsID VariantBaseId(CgsID id)
{
    return id - id % 1600;
}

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
                    mid += (g_rand4A1BE0.Int() + variants) % variants - base + 1;
                }
            }
            return (CSound *)&index->entries[mid];
        }
    }
    return 0;
}

// RenderWare audio (cdecl, outside LTCG; placeholder names).
extern "C" void RwVoiceSetChannelLevel(void *voice, int channel, float level);   // 0x001F5A10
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
        if (c->m2f == 0) {
            RwSoundStopHandle(c->handleA, 1);
            RwSoundSetPosition(c->handleA, c->m08);
            if (c->handleB) {
                RwSoundStopHandle(c->handleB, 1);
                RwSoundSetPosition(c->handleB, c->m08);
            }
        }
        if ((unsigned char)c->m2f < 5 && ((CSoundHandle *)c)->IsActive()) {
            float g = RwSoundGetGain(c->handleA);
            float fade = (float)(unsigned char)c->m2f * g_k3A69B4;
            float v = fade * g;
            RwDspSetValueF((int)c->handleA, v);
            if (c->handleB)
                RwDspSetValueF((int)c->handleB, v);
            c->m2f++;
            return;
        }
        c->state = 0;
        c->m2f = 0;
        return;
    case 1:
        if ((unsigned char)c->m2f < 5) {
            if (RwSoundHandleBusy(c->handleA)) {
                float g = RwSoundGetGain(c->handleA);
                float v = (1.0f - (float)(unsigned char)c->m2f * g_k3A69B4) * g;
                RwDspSetValueF((int)c->handleA, v);
                if (c->handleB)
                    RwDspSetValueF((int)c->handleB, v);
                c->m2f++;
                return;
            }
            c->m2f = 0;
            RwSoundStopHandle(c->handleA, 0);
            if (c->handleB)
                RwSoundStopHandle(c->handleB, 0);
            unsigned char f = c->flags & ~8;
            c->state = 2;
            c->flags = f;
            return;
        }
        c->flags |= 8;
        c->m08 = RwSoundGetPosition(c->handleA);
        RwSoundStopHandle(c->handleA, 0);
        if (c->handleB)
            RwSoundStopHandle(c->handleB, 0);
        c->state = 2;
        c->m2f = 0;
        return;
    }
}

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
    m_20 = -1.0f;
    m_frequency = -1.0f;
    m_pan = 1.175494351e-38f;
    m_34 = 0.0f;
    m_maxDistance = 50.0f;
    m_minDistance = 15.0f;
    m_voice = -1;
    m_priority = 0;
    m_looped = false;
    m_46 = false;
}

// FUNCTION: 0x001cd800
// esc140: case 2 `continue`s on its own (its `test [esi],8; jne` is cross-jumped into the busy test's
// `jne`), and the used bit is compared `<= 0` (the game's `jbe`).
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

// A pooled voice as the pool's Release sees it: the list node starts 8 bytes before it.
struct SVoiceNode { SVoiceNode *next; SVoiceNode *prev; };
struct SVoiceRaw { char pad00[0x134]; int slotId; int m_138; };      // +0x134 slot in the pool's table
struct SVoiceFree { char pad[0x10]; SVoiceNode *head; };
struct SPoolSlot { int id; bool used; char pad05[3]; };
struct SPoolRaw
{
    char        pad00[0x14];
    SVoiceFree *free;                   // +0x14
    SVoiceNode *head;                   // +0x18
    int         count;                  // +0x1C
    int         m_20;                   // +0x20 per-slot size (Acquire)
    SPoolSlot  *slots;                  // +0x24
    int         m_28;                   // +0x28
    char        pad2c[4];
    int         m_30;                   // +0x30 nonzero: every slot is released together
};

static __forceinline SVoiceNode *PopFreeNode(SPoolRaw *p)
{
    SVoiceNode *node = p->free->head;
    if (!node)
        return 0;
    p->free->head = node->next;
    if (node->next)
        node->next->prev = 0;
    SVoiceNode *head = p->head;
    if (!head) {
        node->next = 0;
    } else {
        node->next = head;
        head->prev = node;
    }
    p->head = node;
    return node;
}
// FUNCTION: 0x001cbf30 ?Acquire@CFeVoicePool@@QAEPAUCStreamVoice@@_N@Z
CStreamVoice *CFeVoicePool::Acquire(bool all)
{
    SPoolRaw *p = (SPoolRaw *)this;
    SVoiceNode *node = PopFreeNode(p);
    SVoiceRaw *v = (SVoiceRaw *)((char *)node + 8);
    int size, id;
    if (all) {
        for (int k = 0; k < p->count; k++) {
            for (int j = 0; j < p->count; j++) {
                if (!p->slots[j].used) {
                    p->slots[j].used = true;
                    break;
                }
            }
        }
        size = p->m_20 * p->count;
        id = p->m_28;
        p->m_30 = (int)v;
    } else {
        size = p->m_20;
        for (int j = 0; j < p->count; j++) {
            if (!p->slots[j].used) {
                p->slots[j].used = true;
                id = p->slots[j].id;
                goto done;
            }
        }
        id = 0;
      done:;
    }
    v->m_138 = size;
    v->slotId = id;
    return (CStreamVoice *)v;
}

// FUNCTION: 0x001cc010
void CVoicePool::Release(CStreamVoice *voice)
{
    SPoolRaw *p = (SPoolRaw *)this;
    SVoiceRaw *v = (SVoiceRaw *)voice;
    if (p->m_30) {
        for (int i = 0; i < p->count; i++)
            p->slots[i].used = false;
        p->m_30 = 0;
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
    v->m_138 = 0;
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

// Raw view of the voice pool the init below fills (CSoundMgr+0x2DC4, 0x38 bytes).
struct SVoicePoolView
{
    CPool       nodes;                  // +0x00 the node pool
    CPool      *m_nodes;                // +0x14 (= &nodes)
    SPoolNode  *m_active;               // +0x18 nodes handed out
    int         m_count;                // +0x1C
    int         m_20;
    void       *m_table;                // +0x24 count * 8 bytes
    int         m_28;
    void       *m_mem;                  // +0x2C node storage
    int         m_30;
};

// FUNCTION: 0x001cbe00 (MATCH, m16v 6 -> 0: m_active read through a reference behind the memset: VC then cannot tell it from the m_table store,
// which gets a dependant and so goes ahead of the fill's `xor eax,eax`. Older: m5v unchanged, 21 forms: volatile store, late zeros as the fill value, equal arms 6;
// BLOCK_BORDER behind the store 21-36, the length's `shr` falls behind it. i3a unchanged, 454 generated forms; f38z 36 -> 6: the table size is a named local computed from the MEMBER after its store (`v->m_count = count; int size = v->m_count << 3;`): the m_count store then stays above the shift, the shift runs in place on the dead count register (`shl edi,3; push 0; push edi`) and the release tail's ECX/EDX agree; `count << 3` in the local or `v->m_count << 3` as the argument: 36. Left: one moved row, the game stores m_table right after `mov edi,eax` and only then clears EAX for the fill (ours `xor eax,eax` first); same code from: the store inside the memset argument, a `void *t` local before / after the store, a typed table pointer, the first alloc's `bytes` / `mem` locals reused, a fill local, '\0', `* 8`, an unsigned size, a second `len` local; memset(.., size) or `count << 3` as the length 23, memset's return value stored 46. Older (36): table alloc size: game shl edi in place, ours lea eax,[edi*8]; memset/release-loop scratch regs ECX/EDX swapped; tried: node->m_next = 0 in the null arm (61->36), m_table store before memset, alloc size from m_count, memset through v->m_table; esc154: `count <<= 3` before the alloc, `count * 8` sizes, the tail with `tail->m_next` re-read for the prev link (all 36), for-loop tail through v->m_active/v->m_nodes->m_free re-reads (69); suspect: release tail is an inline list helper with a different load order; esc337: the table alloc+memset as a forceinline helper on a {count, m_20, table} view (loses TU matches), `count <<= 3` into a named tbl local, the release tail as a forceinline VoiceReleaseAll(v) (no change); the tail's ECX/EDX swap is a scratch-register tie; best score 36)
// f39f (6 holds, 12 more forms): memset before the store 26, the store through a `void **` 16, a length local
// ahead of the store / a `char *` copy of the table / `size` reused for the length / `v->m_table = t = alloc` 6,
// memset and the alloc through TU-local inline helpers 6, an alloc-and-clear helper 25. The XBE has this
// `mov edi,eax; mov [r+d],edi; xor eax,eax; rep stosd` order only here and at 0x222311 (not game code).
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
    int size = v->m_count << 3;         // from the member, in a named local: `shl edi,3` in place (f38z)
    v->m_table = g_onlineAlloc(size, 0);
    memset(v->m_table, 0, v->m_count << 3);
    SPoolNode *&active = v->m_active;   // m16v: through a reference, else the m_table store waits behind the fill's `xor eax,eax`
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
    v->m_30 = 0;
}

// FUNCTION: 0x001cc260
void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int p4)
{
    char lang[0x100];
    BuildLangDir(lang, g_audioLangA, g_audioLangB, name, p4);
    sprintf(out, "%s%s%s", dir, lang, ext);
}

#include "core/random.h"
extern CRandom g_rand4A1BE0;            // 0x004A1BE0

// The inline twin of HexDigitValue 0x1CC230 (expanded in BuildLangDir; R6e).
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

// FUNCTION: 0x001cc130 (MATCH, m9l 22 -> 0: strcpy written as a loop with one more use of name in it, see there. Older notes: m5v 22, 30 forms: a copy of name set in one or both arms 22, equal arms on
// name[a] / name[b] 58-92; the copy written in both arms of `if ((int)name > 0)` gives the game's name ESI / mode EBX and
// byte BL (45), but then the loop stands twice. h12a unchanged, 26 forms; the copy as a `name++` loop gives the game's body registers but adds `mov esi,ecx` (57-66); h2h: 22 holds over 451 generated forms (build/agent_h2h/bl.py); f38z (22 holds, scratch header copies, build/agent_f38z/mk.py): the declaration order does not set the homes: (buf, a, p4, b, name), (name, buf, a, b, p4), (p4, name, buf, a, b), (buf, a, b, p4, name) all build the same code, name EBX / mode ESI. MakeSoundPath 0x1CC260 only forwards name, so the register is chosen HERE, by this body's allocation (game: name ESI, mode EBX, a EDI with the else arm's byte read from the stack home, copy loop: difference EAX / byte BL; ours: difference in ESI, byte AL). Same code from the copy as `while ((*t++ = *s++) != 0)`, a do-while with a named char, a mode local; indexed copy loops 30 / 74. esc301 tried, all 22 or worse: declaration (buf, a, b, p4, name) in header/src/caller (22), a driver caller holding an object and a zero live across MakeSoundPath like 0x14B600 (22), d initialised to a before the helper (96), plain `else d = a` (62); registers differ: game name=ESI / mode=EBX, ours name=EBX / mode=ESI; the strcpy loop temp is BL in the game, AL here; tried: name and p4 swapped in the declaration (link fails: header decl is the merge item), the volatile re-read of a in the else arm (62 -> 22, kept), a volatile re-read also at the buf[a] store (77), a pointer name copy, a named index copy, a mode local, the strcpy as a do-while byte loop, valid-digit arm first (73); suspect: the name/mode ESI/EBX homes come from the declaration order (game order is p4 first); best score 22)
// p4=EAX, name=ESI, buf/a/b on the stack (cdecl).
// Copies `name` to `buf` and replaces its character at index `a` (a base-36 digit d) by a variant
// digit: the count is the digit at index `b` (0 counts as 1); mode 1 = (d + 1) % count, mode 2 = a
// random variant (g_rand4A1BE0) % count, else d. d > count forces mode 0. An invalid digit at `a`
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
                d = (unsigned char)((unsigned)g_rand4A1BE0.Int() % c);
                break;
            }
        }
    } else {
        // MATCH_VOLATILE: only this re-read of the index param matched (score 62 -> 22); tried: plain
        // `d = a`, a named copy of a, the same re-read also at the buf[a] store (77), pointer name copy.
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

// FUNCTION: 0x001c9600
void CFeStreamBuffer::Release()
{
    struct View { char m_flag; char pad01[3]; void *m_buf; int m_08, m_0c, m_10; };
    View *v = (View *)this;
    if (this == g_memHookOwner) {
        *GetOnlineMemHooks() = g_defaultMemHooks;
        g_memHookOwner = 0;
    }
    if (v->m_buf) {
        g_onlineFree(v->m_buf);
        v->m_buf = 0;
    }
    v->m_08 = 0;
    v->m_0c = 0;
    v->m_10 = 0;
    v->m_flag = 0;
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
    void         *handle;               // +0x39C (CSoundBank::m_39c) slot handle
    int           size;                 // +0x3A0 the size argument
    int           state;                // +0x3A4 (0x100 = just built / a load is pending)
    unsigned char refs;                 // +0x3A8
    char          pad3a9;
    char          flag;                 // +0x3AA the load flags argument
    bool          loaded;               // +0x3AB
};

// FUNCTION: 0x001c9660
// Reads the bank file; ecx = slot from CBankSlots::Mark, ebx = owner, edi = name, esi = the bank.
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
            ((CSoundBank *)bank)->Func_1C9840();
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
void CSoundBank::Func_1C9840()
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
    Func_1C9900();
}

// FUNCTION: 0x001c98a0
void CSoundBank::Func_1C98A0()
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
    m_39c = 0;
    m_state = 1;
}

// FUNCTION: 0x001c9900
void CSoundBank::Func_1C9900()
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

// FUNCTION: 0x001ca5a0 ?IsIdle@CSoundMgr@@QAE_NXZ
bool CSoundMgr::IsIdle()
{
    char *self = (char *)this;
    m_player.StopAll();
    for (int i = 0; i < *(int *)(self + 0x4f8); i++) {
        *(int *)(*(char * *)(self + 0x4f0) + i * 12) = 0;
        (*(char * *)(self + 0x4f0))[i * 12 + 8] = 0;
    }
    char *tmp1 = self;
    char *tmp0 = tmp1;
    *(int *)(tmp0 + 0x4ec) = 0;
    memset(*(void * *)(self + 0x2de8), 0, *(int *)(self + 0x2de0) * 8);
    *(int *)(self + 0x528) = 0;
    m_2e00 = 0x18;
    return true;
}

// FUNCTION: 0x001ca620
void CSoundMgr::Func_1CA620()
{
    CONV_STACK_THIS();
    ((CListenerSet *)((char *)this + 0x520))->Release();
    for (void **n = *(void ***)((char *)this + 0x518); n; n = (void **)*n) {
    }
    RwListDestroy(*(void **)((char *)this + 0x4E4));
    for (CVoiceNode *n = ((CVoiceList *)&m_voicePool)->m_head; n; n = n->m_next)
        ((CStreamVoice *)((char *)n + 8))->Func_1CB970();
    ((CAudioStreamPool *)&m_streams)->Shutdown();
}

// FUNCTION: 0x001cb970
void CStreamVoice::Func_1CB970()
{
    RwAudioFree((void *)handle, 0, 0);
    int *p = (int *)((char *)this + 0x14C);
    int n = 2;
    do {
        RwHandleRelease(*p);
        *p = 0;
        p[-2] = 0;
        p++;
        n--;
    } while (n);
    *(int *)((char *)this + 0x134) = 0;
    handle = 0;
    *((char *)this + 0x194) = 0;
    state = 0;
    g_onlineFree(*(void **)((char *)this + 0x130));
}

// FUNCTION: 0x001cbb50
bool CStreamVoice::Func_1CBB50(float *level, int *value)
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
    int  m_190;
};

// FUNCTION: 0x001cbca0
void CStreamVoice::Func_1CBCA0(int a, float b, float c, float d, float e)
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
void CStreamVoice::Func_1CBD50(int a)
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
        Rw20C2D0((void *)vq.voice, v->voices[i]);
    }
    Func_1CBCA0(-1, 1.0f, 0.708f, 0.0f, 0.125f);
}

// The block size padded up to a multiple of the stream alignment.
static __forceinline int AlignedSize(int size, int align)
{
    if (!align)
        return size;
    int rem = size % align;
    if (!rem)
        return size;
    return (align - rem) + size;
}

// FUNCTION: 0x001c9500
int CMemStream::Write(const void *data, int size)
{
    if (m_size + (m_base - m_cur) < size) {
        m_error = 1;
        return 0;
    }
    memcpy(m_cur, data, size);
    m_cur += AlignedSize(size, m_align);
    if (m_cur > m_high)
        m_high = m_cur;
    return 1;
}

// FUNCTION: 0x001c9580
int CMemStream::Read(void *data, int size)
{
    if (m_size + (m_base - m_cur) < size) {
        m_error = 1;
        return 0;
    }
    memcpy(data, m_cur, size);
    m_cur += AlignedSize(size, m_align);
    if (m_cur > m_high)
        m_high = m_cur;
    return 1;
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

// RenderWare sound-object parameter calls (cdecl, outside LTCG; placeholder names).
extern "C" void RwSoundSetParam(void *handle, int param, int flag, float value);   // 0x001FBB40
extern "C" int  RwSoundGetParam(void *handle, int param, int flag, int arg);     // 0x001FBBB0

// The pooled voice as 0x1CCED0 sees it.
struct SPoolSoundRaw
{
    char          pad00[0x60];
    void         *handle;               // +0x60
    int           m_64;                 // +0x64
    char          pad68[4];
    int           value;                // +0x6C
    char          pad70[8];
    float         m_78;                 // +0x78
    char          pad7C[0x85 - 0x7C];
    unsigned char volume;               // +0x85
    char          pad86[0x8A - 0x86];
    unsigned char flags;                // +0x8A bit 1: fading voice
};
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


// FUNCTION: 0x001cced0 ?PoolVoiceUpdate@@ (f14 14 -> MATCH: `snd` is ONE function-scope local declared at the top and assigned in the two fade arms, not a block-scope `SPoolSoundRaw *snd = v->sound` per arm (the fade-done arm keeps its own local): the state-3 product then loads step (EAX) before volume (EDX) as the game does; also MATCH: no snd local in state 3 at all, or step read through `((SPoolVoiceRaw *)voice)->step`; still 14: volume through `v->sound->volume` with snd kept for the store, step factor written first; 37: a `unsigned char *vol` pointer. History, f10c 76 -> 14: `spill` exposed by a dead byte read (CONV_EXPOSE_BYTE) and tested itself (`spill = (flags >> 1) & 1; if (!spill)`; with a second `playing` bool the exposure did nothing): the 8-byte frame, the [esp+7] store and every block now agree; left: two loads in state 3, the game reads step into EAX before volume into EDX, ours volume first (swapped factors, int locals in the game's order, a `fade` float local, `f` in two statements: all the same code). Older: block layout: frame/stack slots, jump targets and instruction set equal but the state-3 fade block schedules loads in a different order (step/volume/priority) and the shared RwSoundSetParam tail sits at a different offset; tried: spill volatile bool, step<5 first, nested clear blocks, !(fl&0x80), single fade bool; esc201: the game frame is `sub esp,8` with a dead `mov [esp+7],dl` store of (sound flags >> 1) & 1 (ours `push ecx`, no store); CONV_ALIGN_NEED (callsiteaudit padshape `both`) leaves 76 and costs 0x1CDB70 MATCH and 0x1CC3E0 100 -> 118; MATCH_VOLATILE spill gives the frame and the store but reshapes the state-3 block (100); best score 76; esc264: ddc's 39 needs volatile spill + nested state-3 ifs + a SIGNED char copy of priority in state 1 (`char tmp1 = v->priority; if (g_audioLangC > tmp1)`, 49 here): the signed compare differs from the game's unsigned byte cmp for priority >= 0x80, it only stops VC cross-jumping the state-1 and state-3 volume/handle tails into one. With a faithful compare: unsigned char local 99, int local 83, plain bool spill 84 - not ported; esc348: the state-3 product loads volume before step (game: step*0.2 first into XMM1, then volume/255, then mulss xmm0,xmm1): `t` local before or after snd and swapped operands give the same code (76); a forceinline step helper gets the load order (70) but VC then reassociates the product to ((vol/255)*step)*0.2, and two helpers fold the constants (72): kept the plain form)
// Per-frame fade of a pooled voice (voice=ESI).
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
            f = ((float)snd->volume * (1.0f / 255.0f)) * ((float)v->step * g_k3A69B4);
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
            f = (1.0f -(float)v->step * g_k3A69B4) * ((float)snd->volume * (1.0f / 255.0f));
            if (v->priority < g_audioLangC)
                f = 0.0f;
            snd->volume = (unsigned char)(unsigned)(f * 255.0f);
            h = v->sound->handle;
            break;
        }
        {
            SPoolSoundRaw *done = v->sound;
            int value;
            if (done->m_64) {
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

// A voice as 0x1CC700 sees it (CVoice placeholder fields).
struct SVoiceUpd
{
    char           pad00[0x0C];
    SPoolSoundRaw *sound;               // +0x0C
    char           pad10[0x1C - 0x10];
    float          m_1C;                // +0x1C
    float          m_20;                // +0x20
    float          m_24;                // +0x24 release time left
    float          m_28;                // +0x28 release time
    char           pad2C[4];
    float          m_30;                // +0x30 fade-out time left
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
    float         m_78;                 // +0x78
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
    float          m_20;                // +0x20
    char           pad24[8];
    float          m_2c;                // +0x2C
    char           pad30[6];
    unsigned char  group;               // +0x36
    unsigned char  flags;               // +0x37 bit 4: owned by a cue, bit 5: updated, bit 7: restart
    char           pad38[6];
    unsigned char  priority;            // +0x3E
    unsigned char  noScale;             // +0x3F
};

// FUNCTION: 0x001cc3e0 ?SetParams@CVoice@@QAEXPBUCSoundParams@@@Z
// (formerly NONMATCHING XMM numbering: fixed by one shared `out` float for the handle values and the volume, as ddc / Func_1CC700)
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
            v->m_2c = params->m_maxDistance;
        }
        if (params->m_frequency >= 0.0f)
            v->m_20 = params->m_frequency;
        float out;
        void *handle;
        if (0x10 & v->flags) {
            v->sound->m_78 = v->m_20 * level;
            handle = v->sound->handle;
            if (handle) {
                out = v->m_20 * level;
                RwSoundSetParam(handle, 6, 1, out);
            }
        } else {
            float base = g_streamBaseVolume;
            v->sound->m_78 = level * (v->m_20 * base);
            handle = v->sound->handle;
            if (handle) {
                out = level * (v->m_20 * base);
                RwSoundSetParam(handle, 6, 1, out);
            }
        }
        if (params->m_volume >= 0.0f) {
            float requested = params->m_volume;
            v->volume = requested;
            v->volume = requested < 0.0f ? 0.0f : (requested > 1.0f ? 1.0f : requested);
        }
        if (!v->noScale)
            out = v->volume * g_audio4A1EF0;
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

// FUNCTION: 0x001cc700 Func_1CC700 (MATCH: the game multiplies master as `master * (m_20 * base)` in the base arm, and the b3f arm is `if (!b3f) f = m_1C * g_audio4A1EF0; else f = m_1C;` (the global multiply in its own arm); the swapped-operand and `g * f` spellings scored 26)
void CVoice::Func_1CC700(float d)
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
            v->sound->m_78 = v->m_20 * master;
            h = v->sound->handle;
            if (h) {
                f = v->m_20 * master;
                RwSoundSetParam(h, 6, 1, f);
            }
        } else {
            float base = g_streamBaseVolume;
            v->sound->m_78 = master * (v->m_20 * base);
            h = v->sound->handle;
            if (h) {
                f = master * (v->m_20 * base);
                RwSoundSetParam(h, 6, 1, f);
            }
        }
        if (!v->b3f)
            f = v->m_1C * g_audio4A1EF0;
        else
            f = v->m_1C;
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
            v->m_30 -= d;
            if (v->m_30 < 0.0f) {
                RwSoundStop((RwSound *)v->sound, 1);
                v->flags &= 0xFC;
            }
        } else if (v->flags & 4) {
            if (v->m_24 > 0.0f) {
                SPoolSoundRaw *snd = v->sound;
                if (snd->flags & 2) {
                    f = (v->m_24 / v->m_28) * ((float)snd->volume * (1.0f / 255.0f));
                    snd->volume = (unsigned char)(unsigned)(f * 255.0f);
                    h = v->sound->handle;
                    if (h)
                        RwSoundSetParam(h, 7, 1, f);
                    v->m_24 -= d;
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

struct SBankNode { SBankNode *next; SBankNode *prev; CSoundBank bank; };
struct SBankFree { char pad[0x10]; SBankNode *head; };
struct SBankListRaw { char pad[0x30]; SBankFree *free; SBankNode *head; };

// Unlink from the loaded list, push onto the free list.
static __forceinline void BankNodeMove(SBankListRaw *list, SBankNode *node)
{
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev) {
        node->prev->next = node->next;
        node->prev = 0;
    } else {
        list->head = node->next;
    }
    SBankNode *old = list->free->head;
    node->next = old;
    if (old)
        old->prev = node;
    list->free->head = node;
}

// FUNCTION: 0x001c9de0 ?Unload@CSoundBankList@@QAEXPAX@Z
// Drops one reference to a loaded bank; on the last one it frees the bank, releases its slot id and moves
// its list node from the loaded list onto the free list.
void CSoundBankList::Unload(void *bank)
{
    // matching (permuter_near1103b): `id` is a two-definition variable (bank, then the bank's slot id), the unlink
    // is open-coded here (BankNodeMove scores 4: EDX/ECX for the game's ECX/ECX at the free-list push) and the
    // head store is chained (a single store also scores 4)
    void *id = bank;
    CSoundBank *b = (CSoundBank *)bank;
    int refs = (unsigned char)b->pad3a8;
    if (refs > 0) {
        b->pad3a8 = refs - 1;
        return;
    }
    id = b->m_39c;
    b->Func_1C98A0();
    ((CBankSlots *)this)->Unmark((int)id);
    SBankListRaw *list = (SBankListRaw *)this;
    SBankNode *node = (SBankNode *)((char *)bank - 8);
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev) {
        node->prev->next = node->next;
        node->prev = 0;
    } else {
        SBankNode *next = node->next;
        list->head = list->head = next;     // matching: the chained store
    }
    SBankNode *old = list->free->head;
    node->next = old;
    if (old)
        old->prev = node;
    list->free->head = node;
}

static inline SBankRaw *BankOfNode(SBankNode *node) { return node ? (SBankRaw *)&node->bank : 0; }

// FUNCTION: 0x001c9c80 ?Load@CSoundBankList@@QAEPAXPBDHH@Z
// esc78: BankRead declares name before slot; with (slot, owner, name, ..) the two zero register args
// were set up name (EDI) first, the game sets slot (ECX) first (R9: right to left in declaration order).
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    SBankListRaw *list = (SBankListRaw *)this;
    size_t len = strlen(name);
    for (char *c = (char *)name; len != 0; c++, len--)
        if (*c == '/')
            *c = 0x5C;   // backslash
    SBankRaw *bank = 0;
    for (SBankNode *node = list->head; node; node = node->next) {
        SBankRaw *b = BankOfNode(node);
        if (_stricmp(b->name, name) == 0) {
            bank = b;
            break;
        }
    }
    if (bank) {
        if (bank->loaded) {
            bank->refs++;
            return bank;
        }
        if (bank->state == 0x100)
            bank->loaded = true;
        else
            bank->loaded = BankRead(name, 0, *(SBankOwner **)this, bank, size);
        if (!bank->loaded)
            return 0;
        bank->flag = (char)flags;
        return bank;
    }
    for (SBankNode *node = list->head; node; node = node->next) {
        SBankRaw *b = (SBankRaw *)&node->bank;
        unsigned st = b->state;
        if (!(st & 0x100)) {
            BankRead(0, 0, *(SBankOwner **)this, b, 0);
            return 0;
        }
    }
    SBankNode *fresh = list->free->head;
    if (!fresh)
        return 0;
    list->free->head = fresh->next;
    if (fresh->next)
        fresh->next->prev = 0;
    SBankNode *head = list->head;
    if (!head) {
        fresh->next = 0;
    } else {
        fresh->next = head;
        head->prev = fresh;
    }
    list->head = fresh;
    int slot = ((CBankSlots *)this)->Mark(size);
    BankRead(name, slot, *(SBankOwner **)this, (SBankRaw *)&fresh->bank, size);
    return 0;
}

// FUNCTION: 0x001cb900
bool CStreamVoice::Func_1CB900b()
{
    struct Raw { char active; char pad01[0x13F]; int count; char pad144[0x10]; void *items[1]; };
    Raw *r = (Raw *)this;
    for (int i = 0; i < r->count; i++)
        Rw20C2D0(r->items[i], 0);
    r->count = 0;
    RwStreamSetState(handle, 1);
    Rw1F9350(handle, 0);
    *((char *)this + 0x194) = 0;
    state = 0;
    m_196 = 0;
    r->active = 0;
    return true;
}

// FUNCTION: 0x001ca4a0
// Lays out the engine's bank slots and voice slots; the stages follow m_2e00 (1 or 0x18: start,
// 2: banks done, 0x17: ready). `c` is unused.
bool CSoundMgr::OpenEngine(int a, int b, int c, int d)
{
    CONV_STACK(c);
    switch (m_2e00) {
    case 1:
    case 0x18:
        if (!((CBankSlots *)&m_banks)->Layout(a))
            break;
        m_2e00 = 2;
    case 2:
        if (!((CSlotTable *)&m_voicePool)->Layout(b, d))
            break;
        m_2e00 = 0x17;
    case 0x17:
        return true;
    }
    return false;
}

// FUNCTION: 0x001ca680
// The engine base's own slot 0 (CAudioMgrBase in audio/soundmgr.h, esc56): virtual, so thiscall.
void CAudioMgrBase::Pause()
{
    CSoundMgr *m = (CSoundMgr *)this;
    ((CVoiceSlotPool *)&m->m_player)->SetPaused(true);
    struct Node { Node *next; int pad; CStreamVoice voice; };
    for (Node *n = (Node *)((CVoiceList *)&m->m_voicePool)->m_head; n; n = n->next) {
        if (n->voice.state > 2 && !n->voice.m_195) {
            if (RwStreamGetState(n->voice.handle) == 6)
                n->voice.m_196 = 1;
            RwStreamSetState(n->voice.handle, 3);
            n->voice.state = 8;
            n->voice.m_195 = 1;
        }
    }
    ((CAudioStreamPool *)&m->m_streams)->SetPaused(true);
    m->m_pad2E05[0] = 1;
}

// FUNCTION: 0x001ca710
// The engine base's own slot 1 (esc56): virtual, so thiscall.
void CAudioMgrBase::Resume()
{
    CSoundMgr *m = (CSoundMgr *)this;
    ((CVoiceSlotPool *)&m->m_player)->SetPaused(false);
    struct Node { Node *next; int pad; CStreamVoice voice; };
    for (Node *n = (Node *)((CVoiceList *)&m->m_voicePool)->m_head; n; n = n->next) {
        if (n->voice.state > 2 && n->voice.m_196 == 1) {
            RwStreamSetState(n->voice.handle, 2);
            n->voice.state = 6;
            n->voice.m_195 = 0;
        }
    }
    ((CAudioStreamPool *)&m->m_streams)->SetPaused(false);
    m->m_pad2E05[0] = 0;
}

// FUNCTION: 0x001ca530
void CSoundMgr::UpdateEngine(float sfxVolume, float b, float time, float d)
{
    CListenerSet *listeners = (CListenerSet *)((char *)this + 0x520);
    for (unsigned i = 0; i < listeners->m_count; i++)
        listeners->m_listeners[i]->Slot0();
    for (CVoiceNode *n = ((CVoiceList *)&m_voicePool)->m_head; n; n = n->m_next)
        ((CStreamVoice *)((char *)n + 8))->Func_1CB7E0();
    ((CAudioStreamPool *)&m_streams)->Update();
    m_player.Update(b, sfxVolume, time, d);
}

static __forceinline bool HandleBusy(void *handle) { return RwSoundHandleBusy(handle) != 0; }

// FUNCTION: 0x001cd620
// esc201 (54 -> MATCH): both loops index the element inside the body (`channel = base + i`, `voice = self + 4 +
// i * 0x40`) instead of stepping a pointer in the for-increment: the game's induction pointer then anchors on
// handleB (+0x20, `lea eax,[esi-0x20]` for Update) and `lea esi` follows `xor bl,bl`. The busy test is a bool
// assigned in the switch (`setne al; test al,al`), case 2 continues directly (shared jne), and the keep bits
// read as `(flags & 1) > 0` (test/ja).
// Per-frame update of the one-shot player: refreshes the stream volumes, recycles finished
// channels and voices onto their free stacks, then runs the 3D update.
// this=EDI, b=XMM0, the rest on the stack.
void CSoundPlayer::Update(float b, float sfxVolume, float time, float d)
{
    CONV_STACK(time);               // unused, but the original keeps the stack slot (ret 0xC)
    char *self = m_pad;
    g_streamBaseVolume = b;
    g_audio4A1EF0 = sfxVolume;
    *(unsigned *)(self + 0x2888) = 0;
    for (unsigned char i = 0; i < 16; i++) {
        CPlayerChannel *channel = (CPlayerChannel *)(self + 0x2304) + i;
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
        self[0x2870 + *(unsigned *)(self + 0x2888)] = i;
        ++*(unsigned *)(self + 0x2888);
    }
    *(unsigned *)(self + 0x2884) = 0;
    for (unsigned char i = 0; i < 0x8C; i++) {
        CVoice *voice = (CVoice *)(self + 4 + i * 0x40);
        voice->Func_1CC700(d);
        if (!voice->IsPlaying() && !((voice->flags37 & 1) > 0)) {
            self[0x2784 + *(unsigned *)(self + 0x2884)] = i;
            ++*(unsigned *)(self + 0x2884);
        }
    }
    Func_1CDBC0(d);
}

// ---- CSoundPlayer::Play (0x1CD8D0, this=ESI, params=EDI) ----
// The 3D listener and the voice starter live in the same TU, not decompiled yet.

#pragma inline_depth(0)     // LengthSq is called out of line here
// FUNCTION: 0x001cd8d0
// Starts a one-shot voice: sounds with the distance flag that are further than their maximum
// distance from the listener (and are not UI cues) are dropped; otherwise a free voice is popped
// from the player's stack and started. Returns the voice (0 if none).
// esc229: the member itself (game call sites set params=EDI first and this=ESI last, a member call). It was a
// free PlayVoice plus an out-of-line `CSoundPlayer::Play` forwarder, which the final link kept as an extra
// function that 21 harness-MATCH callers called instead of this one.
CVoice *CSoundPlayer::Play(const CSoundParams *params)
{
    char *self = (char *)this;
    if (!params->m_looped) {
        if (params->m_volume == 0.0f)
            return 0;
        if (*(unsigned char *)((char *)params->m_sound->m_data + 0x54) & 2) {
            CVec4 p;
            p.x = params->m_x;
            p.y = params->m_y;
            p.z = params->m_z;
            CListenerRef *l = (*(CListenerSet **)(self + 0x2880))->Find(&p.x);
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
    unsigned int &count = *(unsigned int *)(self + 0x2884);
    if (count > 0) {
        count--;
        voice = (CVoice *)(self + 4 + (unsigned int)(unsigned char)self[0x2784 + count] * 64);
        StartVoice(voice, params);
    }
    return voice;
}
// FUNCTION: 0x001cd9f0
// Starts a looped/streamed voice on one of the player's channels (16 at +0x2304, free ones on the
// byte stack at +0x2870): sounds with the distance flag further than 50 units from the listener
// are dropped; the channel's levels are set to full on the first handle, silent on the second.
CVoice *CSoundPlayer::PlayLooped(const CSoundParams *params)
{
    CONV_STACK(params);
    char *self = (char *)this;
    if (!params->m_looped) {
        if (params->m_volume == 0.0f)
            return 0;
        if (*(unsigned char *)((char *)params->m_sound->m_data + 0x54) & 2) {
            CVec4 p;
            p.x = params->m_x;
            p.y = params->m_y;
            p.z = params->m_z;
            CListenerRef *l = (*(CListenerSet **)(self + 0x2880))->Find(&p.x);
            CVec3f lp = l->m_data->m_pos;
            CVec4 q;
            q.x = lp.x;
            q.y = lp.y;
            q.z = lp.z;
            p.v = _mm_sub_ps(p.v, q.v);
            if (LengthSq(p) > g_k395D58)
                return 0;
        }
    }
    CPlayerChannel *channel = 0;
    unsigned int &count = *(unsigned int *)(self + 0x2888);
    if (count > 0) {
        count--;
        channel = (CPlayerChannel *)(self + 0x2304 + (unsigned int)(unsigned char)self[0x2870 + count] * 0x34);
        void *handleA = *(void **)((char *)channel + 0x18);
        unsigned char countA = channel->m2c;
        for (int i = 0; i < countA; i++)
            RwVoiceSetChannelLevel(handleA, i, 1.0f);
        unsigned char countB = channel->m2d;
        void *handleB = *(void **)((char *)channel + 0x24);
        for (int i = 0; i < countB; i++)
            RwVoiceSetChannelLevel(handleB, i, 0.0f);
        StartChannel(channel, params, 0);
    }
    return (CVoice *)channel;
}

#pragma inline_depth()

// FUNCTION: 0x001ca780 ?Slot2@CSoundMgr@@
// Returns the flag byte at +0x2E05.
bool CSoundMgr::Slot2()
{
    return *((bool *)this + 0x2E05);
}

// FUNCTION: 0x001ca820
// Reads one layer of a sound object (two dwords: kind, parameter) into the channel's out-fields:
// opens it, wires the six channel levels (the sixth only when the kind is non-zero) and hands back the
// handle, the voice, the stream object and the extra level.
void LoadChannelLayer(void **handle, int *a, const unsigned char *obj, int *b, char *c, int p)
{
    struct SLayerParams { unsigned int flags; unsigned int param; int m08; int *extra; float scale; };
    const unsigned int *o = (const unsigned int *)obj;
    SLayerParams params;
    Rw1F8580(Rw1F8B10(0, kRwGuid36EA4C, 0), &params.flags);
    unsigned int kind = o[0];
    params.flags |= 0x1400000;
    params.scale = 0.5f;
    params.extra = &g_audio3F7B90;
    params.param = o[1];
    int h = Rw20B450(p, &params, 0, 0, 0);
    int stream;
    if (kind)
        stream = Rw1F6370(1, 6);
    else
        stream = Rw1F6370(1, 5);
    int r1 = Rw1F63B0(stream, 0, 1);
    int r2 = Rw1F63B0(stream, 0, 2);
    int r3 = Rw1F63B0(stream, 0, 3);
    int r4 = Rw1F63B0(stream, 0, 4);
    int r5 = Rw1F63B0(stream, 0, 5);
    char extraLevel;
    if (kind)
        extraLevel = (char)Rw1F63B0(stream, 0, kind);
    int voice = Rw1F5AA0(stream);
    RwVoiceSetChannelLevel((void *)voice, r1, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r2, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r3, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r4, 1.0f);
    RwVoiceSetChannelLevel((void *)voice, r5, 1.0f);
    if (kind)
        RwVoiceSetChannelLevel((void *)voice, (unsigned char)extraLevel, 0.0f);
    Rw20C2D0((void *)h, voice);
    *handle = (void *)h;
    *a = voice;
    *b = stream;
    *c = extraLevel;
}

// FUNCTION: 0x001ca790
// match_m34: LoadChannelLayer is declared (handle, a, obj, b, c, p): the register argument (obj, EAX) sits
// between the pushed ones, which schedules `lea eax,[edi+8]` before the last push as in the game.
// Resets a one-shot channel and loads its first layer (and the second one for mode 2).
void CPlayerChannel::Init(int p, const unsigned char *obj, int mode)
{
    gain = 1.0f;
    m00 = 0;
    state = 0;
    m04 = 0;
    m08 = 0;
    m2f = 0;
    m30 = 0;
    flags = 0;
    pitch = 22000.0f;
    LoadChannelLayer(&handleA, &m18, obj, &m1c, &m2c, p);
    const unsigned char *second = obj + 8;
    if (mode == 2) {
        LoadChannelLayer(&handleB, &m24, second, &m28, &m2d, p);
        return;
    }
    handleB = 0;
    m24 = 0;
    m2d = 0;
}

// FUNCTION: 0x001cd760
void CSoundPlayer::StopAll()
{
    CPlayerChannel *channel = (CPlayerChannel *)(m_pad + 0x2304);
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
    char *voice = m_pad + 4;
    for (int i = 0; i < 140; i++, voice += 0x40) {
        CSfxVoice *v = (CSfxVoice *)voice;
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
    }
}

// FUNCTION: 0x001ca270 ?Find@CListenerSet@@QAEPAUCListenerRef@@PBM@Z
// f38i 12 -> MATCH: the second listener's position pointer (otherPos) is taken right after the first copy,
// before the first differences; the pointer then takes ECX (the register the first copy's z temp frees), so z is
// stored before y. Read at the second copy (`d = other->m_data->m_pos`) it took EDX; one pointer reused for both
// copies 8, a pointer for each declared up front 52 (f7c).
// esc536 88 -> 12: ONE CVec3f d reused for both listeners, the differences in place (two locals = 90), each sum
// as statements starting with y (y, x, z; any other order 64-74; one expression = 74 in every order).
// esc386 109 -> 88: pos read after the set pointers and each distance summed in statements.
// Picks the listener nearest to pos from the set (listener set at g_soundMgr+0x520; id is that pointer).
// esc516: a COMDAT in the game (callers spill across it, 0x1CD920 / 0x1CD93D); neutral in the harness.
// esc659: a member of the set, not `__fastcall FindListener(pos, id)`: unpinned LTCG then picks the game's
// pos=ECX, this=EDX by itself and callers load pos before the set (0x1481A0, 0x148520). `inline` keeps the COMDAT;
// this TU's two callers (0x1CD8D0, 0x1CD9F0) emit the copy the other TUs link to.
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

// FUNCTION: 0x001cba60
void CStreamVoice::Func_1CBA60()
{
    if (RwStreamGetState(handle) == 6 || RwStreamGetState(handle) == 5) {
        char *self = (char *)this;
        float base = (flags18D & 0x10) ? 1.0f : g_streamBaseVolume;
        float groupVol = g_streamGroupLevels[m_18C].volume;
        float master = g_streamGroupLevels[m_18C].master;
        for (unsigned i = 0; i < *(unsigned *)(self + 0x190); i++) {
            SRwVoiceLevel q;
            q.index = i;
            q.level = ((float *)(self + 0x15C))[i] * groupVol;
            RwStreamSetVoiceLevel(handle, &q);
        }
        RwStreamSetVolume(handle, master * base);
    }
}

// FUNCTION: 0x001cbbc0
void CStreamVoice::Func_1CBBC0(unsigned remaining, int value)
{
    char *self = (char *)this;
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
        int dst = Rw20C280(vq.voice);
        int chunk = *(int *)(self + 0x138) / *(int *)(self + 0x13C);
        remaining -= Rw1FA7D0(dst + 0x10, chunk - chunk % 0x24);
    }
    req.query = (SRwStreamQuery *)&r;
    req.one = 1;
    r.mode = 3;
    r.value = value;
    r.flag = 2;
    r.count = remaining;
    RwStreamRequest(handle, &req);
}

// ---- p109_aud ----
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


// FUNCTION: 0x001cb5b0 (esc301 MATCH: the self store as a comma expression in Rw1F9350's argument, +0x114 stored before +0x11c; earlier, esc259 27 -> 24: ddc's `int *self = &v->self; *self = v;` pointer store; left: the game computes lea eax,[esi+0x100], pushes it and stores esi through it before the field stores (ours stores through esi and pushes late); earlier: only the order of the three loads/stores from +0x130..+0x138 into +0x114/+0x118/+0x11c (game: loads 138,134,130; stores 11c first, 114 after the self store, 118 late; game pushes &self before loading handle); tried: source orders ascending, descending, game order, temporaries, field-order inline reads, static inline init helper with value params (same code), desc sub-struct pointer (57, worse); esc128: Rw1F9350 stand-in moved to a .nogl.cpp (27, no change), the request block written through an int pointer (57/68), only self through it (37), &self or handle read first (27), a second this copy (27); suspect: the game loads all three before any store, as if the stores went through a pointer the compiler could not prove distinct; best score 27)
bool CStreamVoice::Func_1CB5B0(const char *path, int b)
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    m_195 = 0;
    m_196 = 0;
    m_18C = 0;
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
        // The self link is stored inside the argument expression: the game computes &self, pushes it and
        // stores through it (esc301).
        Rw1F9350(handle, (*(int *)&v->self = (int)v, (int)&v->self));
        state = 1;
        v->m194 = 1;
    }
    return st == 3;
}

// FUNCTION: 0x001cb6c0
bool CFeStreamVoice::Open(const char *path, int a, int b, int c)
{
    SStreamVoiceFile *v = (SStreamVoiceFile *)this;
    m_195 = 0;
    m_196 = 0;
    v->fade = -1.0f;
    if (!v->m194) {
        Func_1CB5B0(path, b);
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
        Func_1CBB50((float *)&a, &b);
        q.value = 0;
        q.mode = 3;
        q.flag = 1;
        RwStreamQuery(handle, &q);
        v->m190 = q.count;
        Func_1CBD50(c);
        return true;
    }
    case 3:
        state = 1;
        Func_1CBBC0(a, c);
        RwStreamSetState(handle, 3);
        break;
    }
    return false;
}

// FUNCTION: 0x001cb7e0
void CStreamVoice::Func_1CB7E0()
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
            Func_1CBA60();
            return;
        }
        break;
    case 8:
        if (st == 5) {
            state = 7;
            Func_1CBA60();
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
    Func_1CBA60();
}

// FUNCTION: 0x001cad10
void CPlayerChannel::Update()
{
    if (state != 2) {
        unsigned char grp = (unsigned char)m30;
        float vol = g_streamGroupLevels[grp].volume;
        float master = g_streamGroupLevels[grp].master;
        if (flags & 0x10) {
            RwSoundSetFrequency((int)handleA, master * pitch);
            if (handleB)
                RwSoundSetFrequency((int)handleB, master * pitch);
        } else {
            RwSoundSetFrequency((int)handleA, g_streamBaseVolume * master * pitch);
            if (handleB)
                RwSoundSetFrequency((int)handleB, g_streamBaseVolume * master * pitch);
        }
        float g = gain;
        if (!((unsigned char *)this)[0x33])
            g = gain * g_audio4A1EF0;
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
    v->h0c = Rw1FAFA0(0, 0, 0, 0, 0);
    v->h04 = Rw1F6370(1, 7);
    v->b38 = (char)Rw1F63B0(v->h04, 0, cfg->m_04);
    v->b39 = (char)Rw1F63B0(v->h04, 0, cfg->m_08);
    v->b3a = (char)Rw1F63B0(v->h04, 0, cfg->m_14);
    v->b3b = (char)Rw1F63B0(v->h04, 0, cfg->m_18);
    v->b3c = (char)Rw1F63B0(v->h04, 0, cfg->m_0c);
    v->b3d = (char)Rw1F63B0(v->h04, 0, cfg->m_10);
    Rw1F63B0(v->h04, 0, 8);
    v->h08 = Rw1F5AA0(v->h04);
    if (cfg->m_1c)
        Rw1FB1A0(v->h0c, v->h08);
    ((CVoice *)voice)->SetMixLevels(1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0);
    v->b00 = 0;
}

// A one-shot channel as PlaceVoice / StartChannel see it (CPlayerChannel with the +0x33 byte named).
struct SChannelRaw
{
    void         *sound;                // +0x00 the sound object of the cue (CSound)
    int           serial;               // +0x04 start order
    int           m08;                  // +0x08
    float         gain;                 // +0x0C
    float         pitch;                // +0x10
    int           handleA;              // +0x14
    int           levelsA;              // +0x18
    int           m1c;                  // +0x1C
    int           handleB;              // +0x20 optional second handle
    int           levelsB;              // +0x24
    int           m28;                  // +0x28
    unsigned char countA;               // +0x2C
    unsigned char countB;               // +0x2D
    unsigned char state;                // +0x2E
    char          m2f;                  // +0x2F
    unsigned char group;                // +0x30
    unsigned char flags;                // +0x31 bit 0 kept, bit 4: no base volume
    char          pad32;
    unsigned char noScale;              // +0x33
};
typedef char CheckSize_SChannelRaw[sizeof(SChannelRaw) == 0x34 ? 1 : -1];

// RenderWare sound-handle calls of the channel set-up (cdecl, outside LTCG; placeholder names).
extern "C" void RwSoundSetVelocity(int handle, const float *v);    // 0x0020BC20
extern "C" void Rw20BC40(int handle, float value);                 // 0x0020BC40
extern "C" void Rw20BC60(int handle, float value);                 // 0x0020BC60
extern "C" void RwSoundSetPan(int handle, float pan);              // 0x0020C290
extern "C" void RwSoundSetLooped(int handle, int looped);          // 0x0020BDC0
extern int g_channelSerial;                                        // 0x004A1EE8 (start counter)
// Next start serial (inlined into StartChannel 0x1CAE30 and StartVoice 0x1CC910).
static inline int NextChannelSerial() { return g_channelSerial++; }

// FUNCTION: 0x001ca9a0
// (MATCH since k1t, 10 -> 0: the driver no longer takes PlaceVoice's address, so LTCG reuses the dead argument slots as
// the game does (10 -> 3); one `v` for both volume blocks, also holding the scaled value (3 -> 0). The notes below are older.)
// (f9c 44 -> 10: the gain product written out in both arms (`gain * g * groupVol` / `gain * groupVol`, the form
// the frequency already had) gives the game's `mulss xmm0,[g]`; `v *= g` under an if loaded g into XMM2 + movaps.
// Left: 10 stack-slot rows, one swap: the game keeps gainSet in place's dead arg slot [esp+0x3c] and the
// fild temp / `a` in a local; ours has the temp / `a` in the arg slot and gainSet in a new lowest local (frame
// 0x2c, game 0x28). No change (10): int bits / float size locals, a/b at function scope, nested volume test,
// gainSet set through a `bool *` local or through inline helpers taking &gainSet; worse: flag-first or nested
// `!gainSet` test (46), gainSet = false just before the m_30 test (52), if/else init (69), ternary scale (84).
// f15b (10 unless noted): the game's flag byte sits at offset 0 of a DWORD slot (place's home); our bool is a
// 1-byte local at [esp+0xf], the top byte of a new slot. Diagnostics: a 4-byte `struct { bool set; char pad[3]; }`
// flag gives 7 (groupVol moves to the game's 0xc, the flag then only swaps with a/bits: flag local 0x10, a/bits
// in place's home), an inlined-helper `bool gainSet` parameter (body in a __forceinline Impl(ch, p, false), either
// parameter order) gets a dword slot too but stays lowest; `int gainSet` 104; a `levels[2]` array for a/b 58; a
// second read of `a` and the fsin asm written in the body with a/b as its named locals change no slot. So the
// source's flag is some 4-byte-slot object and a/bits lose place's home to it; neither form kept (not plausible).)
// (esc388 111 -> 44: (1) the game keeps both params on the stack (ret 8) though its two
// callers are visible; our harness's single call gave `place` EBX. Two driver call sites with a stack
// CSoundParams still gave EBX; the driver now takes &PlaceVoice (R1: declared stdcall kept) -> 75.
// (2) `if (p->m_volume >= 0.0f && !gainSet) gain = ...; if (!gainSet) {...}` (the game's jump-threaded
// double gainSet test, compare first) -> 49. (3) gainSet declared first (the float temp takes voice's
// dead arg slot as in the game) -> 44. Left: gainSet sits in a local slot (game: place's dead arg slot
// [esp+0x3c]) and the fild/fstp temps in arg slots (game: locals 0x14/0x10); `v *= g_audio4A1EF0` loads
// g into XMM2 + movaps (game `mulss xmm0,[g]`, same as StartChannel 0x1CAE30). Tried: arm form
// `v = gain * g` / else (59), `g * v` (49), gainSet before the m_30 test (86) / after groupVol (49).
// Older: control flow, calls and constants match in shape; the game loads the frequency first and keeps the group level in XMM0 (only the volume spilled), shares ONE float->push temp in the dead arg slot [esp+0x38] (frame 0x28; ours 0x2c with its own temp slots); tried: !(f<0) vs f>=0 compares, level local vs inline, f built in two arms vs conditional *=, level declared first)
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
        f = ch->pitch * g_streamBaseVolume * level;
    else
        f = ch->pitch * level;
    RwSoundSetFrequency(ch->handleA, f);
    if (p->m_vx != FLT_MIN || p->m_vy != FLT_MIN || p->m_vz != FLT_MIN)
        RwSoundSetVelocity(ch->handleA, &p->m_vx);
    if (p->m_voice != 0xFFFFFFFF) {
        CSoundFormat fmt = *(CSoundFormat *)(((CSoundFormatHolder *)p->m_sound)->m_src + 0x10);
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
    if (p->m_2c != FLT_MIN) {
        float a = Sin((p->m_2c + 3.0f) * 0.785398185f);
        float b = Sin((p->m_2c + 1.0f) * 0.785398185f);
        RwVoiceSetChannelLevel((void *)ch->levelsA, ch->countA, a);
        if (ch->handleB)
            RwVoiceSetChannelLevel((void *)ch->levelsB, ch->countB, b);
    }
    float v;
    if (p->m_30 >= 0.0f) {
        ch->gain = p->m_30;
        gainSet = true;
    }
    {
        if (!ch->noScale)
            v = ch->gain * g_audio4A1EF0 * groupVol;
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
        if (!ch->noScale)
            v = ch->gain * g_audio4A1EF0 * groupVol;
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

// FUNCTION: 0x001cae30
// (history: was NONMATCHING; dds1: clamp reads g_k3B168C[0], handleB local, Rw20BC60 stand-in unfolded from Rw20BC40; hk: ddc's clamp/min/max-distance arm shapes ported (114 -> 40); left: the game computes the volume in XMM0 with the hoisted 0.0 in XMM1 (mulss xmm0,[gain] memory operand), ours has 0.0 in XMM2 and loads gain into a register; tried: const aliases of g_audio4A1EF0/g_streamBaseVolume (ddc read them as extern const D_ objects; no change), v = v * gain; suspect: XMM allocation, best score 40; older notes: entry now equal (esc201: the serial copy `mov ecx,eax` is the inline NextChannelSerial(), 131 -> 114); left: from +0x102 the hoisted 0.0 sits in XMM1 in the game (ours XMM2), which moves the group-volume product to XMM0 and the clamp's `store 1.0; ja; store v` select; tried: serial local vs ch->serial = g++, sound+8 reloaded per call vs cached, >= 0 compares, esc201: ternary clamp `v < 0 ? 0 : (v > 1 ? 1 : v)` (114, same); best score 114)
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
    RwSoundDetachHandle((void *)ch->handleA, *(int *)((char *)sound + 8));
    if (ch->handleB)
        RwSoundDetachHandle((void *)ch->handleB, *(int *)((char *)sound + 8));
    float level = g_streamGroupLevels[ch->group].master;
    float groupVol = g_streamGroupLevels[ch->group].volume;
    RwSoundSetLooped(ch->handleA, params->m_looped);
    if (ch->handleB)
        RwSoundSetLooped(ch->handleB, params->m_looped);
    if (params->m_frequency >= 0.0f)
        ch->pitch = params->m_frequency;
    else
        ch->pitch = (float)*(unsigned int *)(((CSoundFormatHolder *)ch->sound)->m_src + 0x10);
    float f = g_streamBaseVolume * ch->pitch * level;
    RwSoundSetFrequency(ch->handleA, f);
    if (ch->handleB)
        RwSoundSetFrequency(ch->handleB, f);
    if (params->m_volume >= 0.0f)
        ch->gain = params->m_volume;
    else
        ch->gain = 0.0f;
    ch->noScale = params->m_46;
    float v;
    if (ch->noScale)
        v = groupVol;
    else
        v = g_audio4A1EF0 * groupVol;
    v *= ch->gain;
    float clamped;
    if (v < 0.0f) {
        clamped = 0.0f;
    } else {
        clamped = g_k3B168C[0];
        if (!(v > clamped))
            clamped = v;
    }
    RwDspSetValueF(ch->handleA, clamped);
    if (ch->handleB)
        RwDspSetValueF(ch->handleB, clamped);
    if (params->m_minDistance == FLT_MIN) {
        Rw20BC40(ch->handleA, 10.0f);
        if (ch->handleB)
            Rw20BC40(ch->handleB, 10.0f);
    } else {
        Rw20BC40(ch->handleA, params->m_minDistance);
        if (ch->handleB)
            Rw20BC40(ch->handleB, params->m_minDistance);
    }
    if (params->m_maxDistance == FLT_MIN) {
        Rw20BC60(ch->handleA, 50.0f);
        if (ch->handleB)
            Rw20BC60(ch->handleB, 50.0f);
    } else {
        Rw20BC60(ch->handleA, params->m_maxDistance);
        if (ch->handleB)
            Rw20BC60(ch->handleB, params->m_maxDistance);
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
        CSoundFormat fmt = *(CSoundFormat *)(((CSoundFormatHolder *)params->m_sound)->m_src + 0x10);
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

extern int g_audio3F7B84;                              // 0x003F7B84 (-1 = unset)
extern int g_audio3F7B88;                              // 0x003F7B88
extern int g_audio3F7B8C;                              // 0x003F7B8C

// FUNCTION: 0x001ca350 ?InitEngine@CSoundMgr@@QAEXPBUSSoundConfig@@@Z
// esc201 (42 -> MATCH): three causes. (1) the CAudioStreamPool::Init stand-in had count on the stack (fixed in the
// driver: shift-count use pins ECX; 42 -> 13); (2) the player-init words are written as config fields, both
// stores before the call (`cfg->m_20 = ..; cfg->m_24 = ..; Init(&cfg->m_20)`; 13 -> 6); (3) CSoundBankList::Init
// is declared (effects, count, table): the game sets EDX, EAX, then ECX (R9: right to left = last declared first);
// the callee 0x1C9B30 keeps count=EAX/effects=ECX by first use.
// esc106 (80 -> 42): the listener head zeroed through a this-based int pointer (not `ls`), so the game's reload
// of ls->m_obj for AudioAttachEffects appears (a different base defeats store-to-load forwarding).
// Brings the engine core up from the config block built by CSoundMgr::Init (this=ESI, ret 4).
void CSoundMgr::InitEngine(const SSoundConfig *config)
{
    CONV_STACK(config);
    struct SListenerView {
        void         *m_00, *m_04;
        int           m_08;
        void         *m_effects;                    // +0x0C
        SListenerObj *m_obj;                        // +0x10
    };
    SListenerView *ls = (SListenerView *)((char *)this + 0x520);
    void *fx = m_effects;
    ls->m_obj = AudioCreateListenerObj(4, 0, 0);
    int *head = (int *)((char *)this + 0x520);
    head[0] = 0;
    head[1] = 0;
    AudioAttachEffects(fx, ls->m_obj);
    ls->m_obj->m_gain = 0.01f;
    ls->m_obj->m_flags |= 0x10;
    AudioSetListenerMode(3);
    ls->m_effects = fx;
    SSoundConfig *cfg = (SSoundConfig *)config;     // esc201: the player-init words written as config fields
    cfg->m_20 = (int)m_effects;
    cfg->m_24 = (int)ls;
    m_player.Init((SPlayerInit *)&cfg->m_20);
    m_banks.Init(m_effects, config->m_00, config->m_04);
    m_voicePool.Init(config->m_08, m_effects, config->m_0c);
    m_streams.Init(config->m_18, config->m_10, config->m_1c, (BYTE *)config->m_14);
    SYSTEMTIME st;
    GetSystemTime(&st);
    unsigned seed = ((st.wDay * 60 + st.wHour) * 60 + st.wMinute) * 60 + st.wSecond;
    g_rand4A1BE0.b = seed;
    g_rand4A1BE0.a = ~seed;
    m_2e00 = 1;
    m_pad2E05[0] = 0;
    if (g_audio3F7B84 == -1) g_audio3F7B84 = 0;
    if (g_audio3F7B88 == -1) g_audio3F7B88 = 0;
    if (g_audio3F7B8C == -1) g_audio3F7B8C = 0;
}


// ---- p340_cg1: StartVoice 0x1CC910, CSoundPlayer::Init 0x1CD200, Func_1CDBC0 0x1CDBC0 ----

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
    float           m_2c;               // +0x2C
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

// m21s (18 forms, all 17): named `static const float` constants for 1000, 1 and 0, one or two names per value, change nothing here.
// FUNCTION: 0x001cc910 (t3x 17 -> 0: the zero has to be coloured before 1000.0 (key 7 against 10, tools/regorder.py), which the equal arms of the last `v->volume = 0.0f` do; history: m16v, 7 forms: the pitch floor from a constant object in a local or in equal arms 105-126; m9v unchanged, 35 forms, 17-169: 1000.0 compared from memory and assigned as a literal gives the game's XMM numbers at the
// price of one reload (38, one masked row). m5v unchanged, 26 forms: only XMM numbers differ; the game ranks the 1000.0 / 1.0
// constants before the zero, which has more uses in ours: fewer zero uses 20-56, equal arms 17-122. h12a unchanged, 14 forms: AssignRef on the pitch floor 22, floor helpers 22-126, zero / one locals 105; h2h 22 -> 17 (360 generated forms, build/agent_h2h/sv.py): `0.0f <= params->m_volume`, `out`
// as a ternary, the output clamp and the volume store in inline helpers; the XMM1 / XMM2 tie below is what is left; f39b 34 -> 22: the output clamp writes a NEW variable in each arm (`c = 0` / `c = 1.0f; if (!(out > 1.0f)) c = out;`): the game's three stores to one slot with the 1.0 store ahead of the `ja`; an in-place clamp of `out` stores it before the first compare (34), if / else-if / else or a ternary into c 105-108, a ternary back into out 34. Left: only the XMM1 / XMM2 tie below (15 rows). f39b on the pitch floor: a `pitch` variable (three forms) 114-117, one product expression 114, `!(level > 1000)` 107, a ternary 22 (same code); f18b (34 holds; experiments build/agent_f18b/sv1.py / sv2.py): the tie is between the zero and the 1000.0 of the pitch floor, not zero and 1.0: with the `if (level <= 1000.0f)` statement removed (experiment only) the zero takes XMM1 in BOTH halves and 1.0 XMM2, as the game; removing uses of the zero (the `else v->volume = 0` arm, the `out < 0` arm) or of 1.0 changes nothing. So ours allocates the short 1000.0 web before the function-long zero web, the game the zero first. Forms of the floor tried: `1000.0f >= level` and a by-reference helper 34 (same code), `level` and `out` as one variable 34 (same code: they already share the slot), `(1000.0f < level) ? level : 1000.0f` 37, a `float floor = 1000.0f` local / a by-value helper / `!(level > 1000.0f)` 112-114 (groupVol loses XMM3). esc508 131 -> 34:`CSound *snd` local for the cue and its callback (the game does not reload params->m_sound after the v->cue store; 89), NextChannelSerial() (entry now equal; 121 alone) and the pitch product as two statements (`level = g_streamBaseVolume * level; level = level * v->frequency;`, the game's g*level*freq operand order, 34). Left: the hoisted 0.0 sits in XMM1 and 1000.0/1.0 in XMM2 in the game (ours swapped), which also changes the volume clamp's select shape, the same tie as StartChannel 0x1CAE30; escaping g_channelSerial in the driver (esc506) was +1. esc671 (34 holds): the game's out clamp is `comiss zero,out; jbe; [slot]=zero; jmp` / `comiss out,one; [slot]=one; ja; [slot]=out`, ours stores out first; a second variable for the clamped value in four forms (one-then-out, three-way if, nested ternary, `(out <= 1) ? out : 1`) scores 105-108 and `out = (out > 1.0f) ? 1.0f : out` builds the same code (34), so the select shape follows the XMM1/XMM2 tie. f16b (34 holds): a returning helper `ClampRange(out, 0.0f, 1.0f)` (`if (x < lo) return lo; if (x > hi) return hi; return x;`, also with a ternary tail) for the out clamp scores 29, but only because the post-call XMM3 reload moves before the xorps as in the game; the select shape and the XMM1/XMM2 tie stay, so it is not kept; a one-argument ClampUnit 34; the same helper on the volume clamp as well, or `const float lo/hi` locals: 112. Older note: only the entry: the game schedules the serial copy (mov ecx,eax) before the priority load and loads the sound pointer before building `looped` in ECX; zero/one constants sit in XMM1/XMM2 (ours XMM2/XMM1); everything from the frequency compare on is the same instructions; tried: serial local, serial then group, separated increment, snd local, late group loads, bool local; esc201: NextChannelSerial() as in 0x1CAE30 gives the copy but sinks the global's store (164); best score 131)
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
    level = g_streamBaseVolume * level;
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
        // t3x, matching: the equal arms emit nothing. They are three more stores of zero while the registers are given out (key 7 -> 13),
        // so zero gets XMM1 ahead of 1000.0 as in the game; with two of them the product groupVol * volume turns round.
        if (v != (const void *)params)
            v->volume = 0.0f;
        else if (looped)
            v->volume = 0.0f;
        else if (v != (void *)looped)
            v->volume = 0.0f;
        else
            v->volume = 0.0f;
    }
    float out = v->noScale ? groupVol * v->volume : g_audio4A1EF0 * groupVol * v->volume;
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
        v->m_2c = 50.0f;
    } else {
        v->sound->maxDist = params->m_maxDistance;
        if (v->sound->handle)
            RwSoundSetParam(v->sound->handle, 5, 1, params->m_maxDistance);
        v->m_2c = params->m_maxDistance;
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
        CSoundFormat fmt = *(CSoundFormat *)(((CSoundFormatHolder *)params->m_sound)->m_src + 0x10);
        unsigned int length = (unsigned int)((float)fmt.m_size * (8.0f / fmt.m_bits));
        if (start < length) {
            v->sound->value = start;
            if (v->sound->handle)
                RwSoundSetParam(v->sound->handle, 9, 1, *(const float *)&params->m_voice);
        }
    }
    if (params->m_34 > 0.0f) {
        v->fade = params->m_34;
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

// FUNCTION: 0x001cd200
// esc267 (1 -> MATCH): the 16 extra frame bytes at the top are the mix-item array's: items[9] (the game fills 7),
// not the dead CVec4's space; the level loop stores master before volume (the game's displacement order).
// esc253 (143 -> 1) forms: RemapMixBin without a default (the game's uninitialised r), cfg.m_00 = effects after
// Rw1FBE70, the unsigned chained-store level loop.
// Brings the player up: the 16 one-shot channels, 24 effect handles, the 140 pool voices.
void CSoundPlayer::Init(SPlayerInit *init)
{
    CONV_STACK_THIS();
    CVec4 aligned;                      // dead: the original frame is `and esp,-16`
    char *self = (char *)this;
    *(void **)(self + 0x288c) = init->m_effects;
    *(void **)(self + 0x2880) = init->m_listeners;
    CPlayerChannel *channel = (CPlayerChannel *)(self + 0x2304);
    for (int i = 0; i < 16; i++, channel++)
        channel->Init((int)init->m_effects, init->m_obj, init->m_mode);
    int *handle = (int *)(self + 0x2810);
    for (int i = 0; i < 24; i++, handle++) {
        struct SDspDesc { unsigned flags; int pad04, pad08; int *items; } desc;
        Rw1F8580(Rw1F8B10(0, kRwGuid36EA4C, 0), &desc.flags);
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
        *handle = Rw20B450((int)init->m_effects, &desc, 2, 0, 0);
    }
    SVoiceInitCfg cfg;
    Rw1FBE70(init->m_effects, self + 0x2810, 24);
    cfg.m_00 = (int)init->m_effects;
    cfg.m_1c = init->m_surround;
    cfg.m_04 = RemapMixBin(init->m_mix10);
    cfg.m_08 = RemapMixBin(init->m_mix14);
    cfg.m_14 = RemapMixBin(init->m_mix20);
    cfg.m_18 = RemapMixBin(init->m_mix24);
    cfg.m_0c = RemapMixBin(init->m_mix18);
    cfg.m_10 = RemapMixBin(init->m_mix1c);
    CPoolVoice *voice = (CPoolVoice *)(self + 4);
    for (int i = 0; i < 140; i++, voice++)
        InitPoolVoice(voice, &cfg);
    for (unsigned long i = 0; i < 16; i++)
        g_streamGroupLevels[i].volume = g_streamGroupLevels[i].master = 1.0f;
    Update(1.0f, 1.0f, 0.0f, 0.0f);
}

// A fade of one stream group's level towards a target pair (0x1CDBC0).
struct SGroupFade
{
    float        from[2];               // +0x00
    const float *target;                // +0x08
    float        duration;              // +0x0C
    float        time;                  // +0x10
};

static __forceinline void StepGroupFade(SGroupFade *fade, SStreamGroupLevel *out, float d)
{
    if (fade->time >= 0.0f && fade->duration > 0.0f) {
        float k = 1.0f - fade->time / fade->duration;
        const float *t = fade->target;
        float f0 = fade->from[0];
        out->master = (t[0] - f0) * k + f0;
        float f1 = fade->from[1];
        out->volume = (t[1] - f1) * k + f1;
        fade->time -= d;
    } else if (const float *t = fade->target) {
        out->master = t[0];
        out->volume = t[1];
    }
}

// FUNCTION: 0x001cdbc0
// esc201 (441 -> MATCH): a rolled 16-iteration loop with an `unsigned` counter, the element indexed in the body;
// VC unrolls it 8x itself (the game's `mov esi,2` trip counter; an int counter unrolls without it: 73, unsigned
// char does not unroll: 985). The step caches the target pointer and each `from` in locals (no reload after the
// out stores).
// Advances the 16 stream-group level fades by d seconds.
void CSoundPlayer::Func_1CDBC0(float d)
{
    for (unsigned i = 0; i < 16; i++)
        StepGroupFade((SGroupFade *)(m_pad + 0x2644) + i, &g_streamGroupLevels[i], d);
}

// ---- CSoundBankList::Init (0x1C9B30) -----------------------------------------------------------------------
#include "cg1/spheretree.h"     // CPool
extern int g_3F7B80;                                    // 0x003F7B80 (-1 until the first bank node is set up)
extern "C" void *RwAudioFunc_1F6C40(void *arg);         // 0x001F6C40 (RenderWare audio: returns the owner object)

// Takes the first free bank node onto the used list; 0 when none is free (the game's `xor eax,eax` path).
static inline SBankNode *BankNodeTake(SBankListRaw *list)
{
    SBankNode *node = list->free->head;
    if (!node)
        return 0;
    list->free->head = node->next;
    if (node->next)
        node->next->prev = 0;
    SBankNode *head = list->head;
    if (!head) {
        node->next = 0;
    } else {
        node->next = head;
        head->prev = node;
    }
    list->head = node;
    return node;
}

// FUNCTION: 0x001c9b30
// esc124: matched by writing the free/head pair through its own pointer (`fl = &list->free; fl[0]; fl[1]`):
// stores through the base pointer were sunk below the guard's count load (esc107/esc110 pattern).
// Sets up the bank list (this=EDI, count=EAX, effects=ECX, table=EDX): a pool of `count` 0x3B0-byte bank
// nodes, each taken once to reset its state and then all returned to the free list; the owner from RW.
void CSoundBankList::Init(void *effects, int count, const void *table)
{
    int *self = (int *)this;
    SBankListRaw *list = (SBankListRaw *)this;
    self[5] = count;
    self[0xE] = (int)effects;
    self[3] = (int)table;
    int bytes = count * 0x3C0 + 0x20;
    self[4] = bytes;
    void *mem = g_onlineAlloc(bytes, 0);
    self[6] = (int)mem;
    CPool *pool = (CPool *)(self + 7);
    pool->Init(0x3B0, 16, self[5], 0, mem, bytes);
    int i = 0;
    SBankFree **fl = &list->free;       // esc124: the pair through its own pointer keeps both stores above
    fl[0] = (SBankFree *)pool;          // the count load of the loop guard (plain list-> stores sink below it)
    fl[1] = 0;
    for (; i < self[5]; i++) {
        SBankNode *node = BankNodeTake(list);
        char *n = (char *)node;
        *(int *)(n + 0x3A4) = 0;
        if (g_3F7B80 == -1)
            g_3F7B80 = 0;
        *(int *)(n + 0x3A0) = 0;
        n[0x3B1] = 0;
        n[0x3B0] = 0;
        *(int *)(n + 0x3AC) = 1;
        n[0x3B3] = 0;
    }
    SBankNode *first = list->head;
    if (first) {
        SBankNode *tail = first;
        while (tail->next)
            tail = tail->next;
        SBankNode *old = list->free->head;
        tail->next = old;
        if (old)
            old->prev = tail;
        list->free->head = first;
        list->head = 0;
    }
    self[0] = (int)RwAudioFunc_1F6C40(0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k395D58 = 2500.0f;                  // 0x00395D58
int g_3F7B80 = -1;                                       // 0x003F7B80
int g_audio3F7B84 = -1;                                  // 0x003F7B84
int g_audio3F7B88 = -1;                                  // 0x003F7B88
int g_audio3F7B8C = -1;                                  // 0x003F7B8C
int g_audio3F7B90 = 8;                                   // 0x003F7B90
unsigned char g_audioLangB = 7;                          // 0x003F7BD5
unsigned char g_audioLangC = 10;                         // 0x003F7BD6
SOnlineMemHooks g_defaultMemHooks;                       // 0x004A1BC0
CRandom g_rand4A1BE0;                                    // 0x004A1BE0
SStreamGroupVolume g_streamGroupVolumes[13];             // 0x004A1BEC
float g_musicVolumeScale;                                // 0x004A1C54
int g_channelSerial;                                     // 0x004A1EE8
float g_streamBaseVolume;                                // 0x004A1EEC
float g_audio4A1EF0;                                     // 0x004A1EF0
// ==== end of data ====
