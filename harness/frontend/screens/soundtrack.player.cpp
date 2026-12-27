// Stand-ins for the music player / soundtrack callees of 0x84A80 and 0x84B10 (screen CB3MyBurnoutSettingsEATraxPage).
// CMusicPlayer::PrepareSong and the g_musicPreset storage come from soundtrack.music.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/musicplayerdata.h"

static void (*volatile g_plFp)();
volatile int g_plSink;
volatile int g_plA, g_plB;

// 0x153310: this=EBX.
void CMusicPlayer::Stop()
{
    CMusicPlayer *player = this;
    int a = g_plA, b = g_plB;
    g_plFp();
    g_plSink = ((int *)player)[0] + a + b;
    g_plFp();
    g_plSink = ((int *)player)[1] + a + b;
    g_plFp();
    g_plSink = ((int *)player)[2] + a + b;
}

// 0x1537C0: this=EDI, song=EAX.
void CMusicPlayerImpl::OpenSong(int song)
{
    int t = g_plA;
    g_plSink = song;
    g_plFp();
    g_plSink = m_songOrderPos + t;
    g_plFp();
    g_plSink = m_songOrderCount + t;
    g_plFp();
    g_plSink = m_songOrderPos + t;
}

// 0x1538F0: this=EAX, index=ECX, out=ESI, name and chars on the stack (ret 8).
void CSoundtrackInfo::GetSong(int index, CMusicEntry *out, WCHAR *name, UINT nameChars)
{
    CONV_STACK(name);
    CONV_STACK(nameChars);
    g_plSink = m_id << index;
    g_plFp();
    out->songId = 0;
    g_plFp();
    out->length = 1;
    g_plSink = (int)name + nameChars;
}

static void __fastcall PlSink(int a, const void *p) { g_plSink = a + (int)p; }
void (__fastcall *volatile g_plPin)(int, const void *) = PlSink;
// 0x1535C0: this=EAX, preset=EDX, song and mode on the stack (ret 8).
bool CMusicPlayerImpl::SetSoundtrack(const CMusicPreset *preset, int song, int mode)
{
    CONV_STACK(song);
    CONV_STACK(mode);
    g_plSink = (int)this;
    PlSink(0, preset);
    g_plFp();
    return song != mode;
}

// 0x155CB0: out=EAX, index on the stack (ret 4), this unused.
void CMusicPlayer::LoadSoundtrack(int index, CMusicPreset *out)
{
    CONV_STACK(index);
    ((CSoundtrackInfo *)out)->m_id = index;
    g_plFp();
}

// 0x155BB0: this=EAX.
void CMusicStream::Resume() { g_plSink = m_state; g_plFp(); }

// 0x1539B0: this=EAX, song=ESI (callee-saved: used twice after an opaque call, load/store only).
void CMusicPlayerImpl::SetNextSong(int song)
{
    g_plSink = m_songOrderPos;
    g_plFp();
    g_plSink = song;
    g_plFp();
    g_plA = song;
}

// 0x1D032C (xapilib, stdcall, outside LTCG).
static const void *volatile g_plEsc;
extern "C" int __stdcall XGetSoundtrackSongInfo(unsigned long a, unsigned b, unsigned long *c, unsigned long *d,
                                                 unsigned short *e, unsigned f)
{
    g_plEsc = c;
    g_plEsc = d;
    g_plEsc = e;
    g_plSink = a + b + f;
    *c = 0;
    *d = 0;
    g_plFp();
    return 1;
}
PIN_FUNC(XGetSoundtrackSongInfo);
