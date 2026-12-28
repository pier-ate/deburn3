// Harness driver for src/cg1/audio/audioengine.cpp (tu 559).
extern const float g_k384208 = 1.5258789e-05f; // 0x00384208 (rdataconst.h)
extern const float g_k3A69B4 = 0.2f;       // 0x003A69B4 (rdataconst.h)
extern const float g_k395D58;     // 0x00395D58 (rdataconst.h)
#include "common/conv.h"
#include "common/pin.h"
#include "cg1/audioengine.h"
#include "cg1/spheretree.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "rw/rwcore.h"
#include "audio/soundmgr.h"
#include <stdio.h>
#include "app/feloadtask.h"
#include <xtl.h>
#include "cg1/audiostream.h"
#include "camera/emitterspec.h"
#include "camera/enginedsp.h"

static void (*volatile g_fp)();
volatile int g_sink;
void *volatile g_esc;
extern CRandom g_soundRandom;

extern "C" {
void RwSoundStop(RwSound *s, int f) { g_esc = s; g_sink = f; g_fp(); }
void RwSoundSetCallback(RwSound *s, void *cb) { g_esc = s; g_esc = cb; g_fp(); g_sink = 2; }
void RwSoundStopHandle(void *h, int f) { g_esc = h; g_sink = f; g_fp(); g_sink = 4; }
void RwSoundDetachHandle(void *h, int f) { g_esc = h; g_sink = f; g_fp(); g_sink = 3; }
int RwSoundHandleBusy(void *h) { g_esc = h; g_fp(); return g_sink; }
void AudioSetListenerMode(int m) { g_sink = m; g_fp(); }
void RwVoiceSetChannelLevel(void *v, int ch, float l) { g_esc = v; g_sink = ch; g_esc = (void *)(int)l; g_fp(); }
void RwVoiceSetMixFlag(void *h, int f) { g_esc = h; g_sink = f; g_fp(); }
}
PIN_FUNC(RwVoiceSetChannelLevel); PIN_FUNC(RwVoiceSetMixFlag);
extern "C" void RwStreamQuery(int h, SRwStreamQuery *q) { g_esc = q; g_sink = h; g_fp(); q->count = g_sink; q->pad08 = g_sink + 1; }
extern "C" void RwStreamGetVoice(int h, SRwVoiceQuery *q) { g_esc = q; g_sink = h; g_fp(); q->voice = g_sink; }
PIN_FUNC(RwStreamQuery); PIN_FUNC(RwStreamGetVoice);
PIN_FUNC(RwSoundStop); PIN_FUNC(RwSoundSetCallback); PIN_FUNC(RwSoundStopHandle);
static volatile float g_gainVal;
extern "C" {
float RwSoundGetGain(void *h);
void RwSoundSetPosition(void *h, int p) { g_esc = h; g_sink = p; g_fp(); g_sink = 5; }
int RwSoundGetPosition(void *h);
}
PIN_FUNC(RwSoundGetGain); PIN_FUNC(RwSoundSetPosition); PIN_FUNC(RwSoundGetPosition);
PIN_FUNC(RwSoundDetachHandle); PIN_FUNC(RwSoundHandleBusy); PIN_FUNC(AudioSetListenerMode);

void CAudioListener::Update() { g_sink = 1; }
void CAudioListener::Init(int i) { g_sink = i; }

