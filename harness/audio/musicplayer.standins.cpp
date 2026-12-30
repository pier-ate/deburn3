// Stand-ins for src/audio/musicplayer.cpp's callees outside the TU (music player at 0x4115E8).
#include "core/consts/randomconsts.h"
#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/musicplayerdata.h"
#include "camera/tracktables.h"
#include "audio/soundmgr.h"
#include "game/b3game.h"
#include "frontend/widgetmgr.h"

static void (*volatile g_mpFp)();
volatile int g_mpSink;
const void *volatile g_mpEscape;
volatile CgsID g_mpTrack;

CRandom g_soundRandom;
extern const char *g_bankDjWww;  extern const char *g_bankDjRace;  extern const char *g_bankDjGen;
extern const char *g_bankRegion[];  extern const char *g_bankLanguage[];  extern const char *g_bankExt;  extern const char *g_bankDir;
int g_language;
void *volatile harness_escape_mp[] = {&g_audioStreamPool, &g_soundRandom};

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

extern const char *g_awdName;  extern const char *g_awdDir;
extern const CgsID kIdentSound;
void *volatile harness_escape_awd[] = { 0 };

// 0x1C9C80: this, name, flags and size on the stack, ret 0x10.
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    g_mpSink = (int)name + flags + size;
    g_mpFp();
    return (void *)m_pad[0];
}
// 0x1C99D0: id=EAX, bank/flags on the stack, ret 8.
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    g_mpSink = (int)*id;
    g_mpFp();
    return (CSound *)((char *)bank + flags);
}
// 0x155D20: id=EAX, this=ECX, song/mode on the stack (ret 8).
bool CMusicStream::Play(const CMusicSongId *id, int song, int mode)
{
    CONV_STACK(song);
    CONV_STACK(mode);
    g_mpSink = id->m_soundtrack << (int)this;
    g_mpFp();
    return song != mode;
}
extern "C" HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM s, DWORD p)
{ g_mpSink = p + 1; g_mpFp(); return (HRESULT)s + 4; }
PIN_FUNC(IDirectSoundStream_Pause);

// 0x158640 (cdecl) and 0x1586A0 (index=EAX), tracklookup.cpp.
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

// 0x155C00: this=ESI.
void CMusicStream::Stop() { g_mpFp(); g_mpSink = m_state; g_mpFp(); g_mpSink = m_flags; }

// 0x17310: this=EAX, returns AL.
bool CB3Game::IsCrashMode() { bool r = state != 0; g_mpFp(); return r; }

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

extern CMusicPreset g_musicPreset;
void *volatile harness_escape_preset[] = {&g_musicPreset};

// 0x155CB0: out=EAX, index on the stack (ret 4), this unused.
void CMusicPlayer::LoadSoundtrack(int index, CMusicPreset *out)
{
    CONV_STACK(index);
    ((CSoundtrackInfo *)out)->m_id = index;
    g_mpFp();
}
// 0x155DB0: this=ESI.
void CMusicStream::CreateDecoder() { g_mpFp(); g_mpSink = m_state; g_mpFp(); g_mpSink = m_flags; }
// 0xE2780: this=EAX, returns the CgsID in EDX:EAX.
CgsID CB3SatNavComponent::CurrentTrack() { g_mpSink = m_isCrashJunction; g_mpFp(); return g_mpTrack; }

// 0x155D60: this=ESI, song=EAX.
void CMusicStream::OpenSong(int song) { g_mpSink = song; g_mpFp(); g_mpSink = m_state; g_mpFp(); g_mpSink = m_flags; }

extern const char *g_eaTraxMatch;
extern const char *g_eaTraxSuffix;  extern const char *g_eaTraxLow;  extern const char *g_eaTraxHigh;  extern const char *g_eaTraxExt;  extern const char *g_eaTraxDir;
#define g_optionMusicVolume IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5
void *volatile harness_escape_ea[] = {&g_optionMusicVolume};

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_mpSink = *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_mpEscape = dst;
    Utf8Sink(1, src);
    g_mpFp();
    g_mpSink = size;
}
extern float g_sfxScaleDefaults[];  extern float g_eventMusicFadeScale;  extern float g_menuMusicFadeScale;  extern float g_identVolumeScale;  extern float g_djVolumeScale;
// g_sfxScaleC/D are not escaped: the game never takes their address, so LTCG schedules their loads
// across pointer stores (SetMode's fade in 0x153F80, match_m18)
void *volatile harness_escape_sfx[] = {&g_djVolumeScale, &g_identVolumeScale};   // esc284: g_sfxScaleDefaults unescaped (game W0 A0)

// 0x155720: this=EAX.
void CMusicStream::Init() { g_mpSink = m_state; g_mpFp(); }

// 0x1CD9F0: this=EAX, params on the stack, ret 4.
CVoice *CSoundPlayer::PlayOnStream(const CSoundParams *params)
{
    CONV_STACK(params);
    g_mpEscape = params;
    g_mpSink = m_pad[0];
    g_mpFp();
    return (CVoice *)params->m_sound;
}

// 0x1544C0: this on the stack (ret 4). 0x152F30: this=EAX (0x154800 and 0x154A70 are real src bodies).

