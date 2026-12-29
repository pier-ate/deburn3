// The audio engine's inner types (src/cg1/audio/audioengine.cpp) and the functions of RenderWare Audio it calls. The types the
// game uses are in audio/soundparams.h, audio/soundmgr.h and audio/musicplayerdata.h.
#ifndef CG1_AUDIOENGINE_H
#define CG1_AUDIOENGINE_H

#include "audio/soundparams.h"

// RenderWare Audio (cdecl); so are all functions declared extern "C" below.
extern "C" void RwVoicePlay(void *handle, int flags);      // 0x0020BCE0 RwaVoicePlay: flags 1 = play, 0 = stop
extern "C" void RwVoiceSetWave(void *handle, int flags);    // 0x0020BEB0 RwaVoiceSetWave: flags = the sound, 0 = none
extern "C" int  RwVoiceIsPlaying(void *handle);                 // 0x0020BD20 RwaVoiceIsPlaying
extern "C" float RwSoundGetGain(void *handle);                   // 0x0020BCD0 (handle+0x54)
extern "C" void RwSoundSetPosition(void *handle, int pos);       // 0x0020BD30
extern "C" int  RwSoundGetPosition(void *handle);                // 0x0020BDB0 (handle+0xA8)
extern "C" void AudioSetListenerMode(int mode);                  // 0x001F7800

// A voice for a streamed file in the engine's list of them (CSoundMgr::m_voicePool): the CStreamVoice begins at +8.
struct CVoiceNode
{
    CVoiceNode *m_next;                 // +0x000
    char        m_pad04[0x178 - 4];
    int         m_state;                 // +0x178 the CStreamVoice's state (EStreamVoiceState)
};

// CSoundMgr::m_voicePool, as the engine walks through the voices in use.
struct CVoiceList
{
    char        m_pad00[0x18];
    CVoiceNode *m_head;                 // +0x18
    int CountOpening();                   // 0x001CC110 (this=ECX): how many are being opened (STREAMVOICE_OPENING)
};

// A CStreamVoice (audio/trackaudio.h) as the function sees it that sets the volume of its two channels.
struct CChannelLevels
{
    char  m_pad00[0x15C];
    float m_level[2];                   // +0x15C
    // 0x001CB9E0 (this=ECX, channel=EAX, level on the stack, ret 4); channel -1 = both.
    void SetLevel(int channel, float level);
};

// One slot of a CSlotTable: where it is, and whether a sound uses it.
struct CSlotEntry
{
    int  m_offset;
    bool m_used;
    char m_pad[3];
};

// A block of audio memory cut into slots of one size (Layout), with a mark for each slot in use. It is the end of the pool of
// voices (CVoicePool), whose sounds get their memory here.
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

// A digit or letter to its value, 0-9 and A-Z = 0 to 35 (0x1CC230: c=AL, out=ECX).
bool Base36DigitValue(char c, unsigned char *out);

// A piece of audio memory that holds one sound bank.
struct CBankSlot
{
    int           m_address;            // +0x00 (Unmark finds a slot by it)
    int           m_size;               // +0x04 (Mark finds a slot by it)
    bool          m_used;             // taken, from before its bank is read
    char          m_pad[3];
};

struct SBankFree;
struct SBankNode;

// The inside of CSoundMgr::m_banks: the same object as audio/soundparams.h's CSoundBankList.
struct CBankSlots
{
    void      *m_loader;                // +0x00 RenderWare Audio's object that loads the banks
    char       m_pad04[4];
    int        m_base;                  // +0x08 where the slots begin in audio memory
    CBankSlot *m_slots;                 // +0x0C
    int        m_poolSize;              // +0x10 bytes
    int        m_count;                 // +0x14
    void      *m_poolMemory;            // +0x18
    char       m_pool[0x30 - 0x1C];     // +0x1C CPool of SBankNode
    SBankFree *m_free;                  // +0x30 &m_pool
    SBankNode *m_used;                  // +0x34 the loaded banks
    void      *m_effects;               // +0x38
    void Unmark(int address);           // 0x001C9ED0 (this=ECX, address=EDI)
    int  Mark(int size);                // 0x001C9E90 (this=ESI, size=EDI)
    bool Layout(int base);              // 0x001C9C30 (this=ECX, base on the stack, ret 4)
};
typedef char CheckSize_CBankSlots[sizeof(CBankSlots) == 0x3C ? 1 : -1];