// --- p4_cg1 stand-ins ---
static int g_cs1, g_cs2, g_cs3, g_cs5, g_cs6, g_cs7;
extern "C" void RwAudioFree(void *h, int a, int b) { g_esc = h; g_sink = a + b; g_fp(); }
PIN_FUNC(RwAudioFree);
extern "C" void RwaStreamSetLooped(int handle, int arg) { g_cs5 = handle + arg; g_fp(); }
extern "C" void RwStreamSetState(int handle, int state) { g_cs6 = handle - state; g_fp(); g_cs6 = 5; }
PIN_FUNC(RwaStreamSetLooped);
PIN_FUNC(RwStreamSetState);
// 0x1CA270 CListenerSet::Find is not pinned (esc659): as a member LTCG gives the game's pos=ECX, this=EDX by itself.
// p96_aud: out-of-LTCG stream calls (0x1CBA60 / 0x1CBBC0 now live in src).
extern float g_streamBasePitch;
extern float g_engineVolumeScale;
extern "C" void RwStreamSetVoiceLevel(int h, SRwVoiceLevel *q) { g_cs3 = h; g_esc = q; g_fp(); }
extern "C" void RwStreamSetVolume(int h, float v) { g_cs3 = h; g_cs3 = (int)v; g_fp(); }
extern "C" void RwStreamRequest(int h, SRwStreamRequest *r) { g_cs3 = h; g_esc = r; g_esc = r->query; g_fp(); }
extern "C" int RwaVoiceGetWave(int v) { g_cs3 = v; g_fp(); return g_cs3; }
extern "C" int RwaWaveGetSamplesFromBytes(int a, int b) { g_cs3 = a; g_cs3 = b; g_fp(); return g_cs3; }
PIN_FUNC(RwStreamSetVoiceLevel); PIN_FUNC(RwStreamSetVolume); PIN_FUNC(RwStreamRequest); PIN_FUNC(RwaVoiceGetWave); PIN_FUNC(RwaWaveGetSamplesFromBytes);
// 0x1CB2D0: obj=ESI (used twice after the call, never written).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...) { g_esc = buf; g_esc = (void *)fmt; g_fp(); buf[0] = 0; return g_sink; }
PIN_FUNC(sprintf);
extern unsigned char g_audioLangA;
extern unsigned char g_audioLangB;
extern unsigned char g_audioLangC;

CVoiceSlotPool g_pool;
CSoundFormatHolder g_fmt;
CListenerSet g_lset;
CVoicePool g_vpool;
CStreamVoice g_sv;

CSoundBankList g_banks;
CBankSlots g_slots;
CListenerSet g_listeners;
CListenerRef g_lref;
CVoiceList g_voices;
CChannelLevels g_levels;
CSlotTable g_table;
CSoundHandle g_handle;
CVoice g_voice;
void *volatile harness_escape[] = {&g_banks, &g_slots, &g_listeners, &g_voices, &g_levels, &g_table, &g_handle, &g_voice, &g_pool, &g_fmt, &g_lset, &g_vpool, &g_sv};

