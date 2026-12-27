// Stand-in for the audio engine update 0x1CA530 (this=EAX, 4 stack args, ret 0x10) and its
// callees, shaped after the originals so LTCG picks the same registers:
// - 0x1CB7E0 voice update: this in EAX;
// - 0x1CE0B0 stream update: this in EBX (count reloaded from [ebx+0x4D8], ESI walks the
//   0x26C-byte streams, EDI counts), calling 0x1CEB10 (EAX) / 0x1CEFC0 / 0x1CEF10;
// - 0x1CD620 player update: this in EDI, b in XMM0, three stack args (ret 0xC).
// Leaf stand-ins call through a function pointer so they clobber EAX/ECX/EDX like the real ones.
#include "audio/soundmgr.h"

typedef void (*Hook)();
volatile int g_rwSink;
static void Nop() { g_rwSink++; }
Hook volatile g_hook = Nop;

struct CListener { virtual void Update() = 0; };

struct CEngineVoice
{
    char pad[0x194];
    bool active;                        // +0x194
    void Update();                      // 0x1CB7E0
};

struct CVoiceNode { CVoiceNode *next; int pad; CEngineVoice voice; };

struct CStream
{
    char pad[0x10];
    int  handle;                        // +0x10
    char pad2[0x24 - 0x14];
    int  state;                         // +0x24
    char pad3[0x26C - 0x28];
    void Flush();                       // 0x1CEB10 (this=EAX)
};
void StreamPump();                      // 0x1CEFC0
void StreamSubmit();                    // 0x1CEF10

struct CStreamSet
{
    CStream streams[2];
    int     count;                      // +0x4D8
    void    Update();                   // 0x1CE0B0
};

struct CChannel                         // 0x34 bytes at player+0x2304
{
    char          pad[0x20];
    int           handle;               // +0x20
    char          pad2[0x2E - 0x24];
    unsigned char state;                // +0x2E
    char          pad3[0x34 - 0x2F];
    void Update();                      // 0x1CAD10 (this=EAX)
};

struct CPlayer
{
    char     pad[0x2304];
    CChannel channels[16];              // +0x2304
    char     list[16];                  // +0x2644..
    char     pad2[0x2884 - 0x2654];
    int      active;                    // +0x2884
    int      count;                     // +0x2888
    void Update(float b, float a, float t, float d);    // 0x1CD620
};

struct CEngineView
{
    char        pad0[8];
    CStreamSet  streams;                // +0x8
    char        pad1[0x520 - 0x8 - sizeof(CStreamSet)];
    CListener  *listeners[2];           // +0x520
    unsigned    numListeners;           // +0x528
    char        pad2[0x534 - 0x52C];
    CPlayer     player;                 // +0x534
    char        pad3[0x2DDC - 0x534 - sizeof(CPlayer)];
    CVoiceNode *voices;                 // +0x2DDC
};

float g_mix[4];
unsigned char g_freeList[16];
int g_freeCount;

void CEngineVoice::Update()
{
    if (!active)
        return;
    active = false;         // esc83: this used only before the call -> EAX, as 0x1CB7E0
    g_hook();
}

void CStream::Flush() { g_hook(); handle = 0; }
void StreamPump() { g_hook(); }
void StreamSubmit() { g_hook(); }

void CStreamSet::Update()
{
    for (int i = 0; i < count; i++) {
        CStream *s = &streams[i];
        if (s->state >= 10 && s->state <= 11) {
            if (s->handle)
                s->Flush();
            StreamPump();
            StreamSubmit();
        }
    }
}

void CChannel::Update() { g_hook(); handle = 0; }

void CPlayer::Update(float b, float a, float t, float d)
{
    g_mix[0] = b;
    g_mix[1] = a;
    count = 0;
    CChannel *c = channels;
    for (unsigned char i = 0; i < 16; i++, c++) {
        c->Update();
        if (c->state == 3) {
            g_hook();
            c->state = 0;
            g_freeList[g_freeCount++] = i;  // esc83: off `this`, so the channel walker takes ESI and this EDI (0x1CD620)
        }
    }
    active = 0;
    g_mix[2] = t;
    g_mix[3] = d;
    g_hook();
}

void CSoundMgr::UpdateEngine(float sfxVolume, float b, float time, float d)
{
    CEngineView *e = (CEngineView *)this;
    // esc83: walk the listeners through a pointer to the set, as the matched original does
    // (src/cg1/audio/audioengine.cpp): the original indexes [edi+esi*4+0x520] with this in EDI.
    struct CListenerSetView { CListener *items[2]; unsigned count; };
    CListenerSetView *ls = (CListenerSetView *)((char *)this + 0x520);
    for (unsigned i = 0; i < ls->count; i++)
        ls->items[i]->Update();
    for (CVoiceNode *n = e->voices; n; n = n->next)
        n->voice.Update();
    e->streams.Update();
    e->player.Update(b, sfxVolume, time, d);
}