// ---- the slots of CSoundPlayer ----
struct CStreamVoice;                                            // audio/trackaudio.h
extern "C" void RwAudioFree(void *handle, int a, int b);         // 0x001F5F30

// One voice slot (0x40 bytes) and stream slot (0x34 bytes) of the slot pool at CSoundMgr+0x534.
struct CPoolVoice
{
    char          m_pad00[0x37];
    unsigned char m_flags;              // +0x37 bit 0: in use
    char          m_pad38[0x40 - 0x38];
};
// The stream slot is a CPlayerChannel (below).
struct CPoolStream { char m_pad[0x34]; };

void PoolVoiceSetPaused(CPoolVoice *voice, bool paused);         // 0x001CCE50 (voice=EAX, paused=CL)
void PoolStreamSetPaused(CPoolStream *stream, bool paused);      // 0x001CB250 (stream=EAX, paused=CL)
void PoolVoiceUpdate(CPoolVoice *voice);                         // 0x001CCED0 (voice=ESI)
void PoolStreamUpdate(CPoolStream *stream);                      // 0x001CB2D0 (stream=ESI)

// The memory of a CSoundPlayer (audio/soundparams.h) with its slots: 140 voices and 16 streams.
struct CVoiceSlotPool
{
    char        m_pad00[4];
    CPoolVoice  m_voices[0x8C];         // +0x004
    CPoolStream m_streams[16];          // +0x2304
    char        m_groupSlots[0x2784 - 0x2644];      // +0x2644 a SStreamGroupSlot (audio/listener.h) for each of 16 groups
    unsigned char m_free[0x8C];         // +0x2784 stack of free voice indices
    int         m_hardwareVoices[24];    // +0x2810 RenderWare Audio's voices for the sounds of m_voices
    unsigned char m_freeStreams[16];    // +0x2870 stack of free channel indices
    CListenerSet *m_listeners;          // +0x2880
    unsigned    m_freeCount;            // +0x2884
    unsigned    m_freeStreamCount;      // +0x2888
    void       *m_effects;              // +0x288C
    CPoolVoice *Alloc();               // 0x001CD880 (this=EAX)
    CPoolStream *AllocStream();         // 0x001CD800 (this=EBX): first stream slot that is idle and free
    void        SetPaused(bool paused); // 0x001CDB70 (this on the stack, paused=EBX, ret 4)
};

typedef char CheckSize_CVoiceSlotPool[sizeof(CVoiceSlotPool) == 0x2890 ? 1 : -1];

// A sound (audio/soundparams.h's CSound) with the function that works out its length in samples.
struct CSoundFormatHolder
{
    char          m_pad00[8];
    CSoundData   *m_src;                // +0x08
    int           NumSamples();         // 0x001CE000 (this=EAX)
};

// The three have nothing to do with languages: where the name of a file has the digit of its variant and the number of variants
// (6 and 7), and how many settings a new voice must get before it can be heard in the fades around a pause (10).
extern unsigned char g_variantDigitAt;                                // 0x003F7BD4
extern unsigned char g_variantCountAt;                                // 0x003F7BD5
extern unsigned char g_minSettingsHeard;                                // 0x003F7BD6
// 0x1CC260 (name=ESI, the rest on the stack): "<dir><name><ext>" into out, with the digit of the variant (ESoundVariant).
void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int variant);
enum ESoundVariant                      // which variant of a recording MakeSoundPath takes
{
    SOUNDVARIANT_AS_NAMED = 0,
    SOUNDVARIANT_NEXT     = 1,          // the one after the named one
    SOUNDVARIANT_RANDOM   = 2
};
void CopyVariantName(char *buf, unsigned char digitAt, unsigned char countAt, const char *name, int mode);  // 0x001CC130 (mode=EAX, name=ESI)
struct SPoolElem;                                                // a voice of CVoicePool: audioengine.cpp's view of a CStreamVoice
void PoolElemInit(int effects, int numPieces, SPoolElem *elem);  // 0x001CB480 (effects=EAX, numPieces=ECX, elem=ESI)
// Starts the open stream, or lets a paused one go on; `flag` makes it repeat.
void PlayStream(CStreamVoice *voice, int unused, bool flag);              // 0x001CBA10 (voice=EAX, flag=DL)