// --- p6_cg1 stand-ins ---
static int g_cs8, g_cs9;
void (*g_onlineFree)(void *mem);                      // 0x7593D8
extern SOnlineMemHooks g_defaultMemHooks;                    // 0x4A1BC0
static SOnlineMemHooks g_hooks;
extern CFeStreamBuffer *g_memHookOwner;               // 0x4A1ED8 (audioengine.cpp's since q33x)
extern "C" SOnlineMemHooks *GetOnlineMemHooks();
PIN_FUNC(GetOnlineMemHooks);
extern "C" unsigned RwListCount(void *list) { g_esc = list; g_fp(); return g_cs8; }
extern "C" void *RwListGet(void *list, unsigned i) { g_esc = list; g_cs8 = i; g_fp(); return (void *)g_cs8; }
extern "C" void RwListDestroy(void *list) { g_esc = list; g_fp(); }
extern "C" void RwListFree(void *list) { g_esc = list; g_fp(); }
extern "C" void RwHandleRelease(int h) { g_cs8 = h; g_fp(); }
extern "C" int RwStreamGetState(int h) { g_cs8 = h; g_fp(); return g_cs8; }
extern "C" void RwStreamGetInfo(int h, SRwStreamInfo *info) { g_cs8 = h; g_esc = info; info->value = g_cs8; info->level = 1.0f; g_fp(); }
PIN_FUNC(RwListCount); PIN_FUNC(RwListGet); PIN_FUNC(RwListDestroy); PIN_FUNC(RwListFree);
PIN_FUNC(RwHandleRelease); PIN_FUNC(RwStreamGetState); PIN_FUNC(RwStreamGetInfo);
// 0x1C9900: this on the stack, ret 4.
struct SBankRaw;
// The CRT's _stricmp (0x244C51) is outside LTCG: a naked cdecl stand-in (as harness/track/texdict.drv.cpp).
extern "C" __declspec(naked) int __cdecl _stricmp(const char *a, const char *b)
{
    __asm
    {
        mov     ecx, [esp + 4]
        mov     edx, [esp + 8]
    again:
        mov     al, [ecx]
        cmp     al, [edx]
        jne     done
        inc     ecx
        inc     edx
        test    al, al
        jne     again
    done:
        movsx   eax, al
        // esc496: the CRT's _stricmp is outside LTCG, so its callers keep no XMM value across it (esc494)
        xorps   xmm0, xmm0
        xorps   xmm1, xmm1
        xorps   xmm2, xmm2
        xorps   xmm3, xmm3
        xorps   xmm4, xmm4
        xorps   xmm5, xmm5
        xorps   xmm6, xmm6
        xorps   xmm7, xmm7
        ret
    }
}
// 0x1C9660 BankRead is now in src; its out-of-LTCG callees (cdecl, outside LTCG):
static int g_bkA;
extern "C" void RwBankOpen(const char *name, void *handle, int size, int a, int b, int c, int flags, struct SBankOwner *owner)
{
    g_esc = (void *)name; g_esc = handle; g_esc = owner;
    g_bkA = size + a + b + c + flags;
    g_fp();
}
extern "C" int RwBankPoll(struct SBankOwner *owner) { g_esc = owner; g_fp(); return g_bkA; }
extern "C" void RwBankFinish(struct SBankOwner *owner) { g_esc = owner; g_fp(); }
PIN_FUNC(RwBankOpen); PIN_FUNC(RwBankPoll); PIN_FUNC(RwBankFinish);
// 0x1CE100: this=EBX.
void CAudioStreamPool::Shutdown()
{
    int a = g_cs8, b = g_cs9;
    g_fp();
    g_cs8 = a + b;
    g_fp();
    g_cs9 = a - b;
    g_fp();
    g_cs8 = a * b;
    g_esc = this;
    g_fp();
    m_count = 0;
}
CSoundBank g_bank;
static char g_mgr[0x6C00];      // CSoundMgr is polymorphic: raw storage
// Keeps the CSoundMgr vtable (0x3AD174) alive so Slot2 (0x1CA780) is linked.
void CSoundMgr::PauseAll() { g_sink = 20; }
void CSoundMgr::UnpauseAll() { g_sink = 21; }
void CSoundMgr::LoadEffects() { g_sink = 23; }
void CSoundMgr::DisableEffects() { g_sink = 24; }
#include <new>
__declspec(noinline) void KeepMgrVtable() { new (g_mgr) CSoundMgr; }
CStreamVoice g_voice2;
CFeStreamBuffer g_fbuf;
void *volatile harness_escape2[] = {&g_bank, &g_hooks, &g_memHookOwner, &g_onlineFree, &g_mgr, &g_voice2, &g_fbuf, (void *)&KeepMgrVtable};


// --- p109_aud stand-ins ---
static int g_cs11;
extern "C" void RwSoundSetFrequency(int h, float hz) { g_cs11 = h; g_cs11 = (int)hz; g_fp(); }
extern "C" void RwDspSetValueF(int h, float v) { g_cs11 = h + (int)v; g_fp(); }
extern "C" int RwaSoundCreate(int a, int b, int c, int d, int e) { g_cs11 = a + b + c + d + e; g_fp(); return g_cs11; }
extern "C" int RwaMixDescCreate(int a, int b) { g_cs11 = a + b; g_fp(); return g_cs11; }
extern "C" int RwaMixDescAddEntry(int o, int a, int b) { g_cs11 = o + a + b; g_fp(); return g_cs11; }
extern "C" int RwaMixLevelsCreate(int o) { g_cs11 = o; g_fp(); return g_cs11; }
extern "C" void RwaSoundSetMixLevels(int a, int b) { g_cs11 = a - b; g_fp(); }
extern "C" char *strncpy(char *d, const char *s, size_t n) { g_esc = d; g_esc = (void *)s; g_fp(); d[0] = s[n]; return d; }
PIN_FUNC(strncpy);
PIN_FUNC(RwSoundSetFrequency); PIN_FUNC(RwDspSetValueF); PIN_FUNC(RwaSoundCreate); PIN_FUNC(RwaMixDescCreate);
PIN_FUNC(RwaMixDescAddEntry); PIN_FUNC(RwaMixLevelsCreate); PIN_FUNC(RwaSoundSetMixLevels);
CPlayerChannel g_chan;
CPoolVoice g_poolv;
void *volatile harness_escape3[] = {&g_chan, &g_poolv};

