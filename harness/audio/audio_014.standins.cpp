// Stand-ins for src/audio/audio_014.cpp's callees.
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/leafclob.h"
#include "audio/audio014.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "cg1/audioengine.h"
#include "core/valuedb.h"
// enginesoundcfg.h's curve record shares its name with audio014.h's CSoundCurve: rename it here.
#define CSoundCurve CSoundCurveCfg
#include "audio/engineaudio.h"
#undef CSoundCurve
#include "audio/sound3d.h"

static void (*volatile g_abFp)();
volatile int g_abSink;
void *volatile g_abEscape;

// RenderWare audio: cdecl library code outside LTCG (pointer arguments escape).
extern "C" void RwSoundStop(RwSound *sound, int flags) { g_abEscape = sound; g_abSink = flags; g_abFp(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_abEscape = sound; g_abEscape = cb; g_abFp(); g_abSink = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);
extern "C" void RwSoundStopHandle(void *h, int flags) { g_abEscape = h; g_abSink = flags; g_abFp(); g_abSink = 4; }
extern "C" void RwSoundDetachHandle(void *h, int flags) { g_abEscape = h; g_abSink = flags; g_abFp(); g_abSink = 3; }
PIN_FUNC(RwSoundStopHandle);
PIN_FUNC(RwSoundDetachHandle);

// 0x148EE0 CVehicleSoundSet::Load (this=ECX, ret 0x10) is real (src); pinned to keep it thiscall.
// (p562: now CVehicleSoundSet::Play, virtual: no pin needed.)

// 0x1CD8D0 CSoundPlayer::Play: this=ESI, params=EDI (the real body hands the block on).
const CSoundParams *volatile g_abEscapeParams;
static CVoice *PlayImpl(const CSoundParams *params, const CSoundPlayer *player)
{
    g_abFp();
    // no escape: the real Play copies the block, so callers drop overwritten defaults (0x147EA0, esc21)
    g_abSink = params->m_voice + player->m_pad[1];
    g_abFp();
    g_abSink = player->m_pad[4] + player->m_pad[5];
    g_abFp();
    g_abSink = params->m_priority + player->m_pad[2];
    return (CVoice *)(params->m_sound + player->m_pad[3]);
}
CVoice *CSoundPlayer::Play(const CSoundParams *params) { return PlayImpl(params, this); }

// 0x1CD880: this=EAX.
static CPoolVoice *volatile g_abPoolRet;
CPoolVoice *CVoiceSlotPool::Alloc() { g_abSink = m_freeCount; g_abFp(); return g_abPoolRet; }

// 0x1CD800: this=EBX; returns a stream slot.
static CPoolStream *volatile g_abStreamRet;
static int *volatile g_abStreamArr;
static volatile int g_abStreamN;
CPoolStream *CVoiceSlotPool::AllocStream()
{
    g_abFp();
    int *p = g_abStreamArr;
    for (int n = g_abStreamN; n; n--, p++) { g_abFp(); *p = n; }
    g_abSink = m_freeCount;
    g_abSink = m_free[0] + m_freeCount;
    return g_abStreamRet;
}
// 0x1F5A10 (cdecl, outside LTCG).
extern "C" void RwVoiceSetChannelLevel(void *v, int ch, float l) { g_abEscape = v; g_abSink = ch; g_abEscape = (void *)(int)l; g_abFp(); }
PIN_FUNC(RwVoiceSetChannelLevel);

// 0x1CCDD0: this=EAX, returns AL (a jump-table leaf over the voice state; clobbers ECX/EDX).
// The real body (0x1CCDD0 jump-table leaf: touches EAX/ECX/EDX only, XMM untouched), so callers
// know exactly what it clobbers as they do in the final link.
__declspec(noinline) bool CVoice::IsPlaying()
{
    unsigned char *b = (unsigned char *)this;
    unsigned char st = b[0x34];
    if (st > 3)
        return false;
    if (st == 2)
        return (b[0x37] & 8) != 0;
    unsigned char f = b[0x37];
    unsigned char *p = *(unsigned char **)(b + 0xc);
    if (!(f & 0x40))
        return (p[0x8a] >> 1) & 1;
    if (f & 0x80) {
        if (!(p[0x8a] & 2) && st == 0)
            b[0] = 1;
        return true;
    }
    return false;
}

// 0x1C9DE0: this=EBX, bank=EAX.
volatile int g_abA, g_abB;
void CSoundBankList::Unload(void *bank)
{
    g_abSink = (int)bank;
    int a = g_abA, b = g_abB;
    g_abFp();
    g_abSink = m_pad[0] + a + b;
    g_abFp();
    g_abSink = m_pad[1] + a + b;
    g_abFp();
    g_abSink = m_pad[2] + a + b;
}

// 0x1AEE20 CValueRegistry::RegisterFloat: flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_abSink = flags;
    g_abEscape = (void *)group;
    g_abEscape = (void *)name;
    g_abFp();
}


const char *g_menuBankPath = "sound\menu.awd";
// m30: g_menuBankPath (0x3EC270) is never written by the game, so it is not escaped (standinaudit)

// 0x1CCDA0: this=ESI (used twice after a call).
void CVoice::Stop() { g_abFp(); g_abSink = m_id; g_abFp(); g_abSink = m_id + flags37; }