// ---- sound banks ----
// One sound of a bank.
struct CBankEntry                      // 0x10 bytes
{
    CgsID id;                           // +0x00 CgsIDFromString of the sound's name
    void *sound;                        // +0x08 entry of the bank's list
    int   m_pad0C;
};
// Loaded sound bank (the object at node+8 of the bank list; 0x1C9840, 0x1C98A0): up to 56 sounds, sorted by the id of their names so that
// one can be found quickly.
enum EBankState                         // CSoundBank::m_state
{
    BANKSTATE_EMPTY   = 1,
    BANKSTATE_WAITING = 2,              // for the file
    BANKSTATE_READING = 0x10,
    BANKSTATE_LOADED  = 0x100
};
struct CSoundBank
{
    CBankEntry entries[56];             // +0x000
    char       pad380[0x398 - 0x380];
    void      *m_list;                  // +0x398 RenderWare-side sound list
    void      *m_slotAddress;                   // +0x39C
    char       pad3a0[4];
    int        m_state;                 // +0x3A4 EBankState
    char       m_refs;
    signed char m_count;                // +0x3A9 entries in use
    void BuildEntries();                 // 0x001C9840 (this on the stack, ret 4): fills the entries from m_list
    void SortEntries();                 // 0x001C9900 (this on the stack, ret 4)
    void Unload();                 // 0x001C98A0 (this=ESI): clears the entries and frees m_list
};

// RenderWare Audio's sound lists and streams.
extern "C" unsigned RwListCount(void *list);                     // 0x001F65A0
extern "C" void    *RwListGet(void *list, unsigned index);       // 0x001F6590 (entry; name text at +4)
extern "C" void     RwListDestroy(void *list);                   // 0x001F68D0
extern "C" void     RwListFree(void *list);                      // 0x001F6720
extern "C" void     RwMixLevelsDestroy(int handle);                 // 0x001F5A30 RwaMixLevelsDestroy: mix levels and their description
extern "C" int      RwStreamGetState(int handle);                // 0x001F9400
// Its answers: RwaNodeState of renderware/audio/rwanode.h, 2 and 9 in the meanings of rwastream.h.
enum ERwStreamState
{
    RWSTREAMSTATE_OPENING = 2,
    RWSTREAMSTATE_STOPPED = 3,
    RWSTREAMSTATE_PAUSED  = 5,          // the buffers are full: it can start at once
    RWSTREAMSTATE_PLAYING = 6,
    RWSTREAMSTATE_NO_FILE = 9
};
// The attributes of a sound that RwSoundSetParam and RwSoundGetParam take: RwaVoice3DSlot of renderware/audio/rwasound.h.
enum ERwSoundParam
{
    RWSOUND_MIN_DISTANCE = 4,
    RWSOUND_MAX_DISTANCE = 5,
    RWSOUND_FREQUENCY    = 6,
    RWSOUND_VOLUME       = 7,
    RWSOUND_POSITION     = 9,           // in samples
    RWSOUND_LOOPED       = 10
};
// Where a playing stream has got to: RwaBufferPosition of renderware/audio/rwanode.h. `segment` is the segment and `seconds` the place
// in it, no level. The caller sets mode (3 = the segment by number) and flag (1 = the place in seconds, 2 = in samples).
struct SRwStreamInfo { int segment; int mode; float seconds; int flag; };
extern "C" void     RwStreamGetInfo(int handle, SRwStreamInfo *info);   // 0x001F9220

// Online-library allocator hook table (0x7593D4; slot 1 = g_onlineFree) and its default copy.
struct SOnlineMemHooks { void *fn[4]; };
extern "C" SOnlineMemHooks *GetOnlineMemHooks();                 // 0x001E0E00
extern SOnlineMemHooks g_defaultMemHooks;                        // 0x004A1BC0

// ---- listeners, voices and channels ----
extern "C" void RwaVoiceSetMixLevels(void *obj, int arg);                    // 0x0020C2D0
extern "C" void RwaStreamOpen(int handle, int arg);                   // 0x001F9350


#include "audio/soundparams.h"
// The listener, a player's ears in the world, as CListenerSet::Find (0x001CA270) returns it; used by CSoundPlayer::Play (0x1CD8D0).
struct CListenerRef
{
    char  pad00[4];
    float m_lastTime;                                               // +0x04 of the last Update
    CListenerData *m_data;                                          // +0x08
    void SetAt(const CVec3f *at);                                   // 0x001CA080 (this=ECX, at=EAX)
    void SetUpVector(const CVec3f *up);                             // 0x001CA130 (this=ECX, up=EAX)
    void Update(const CVec3f *pos, float time);                     // 0x001C9F10 (this=ESI, pos=EAX, time on the stack, ret 4): position and velocity from the new position
};
void __stdcall StartVoice(CVoice *voice, const CSoundParams *params);   // 0x001CC910 (ret 8)