// --- p21_aud stand-ins ---
#include "cg1/memstream.h"
static int g_cs10;
static float g_mix[4];
extern "C" void RwaVoiceSetMixLevels(void *obj, int arg) { g_esc = obj; g_cs10 = arg; g_fp(); }
extern "C" void RwaStreamOpen(int handle, int arg) { g_cs10 = handle + arg; g_fp(); }
PIN_FUNC(RwaVoiceSetMixLevels); PIN_FUNC(RwaStreamOpen);
// 0x1CE0B0 (this=EBX) / 0x1CE1B0 (this=EBX, ret 4).
void CAudioStreamPool::Update()
{
    for (int i = 0; i < m_count; i++) {
        CAudioStream *s = &m_streams[i];
        if (s->m_state >= 10 && s->m_state <= 11) {
            if (s->m_available)
                g_fp();
            g_fp();
            g_fp();
        }
    }
}
void CAudioStreamPool::SetPaused(bool pause)
{
    for (int i = 0; i < m_count; i++)
        m_streams[i].SetPaused(pause);
}
// 0x1CE980: this=ESI, pause on the stack, ret 4.
void CAudioStream::SetPaused(bool pause)
{
    CONV_STACK(pause);
    g_fp();
    m_state = pause;
    m_flags &= ~1;
}
// 0x1CC700: this=EAX, d on the stack (ret 4). 0x1CDBC0: this=EAX, d=XMM0.
// 0x1CA680 / 0x1CA710 need no pin: CAudioMgrBase's own virtual slots (esc56).
CMemStream g_mstream;
CVoice g_voice3;
CSoundPlayer g_player;

// p102_cg1: 0x1CBE00 callees. 0x1BEF30 CPool::Init: align=EAX, size=EBX, this=ESI, count/init/memory on the stack.
static volatile int g_poolRet;
// m15: the real body (src/cg1/math/spheretree.cpp) so 0x1C9B30's call gets size=EBX like the game.
__declspec(noinline) void CPool::Init(int size, int align, int count, const void *init, void *memory, int memoryBytes)
{
    if (align == 0)
        m_align = 1;
    else
        m_align = align;
    if (count == 0) {
        m_block = NULL;
        m_stride = size;
        m_count = 0;
        m_free = NULL;
        return;
    }
    SPoolNode *node = (SPoolNode *)((((int)memory + m_align + 7) & ~(m_align - 1)) - 8);
    int stride = (m_align + size + 7) & ~(m_align - 1);
    m_block = node;
    m_free = node;
    node->m_prev = NULL;
    for (unsigned int i = 1; i < (unsigned int)count; i++) {
        SPoolNode *prev = node;
        node = (SPoolNode *)((char *)node + stride);
        prev->m_next = node;
        node->m_prev = prev;
    }
    node->m_next = NULL;
    if (init) {
        SPoolNode *n = m_free;
        do {
            char *dst = (char *)(n + 1);
            const char *src = (const char *)init;
            for (int j = size; j != 0; j--)
                *dst++ = *src++;
            n = n->m_next;
        } while (n);
    }
    m_count = count;
    m_stride = stride;
}
extern "C" int RwaStreamCreate(int a, int b, int c, int d, int e) { g_cs11 = a + b + c + d + e; g_fp(); return g_cs11; }
PIN_FUNC(RwaStreamCreate);
static void *PoolAlloc(int size, int flags) { g_cs3 = size + flags; g_fp(); return g_esc; }
void *(*g_onlineAlloc)(int size, int flags) = PoolAlloc;
// p316_cg1: RenderWare handle calls of PlaceVoice (0x1CA9A0) / StartChannel (0x1CAE30), outside LTCG.
extern int g_channelSerial;                                   // 0x4A1EE8
static float g_cs12;
extern "C" void RwSoundSetVelocity(int h, const float *v) { g_cs11 = h; g_esc = (void *)v; g_cs12 = v[0] + v[2]; g_fp(); }
extern "C" void RwaVoiceSetMinDistance(int h, float v) { g_cs11 = h; g_cs12 = v; g_fp(); }
extern "C" void RwaVoiceSetMaxDistance(int h, float v) { g_cs12 = v; g_cs11 = h; g_fp(); }   // body differs from RwaVoiceSetMinDistance's so the link doesn't fold them
extern "C" void RwSoundSetPan(int h, float v);
extern "C" void RwSoundSetLooped(int h, int v);
extern "C" void RwDspSetPosition(int h, const CVec3f *pos) { g_cs11 = h; g_esc = (void *)pos; g_cs12 = pos->x; g_fp(); }
PIN_FUNC(RwSoundSetVelocity); PIN_FUNC(RwaVoiceSetMinDistance); PIN_FUNC(RwaVoiceSetMaxDistance); PIN_FUNC(RwSoundSetPan); PIN_FUNC(RwSoundSetLooped); PIN_FUNC(RwDspSetPosition);
// 0x14B6A8 (in 0x14B600): name=ESI, the rest pushed; kept out of HarnessEntry's busy frame.
static __declspec(noinline) int CallSoundPath()
{
    char buf[256];
    MakeSoundPath("g_crsh04", "sound\\", ".awd", buf, 2);
    return buf[0];
}
// CSoundBankList::Unload 0x1C9DE0 has 16 game sites: this=EBX = 0x40B7F4 (a global list) or
// lea [esi+0x4E4], bank=EAX loaded from memory, never a constant (esc156: two driver sites).
__declspec(noinline) void UnloadSiteGlobal(void **slot)
{
    g_banks.Unload(*slot);
}
__declspec(noinline) void UnloadSiteMember(char *owner, void **slot)
{
    ((CSoundBankList *)(owner + 0x4E4))->Unload(*slot);
}

