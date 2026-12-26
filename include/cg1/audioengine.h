// Audio engine core (config/tu_split.csv tu 559, 0x1C9500-0x1CE050): small helpers.
// Names are placeholders. Only additions; the engine's main types live in audio/soundparams.h,
// audio/soundmgr.h and audio/musicplayerdata.h.
#ifndef CG1_AUDIOENGINE_H
#define CG1_AUDIOENGINE_H

#include "audio/soundparams.h"

// RenderWare audio, outside LTCG (cdecl; placeholder names).
extern "C" void RwSoundStopHandle(void *handle, int flags);      // 0x0020BCE0
extern "C" void RwSoundDetachHandle(void *handle, int flags);    // 0x0020BEB0
extern "C" int  RwSoundHandleBusy(void *handle);                 // 0x0020BD20
extern "C" float RwSoundGetGain(void *handle);                   // 0x0020BCD0 (leaf: fld [handle+0x54]; p158_cg1, placeholder name)
extern "C" void RwSoundSetPosition(void *handle, int pos);       // 0x0020BD30 (p158_cg1, placeholder name)
extern "C" int  RwSoundGetPosition(void *handle);                // 0x0020BDB0 (leaf: [handle+0xA8]; p158_cg1, placeholder name)
extern "C" void AudioSetListenerMode(int mode);                  // 0x001F7800

// Linked list of voices at +0x18 of the voice pool (CSoundMgr+0x2DC4).
struct CVoiceNode
{
    CVoiceNode *m_next;                 // +0x000
    char        m_pad04[0x178 - 4];
    int         m_kind;                 // +0x178
};

struct CVoiceList
{
    char        m_pad00[0x18];
    CVoiceNode *m_head;                 // +0x18
    int CountKind1();                   // 0x001CC110 (this=ECX)
};

// Per-channel level table (0x1CB9E0).
struct CChannelLevels
{
    char  m_pad00[0x15C];
    float m_level[2];                   // +0x15C
    // 0x001CB9E0 (this=ECX, channel=EAX, level on the stack, ret 4); channel -1 = both.
    void SetLevel(int channel, float level);
};

// Slot table (0x1CBF00): `count` 8-byte entries {offset, used}.
struct CSlotEntry
{
    int  m_offset;
    bool m_used;
    char m_pad[3];
};

struct CSlotTable
{
    char        m_pad00[0x1C];
    int         m_count;                // +0x1C
    int         m_stride;               // +0x20
    CSlotEntry *m_entries;              // +0x24
    int         m_base;                 // +0x28
    // 0x001CBF00 (this=ECX, base=EDX, stride=ESI).
    bool Layout(int base, int stride);
};

// Hex digit to value (0x1CC230: c=AL, out=ECX).
bool HexDigitValue(char c, unsigned char *out);

// Bank slots of a sound bank list entry: {id, ?, loaded} x 12 bytes at +0xC, count at +0x14.
struct CBankSlot
{
    int           m_handle;             // +0x00 (Unmark finds a slot by it)
    int           m_id;                 // +0x04 (Mark finds a slot by it)
    bool          m_loaded;
    char          m_pad[3];
};

struct CBankSlots
{
    char       m_pad00[0xC];
    CBankSlot *m_slots;                 // +0x0C
    char       m_pad10[4];
    int        m_count;                 // +0x14
    void Unmark(int id);                // 0x001C9ED0 (this=ECX, id=EDI)
    int  Mark(int id);                  // 0x001C9E90 (this=ESI, id=EDI)
    bool Layout(int base);              // 0x001C9C30 (this=ECX, base on the stack, ret 4); +8 = base offset
};

// Listener set at g_soundMgr+0x520 (0x1CA1E0).
struct CAudioListener
{
    virtual void Slot0();
    virtual void Init(int index);       // slot 1
};

struct CListenerSet
{
    CAudioListener *m_listeners[2];          // +0x00
    unsigned   m_count;                 // +0x08
    // 0x001CA1E0 (this=EBX, count=EDI).
    bool SetCount(unsigned count);
    void Release();                     // 0x001CA220 (this=EBX); +0x10 = a last handle
    struct CListenerRef *Find(const float *pos);   // 0x001CA270 (pos=ECX, this=EDX): the listener nearest to pos
};


// ---- p4_cg1 additions (names are placeholders) ----
struct CStreamVoice;                                             // audio/trackaudio.h
extern "C" void RwAudioFree(void *handle, int a, int b);         // 0x001F5F30 (cdecl, outside LTCG)