// CSoundPlayer::Play (0x1CD8D0) as a free function; always expanded.
__forceinline CVoice *PlayVoice(const CSoundParams *params, CSoundPlayer *player)
{
    return player->Play(params);
}

// A channel of the player, for the sounds of PlayLooped (16 at +0x2304, 0x34 bytes each).
struct CPlayerChannel
{
    int           sound;                // +0x00 the CSound it plays
    int           serial;               // +0x04 start order
    int           position;             // +0x08 where the sound goes on after a pause
    float         gain;                 // +0x0C 1.0
    float         pitch;                // +0x10 in Hz, 22000.0
    void         *handleA;              // +0x14
    int           levelsA;              // +0x18 how loud handleA is in each loudspeaker (RwaMixLevels)
    int           mixDescA;             // +0x1C the description of these levels (RwaMixDesc)
    void         *handleB;              // +0x20 a second voice with the same recording, only when Init gets mode 2
    int           levelsB;              // +0x24
    int           mixDescB;              // +0x28
    char          extraA;               // +0x2C index of its extra output in levelsA (CSoundParams::m_channelPan). No loudspeaker: the
                                        //       input of a filter, 0xE and 0xF of RenderWare's outputs (g_soundFilterOutputs)
    char          extraB;               // +0x2D
    unsigned char state;                // +0x2E EVoiceState
    char          fadeStep;             // +0x2F 0 .. 5
    char          group;                // +0x30 index into g_streamGroupLevels
    unsigned char flags;                // +0x31 VOICEF_*
    char          pad32;
    unsigned char ignoreVolume;         // +0x33 the effects volume does not apply

    void Init(int p, const unsigned char *obj, int mode);   // 0x001CA790 (this=EAX, obj=EDI, ret 8)
    void Update();                                          // 0x001CAD10 (this=EAX): per-frame levels
};

// 0x001CAE30 (stdcall, ret 8): starts the sound of `params` on a channel. `unused` is ignored, but must stay: it
// explains the counter that 0x149B30 keeps on its stack and never reads.
void __stdcall StartChannel(CPlayerChannel *channel, const CSoundParams *params, int unused);

// 0x001CA820 (obj=EAX, five stack arguments, cdecl): makes one of a channel's voices. `obj` is a pair of g_soundFilterOutputs, the extra
// output and the filter's voice that this one plays into.
void CreateChannelVoice(void **handle, int *levels, const unsigned char *obj, int *stream, char *extraLevel, int effects);
// What it calls in RenderWare Audio.
extern "C" int  RwaClassFindByUUID(int a, const void *guid, int b);              // 0x001F8B10
extern "C" void RwaClassInitParams(int a, unsigned int *out);                    // 0x001F8580 (writes the first dword of the block)
extern "C" int  RwaVoiceCreate(int p, void *block, int a, int b, int c);     // 0x0020B450 (returns the handle)
extern const unsigned char kRwGuid36EA4C[16];                          // 0x0036EA4C
// The mix bins of a RenderWare voice, as CreateChannelVoice 0x1CA820 hands them over: front, centre, low frequency and back at volume 0,
// the bins 0x11 and 0x12 (DSMIXBIN_FXSEND_6 and 7, the inputs of the two filters of the engine sound, CEngineDsp::Init) at full volume.
struct SVoiceMixBins
{
    int count;
    struct { int bin; float volume; } bins[8];
};
extern SVoiceMixBins g_voiceMixBins;                                   // 0x003F7B90

// ---- RenderWare Audio's streams ----
// Query blocks of the stream calls 0x1F94A0 (a segment: `value` = its number, `mode` and `flag` as in SRwStreamInfo; it answers with
// the length in pad08 and the count of voices) and 0x1F9670 (one voice).
struct SRwStreamQuery { int value; int mode; int pad08; int flag; int count; };
// Asks a stream for one of its voices (stereo has one for each side).
struct SRwVoiceQuery  { int voice; int index; int zero; };
extern "C" void RwStreamQuery(int handle, SRwStreamQuery *q);        // 0x001F94A0
extern "C" void RwStreamGetVoice(int handle, SRwVoiceQuery *q);      // 0x001F9670
extern "C" void RwMixLevelsSet(void *voice, int channel, float level);   // 0x001F5A10