#include "camera/emitterspec.h"
#include "vehicle/carentity.h"

extern "C" __declspec(dllexport) int HarnessEntry(int which, int a, int b, float f, char c, unsigned char *out, const CgsID *id)
{
    switch (which) {
    case 0: return (int)g_banks.FindSound(id, a);
    case 60: g_vpool.Init(a, out, b); return 0;
    case 33: return (int)g_banks.Load((const char *)out, a, b);
    case 1: return g_slots.Mark(a);
    case 2: g_slots.Unmark(a); return 0;
    case 3: return g_listeners.SetCount(a);
    case 4: g_handle.Stop(); return 0;
    case 5: return g_handle.IsActive();
    case 6: g_levels.SetLevel(a, f); return 0;
    case 7: return g_table.Layout(a, b);
    case 8: return g_voices.CountKind1();
    case 9: return Base36DigitValue(c, out);
    case 10: g_voice.Stop(); return 0;
    case 11: return g_slots.Layout(a);
    case 12: g_lset.Release(); return 0;
    case 13: return (int)g_pool.Alloc();
    case 14: g_pool.SetPaused(c != 0); return 0;
    case 15: return g_fmt.FormatTime();
    case 35: return (int)g_pool.AllocStream();   // 0x1495A6 (this=EBX)
    case 16: PlayStream(&g_sv, 0, c != 0); return 0;
    case 17: g_vpool.StopAll(); return 0;
    case 34: g_player.StopAll(); return 0;        // 0x13530F (this pushed)
    case 19: g_fbuf.Release(); return 0;
    case 20: g_bank.BuildEntries(); return 0;
    case 21: ((CSoundMgr *)g_mgr)->ReleaseEngine(); return 0;
    case 22: g_bank.Unload(); return 0;
    case 23: g_voice2.Release(); return 0;
    case 24: return g_voice2.GetPlayingInfo((float *)out, &a);
    case 25: return g_voice3.IsPlaying();
    case 26: UnloadSiteGlobal((void **)out); UnloadSiteMember((char *)id, (void **)out); return 0;
    case 27: ((CSoundMgr *)g_mgr)->UpdateEngine(f, f + 1.0f, f + 2.0f, f + 3.0f); return 0;
    case 28: ((CSoundMgr *)g_mgr)->ResumeVoices(); return 0;
    case 38: return ((CSoundMgr *)g_mgr)->OpenEngine(a, b, 0, 1);   // 0x1352bc (this=EDI, four pushes)
    case 39: { CPlayerChannel ch; ch.Init(a, out, b); return ch.countA; }   // 0x1CD23C (this=EAX, obj=EDI, two pushes)
    case 37: ((CSoundMgr *)g_mgr)->PauseVoices(); return 0;
    // 0x1CA9A0: the game calls it from 0x13F3F0 and 0x159060 with a stack CSoundParams (both args pushed);
    // one call site with a computed pointer let LTCG pass `place` in EBX (esc388). k1t: both sites, the second one real
    // (audioengine.emitter.cpp); its address is no longer taken, see there.
    case 70: { CSoundParams sp; sp.m_volume = f; PlaceVoice((SVoice *)out, (const SEmitterPlace *)&sp); return 0; }
    case 72: ((SBalance *)out)->PlaceEmitter((SVoice *)id, (const CEngineEmitterPlayer *)out, f, f + 1.0f); return 0;
    case 71: { CSoundParams sp; StartChannel((CPlayerChannel *)out, &sp, 0); return 0; }   // 0x1CAE30
    case 36: return ((CSoundMgr *)g_mgr)->IsIdle();   // 0x13566D (this=ESI)
    case 29: return g_voice2.Close();
    case 30: return g_mstream.Write(out, a);
    case 31: return g_mstream.Read(out, a);
    case 32: { CSoundParams sp; sp.m_looped = c != 0; sp.m_volume = f; sp.m_sound = (CSound *)out; return (int)PlayVoice(&sp, &g_player); }
    case 55: ((CSoundMgr *)g_mgr)->InitEngine((const SSoundConfig *)out); return 0;   // 0x135123 (this=ESI, config pushed)
    case 57: return (int)g_player.PlayOnStream((const CSoundParams *)out);   // 0x137799 (this=EAX, params pushed)
    case 40: g_voice3.SetMixLevels(f, f + 1.0f, f + 2.0f, f + 3.0f, f + 4.0f, f + 5.0f, c); return 0;
    case 56: g_lref.Update((const CVec3f *)out, f); return 0;   // 0x13FCC7 (this=ESI, pos=EAX, time pushed)
    case 41: g_lref.SetAt((const CVec3f *)out); return 0;      // 0x13FCAF (up=EAX, this=ECX)
    case 42: g_lref.SetUpVector((const CVec3f *)out); return 0;   // 0x13FCB9
    case 43: ((CStreamVoice *)g_mgr)->SetMixLevels(-1, f, f + 1.0f, f + 2.0f, f + 3.0f); return 0;   // 0x150DE3 (this=EDI, a=ECX)
    case 44: ((CStreamVoice *)g_mgr)->AttachVoices(a); return 0;   // 0x1CB79D (this=ECX, a=EAX)
    case 46: g_bank.SortEntries(); return 0;
    case 47: return (int)((CFeVoicePool *)&g_vpool)->Acquire(c != 0);   // 0x15002 (this=ECX)
    case 45: g_vpool.Release((CStreamVoice *)out); return 0;   // 0x1546D (this=EAX, voice pushed)
    case 48: g_voice2.ApplyVolume(); return 0;
    case 49: ((CStreamVoice *)g_mgr)->RequestData(a, b); return 0;   // 0x1CB7BA (this=ESI, remaining=EAX, value pushed)
    case 50: return (int)((CListenerSet *)out)->Find(&f);
    case 51: return ((CFeStreamVoice *)&g_voice2)->Open((const char *)out, a, b, (int)f);   // 0x1505a (this=EAX, path=ECX, c=EDI, a, b pushed)
    case 52: g_voice2.Update(); return 0;
    case 53: g_chan.Update(); return 0;
    case 80: ((CSoundPlayer *)out)->Init((SPlayerInit *)(out + 0x2900)); return 0;   // 0x1CA3C9 (this pushed, init=EAX)
    case 81: ((CSoundPlayer *)out)->UpdateGroupFades(f); return 0;   // 0x1CD72E (this=EAX, d=XMM0)
    case 82: { CSoundParams sp; StartVoice((CVoice *)out, &sp); return 0; }   // 0x1CD9DE
    case 199: { CgsSoundParams sp; return (int)sp.m_sound; }   // 0x1CD180 out of line (game callers: audio TUs, esc39)
    case 54: InitPoolVoice(&g_poolv, (const SVoiceInitCfg *)out); return 0;   // 0x1CD476 (voice=EAX, cfg=EDI)
    case 61: g_voice.SetParams((const CSoundParams *)out); return 0;   // 0x1CC3E0 (this=EAX, params=EDI)
    case 18: return CallSoundPath();
    }
    return 0;
}


