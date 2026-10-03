// Stand-ins for src/audio/audio_020.cpp's callees outside the TU (music player at 0x4115E8).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/musicplayerdata.h"
#include "camera/tracktables.h"
#include "audio/soundmgr.h"
#include "game/raceobj.h"

static void (*volatile g_mpFp)();
volatile int g_mpSink;
const void *volatile g_mpEscape;

CAudioStreamPool g_audioStreamPool;
CRandom g_rand4A1BE0;
const char *g_bankDir, *g_bankExt, *g_bankRegion[3], *g_bankLanguage[9];
int g_language;
void *volatile harness_escape_mp[] = {&g_audioStreamPool, &g_rand4A1BE0, &g_bankDir, &g_bankExt,
    &g_bankRegion, &g_bankLanguage, &g_language};

// 0x1CB210: this=ECX, returns AL (a jump-table leaf).
bool CSoundHandle::IsActive() { bool r = ((char *)this)[0x2e] != 0; g_mpFp(); return r; }
typedef bool (CSoundHandle::*PFN_IsActive)();
PIN_METHOD(CSoundHandle, IsActive, PFN_IsActive);
// 0x1CB1C0: this=ESI.
void CSoundHandle::Stop() { g_mpSink = ((int *)this)[5]; g_mpFp(); g_mpSink = ((int *)this)[8]; }

// 0x1CE920: this=EAX.
bool CAudioStream::Close() { bool r = m_inUse; g_mpFp(); return r; }
// 0x1CEA80: this=ESI.
void CAudioStream::Stop() { g_mpFp(); g_mpSink = m_state; g_mpFp(); g_mpSink = m_flags; }
// 0x1CE180: this=ESI, stream=EDI (copy of the real body).
void CAudioStreamPool::Free(CAudioStream *stream)
{
    for (int i = 0; i < m_count; i++) {
        if (&m_streams[i] == stream) {
            m_streams[i].m_inUse = false;
            return;
        }
    }
}

// 0x155BB0: this=EAX. 0x153230: this=EAX.
void CMusicStream::Resume() { g_mpSink = m_state; g_mpFp(); }
void CMusicPlayer::Func_153230() { g_mpSink = m_state; g_mpFp(); }

// 0x158640 (cdecl) and 0x1586A0 (index=EAX), camera_001.cpp.
int FindTrackIndex(CgsID id) { g_mpSink = (int)id; g_mpFp(); return (int)(id >> 32); }
int GetTrackRegion(int index) { g_mpSink = index; g_mpFp(); return g_mpSink; }
PIN_FUNC(FindTrackIndex);

// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_mpEscape = buf;
    g_mpEscape = fmt;
    g_mpFp();
    buf[0] = 0;
    return g_mpSink;
}
PIN_FUNC(sprintf);

// 0x1C9DE0: this=EBX, bank=EAX.
volatile int g_mpA, g_mpB;
void CSoundBankList::Unload(void *bank)
{
    g_mpSink = (int)bank;
    int a = g_mpA, b = g_mpB;
    g_mpFp();
    g_mpSink = m_pad[0] + a + b;
    g_mpFp();
    g_mpSink = m_pad[1] + a + b;
    g_mpFp();
    g_mpSink = m_pad[2] + a + b;
}

// 0x153310: this=EBX.
void CMusicPlayer::Stop()
{
    CMusicPlayer *player = this;
    int a = g_mpA, b = g_mpB;
    g_mpFp();
    g_mpSink = ((int *)player)[0] + a + b;
    g_mpFp();
    g_mpSink = ((int *)player)[1] + a + b;
    g_mpFp();
    g_mpSink = ((int *)player)[2] + a + b;
}

// 0x155C00: this=ESI.
void CMusicStream::Stop() { g_mpSink = m_state; g_mpFp(); }

// 0x17310: this=EAX, returns AL.
bool CRaceObj::IsShowingReplay() { bool r = state != 0; g_mpFp(); return r; }

// 0x1D032C (xapilib, stdcall, outside LTCG).
BOOL WINAPI XGetSoundtrackSongInfo(DWORD a, UINT b, PDWORD c, PDWORD d, PWSTR e, UINT f)
{
    g_mpEscape = c;
    g_mpEscape = d;
    g_mpEscape = e;
    g_mpSink = a + b + f;
    *c = 0;
    *d = 0;
    g_mpFp();
    return TRUE;
}
PIN_FUNC(XGetSoundtrackSongInfo);