// The volume of one voice of a stream.
struct SRwVoiceLevel { int index; float level; };
// Moves a stream to the place that the query describes; `flush`: what has been read before is thrown away.
struct SRwStreamRequest { SRwStreamQuery *query; int flush; };
extern "C" void RwStreamSetVoiceLevel(int handle, SRwVoiceLevel *q);   // 0x001F9410
extern "C" void RwStreamSetPitch(int handle, float pitch);            // 0x001F9460 RwaStreamSetPitch
extern "C" void RwStreamSetPosition(int handle, SRwStreamRequest *r);      // 0x001F9170 RwaStreamSetPosition
extern "C" int  RwaVoiceGetWave(int voice);                                   // 0x0020C280
extern "C" int  RwaWaveGetSamplesFromBytes(int dst, int size);                           // 0x001FA7D0
// The pitch and the volume of one group of recordings (music, speech, engines ...), which the game turns up and down as a whole.
struct SStreamGroupLevel { float frequencyScale; float volume; };
extern SStreamGroupLevel g_streamGroupLevels[];                        // 0x004A1BE8 (volume overlaps g_streamGroupVolumes[].m_volume)
extern float g_streamBasePitch;                                       // 0x004A1EEC the pitch of slow motion, for all without VOICEF_NO_SLOWDOWN


// ---- more of RenderWare Audio ----
extern "C" void RwSoundSetFrequency(int handle, float hz);       // 0x0020BC80
extern "C" void RwDspSetValueF(int handle, float value);         // 0x0020BCB0 (same function as RwDspSetValue, float argument)
extern "C" int  RwaSoundCreate(int a, int b, int c, int d, int e);     // 0x001FAFA0
extern "C" int  RwaStreamCreate(int a, int b, int c, int d, int e);     // 0x001F9050
extern "C" int  RwaMixDescCreate(int a, int b);                          // 0x001F6370
extern "C" int  RwaMixDescAddEntry(int obj, int a, int b);                 // 0x001F63B0 (result stored as a byte)
extern "C" int  RwaMixLevelsCreate(int obj);                               // 0x001F5AA0
extern "C" void RwaSoundSetMixLevels(int a, int b);                          // 0x001FB1A0
// Init block read by 0x1CC2C0 (a stack copy built by the caller at 0x1CD200).
struct SVoiceInitCfg
{
    int  m_effects;
    int  m_bin10, m_bin14, m_bin18, m_bin1c, m_bin20, m_bin24;   // +0x04 .. +0x18
    bool m_surround;                                 // +0x1C
};
void InitPoolVoice(CPoolVoice *voice, const SVoiceInitCfg *cfg);   // 0x001CC2C0 (voice=EAX, cfg=EDI)


// ---- starting the engine (InitEngine 0x1CA350) ----
// RenderWare Audio's listener object, the same as audio/listener.h's CSoundListener.
struct SListenerObj
{
    char     m_pad00[0x64];
    float    m_rolloffFactor;                    // +0x64 how fast sounds get quieter with the distance
    char     m_pad68[0x70 - 0x68];
    unsigned m_flags;                   // +0x70 what changed
};
extern "C" SListenerObj *AudioCreateListenerObj(int a, int b, int c);   // 0x001F7A90
extern "C" void AudioAttachEffects(void *effects, SListenerObj *l);      // 0x0020A1F0
// Init block handed to CSoundPlayer::Init (0x1CD200): config +0x20 {effects, listener set}.
struct SPlayerInit
{
    void *m_effects;                    // +0x00
    void *m_listeners;                  // +0x04
    const unsigned char *m_obj;         // +0x08 g_soundFilterOutputs, handed on to CPlayerChannel::Init: where the channels' voices go
    int   m_mode;                       // +0x0C 2 = each channel has two voices
    int   m_mix10, m_mix14, m_mix18, m_mix1c, m_mix20, m_mix24;   // +0x10 .. +0x24 mix-bin selectors
    bool  m_surround;                   // +0x28
};
extern "C" void RwaSoundManagerSetVoices(void *effects, void *handles, int count);   // 0x001FBE70


#endif