// p154_aud: LoadChannelLayer's callees (0x1CA820 itself is in the source under test).
const unsigned char kRwGuid36EA4C[16] = {0x46, 0x37, 0xdc, 0x61, 0x48, 0x5c, 0x00, 0x4d};
extern int g_audio3F7B90;
extern "C" int RwaClassFindByUUID(int a, const void *guid, int b) { g_esc = (void *)guid; g_sink = a + b; g_fp(); return g_sink; }
extern "C" void RwaClassInitParams(int a, unsigned int *out) { g_esc = out; g_sink = a; g_fp(); *out = g_sink; }
extern "C" int RwaVoiceCreate(int p, void *block, int a, int b, int c) { g_esc = block; g_sink = p + a + b + c; g_fp(); return g_sink; }
PIN_FUNC(RwaClassFindByUUID); PIN_FUNC(RwaClassInitParams); PIN_FUNC(RwaVoiceCreate);
void *volatile harness_escape_cl[] = {&g_audio3F7B90};

// p137_aud: InitEngine (0x1CA350) callees and globals.
extern int g_soundEngineMonitorId3;  extern int g_soundEngineMonitorId2;  extern int g_soundEngineMonitorId1;
// AudioCreateListenerObj / AudioAttachEffects: harness/cg1/audio/audioengine.listener.nogl.cpp (outside LTCG).
extern "C" void RwaSoundManagerSetVoices(void *effects, void *handles, int count) { g_esc = effects; g_esc = handles; g_cs1 = count; g_fp(); }
PIN_FUNC(RwaSoundManagerSetVoices);
// m15: CSoundBankList::Init 0x1C9B30 is the real body (src); its callees.
extern int g_soundBankMonitorId;   // RwaWaveDictReadCreate is in audioengine.rwaudio.nogl.cpp (outside LTCG)
void WINAPI GetSystemTime(SYSTEMTIME *t) { g_esc = t; t->wDay = (WORD)g_sink; t->wHour = (WORD)g_sink; t->wMinute = (WORD)g_sink; t->wSecond = (WORD)g_sink; g_fp(); }
PIN_FUNC(GetSystemTime);
// 0x1CE050: size=EAX, count=ECX, this/device/buffers on the stack (ret 0xC).
void CAudioStreamPool::Init(int totalSize, int count, CFileDevice *device, BYTE *buffers)
{
    CONV_STACK_THIS(); CONV_STACK(device); CONV_STACK(buffers);
    g_sink = totalSize / count; g_cs1 <<= count; g_esc = device; g_esc = buffers; g_fp();   // esc201: count=ECX by the shift (was on the stack)
}
// 0x1DBB70 RwV3dLength (non-LTCG, cdecl, result in ST0).
RwReal RwV3dLength(const RwV3d *in) { g_esc = (void *)in; g_fp(); return (RwReal)g_sink; }
PIN_FUNC(RwV3dLength);


// p164_aud: 0x1CCED0's out-of-LTCG callees (cdecl).
extern "C" void RwSoundSetParam(void *h, int p, int f, float v) { g_esc = h; g_cs1 = p + f + (int)v; g_fp(); }
extern "C" int RwSoundGetParam(void *h, int p, int f, int a) { g_esc = h; g_cs1 = p + f + a; g_fp(); return g_cs1; }
PIN_FUNC(RwSoundSetParam); PIN_FUNC(RwSoundGetParam);
extern "C" void RwSoundSetVec(void *h, int p, int f, const float *v) { g_esc = h; g_esc = (void *)v; g_cs1 = p + f; g_fp(); }
PIN_FUNC(RwSoundSetVec);