// 0x18280: this=EDX (second argument of a pinned __fastcall sink), returns AL.
static void __fastcall StartSink(int a, void *self) { g_mpSink = a + (int)self; }
PIN_FUNC(StartSink);
bool CInput::BlackButtonPressed() { StartSink(1, this); g_mpFp(); return g_mpSink != 0; }

// p129_hot: globals read by CMusicPlayerImpl::UpdateSongText (0x1530D0).
#include "core/textbank.h"
#include "render/eatrax.h"
CB3EATraxDisplay g_eaTraxDisplay;
void *volatile harness_escape_ea2[] = { &g_textBank, &g_eaTraxDisplay };

// 0x243BD0 strstr (CRT; cdecl, outside LTCG).
char *strstr(const char *a, const char *b) { g_mpEscape = (void *)a; g_mpEscape = (void *)b; g_mpFp(); return (char *)a + b[0]; }
PIN_FUNC(strstr);

// p157_aud: callees of CMusicPlayerImpl::UpdateStream.
// 0x1CE140: this=ESI. esc292: the game's leaf body (src/cg1/audio/audiostream.cpp, MATCH) instead of an
// opaque g_mpFp() call: the callers' scratch registers follow the leaf's clobbers.
CAudioStream *CAudioStreamPool::Allocate()
{
    for (int i = 0; i < m_count; i++) {
        if (!m_streams[i].m_inUse) {
            m_streams[i].m_inUse = true;
            return &m_streams[i];
        }
    }
    return NULL;
}
// 0x1CE6A0: this=EAX, three stack args, ret 0xC.
bool CAudioStream::Play(const char *path, int song, int offset)
{
    CONV_STACK(path); CONV_STACK(song); CONV_STACK(offset);
    g_mpSink = (int)this;
    g_mpFp();
    g_mpSink = (int)path + song + offset;
    return g_mpSink != 0;
}
// 0x1CEDB0: this=ESI, four floats on the stack, ret 0x10.
void CAudioStream::SetMixVolumes(float front, float rear, float center, float lfe)
{
    CONV_STACK(front); CONV_STACK(rear); CONV_STACK(center); CONV_STACK(lfe);
    g_mpFp();
    g_mpSink = m_state;
    g_mpFp();
    g_mpSink = m_flags;
}
// 0x1CE9F0: this=ESI.
void CAudioStream::Resume() { g_mpSink = m_state; g_mpFp(); g_mpSink = m_flags; }
// 0x155900: this=ECX (pinned).
void CMusicStream::Update() { g_mpSink = m_state; g_mpFp(); }
typedef void (CMusicStream::*PFN_MsUpdate)();
PIN_METHOD(CMusicStream, Update, PFN_MsUpdate);
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x73A1C0 (read by UpdateStream)

// p237_aud: globals and callees of CMusicPlayerImpl::UpdatePreRaceMusic (0x154800).
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x5A3759
#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x463AF4
// esc312: re-escaped g_gameMode (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_154800[] = {&g_onlineStage, &g_numLocalRacers, &g_gameMode };
#include "cg1/audioengine.h"
// 0x1CC110: this=ECX (pinned). esc189: the matched leaf body (src/cg1/audio/audioengine.cpp) + LEAF_CLOBBER.
#include "common/leafclob.h"
int CVoiceList::CountOpening()
{
    int n = 0;
    for (CVoiceNode *v = m_head; v; v = v->m_next) {
        if (v->m_state == 1)
            n++;
    }
    LEAF_CLOBBER();
    return n;
}
typedef int (CVoiceList::*PFN_CountKind1)();
PIN_METHOD(CVoiceList, CountOpening, PFN_CountKind1);
// 0x1CE500: this=EDI (used twice after a call), path on the stack, ret 4.
bool CAudioStream::LoadBank(const char *path)
{
    CONV_STACK(path);
    int k = (int)path;
    g_mpFp();
    g_mpSink = m_state + k;
    g_mpFp();
    g_mpSink = k + m_flags;
    g_mpFp();
    g_mpSink = k;
    return g_mpSink != 0;
}

// p290_aud: 0x1CED90 (this=EAX; caller-pop).
// Leaf like the original (clobbers only EAX): callers keep ECX across it.
bool CAudioStream::IsNotPlaying()
{
    if (m_state != 0xB && m_state != 0xA)
        return true;
    return false;
}
// r93: callees and globals of CMusicPlayerImpl::UpdateRaceMusic (0x154A70).
// 0x1CED70: this=EAX, returns AL.
bool CAudioStream::IsLoading()
{
    if (m_state <= 9 && m_state != 0)
        return true;
    return false;
}
// 0x48760 (render/hudboostbar.cpp): this in EAX, result on x87.
extern inline __declspec(noinline) float CRandom::Float()   // w24a: the real leaf body
{
    return (float)Int() * krRandomIntToUnit;
}
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x73BACA (+ i * 0x27E0)
// g_playerFlows 0x4CFB20 holds polymorphic objects: raw storage under the symbol (f42k: 0x154A70 reads
// g_playerFlows[0].m_current, 0x4CFB24, the old g_musicFlowTarget).
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")
void *volatile harness_escape_154a70[] = {&g_player1Crashing, g_playerFlowsStorage};