// One voice slot (0x40 bytes) and stream slot (0x34 bytes) of the slot pool at CSoundMgr+0x534.
struct CPoolVoice
{
    char          m_pad00[0x37];
    unsigned char m_flags;              // +0x37 bit 0: in use
    char          m_pad38[0x40 - 0x38];
};
struct CPoolStream { char m_pad[0x34]; };

void PoolVoiceSetPaused(CPoolVoice *voice, bool paused);         // 0x001CCE50 (voice=EAX, paused=CL)
void PoolStreamSetPaused(CPoolStream *stream, bool paused);      // 0x001CB250 (stream=EAX, paused=CL)
void PoolVoiceUpdate(CPoolVoice *voice);                         // 0x001CCED0 (voice=ESI), not decompiled
void PoolStreamUpdate(CPoolStream *stream);                      // 0x001CB2D0 (stream=ESI), not decompiled

struct CVoiceSlotPool
{
    char        m_pad00[4];
    CPoolVoice  m_voices[0x8C];         // +0x004
    CPoolStream m_streams[16];          // +0x2304
    char        m_pad2644[0x2784 - 0x2644];
    unsigned char m_free[0x100];        // +0x2784 stack of free voice indices
    unsigned    m_freeCount;            // +0x2884
    CPoolVoice *Alloc();                // 0x001CD880 (this=EAX)
    CPoolStream *AllocStream();         // 0x001CD800 (this=EBX): first stream slot that is idle and free
    void        SetPaused(bool paused); // 0x001CDB70 (this on the stack, paused=EBX, ret 4)
};

// Sound format block (28 bytes) at +0x10 of the object behind +8 (0x1CE000).
struct CSoundFormat
{
    unsigned      m_00, m_04;
    unsigned      m_size;               // +0x08
    unsigned char m_bits;               // +0x0C
    char          m_pad0D[0x1C - 0x0D];
};
struct CSoundFormatHolder
{
    char          m_pad00[8];
    char         *m_src;                // +0x08
    int           FormatTime();         // 0x001CE000 (this=EAX)
};

// 0x1CC260 (name=ESI, the rest on the stack): "<dir><lang-dir><ext>" into out.
extern unsigned char g_audioLangA;                                // 0x003F7BD4
extern unsigned char g_audioLangB;                                // 0x003F7BD5
extern unsigned char g_audioLangC;                                // 0x003F7BD6
void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int p4);
void BuildLangDir(char *buf, unsigned char a, unsigned char b, const char *name, int p4);  // 0x001CC130 (p4=EAX, name=ESI)
struct SPoolElem;                                                // a voice-pool element (opaque)
void PoolElemInit(int effects, int scaled, SPoolElem *elem);     // 0x001CB480 (effects=EAX, scaled=ECX, elem=ESI), not decompiled
void FadeOutStream(CStreamVoice *voice, int unused, bool flag);              // 0x001CBA10 (voice=EAX, flag=DL)

// ---- p6_cg1 additions (names are placeholders) ----
// Loaded sound bank (the object at node+8 of the bank list; 0x1C9840, 0x1C98A0).
struct CBankEntry                       // 0x10 bytes
{
    CgsID id;                           // +0x00 CgsIDFromString of the sound's name
    void *sound;                        // +0x08 entry of the bank's list
    int   m_0c;
};
struct CSoundBank
{
    CBankEntry entries[56];             // +0x000
    char       pad380[0x398 - 0x380];
    void      *m_list;                  // +0x398 RenderWare-side sound list
    void      *m_39c;                   // +0x39C
    char       pad3a0[4];
    int        m_state;                 // +0x3A4 (0x100 = just built, 1 = released)
    char       pad3a8;
    signed char m_count;                // +0x3A9 entries in use
    void Func_1C9840();                 // 0x001C9840 (this on the stack, ret 4): fills the entries from m_list
    void Func_1C9900();                 // 0x001C9900 (this on the stack, ret 4; not decompiled)
    void Func_1C98A0();                 // 0x001C98A0 (this=ESI): clears the entries and frees m_list
};

// RenderWare sound-list calls (cdecl, outside LTCG; placeholder names).
extern "C" unsigned RwListCount(void *list);                     // 0x001F65A0
extern "C" void    *RwListGet(void *list, unsigned index);       // 0x001F6590 (entry; name text at +4)
extern "C" void     RwListDestroy(void *list);                   // 0x001F68D0
extern "C" void     RwListFree(void *list);                      // 0x001F6720
extern "C" void     RwHandleRelease(int handle);                 // 0x001F5A30
extern "C" int      RwStreamGetState(int handle);                // 0x001F9400
struct SRwStreamInfo { int value; int mode; float level; int flag; };
extern "C" void     RwStreamGetInfo(int handle, SRwStreamInfo *info);   // 0x001F9220

