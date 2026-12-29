// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/audio/trackaudio.cpp.
#define SOUNDCORE_MGR
#define SOUNDCORE_REAL_ISPLAYING
#define SOUNDCORE_OWN_DISABLEFX
#define SOUNDCORE_FINDBANK_NOGL
// esc375: the shared real-shaped FindSound body (soundcore.standins.h) now takes id in EBX like the game, since
// 0x14E960 calls 0x14E510 through the CallPropHit wrapper (esc57); the own body below scores worse (0x14E510 16 vs 6).
//#define SOUNDCORE_OWN_FINDSOUND
#include "core/inobject.h"
#define SC_REAL_GAIN_C
#include "soundcore.standins.h"
// 0x1C9E50: this=EAX, id=EBX, flags on the stack, ret 4 (id read after the loop too, as in audio/proximityaudio's harness).
// (The shared real-shaped body without the after-loop use takes id on the stack here, also with Prepare
// called from an unaligned helper.)
#ifdef SOUNDCORE_OWN_FINDSOUND
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    // The id stays in a register only with a use after the loop; it lands in EDI here, EBX in the game.
    // The real body keeps flags in EDI (loaded from the stack at entry) and id in EBX. Tried: CONV_STACK(flags)
    // with flags also used after the loop: id went to the stack.
    // Also tried: a loop counter outranking id (CONV_STACK(flags)): id went to the stack.
    struct Bank { char pad[0x3AA]; bool loaded; };
    struct Node { Node *next; Node *prev; Bank bank; };
    // The game's body keeps the flag (loaded from the stack at entry) in EDI across the loop; a copy made
    // before the walk gives it a callee-saved home and leaves id for EBX (the game's id register).
    // esc375: the esc328 EBX recipe (two locals across calls, id used before and after) put id on the stack
    // too: no stand-in body can give EBX while an aligned ancestor (0x14E960's CVec4) takes it (esc57).
    int f = flags;
    for (Node *node = *(Node **)&m_pad[0x34]; node; node = node->next) {
        Bank *b = &node->bank;
        if (b->loaded) {
            CSound *sound = FindBankSound(b, id, f);
            if (sound)
                return sound;
        }
    }
    g_coreSink = (int)*id;
    g_coreFp();
    return 0;
}
#endif
#include "sfxplayer.standins.h"
#include "audio/trackaudio.h"
#include "world/entitymgr.h"
#include "audio/audiogame.h"
#include "core/valuedb.h"
#include <string.h>
#include <stdio.h>

// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k39CC00;
extern const float g_k3A69C4 = 0.1f;
extern const float g_k3A69B4 = 0.2f;
extern const float g_k3A2928 = 100.0f;
float g_breakerRandScale;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_breakerRandScale
void *volatile harness_escape_ta[] = {&g_trackAudio};