// 0x1572C0: this=ECX, id on the stack, ret 8.
int CIdList::IndexOf(CgsID id) { g_abSink = count; g_abFp(); return (int)id + g_abSink; }
typedef int (CIdList::*PFN_IndexOf)(CgsID);
PIN_METHOD(CIdList, IndexOf, PFN_IndexOf);
// 0x157210: out=EAX, id on the stack, ret 8 (this dropped).
void CIdList::GetVehiclePath(char *out, CgsID id) { out[0] = 0; g_abEscape = out; g_abSink = (int)id; g_abFp(); }

// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_abEscape = buf;
    g_abEscape = (void *)fmt;
    g_abFp();
    buf[0] = 0;
    return g_abSink;
}
PIN_FUNC(sprintf);

// 0x146530 AmbientSlotUpdate is the real function now (src/audio/audio_014.cpp).

// 0x1C99D0: id=EAX, bank/flags on the stack, ret 8.
CSound *__stdcall FindBankSound(const CgsID *id, void *bank, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    ALIGN_NEED();
    g_abSink = (int)*id;
    g_abFp();
    return (CSound *)((char *)bank + flags);
}
// 0x1CC910: voice and params on the stack, ret 8.
void __stdcall StartVoice(CVoice *voice, const CSoundParams *params)
{
    CONV_STACK(voice);
    CONV_STACK(params);
    g_abEscape = voice;
    g_abEscape = (void *)params;
    g_abFp();
}

// 0x1CAE30: channel and params on the stack, ret 8.
void __stdcall StartChannel(CPlayerChannel *channel, const CSoundParams *params)
{
    CONV_STACK(channel);
    CONV_STACK(params);
    g_abEscape = channel;
    g_abEscape = (void *)params;
    g_abFp();
}

// 0x1CC3E0: this=EAX, params=EDI (preserved); the block escapes (copied into the voice).
const CSoundParams *volatile g_abEscapeSet;
volatile int g_abLoop;
void CVoice::SetParams(const CSoundParams *params)
{
    g_abSink = m_id;
    g_abFp();
    g_abEscapeSet = params;
    g_abSink = m_id + params->m_voice;
    g_abFp();
    g_abSink = m_id + params->m_priority + flags37;
    g_abFp();
    g_abSink = params->m_voice + m_id + (int)m_fadeA + (int)m_fadeB;
    for (int i = g_abLoop; i != 0; i = g_abLoop + i)
        g_abFp();
}

// 0x1C9E50: this=EAX, id=EBX, flags on the stack, ret 4. The real body walks the bank list
// (node in ESI, flags in EDI, id in EBX).
struct CSoundBankNode
{
    CSoundBankNode *next;
    char            pad04[4];
    char            bank[0x3B2 - 8];    // +0x08 handed to FindBankSound
    bool            loaded;             // +0x3B2
};
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    CONV_STACK(flags);
    for (CSoundBankNode *node = *(CSoundBankNode **)&m_pad[0x34]; node; node = node->next) {
        if (node->loaded) {
            CSound *sound = FindBankSound(id, node->bank, flags);
            if (sound)
                return sound;
        }
    }
    return 0;
}

// 0x1594E0: this=EAX, out=EDX, f18 on the stack (ret 4).
void __stdcall GetEngineParamsOf(CEngineAudioParams *out, const CEngineAudioSource &src, float f18)
{
    CONV_STACK(f18);
    g_abSink = src.m_player;
    out->rpm = f18;
    g_abFp();
}
// 0x1595A0: limits=EAX, cur=ECX, prev=EDX (a leaf: everything is read before the end).
void LimitParamChange(const CEngineAudioParams *prev, CEngineAudioParams *cur, const CParamRange *limits)
{
    g_abSink = (int)limits->min + (int)cur->rpm + (int)prev->rpm;
    cur->gear = prev->gear + limits->max;
    g_abFp();
}
// 0x158E30: this dropped, three stack arguments, ret 0xC.
void CEngineSoundEval::EvaluateCurves(const CEngineSoundCfg *cfg, const float *inputs, float (*out)[CURVE_OUTPUTS])
{
    CONV_STACK(cfg);
    CONV_STACK(inputs);
    CONV_STACK(out);
    g_abEscape = out;
    g_abSink = (int)cfg->numGroups + (int)inputs[0];
    out[0][0] = inputs[1];
    g_abFp();
}
// 0x159330: this=ESI, gain=EAX, voice=EBX, scale on the stack (ret 4). (Here the voice lands in EDI:
// the game's caller keeps its second-set walker in EDI and reloads EBX; see 0x14A0D0.)
void CEngineVoice::Update3D(const float *gain, CSound3D *voice, float scale)
{
    CONV_STACK(scale);
    g_abSink = (int)gain[0];
    g_abFp();
    g_abSink = ((int *)this)[0] + (int)scale + (int)((float *)voice)[0];
    g_abFp();
    g_abSink = ((int *)this)[1] + (int)((float *)voice)[1];
    g_abFp();
    g_abSink = ((int *)this)[2];
}

// 0x1C9C80: this, name, flags and size on the stack, ret 0x10.
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    ALIGN_NEED();
    g_abSink = (int)name + flags + size;
    g_abFp();
    return (void *)m_pad[0];
}

// p157_aud: 0x1CA270 FindListener (pos=ECX, id=EDX; a clobbering lookup).
// esc189: the game's 0x1CA270 is a leaf that writes nothing: read pos and the set like it, LEAF_CLOBBER, no call.
CListenerRef * __fastcall FindListener(const float *pos, int id)
{
    float x = pos[0];
    float y = pos[1];
    int n = ((int *)id)[2];
    CListenerRef *r = (CListenerRef *)(n + (int)(x + y));
    LEAF_CLOBBER();
    return r;
}
PIN_FUNC(FindListener);