// Online-library allocator hook table (0x7593D4; slot 1 = g_onlineFree) and its default copy.
struct SOnlineMemHooks { void *fn[4]; };
extern "C" SOnlineMemHooks *GetOnlineMemHooks();                 // 0x001E0E00
extern SOnlineMemHooks g_defaultMemHooks;                        // 0x004A1BC0

// ---- p21_aud additions (names are placeholders) ----
extern "C" void Rw20C2D0(void *obj, int arg);                    // 0x0020C2D0 (cdecl, outside LTCG)
extern "C" void Rw1F9350(int handle, int arg);                   // 0x001F9350 (cdecl, outside LTCG)


// 0x1CA270 / 0x1CC910 (audioengine, not decompiled): used by CSoundPlayer::Play (0x1CD8D0).
#include "audio/soundparams.h"
struct CListenerData { char pad00[0x30]; CVec3f m_pos; };           // +0x30 listener position
struct CListenerRef
{
    char pad00[8];
    CListenerData *m_data;                                          // +0x08
    void SetUp(const CVec3f *up);                                   // 0x001CA080 (this=ECX, up=EAX)
    void SetFront(const CVec3f *front);                             // 0x001CA130 (this=ECX, front=EAX)
    void Update(const CVec3f *pos, float time);                     // 0x001C9F10 (this=ESI, pos=EAX, time on the stack, ret 4): position and velocity from the new position
};
// 0x001CA270 is CListenerSet::Find (esc659; formerly a __fastcall FindListener(pos, id) free function).
void __stdcall StartVoice(CVoice *voice, const CSoundParams *params);   // ret 8

// 0x1CD8D0 CSoundPlayer::Play (params=EDI, this=ESI). A free-function view of it (esc229: the member is the
// game's single function; this forwarder is always expanded).
__forceinline CVoice *PlayVoice(const CSoundParams *params, CSoundPlayer *player)
{
    return player->Play(params);
}

// A one-shot channel of the player (16 at +0x2304, 0x34 bytes each; placeholder names).
struct CPlayerChannel
{
    int           m00;                  // +0x00
    int           m04;                  // +0x04
    int           m08;                  // +0x08
    float         gain;                 // +0x0C 1.0
    float         pitch;                // +0x10 22000.0
    void         *handleA;              // +0x14
    int           m18;                  // +0x18
    int           m1c;                  // +0x1C
    void         *handleB;              // +0x20 optional second handle
    int           m24;                  // +0x24
    int           m28;                  // +0x28
    char          m2c;                  // +0x2C
    char          m2d;                  // +0x2D
    unsigned char state;                // +0x2E
    char          m2f;                  // +0x2F
    char          m30;                  // +0x30
    unsigned char flags;                // +0x31 bit 0 kept
    char          pad32[2];

    void Init(int p, const unsigned char *obj, int mode);   // 0x001CA790 (this=EAX, obj=EDI, ret 8)
    void Update();                                          // 0x001CAD10 (this=EAX): per-frame levels (p109_aud)
};

// 0x001CAE30 (stdcall, ret 8): starts the sound of `params` on a channel. `unused` is ignored (LTCG drops it: ret 8); the counter
// 0x149B30 keeps on its stack and never reads is explained by such an argument.
void __stdcall StartChannel(CPlayerChannel *channel, const CSoundParams *params, int unused);

// 0x001CA820 (obj=EAX, five stack arguments, cdecl; not decompiled): reads one layer of the
// sound object into the channel's out-fields.
void LoadChannelLayer(void **handle, int *a, const unsigned char *obj, int *b, char *c, int p);
// p154_aud: LoadChannelLayer's callees (cdecl, outside LTCG; placeholder names).
extern "C" int  Rw1F8B10(int a, const void *guid, int b);              // 0x001F8B10
extern "C" void Rw1F8580(int a, unsigned int *out);                    // 0x001F8580 (writes the first dword of the block)
extern "C" int  Rw20B450(int p, void *block, int a, int b, int c);     // 0x0020B450 (returns the handle)
extern const unsigned char kRwGuid36EA4C[16];                          // 0x0036EA4C
// (q27x) The mix bins of a RenderWare voice, as LoadChannelLayer 0x1CA820 hands them over: front, centre, low frequency and back at volume 0,
// the bins 0x11 and 0x12 (DSMIXBIN_FXSEND_6 and 7, the reverb's inputs) at full volume.
struct SVoiceMixBins
{
    int count;
    struct { int bin; float volume; } bins[8];
};
extern SVoiceMixBins g_voiceMixBins;                                   // 0x003F7B90