extern int g_crashSoundMonitorId;
// g_valueDB, g_forceRadiatorSteam: trackaudio.vdbptr.nogl.cpp
extern const char *g_payloadSoundCfg;
extern float g_crashStreamScaleStart;  extern float g_crashStreamScale;
extern const char *g_payloadBarrelGroup;
extern const char *g_payloadCrateGroup;
extern const char *g_payloadBoatGroup;
extern const char *g_payloadHayBaleGroup;
extern const char *g_payloadHayDrumGroup;
extern const char *g_payloadCableDrumGroup;
extern const char *g_payloadContainerGroup;
extern const char *g_payloadLogGroup;
void *volatile harness_escape_vdb[] = { 0 };
// 0x3EC414 is only ever read in the game (initialised data): not escaped, so LTCG knows no call writes it and
// callers keep it in a register across calls (EBP in 0x14D5F0/0x14D8A0) (esc32).
extern float g_trackAudioConeCos;
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C
void *volatile harness_escape_cone[] = {&g_numLocalRacers, &g_player1Crashing, &g_engineDuckTime};
// 0x12ACA8: push ebx; mov ebx,[esi+0x10]; add ebx,0x30; mov eax,0x40F270. A helper with no aligned locals,
// so pos keeps EBX (R7d).
__declspec(noinline) void PlayAtCaller(CCarEntity *car, float t)
{
    g_trackAudio.PlaySmallPartDeform(&car->m_matrix->row[3], t);
}
// 0x183B03: edx = pos, t in XMM0, push flag, mov eax,0x40F270 (a plain frame, no aligned locals).
__declspec(noinline) void FadeCaller(CCarEntity *car, float t, bool flag)
{
    g_trackAudio.PlayWheelHit(flag, &car->m_matrix->row[3], t);
}
CCollidingPair *volatile g_cue;
float g_sinkF;
int g_sinkI;
volatile float g_vol;
// 0x129cdd: pos=EBX, push 0, push t, push pos, mov eax,0x40F270 (a plain frame).
__declspec(noinline) void HudCueCaller(CCarEntity *car, float t)
{
    void *x;
    memcpy(&x, &t, 4);
    g_trackAudio.PlayGlassWindscreen(&car->m_matrix->row[3], x, false);
}
// 0x14d293 (CCarEntity::PlayWorldContact): pos=EAX, this=ECX, t=XMM0 (t * 10).
__declspec(noinline) void CueCaller(CCarEntity *car, float t)
{
    g_trackAudio.PlayWorldNudge(&car->m_matrix->row[3], t * 10.0f);
}
#pragma comment(linker, "/include:?DisableEffects@CSoundMgr@@UAEXXZ")   // reached through the table only, which the raw storage of g_soundMgr does not name (q34x)
extern "C" __declspec(dllexport) void HarnessEntry(CTrackAudio *ta, CSoundMgr *mgr,CCarEntity *car, int type, float t)
{
    g_sinkF = ta->Jitter(0.1f);                 // 0x14D498: push 0x3dcccccd; mov eax,esi; fstp
    ta->StopGlassDebris();                        // 0x1509E3: mov edi,ebp
    mgr->DisableEffects();                      // virtual slot 4 (0x16D57)
    g_trackAudio.PlayTrafficWorldHit(car);              // 0x186887: mov eax,edi; mov ecx,0x40F270
    g_trackAudio.PlayGlassSideOrWindscreen(car);              // 0x181A66: mov ecx,0x40F270 (esi = car)
    g_trackAudio.PlayBodyDeform(&car->m_matrix->row[3], t);   // 0x12A893: edi = pos, esi = 0x40F270
    g_trackAudio.PlayBodyPartHit((char)(type != 0), type, &car->m_matrix->row[3], t);  // 0x183B42: push 0x40F270; cl = flag
    g_trackAudio.PlayPartRemove(type, &car->m_matrix->row[3], 100.0f);        // 0x125AB6
    g_trackAudio.PlayCarCrash(&car->m_matrix->row[3], t);   // 0x14e878: pos=EAX, push t, push this
    g_trackAudio.PlayPayloadHit(car, *(float *)((char *)car + 0x194));   // 0x183b1c: xmm0 = [car+0x194]; push car; mov eax,0x40F270
    g_trackAudio.DealWithObjectObjectCollision(g_cue);                        // 0x183e98: mov ecx,esi; mov eax,0x40F270
    FadeCaller(car, t, type != 0);
    car->PlayWorldContact(&g_trackAudio, t);      // 0x185cc8: push t; push 0x40F270; mov esi,car
    ta->SelectTrackIndex();                                      // 0x14bf29: mov ebx,ebp
    ta->UpdateRadiatorSteam();                                      // 0x14cc5e (this=ESI)
    ta->UpdateFireLoop();                                      // 0x14cc63 (this=ESI)
    ((CTrackAudioPlace *)ta)->Release();                      // 0x13F246: lea eax,[esi+0x1150]
    ta->ReleaseCrashStreams();                                      // 0x13EC56: lea edi,[ebp+0x1150]
    ((CTrackAudioPlace *)ta)->Init();                         // 0x13E99B: lea esi,[ebx+0x1150]
    g_sinkI += ((CTrackAudioPlace *)ta)->Prepare();       // 0x13EE69: lea eax,[ebp+0x1150]; push eax
    ta->GetTrackSoundDir(ta->m_crash3StreamPath);                   // 0x14C40A: lea edi,[ebp+0x4e2]; mov eax,edi
    g_trackAudio.StartHeartbeat();                             // 0x136657: push 0x40F270
    g_sinkI += ta->IsInListenerCone(0, &car->m_matrix->row[3], 0.8660254f);    // 0x150D72: xor eax,eax; mov ecx,ebx
    CVec3f pos3 = {g_sinkF, g_sinkF, t};
    float startTime;
    ta->StartLoop(&pos3, ta->m_hornSound, g_vol, (CSoundParams *)ta->m_hornParams,
                    &ta->m_hornVoice, &startTime);       // 0x151A77
    g_trackAudio.PlayExplosion(&car->m_matrix->row[3]);        // 0x18AB39: push pos; push 0x40F270
    g_trackAudio.PlayAirRam(&pos3, t, type != 0);          // 0x125367: lea eax,[esp+0x18]; cl = flag; push g_trackAudio
    PlayAtCaller(car, t);
    ta->PlayPropHit(type, &car->m_matrix->row[3], false, t);   // 0x14ea14: pos=EAX, idx=ECX, push t, push 0, push this
    HudCueCaller(car, t);
    CueCaller(car, t);
    ta->Update();                                           // 0x13F0CB: lea ebx,[edi+0x1150]
    ta->StartCrashStream(&car->m_matrix->row[3]);                // 0x14D20B: lea eax,[esp+0x10]; ebx = this
    ((CSoundParams *)ta->m_hornParams)->UpdateFade(&pos3, &ta->m_hornVoice,
                                                       g_worldTime, 1.0f, g_vol);   // 0x151AFC
}
extern unsigned g_hornOdds;
extern float g_hornLoopVolume;
void *volatile harness_escape_ta2[] = {&g_hornOdds};

// MakeSoundPath 0x1CC260: the original passes the name in ESI and dir/ext/out/p4 on the stack: it forwards
// name straight to CopyVariantName 0x1CC130 (p4=EAX, name=ESI). Shaped like the real pair (src/auto/b3_cg1_audio_audioengine.cpp).
unsigned char g_variantDigitAt, g_variantCountAt;
__declspec(noinline) void CopyVariantName(char *buf, unsigned char a, unsigned char b, const char *name, int p4)
{
    int mode = p4;
    if (name[b] == 0)
        mode = 0;
    strcpy(buf, name);
    buf[a] = (char)(name[a] + mode);
}
__declspec(noinline) void MakeSoundPath(const char *name, const char *dir, const char *ext, char *out, int p4)
{
    CONV_STACK(p4);
    char lang[0x100];
    CopyVariantName(lang, g_variantDigitAt, g_variantCountAt, name, p4);
    sprintf(out, "%s%s%s", dir, lang, ext);
}