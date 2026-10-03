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
};

// Listener set at g_soundMgr+0x520 (0x1CA1E0).
struct CListener
{
    virtual void Slot0();
    virtual void Init(int index);       // slot 1
};

struct CListenerSet
{
    CListener *m_listeners[2];          // +0x00
    unsigned   m_count;                 // +0x08
    // 0x001CA1E0 (this=EBX, count=EDI).
    bool SetCount(unsigned count);
};

#endif