// ---- p92_aud additions (names are placeholders) ----
// Query blocks of the stream calls 0x1F94A0 (the count of voices) and 0x1F9670 (one voice).
struct SRwStreamQuery { int value; int mode; int pad08; int flag; int count; };
struct SRwVoiceQuery  { int voice; int index; int zero; };
extern "C" void RwStreamQuery(int handle, SRwStreamQuery *q);        // 0x001F94A0 (outside LTCG)
extern "C" void RwStreamGetVoice(int handle, SRwVoiceQuery *q);      // 0x001F9670 (outside LTCG)
extern "C" void RwVoiceSetChannelLevel(void *voice, int channel, float level);   // 0x001F5A10 (outside LTCG)

// ---- p96_aud additions (names are placeholders) ----
struct SRwVoiceLevel { int index; float level; };
struct SRwStreamRequest { SRwStreamQuery *query; int one; };
extern "C" void RwStreamSetVoiceLevel(int handle, SRwVoiceLevel *q);   // 0x001F9410 (outside LTCG)
extern "C" void RwStreamSetVolume(int handle, float volume);           // 0x001F9460 (outside LTCG)
extern "C" void RwStreamRequest(int handle, SRwStreamRequest *r);      // 0x001F9170 (outside LTCG)
extern "C" int  Rw20C280(int voice);                                   // 0x0020C280 (outside LTCG)
extern "C" int  Rw1FA7D0(int dst, int size);                           // 0x001FA7D0 (outside LTCG)
struct SStreamGroupLevel { float master; float volume; };
extern SStreamGroupLevel g_streamGroupLevels[];                        // 0x004A1BE8 (volume overlaps g_streamGroupVolumes[].m_volume)
extern float g_streamBaseVolume;                                       // 0x004A1EEC (stream volume when flag 0x10 of +0x18D is clear)


// ---- p109_aud additions (names are placeholders) ----
extern "C" void RwSoundSetFrequency(int handle, float hz);       // 0x0020BC80 (outside LTCG)
extern "C" void RwDspSetValueF(int handle, float value);         // 0x0020BCB0 (same function as RwDspSetValue, float argument)
extern "C" int  Rw1FAFA0(int a, int b, int c, int d, int e);     // 0x001FAFA0
extern "C" int  Rw1F9050(int a, int b, int c, int d, int e);     // 0x001F9050 (p112_aud)
extern "C" int  Rw1F6370(int a, int b);                          // 0x001F6370
extern "C" int  Rw1F63B0(int obj, int a, int b);                 // 0x001F63B0 (result stored as a byte)
extern "C" int  Rw1F5AA0(int obj);                               // 0x001F5AA0
extern "C" void Rw1FB1A0(int a, int b);                          // 0x001FB1A0
// Init block read by 0x1CC2C0 (a stack copy built by the caller at 0x1CD200).
struct SVoiceInitCfg
{
    int  m_00;
    int  m_04, m_08, m_0c, m_10, m_14, m_18;   // +0x04 .. +0x18
    bool m_1c;                                 // +0x1C
};
void InitPoolVoice(CPoolVoice *voice, const SVoiceInitCfg *cfg);   // 0x001CC2C0 (voice=EAX, cfg=EDI)


// ---- p137_aud additions (InitEngine 0x1CA350; names are placeholders) ----
// Listener object returned by the RW-audio side (+0x64 gain, +0x70 flags).
struct SListenerObj
{
    char     m_pad00[0x64];
    float    m_gain;                    // +0x64
    char     m_pad68[0x70 - 0x68];
    unsigned m_flags;                   // +0x70
};
extern "C" SListenerObj *AudioCreateListenerObj(int a, int b, int c);   // 0x001F7A90 (cdecl, outside LTCG)
extern "C" void AudioAttachEffects(void *effects, SListenerObj *l);      // 0x0020A1F0 (cdecl; keeps EDX)
// Init block handed to CSoundPlayer::Init (0x1CD200): config +0x20 {effects, listener set}.
struct SPlayerInit
{
    void *m_effects;                    // +0x00
    void *m_listeners;                  // +0x04
    const unsigned char *m_obj;         // +0x08 sound object of the one-shot channels (0x1CD200 hands it to CPlayerChannel::Init)
    int   m_mode;                       // +0x0C
    int   m_mix10, m_mix14, m_mix18, m_mix1c, m_mix20, m_mix24;   // +0x10 .. +0x24 mix-bin selectors
    bool  m_surround;                   // +0x28
};
extern "C" void Rw1FBE70(void *effects, void *handles, int count);   // 0x001FBE70 (cdecl, outside LTCG; placeholder name)


#endif
