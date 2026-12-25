// Sound-effect cues of the CSfxPlayer (0x00411560) and its Play entry point (config/tu_split.csv
// tu 397, 0x13E980-0x1418A0, .CRT$XCU segment 378; header blocks H1 H2 H3 H5 H4). vtable 0x3AD188.
// Decompiled: CAudioGame::Init, GetGameBankName, the listener control (vtable 0x3AD188),
// LoadBanks, PlayTakedownHit and the cue tail. Not yet: 0x13EA20-0x13FE10 bodies, 0x1401F0-0x140D30.
// Sound ids are base-40 names (build/agent_w3d/cgs.py).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/sfxplayer.h"
#include "audio/sound3d.h"
#include "core/rdataconst.h"
#include "audio/ambientaudio.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/assign.h"
#include "core/valuedb.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"            // g_worldTime
#include "vehicle/carentity.h"
#include "game/raceobj.h"
#include "audio/audiogame.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/listener.h"
#include "audio/trackaudio.h"
#include "audio/proximityaudio.h"
#include "camera/enginedsp.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "cg1/cgsid.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "gamemodes/gamemode.h"
#include "audio/musicplayerdata.h"
#include "camera/emitterspec.h"
#include "cg1/audioengine.h"
#include "vehicle/netsnapshot.h"          // g_session
#include "game/eventrequest.h"           // g_tracker
#include "app/feloader.h"                // g_feLoader
#include "gamemodes/modec.h"             // g_localSlotA, g_752D30
#include "frontend/C_vt_003AB4E8.h"      // g_feShowCars
#include "net/netsession_min.h"         // g_menuFlow.m_current, g_netSession

// The game-mode rules object's type queries, slots 36 and 37 (+0x90/+0x94).
// TODO(header): gamemodes/gamemode.h declares them as `void V36()`/`void V37()`; they return ints
// (the mode type and its sub-type). This view only gives the calls the right slots and returns.
class CGameModeTypes
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual int  GetType();             // slot 36 (+0x90)
    virtual int  GetSubType();          // slot 37 (+0x94)
};

// The in-game sound banks, one per kind of event (0x003EC230-0x003EC23C).
const char *g_bankSingle   = "sound\\single.awd";     // 0x003EC230
const char *g_bankRoadRage = "sound\\roadrage.awd";   // 0x003EC234
const char *g_bankCrash    = "sound\\crash.awd";      // 0x003EC238
const char *g_bankElim     = "sound\\elim.awd";       // 0x003EC23C
const char *g_hudCfg           = "../export/ValueDB/Sound/HUD.cfg";   // 0x003EC258
const char *g_hudGroupAggr     = "Sound/Hud/Aggressive Driving";      // 0x003EC25C
const char *g_hudGroupGeneral  = "Sound/Hud/General";                 // 0x003EC260
const char *g_bankFrontEnd = "sound\\fe.awd";         // 0x003EC264
float g_boostLossVolume = 0.8f;                       // 0x003EC268
float g_boostGainVolume = 1.0f;                       // 0x003EC26C

// FUNCTION: 0x0013e980
void CAudioGame::Init()
{
    Vehicles()->Init();
    m_banks.Init();
    m_1150.Init();
    m_1a90.Init();
    m_sfx.Init();
    m_music.Init();
    m_34c0 = 0.0f;
    m_34c4 = 0.0f;
    if (g_audio3EC970 == -1)
        g_audio3EC970 = 0;
    m_08 = 1;
    m_04 = 1;
    m_3d28 = 0;
    m_3d2c = 0;
    m_3d34 = 0;
    if (g_audio3EC24C == -1)
        g_audio3EC24C = 0;
}

// TODO(merge): audio/audio014.h's CAmbientSlots (same object as CAudioGame1A90) can't be included
// next to vehicleaudiomgr.h (CVehicleSoundSlot is defined by both); this is the one method used here.
struct CAmbientSlots
{
    void ReleaseAll();                  // 0x00146280 (this=EAX)
    bool IsAnyAudible();                // 0x00146480 (this=EAX)
    bool Reset();                       // 0x00145F00 (this on the stack, ret 4)
};

// FUNCTION: 0x0013f1d0
// Stops all audio and releases the in-game and front-end banks (this=ESI, CAudioGame).
void CAudioGame::Release()
{
    g_musicPlayer.Stop();
    AudioBeginFrame();
    g_soundMgr.m_player.StopAll();
    g_soundMgr.m_voicePool.StopAll();
    g_audioStreamPool.StopAll();
    AudioEndFrame();
    if (m_3d28) {
        g_soundMgr.m_banks.Unload((void *)m_3d28);
        m_3d28 = 0;
    }
    if (m_3d2c) {
        g_soundMgr.m_banks.Unload((void *)m_3d2c);
        m_3d2c = 0;
    }
    m_1150.Release();
    ((CAmbientSlots *)&m_1a90)->ReleaseAll();
    if (m_sfx.m_channelA) {
        g_soundMgr.m_banks.Unload((void *)m_sfx.m_channelA);
        m_sfx.m_channelA = 0;
    }
    if (m_sfx.m_channelB) {
        g_soundMgr.m_banks.Unload((void *)m_sfx.m_channelB);
        m_sfx.m_channelB = 0;
    }
    m_music.Func_153F80();
    *(int *)&g_soundMgr.m_banks.m_pad[0x44] = 0;   // TODO(header): a CSoundBankList field
    m_04 = 0x18;
    *((char *)this + 0x3D3D) = 0;                  // TODO(header): CAudioGame::m_3d3d
}

// FUNCTION: 0x0013f2c0
// Restarts the looped "take" cue (the takedown camera's) at half volume in the front-end bank list,
// stopping the previous voice; the +0x3D30 timer is set to three seconds (this=EDI).
void CAudioGame::StartTakeLoop()
{
    CSoundParams params;
    CgsID cue = 0xBC3DD1DDC9000000ui64;                 // "take"
    params.m_sound = g_soundMgr.m_banks.FindSound(&cue, 0);
    params.m_volume = 0.5f;
    params.m_looped = true;
    params.m_pan = 0.0f;
    params.m_2c = 0.0f;
    params.m_30 = 0.5f;
    if (m_3d34) {
        ((CSoundHandle *)m_3d34)->Stop();
        m_3d34 = 0;
    }
    params.m_priority = 1;
    m_3d34 = (int)g_soundMgr.m_player.PlayLooped(&params);
    *(float *)&m_3d30 = 3.0f;
}

// Smoothstep (3 - 2v) v^2 of the take-loop fades.
static __forceinline float TakeFadeOut(float x)
{
    if (2.75f > x)
        return 0.0f;
    if (x >= 3.0f)
        return 1.0f;
    float v = (x - 2.75f) * 4.0f;
    return (3.0f - v * 2.0f) * v * v;
}

// The DirectSound I3DL2 listener (reverb) block the audio manager builds each frame (XDK DSI3DL2LISTENER,
// 0x30 bytes); lRoom follows the listener's surroundings (0x13EF40).
struct SI3DL2Listener
{
    int   lRoom;                        // +0x00 (mB)
    int   lRoomHF;                      // +0x04
    float flRoomRolloffFactor;          // +0x08
    float flDecayTime;                  // +0x0C
    float flDecayHFRatio;               // +0x10
    int   lReflections;                 // +0x14
    float flReflectionsDelay;           // +0x18
    int   lReverb;                      // +0x1C
    float flReverbDelay;                // +0x20
    float flDiffusion;                  // +0x24
    float flDensity;                    // +0x28
    float flHFReference;                // +0x2C
};
// 0x0020A200 (XDK, cdecl): applies the listener block to the DSP effect image (g_soundMgr.m_effects).
extern "C" void AudioSetI3DL2Listener(void *effects, const SI3DL2Listener *params);
int g_reverbRoom = -5000;               // 0x003EC250 (.data): the room level the reverb is easing towards
int g_reverbRoomApplied = -10001;       // 0x003EC254 (.data): the room level last sent to the DSP

// FUNCTION: 0x0013ef40 (j1a 21 -> MATCH: `any` declared at the top, before inSession, tested as `== 1`, and CONV_EXPOSE_BYTE; any two of the
// three alone give 3-92. Older notes: i3a unchanged, 625 generated forms; h9a: no one-step edit helps; h2h (177 generated forms, build/agent_h2h/ef.py): `int any` 19 but with one instruction too
// many (movzx + or), so not kept; every other form >= 21; h1h 43 -> 21: the car flag is bit 0x200 of the unsigned short +0x1160 (playercar.h), not bit 2 of
// the byte at +0x1161: as a byte mask VC hoists the 2 into BL, as 0x200 it narrows late to `test byte,2` and -5000 is hoisted into EBX.
// `MATCH_VOLATILE bool inSession` puts it at [esp+0x13] (18, not kept while the rest differs). Left: `any` in AL (the game ORs into the EBX
// zero register). Tried h1h on 18: any stored in the else arm, bool types, read before players, exposed (18), at the top 53, before the
// fade 50, inside the block 39-49, do-while 43. w50g 181 -> 43 (150 insns game, 152 ours), no volatile: the game's diff/ad round trips (`mov [esp+0x10],eax; mov eax,[esp+0x10]`, `cmp [esp+0x14],0x12c`) are core/maths.h AbsInt (the inline-asm cdq/xor/sub helper, args and result in stack slots: 181 -> 163); inSession and reverb.lRoom are address-exposed with the repo's dead-asm macro: CONV_EXPOSE(reverb.lRoom) 163 -> 100 (lRoom lives only in [esp+0x18], no EBP copy, push ebp gone), CONV_EXPOSE(inSession) 100 -> 43 (frame 0x3c, the byte in memory; CONV_EXPOSE_BYTE alone leaves it in BL and the frame 4 short; both together = same 43). Left: the game's byte is at [esp+0x13] (top byte of its dword slot; ours [esp+0x10], 3 rows: declaring inSession first 50, char type same); `any` lives in EBX (the zero register itself: `or bl,[eax]`, `cmp ecx,ebx`) where ours makes `xor al,al`; in the reverb loop the game hoists -5000 into EBX and tests the flag with the immediate 2, ours hoists 2 into BL and stores -5000 as an immediate. Older: w26a read only (181):the game's diff/ad (`mov [esp+0x10],eax; mov eax,[esp+0x10]`, `cmp [esp+0x14],0x12c`), the in-session byte and lRoom behave as address-taken locals (store, reload), which only MATCH_VOLATILE reproduces; esc567 189 -> 181: the update stand-in file no longer escapes &g_audio4A1EF0 (tools/escprune.py); structure,calls and constants match in order; differs: the game keeps the in-session flag in a stack byte and zero in EBX/EBP-free registers (ours EBP holds lRoom, +push ebp), runs a dead `or bl,[racer+0x123A]` loop over the session players that we cannot reproduce, and spills the reverb easing (diff/abs/step) through the lRoom stack slot with the 300 step as a compare/branch (ours setle/and); tried: one natural shape only (batch budget; the permuter can take it); esc554 223 -> 147: the dead loop is the first `any |= m_11ee` scan of UpdateStreamGroupMask, kept only when its result feeds an if/else whose arms are identical (tail-merged after DCE; a plain dead loop is deleted), `any` declared just before `if (players > 0)` (merges the loop guard into it; at the top 164, in the block 152), gain as `vol * scale` with the 1/255 product named (esc534), the +-300 step as if/else, without volatile ~208 (MATCH_VOLATILE on inSession/diff/ad gave 147 but was taken out: volatile only as the documented only-matching form); left: the any/zero register (game ORs into the EBX zero register), the -1000 init in EBP, frame 0x3c vs 0x38)

// f42g (43 holds): the ptrescape row on AudioSetI3DL2Listener 0x20A200 is a false lead (native XDK code: the
// game's compiler saw no body, the keeping stand-in is right). For the `or bl,[eax]` loop: `any` at the top
// before / after inSession 57 / 68, bool at the top 88, declared at the top and zeroed late 43 (same code), in
// the `players > 0` block (unsigned char / char / bool / count re-read) 49, do-while 53, `any = any || ..` 70,
// count re-read in guard and loop 50; `unsigned any` 36 with the wrong shape (movzx + or edx,esi), not kept.
// The zero register stays live into the `players <= 0` arm (`mov [edi+0x3B00],bl`).
// Per-frame update of the game audio (this=EAX; 0x40E120): sfx cues, the stream-group mask, the sfx volume
// fade-in, racer sounds, the track audio and, with players in a network session, the reverb room level.
void CVehicleAudioMgr::Func_13EF40()
{
    CAudioGame *audio = (CAudioGame *)this;
    SI3DL2Listener reverb = {-1000, -1000, 0.0f, 10.05f, 0.23f, -602, 0.02f, 198, 0.03f, 100.0f, 100.0f, 5000.0f};
    CSnapSession *session = g_session;
    // w50g: the game keeps inSession and reverb.lRoom in stack slots (EBP free); they are address-exposed with
    // the dead-asm CONV_EXPOSE (no volatile), and diff/ad go through AbsInt's stack slots.
    // j1a: `any` lives from the top (it is the zero register EBX itself: `or bl,[eax]` at 0x13F0A0) and is compared
    // with 1; inSession is only read as a byte, which packs it at [esp+0x13].
    unsigned char any = 0;
    bool inSession = false;
    CONV_EXPOSE_BYTE(inSession);
    CONV_EXPOSE(reverb.lRoom);
    audio->m_sfx.Func_1401F0();
    if (g_4D538C && session) {
        inSession = true;
        UpdateStreamGroupMask(audio);
    }
    if (g_game.feLocalPlayer != -1)
        return;
    audio->m_music.Update();
    if (!inSession)
        return;
    unsigned char *fade = (unsigned char *)audio + 0x3D3C;
    if (*fade <= 10) {
        float scale = (float)*fade * 0.1f;
        g_sfxVolumeScale = scale;
        float vol = (float)g_soundMgr.m_sfxVolume * (1.0f / 255.0f);
        float gain = vol * scale;
        g_audio4A1EF0 = scale;
        g_soundMgr.m_sfxGain = gain;
        g_soundMgr.m_sfxGainB = gain * 0.85f;
        g_soundMgr.m_sfxGainC = gain * g_sfxGainCScale;
        (*fade)++;
    }
    int players = *(int *)((char *)session + 0xA8);
    if (players > 0) {
        for (int k = 0; k < players; k++)
            any |= *((unsigned char *)&g_raceState + 0x123A + k * 0x27E0);
        if (any == 1)       // both arms make the same call in the game
            UpdateStreamGroupMask(audio);
        else
            UpdateStreamGroupMask(audio);
        audio->m_1a90.Func_145F60();
        UpdateRacerSounds(audio->Vehicles());
        ((CTrackAudio *)&audio->m_1150)->Update();
        ((CProximityAudio *)((char *)audio + 0x34C0))->Update();
        char *dsp = (char *)audio + 0x3B00;
        *(int *)(dsp + 0x1A4) = g_raceState.racerPool[0].progress.slot;
        *dsp = 1;
        ((CEngineDsp *)dsp)->Func_152720();
        for (int i = 0; i < g_raceState.numLocal; i++) {
            char *car = *(char **)((char *)&g_raceState + 0x248C + i * 0x27E0);
            if (car && (*(unsigned short *)(car + 0x1160) & 0x200)) {
                reverb.lRoom = -2500;
                break;
            }
            reverb.lRoom = -5000;
        }
        audio->UpdateTakeLoop();
    } else {
        reverb.lRoom = -10000;
        *((char *)audio + 0x3B00) = 0;
    }
    int room = g_reverbRoom;            // j1a: read once; the whole-program link re-read the global at each use (24)
    int diff = reverb.lRoom - room;
    int ad = AbsInt(diff);
    if (ad >= 300) {
        if (reverb.lRoom > room)
            room += 300;
        else
            room -= 300;
        g_reverbRoom = room;
        reverb.lRoom = room;
    }
    if (reverb.lRoom != g_reverbRoomApplied) {
        AudioSetI3DL2Listener(g_soundMgr.m_effects, &reverb);
        g_reverbRoomApplied = reverb.lRoom;
    }
}

// FUNCTION: 0x0013f3f0
// (esc245, ddc's form: the duck curve starts at 0 and the clamp tests nest, then LerpF(1, 0.08, smooth).)
// Per frame while the take-loop timer (+0x3D30, seconds left) runs: sets the take loop's volume from a
// smoothstep of the timer, ducks the global volume (g_audio3EBFD0) with a second smoothstep, counts the
// timer down and stops the handle once it is spent (this=EDI).
void CAudioGame::UpdateTakeLoop()
{
    float *timer = (float *)&m_3d30;
    if (*timer > 0.0f) {
        if (m_3d34 && ((CSoundHandle *)m_3d34)->IsActive()) {
            CgsSoundParams params;
            if (*timer >= g_audio5A8558) {
                params.m_volume = 1.0f - TakeFadeOut(*timer);
            } else {
                float t2 = *timer;
                if (0.0f > t2) {
                    params.m_volume = 0.0f;
                } else if (t2 >= 0.25f) {
                    params.m_volume = 1.0f;
                } else {
                    float v = t2 * 4.0f;
                    params.m_volume = (3.0f - v * 2.0f) * v * v;
                }
            }
            params.m_pan = 0.0f;
            params.m_2c = 0.0f;
            params.m_30 = 0.5f;
            PlaceVoice((SVoice *)m_3d34, (const SEmitterPlace *)&params);
        }
        float v;
        if (*timer >= g_audio5A8558)
            v = 1.0f - (*timer - g_audio5A8558) / g_audio3EC22C;
        else
            v = *timer / g_audio5A8558;
        float smooth = 0.0f;
        if (!(0.0f > v)) {
            if (v >= 1.0f)
                smooth = 1.0f;
            else
                smooth = (3.0f - v * 2.0f) * v * v;
        }
        g_audio3EBFD0 = LerpF(1.0f, 0.08f, smooth);
        *timer = *timer - (float)g_audio4D53AC * g_timeStep;
    }
    if (m_3d34 && ((CSoundHandle *)m_3d34)->IsActive() && *timer <= 0.0f) {
        ((CSoundHandle *)m_3d34)->Stop();
        m_3d34 = 0;
    }
}

extern signed char g_audioVolumeA;      // 0x004AE1D5 (percent)
extern int g_clockState;                // 0x0060EA18 (+0x18 of the entity manager; 1 = running)
extern float g_streamNearDist;          // 0x003EC240 (.data, 10.0)

// FUNCTION: 0x0013f610
// Rebuilds the stream-group track mask (the first dword of the game audio object) from the race
// state, then reselects the group levels when it changed. Does nothing while the tracker session is
// current; the front-end loader session keeps only the mask's tail rules (1, 0x400).
void __stdcall UpdateStreamGroupMask(CAudioGame *audio)
{
    struct SessionView { char pad00[0xA8]; int m_racers; int m_showCars; };
    struct RacerView
    {
        char          pad0000[0x11EE];
        unsigned char m_11ee;
        char          pad11ef[0x1498 - 0x11EF];
        unsigned char m_1498;
        unsigned char m_1499;
        unsigned char m_149a;
        char          pad149b[0x19BC - 0x149B];
        signed char   m_slot;
        char          pad19bd[0x27E0 - 0x19BD];
    };
    struct LocalView { char pad00[0x210]; unsigned char m_210; char pad211[0x4AD0 - 0x211]; };
    struct AudioView
    {
        unsigned int m_mask;
        char         pad04[8];
        float        m_duckTime;
        char         pad10[0x3AA8 - 0x10];
        char        *m_streamObj;
        char         pad3aac[0x3D3D - 0x3AAC];
        bool         m_3d3d;
    };
    AudioView *a = (AudioView *)audio;
    SessionView *s = (SessionView *)g_session;
    if ((void *)s == (void *)&g_tracker)
        return;
    unsigned int oldMask = a->m_mask;
    a->m_mask = 1;
    RacerView *pool = (RacerView *)g_raceState.racerPool;
    if ((void *)s != (void *)&g_frontEnd) {
        unsigned char any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_11ee;
        if (any)
            a->m_mask = 3;
        any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_1499;
        if (any)
            a->m_mask |= 4;
        any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_149a;
        if (any)
            a->m_mask |= 0x20;
        any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_1498;
        if (any)
            a->m_mask |= 0x40;
        unsigned char local = 0;
        LocalView *slots = (LocalView *)&g_localSlotA;
        for (int i = 0; i < s->m_racers; i++)
            local |= (i < g_localCountA ? &slots[i] : 0)->m_210;
        if (local)
            a->m_mask |= 8;
        bool found = false;
        for (int i = 0; i < s->m_racers; i++) {
            int slot = pool[i].m_slot;
            for (int j = 0; j < s->m_showCars; j++) {
                if (Abs(((float *)((char *)g_feShowCars + 0x18A4 + j * 0x2470))[slot]) < g_streamNearDist) {
                    found = true;
                    break;
                }
            }
        }
        if (found)
            a->m_mask |= 0x80;
        if (g_clockState != 1)
            a->m_mask |= 0x10;
        if (((CAmbientSlots *)&g_soundMgr.m_pad47A0[256])->IsAnyAudible())
            a->m_mask |= 0x100;
        if (a->m_duckTime > g_worldTime)
            a->m_mask |= 0x200;
        if (a->m_3d3d || g_752D31 || g_752D30)
            a->m_mask = 0x800;
    }
    if (a->m_streamObj && *(int *)(a->m_streamObj + 0x24) == 11 && g_audioVolumeA > 0)
        a->m_mask |= 0x400;
    if (a->m_mask != oldMask)
        SelectStreamGroupLevels((SStreamGroupSet *)a);
}

// FUNCTION: 0x0013f840
// f12c 111 -> MATCH: (1) the outputs and the player slots are INDEXED by g (`set->m_out[g]`, `slots[g]`), only
// the level table is a walked pointer: with three walked pointers VC folds src into out (`sub ebp,edx`), with
// the compiler's own strength-reduced out/slot pointers src stays a separate (spilled) pointer as in the game;
// (2) the scanned definition through an int index `e`, not an entry pointer (lea/shl + [ecx+abs]); alone this
// moved `set` to EDX and cost the caller 0x13F610 (esc394), with (1) the convention stays EAX; (3) the picked
// definition is copied as one 8-byte SStreamGroupOut in each arm of `if (found)` (`mov ecx,[eax*4+defs]` /
// `mov eax,[eax*4+defs+4]`): a `sel` index or ternary scored 13, field stores 60.
// History (esc394 124 -> 111): the pick index chosen by an if/else into an int, the pointer walks advanced in the for header in the game's order src, g, out, slot. NOT KEPT then:the scanned entry as a byte offset `(tracks[k]*15+g)*12` read [off+abs] per field (the game's lea/shl ecx,2; [ecx+0x4191b8]) took this to 90 but moved `set` from EAX to EDX and lost the caller 0x13F610's MATCH (mov edx,ebx before the call); left: ours folds src into out + (src0 - out0) (`sub ebp,edx`, both strides 8) where the game keeps src in [esp+0x14], the entry pointer, AL/DL swap; an indexed pick read gave 106. Older note: the game indexes g_streamGroupDefs[tracks[k]*15+g] per access (shl-by-2 index in ECX, no entry pointer) and keeps n in memory with best/worst/found, a countdown 15 beside g, src pointer spilled; ours takes an entry pointer, swaps AL/DL in the mask loop and uses a sub-based pointer walk; tried: pointer walks, indexed, do-while, countdown beside g, n/best/worst/found declared together, decl order of bit/n)
// For each of the 15 stream groups picks, among the active tracks of the set, the one whose
// definition is exclusive and has the highest volume (else the quietest non-exclusive one), copies
// its level/volume to the set's output and re-arms the sound player's group slot.
void SelectStreamGroupLevels(SStreamGroupSet *set)
{
    char tracks[12];
    char n = 0, best = 0, worst = 0, found = 0;
    char bit;
    unsigned int mask = set->m_mask;
    for (bit = 0; bit < 12; bit++) {
        if (mask & (1 << bit))
            tracks[n++] = bit;
    }
    if (n == 0)
        return;
    SStreamGroupSlot *slots = (SStreamGroupSlot *)((char *)&g_soundMgr.m_player + 0x2644);
    const SStreamGroupLevel *src = g_streamGroupLevels;
    for (int g = 0, cnt = 15; cnt != 0; src++, g++, cnt--) {
        best = 0; worst = 0; found = 0;
        for (char k = 0; k < n; k++) {
            int e = tracks[k] * 15 + g;
            if (g_streamGroupDefs[e].exclusive) {
                if (g_streamGroupDefs[e].volume > g_streamGroupDefs[tracks[best] * 15 + g].volume)
                    best = k;
                found = 1;
            } else {
                if (g_streamGroupDefs[tracks[worst] * 15 + g].volume > g_streamGroupDefs[e].volume)
                    worst = k;
            }
        }
        // The definition's first two floats are the output pair (one 8-byte copy in the game).
        if (found)
            set->m_out[g] = *(const SStreamGroupOut *)&g_streamGroupDefs[tracks[best] * 15 + g];
        else
            set->m_out[g] = *(const SStreamGroupOut *)&g_streamGroupDefs[tracks[worst] * 15 + g];
        slots[g].level = src->master;
        slots[g].volume = src->volume;
        slots[g].out = &set->m_out[g];
        slots[g].m_0c = 0.1f;
        slots[g].m_10 = 0.1f;
    }
}

const char *GetGameBankName();
extern int g_reverbRoomApplied;         // 0x003EC254 (last lRoom sent to the DSP; -10001 = none)

// esc551: CMusicPlayer::SetMode as 0x13EA20 expands it: the `old == mode` test re-reads m_mode
// (`cmp [esi+0x5f8], edx`). Every other game copy compares the loaded `old` (0x14A2E `cmp eax, ecx`,
// 0x67905 `cmp eax, edi`, ...), so the shared header keeps `old == mode`.
static __forceinline void MusicSetModeReread(CMusicPlayer *mp, int mode)
{
    float fade;
    if (mode == 5 || mode == 4 || mode == 6)
        fade = g_sfxScaleD;
    else
        fade = g_sfxScaleC;
    int old = mp->m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    mp->m_paused = (mode == 5);
    mp->m_fade = fade;
    g_musicFlag_40FBAE = (mode == 5 || mode == 6);
    if (mp->m_mode == mode)
        return;

    mp->m_mode = mode;
    switch (old) {
    case 4:
        if (mode == 5 && mp->m_state != 13) {
            stopB = false;
            stopA = false;
        }
        // fall through
    case 1:
    case 2:
    case 3:
    case 5:
        if (mp->m_state != 1 || mode == 4) {
            if (stopA)
                mp->Func_155330();
            if (mp->m_mode != 3 && stopB) {
                if (mp->IsIdle() || !mp->IsReady()) {
                    mp->Restart();
                    restarted = true;
                }
                if (mp->m_d0)
                    mp->m_state = 11;
                else {
                    mp->Func_153230();
                    mp->m_state = 0;
                }
            }
        }
        break;
    }
    if (mp->m_mode == 4) {
        mp->Func_1552E0();
        if (!restarted && (!mp->m_538 || mp->m_566 || !mp->IsReady()))
            mp->Restart();
        mp->m_state = 0;
    }
}

// FUNCTION: 0x0013ea20
// esc551 MATCH (102 -> 0): SetMode through the TU-local MusicSetModeReread (compare re-reads m_mode, fade
// chosen before `old` is read), the real CgsIDToString in the harness (buf=EDI keeps `name` in EDI),
// dir[0x34]/path[0x40] (game slots +0x14/+0x48), `f10 | f0c` for the game's load order.
// (Older: esc549 210 -> 102: m_music.SetMode(5) (the header inline; the game works
// through esi = &m_music) instead of a hand expansion, the 1/255 product named (in one expression VC folded
// (1/255)*scale with the just-stored 0.0), strcpy(dir, "tracks\\") (two dword copies, no zero fill), buffer
// sizes from the game's slots (name 0x10 at +0x14, dir 0x30 at +0x24, path 0x44: frame 0x88; dir 0x34/path 0x30
// was worse), the stage-11 timer zeroed as a float; left: SetMode's `old == mode` test, which the game makes
// as `cmp [esi+0x5f8], edx` with 5 in EDX (a re-read of m_mode, shared header include/audio/musicplayer.h,
// not changed), and the path buffer's slot +4. Older note: structure, stage order, jump table, calls and ret 4 match; differs: frame 0x84 vs the game 0x88 (the game keeps dir[8] "tracks\\" as two dword copies and a different string-buffer layout), the game hoists edi=11 for `m_04 = 11` and the state-9/10 stores, and ours reloads m_3d28/run slightly differently; tried: 2 shapes of the m_3d28/m_3d2c tests)
// The staged audio prepare step (this on the stack, ret 4; called by CB3World::Prepare): switches the music
// player to mode 5, then runs the load stages 1..11 in turn (a state machine in m_04), returning true when
// the last stage is done and false whenever a stage is still busy or failed.
bool CAudioGame::Func_13EA20()
{
    CONV_STACK_THIS();
    bool run;
    if (g_raceState.f10 | g_raceState.f0c) {    // esc551: operand order = the game's load order (f0c into EAX)
        *((unsigned char *)this + 0x3D3C) = 0;
        g_sfxVolumeScale = 0.0f;
        g_audio4A1EF0 = 0.0f;
        // esc549: the 1/255 product named (in one expression VC folds (1/255)*scale with the just-stored 0.0)
        float vol = g_soundMgr.m_sfxVolume * (1.0f / 255.0f);
        g_soundMgr.SetSfxGains(vol * g_sfxVolumeScale);
        run = true;
        if (m_music.m_mode == 4)
            MusicSetModeReread(&m_music, 5);    // esc551: the header body with the re-read compare
    } else {
        run = false;
    }
    m_duckTime = 0.0f;
    *((unsigned char *)this + 0x3D3D) = 0;
    g_reverbRoomApplied = -10001;
    switch (m_04) {
    case 23:
    case 24:
    case 1:
        if (run && *(int *)((char *)&m_music + 0x5F0) != 23 && !m_music.Func_153BE0(5))
            return false;
        m_04 = 2;
    case 2:
        if (!((CMusicPlayerImpl *)&m_music)->Func_154460()) {
            ((CMusicPlayerImpl *)&m_music)->Func_1543B0();
            return false;
        }
        ((CTrackAudio *)&m_1150)->Func_14CDF0();
        if (g_game.IsShowingReplay() && !g_752D80)
            m_music.Func_155330();
        m_04 = 3;
    case 3:
        if (run && !m_sfx.LoadBanks(true))
            return false;
        m_04 = 4;
    case 4:
        if (!m_3d28 && run) {
            char dir[0x34];     // esc549: sizes from the game's slots (name +0x14, dir +0x24, frame 0x88)
            char name[0x10];
            char path[0x40];
            strcpy(dir, "tracks\\");    // esc549: two dword copies, no zero fill (game 0x13ECBA)
            CgsIDToString(*(const CgsID *)&g_raceState.f0c, name);
            strncat(dir, name, 2);
            strcat(dir, "\\");
            strncat(dir, name + 3, 2);
            strcat(dir, "_");
            strncat(dir, "v1", 2);
            strcat(dir, "\\");
            sprintf(path, "%ssound.awd", dir);
            m_3d28 = (int)g_soundMgr.m_banks.Load(path, 1, 0x1000);
            if (!m_3d28)
                return false;
        }
        if (run && !m_3d2c) {
            m_3d2c = (int)g_soundMgr.m_banks.Load(GetGameBankName(), 1, 0x1000);
            if (!m_3d2c)
                return false;
        }
        m_04 = 5;
    case 5:
        if (run)
            g_soundMgr.StopAll();
        *(int *)((char *)this + 0x3D38) = 0;
        ((CListenerSet *)((char *)&g_soundMgr.m_banks + 0x3C))->SetCount(m_08);
        m_04 = 6;
    case 6:
        m_04 = 7;
    case 7:
        m_04 = 8;
    case 8:
        if (run) {
            m_34c0 = 0.0f;
            m_34c4 = 0.0f;
        }
        m_04 = 9;
        return false;
    case 9:
        if (run && !m_1150.Func_14B600())
            return false;
        m_04 = 10;
    case 10:
        if (run && !((CAmbientSlots *)&m_1a90)->Reset())
            return false;
        m_04 = 11;
    case 11:
        *(float *)&m_3d30 = 0.0f;   // esc549: a float store (xorps; movss) like the timer's other writes
        g_audio3EBFD0 = 1.0f;
        if (run)
            g_game.IsShowingReplay();
        m_04 = 23;
        return true;
    }
    return false;
}

// FUNCTION: 0x0013f9c0
// The in-game bank for the current game mode (0 outside a race).
const char *GetGameBankName()
{
    if (g_game.current) {
        CGameModeTypes *mode = reinterpret_cast<CGameModeTypes *>(g_game.current->mode);
        int type = mode->GetType();
        int subType = mode->GetSubType();
        switch (type) {
        case 1:
            return g_bankElim;
        case 0:
        case 4:
            return g_bankSingle;
        case 3:
            return g_bankRoadRage;
        case 6:
            return g_bankCrash;
        default:
            switch (subType) {
            case 0:
                return g_bankSingle;
            case 1:
            case 2:
                return g_bankRoadRage;
            case 3:
            case 4:
            case 5:
                return g_bankCrash;
            }
        }
    }
    return 0;
}

// Engine-sound ducking: the vehicle sounds stay quiet until this world time (0x0040E12C).
// Really a field (+0xC) of g_vehicleAudioMgr (audio/vehicleaudiomgr.h) that is not declared there yet.
extern float g_engineDuckTime;

// m8s (50 forms, 2 holds): `int z = ..slot; m_slot = z ? z : z;` with `(z ? z : z)->m_68 = 1.0f` on the first arm's listener puts the replay arm's listener in
// EDX, as in the game, but the slot itself in EAX for EDX (also 2). The game's slot takes part in the EAX/ECX/EDX rotation, so one more
// value that leaves no instruction must take ECX between the two listener loads.
// m17s (20 forms, 2 holds): flags in both arms, a dead arm, pointer locals, equal arms 2-49.
// FUNCTION: 0x0013fa60  (NONMATCHING: the replay branch loads g_currentListener into ECX, the game EDX (the one !i/!r pair left); tried inverted if, a local, an inline SetLevel (per arm: 29), per-arm m_68+flags statements (2), a float level local per arm (2), ternaries, a real-shaped 0x17310 stand-in, replay-first order (11), flags before level (19), per-arm local pointers (2), bool replay local (2), raw-pointer store in one arm (2); suspect: CurrentListener access shape (g_soundMgr+0x530 cast vs a real member); best score 2; esc560: still 2: the stand-in 0x17310 in game/gameobj.cpp's MATCHing form, `!= 0`/bool/u64-local net test, direct/`== 0`/int replay tests, always-true `&zero`/`&replay` guards and conditions (the 0x1298B0 lever), xmmclobber --gp (no clobber difference), 900 s permuter (300 variants); the game's temporaries rotate ECX/EDX (zero stores at the top) and the replay arm falls through into the join, which takes ECX; f3d: still 2 with 20 more forms: `zero.x` / `(float)0` / a shared level local as the replay value, m_flags70 as a bit-field (one arm, both arms, m_flags6c too), `f = f | 0x20` with two CurrentListener() reads, pointer+flags locals, level setters as free inlines in both argument orders and as a member (one arm, both arms); duplicated tails (flags + m_18 + return per arm) do not merge (29), a switch on the bool 11, `= m_04` 10, the m_18 store between the flag load and store 13; f37a: still 2, but the mechanism is measured (build/agent_f37a/spec_13fa60_*.py): the two arm pointers are handed scratch registers round-robin (EAX, ECX, EDX) in IL order, and every scratch temp removed earlier shifts BOTH (no net block: EDX / EAX; no m_slot: ECX / EDX; no m_flow: EDX / EAX), the join's pointer and flags are always EAX / ECX. Ours gives consecutive registers (EAX, ECX), the game EAX, EDX: the game's IL has ONE more single-use scratch temp between the non-replay arm's pointer and the replay arm's pointer that leaves no instruction. Which constant an arm stores does not matter (swapped / 0.5f: same registers); SetListenerMuted(bool) and SetListenerLevel(float) free helpers per arm 2, ternary argument 22, replay arm returning early 28, m_18 first 43, `m_68 = m_18 = 0.0f` 30)
// m13s (57 builds, still 2, build/agent_m13s/i5.py `k3`): both arm pointers get the game's EAX / EDX when the slot byte AND the first arm's
// pointer are taken out of the rotation (`player > z ? z : z`, `l ? l : l`); the slot byte then sits in EAX instead of EDX, which are
// the two rows left. It would need EAX and ECX busy at its load. Second tests, dead arms, borders, dead nops between the arms: all 2.
// Stops the listener and binds the control to a player (the flow and slot only in network races).
bool C_vt_003AD188::Reset(int player)
{
    CVec3f zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    m_listener->m_velocity = zero;
    m_listener->m_flags6c |= 2;
    m_04 = 0.0f;
    if (*(const unsigned __int64 *)&g_raceState.f0c) {
        m_flow = &g_playerFlows[player];
        m_slot = g_raceState.racerPool[player].progress.slot;
    }
    m_0c = false;
    bool replay = g_game.IsShowingReplay();
    if (!replay)
        CurrentListener()->m_68 = 1.0f;
    else
        CurrentListener()->m_68 = 0.0f;
    CurrentListener()->m_flags70 |= 0x20;
    m_18 = 0.0f;
    return true;
}

// The network session's polymorphic part (+0x1B8 of g_session), slot 44 (+0xB0).
// TODO(header): CSnapSession is only a stub.
class CSessionSlots
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43();
    virtual bool IsSet();               // slot 44 (+0xB0)
};

// Camera-flow state ids that drive the listener from the flow's pose.
static const CgsID kFlowIdA = 0xBA38E6DCF8C737FFui64;
static const CgsID kFlowIdB = 0xBA38E82B9CC11F7Fui64;
static const CgsID kFlowIdC = 0xBA38E7C8878337FFui64;
static const CgsID kFlowIdD = 0xBA38E5FB73BF9888ui64;
static const CgsID kFlowIdE = 0xBA38E5FB73BFF1FFui64;
static const CgsID kFlowIdNone = 0x6D6123044330FCCFui64;

// TODO(header): CPlayerFlow's pose, inside m_context (+0x250): the orientation quaternion and the
// position of the flow camera.
#define FLOW_QUAT(f) (*(CQuat *)((char *)(f) + 0x270))
#define FLOW_POS(f)  (*(CVec4 *)((char *)(f) + 0x280))

// FUNCTION: 0x0013fb30 (i3a 16 -> 0 without a source change: the harness bodies of the listener ref's SetUp / SetFront read the vector
// like the game's instead of keeping its address, so the local matrix does not escape. h2h 46 -> 16: `pos += row[1] * 2.0f` written in each arm (VC merges the tails), not a shared
// `fwd` added once after the if. Left: the first arm's matrix copy, [eax+0x30] loaded early and [esp+0x60] stored after the subps;
// 600 generated forms no lower, build/agent_h2h/ls.py. This body scores 0 in the whole-program relink of the h1 snapshot, so the rest is
// the harness context: a sublink with audioengine + vehicle/* gives 15, plus render/radialblur or net/C_vt_003AC6E8 only the g_game
// register is left. `HARNESS-ORDER: drv-first` and a second user of the CVec4 operators in the harness: 16; h1h (no gain, 20 forms): the game skips ECX in the scratch rotation after ToMatrix. AssignRef for the m_0c store 50, m_0c before pos 52, flow as FLOW_POS(m_flow) 51, `m = &local` first 61 / last 70, the matrix by const ref 65, time first 74, an at-vector copy 114; Vec4Sub, a ref, m->row, AssignV and a quat ref are neutral. Only register choices: the game keeps `flow` in EDX and reloads m_flow into EAX after the m_0c store, pushes the operator-=/+= operands through EDX/ECX where we use ECX/EAX, g_session via ECX; needs HARNESS-LINK /d2:"-inlT56 -inlfcsw20" in the driver so the CVec4 operators stay out of line; tried: inline_depth(0) (inlines CMatrix= and *float out of line, worse), forceinline matrix copy, statement order of m_0c/pos, typed session local)
// Places the 3D-audio listener: from the camera flow's pose while it plays a fixed camera, else
// behind the player's car.
void C_vt_003AD188::Update()
{
    CPlayerFlow *flow = m_flow;
    if (!flow || !g_4D538C || !*(const unsigned __int64 *)&g_raceState.f0c)
        return;
    CState *state = flow->m_current;
    CgsID id;
    bool pose = false;
    if (!state) {
        id = kFlowIdNone;
    } else {
        id = state->m_id;
        if (id == kFlowIdA || id == kFlowIdB || id == kFlowIdC)
            pose = true;
        else if (id == kFlowIdD) {
            if (g_game.IsShowingReplay())
                pose = true;
        } else if (id == kFlowIdE)
            pose = true;
    }
    CVec4 pos;
    CMatrix local;
    CMatrix *m;
    float time;
    if (pose || g_752D80) {
        local = FLOW_QUAT(flow).ToMatrix();
        m = &local;
        pos.v = _mm_sub_ps(FLOW_POS(flow).v, local.row[2].v);
        m_0c = true;
        time = m_flow->m_c28;
        if (id == kFlowIdC && ((CSessionSlots *)*(void **)((char *)g_session + 0x1B8))->IsSet()) {
            pos.y = m_18 + pos.y;
            if (500.0f > pos.y)
                m_18 = m_18 + 1.0f;
        }
    } else {
        CCarEntity *car = (CCarEntity *)g_slotCars[m_slot].car;   // TODO(header): CSlotCar vs CCarEntity
        pos = car->GetPosition();
        if (*((char *)car + 0x210)) {
            local = FLOW_QUAT(flow).ToMatrix();
            m = &local;
            pos -= local.row[2];
            pos += local.row[1] * 2.0f;   // 0x3B1688 = 2.0 (was 0.5: esc615 behaviour fix)
        } else {
            m = car->m_matrix;
            pos -= m->row[2];
            pos += m->row[1] * 2.0f;
        }
        m_0c = false;
        time = g_audioTime;
    }
    CListenerRef *ref = (CListenerRef *)this;
    ref->SetUp((const CVec3f *)&m->row[2]);
    ref->SetFront((const CVec3f *)&m->row[1]);
    ref->Update((const CVec3f *)&pos, time);
}

// CSfxPlayer with its gains as named members. TODO(header): merge into audio/sfxplayer.h (padding at +0x01, +0x14, +0x20..+0x5C there).
// Real members matter: VC then knows that two of them never overlap, which is what lets the stores sink behind the pushes.
struct CSfxPlayerGains
{
    char  m_enabled;            // +0x00
    char  m_01;                 // +0x01
    char  pad02[2];
    int   m_voice;              // +0x04
    int   m_testVoiceA;         // +0x08
    int   m_testVoiceB;         // +0x0C
    int   m_10;                 // +0x10
    int   m_14;                 // +0x14
    int   m_18;                 // +0x18
    float m_testLevel;          // +0x1C
    float m_popup;              // +0x20 "Popup Message Volume" and so on: the names of Sound/HUD.cfg
    float m_position;           // +0x24
    float m_lap;                // +0x28
    float m_touch;              // +0x2C
    float m_slam;               // +0x30
    float m_slammed;            // +0x34
    float m_takenDown;          // +0x38
    float m_takenOut;           // +0x3C
    float m_crashEscape;        // +0x40
    float m_crashBonus;         // +0x44
    int   m_testTimer;          // +0x48
    int   m_4C;                 // +0x4C
    int   m_cooldown;           // +0x50
    int   m_54;                 // +0x54
    float m_shunt3D;            // +0x58
    float m_slam3D;             // +0x5C
    int   m_lastTick;           // +0x60
    int   m_tickCount;          // +0x64
    char  m_68;                 // +0x68
    char  m_busy;               // +0x69
    char  pad6A[0x78 - 0x6A];
    int   m_bankA;              // +0x78
    int   m_bankB;              // +0x7C
};

// FUNCTION: 0x0013fe10 (MATCH m34x 37 -> 0, plain C++: the gains as real members, no pointer array; the four addresses that get a register
// (+0x58 +0x5C +0x20 +0x24) are the ones set first, the voice fields are cleared after the gains. Older notes: k1a 39 unchanged, 136 whole-function forms (a gain struct with inlined setters, arrays): 259+; i3a 72 -> 39: the real registry and a native g_valueDB in the harness (72 -> 66), then ~2,300
// generated forms: the position gain stored last, the crash bonus gain with the other array elements (66 -> 39); every gain as a
// plain named pointer or through an inlined setter 111-260. h15a 84 -> 72 (~4200 climbed forms: which stores go through the array element and their order).
// Lead: twelve plain named pointers and no array give the game's homes (popup / shunt / slam / position in ECX / ESI / EDI / EBP,
// the other eight spilled to [esp]..[esp+0x1c]) but 83-142: the stores then schedule late as in the game, the pushes do not. h8a unchanged: 25 forms without the pointer array (reference setters, plain fields) 312-379;
//h2h 261 -> 84 (about 1000 generated forms, build/agent_h2h/ini.py, ini2.py, ini3.py): the eight
// message gains' addresses live in a stack array (the game's 0x20 frame, [esp]..[esp+0x1c]), each filled in the same statement as the store
// through it, `*(vol[i] = p) = v`; CONV_EXPOSE keeps the array in memory (without it VC promotes it to registers, 346-378). The other
// four addresses are named pointers. Left: the game stores +0x20, +0x44, +0x58, +0x5C, +0x24 last, between the pushes of the first
// RegisterFloat call; in that source order the element pointer moves from EDX to ECX here (118-145), so they are written earlier.
// Tried before: volatile array 148, plain array / named pointers 261, loop fill 377)
// Sets the message cue gains and registers them in the value database (Sound/HUD.cfg).
void CSfxPlayer::Init()
{
    CSfxPlayerGains *g = (CSfxPlayerGains *)this;
    g->m_bankA = 0;
    g->m_bankB = 0;
    g->m_cooldown = 0;
    g->m_54 = 0;
    g->m_14 = 0;
    g->m_testLevel = 1.0f;
    g->m_shunt3D = 0.8f;
    g->m_slam3D = 0.8f;
    g->m_popup = 0.2f;
    g->m_position = 0.8f;
    g->m_lap = 0.8f;
    g->m_touch = 0.8f;
    g->m_slam = 0.8f;
    g->m_slammed = 0.8f;
    g->m_takenDown = 1.0f;
    g->m_takenOut = 1.0f;
    g->m_crashEscape = 1.0f;
    g->m_crashBonus = 0.8f;
    g->m_voice = 0;
    g->m_testVoiceA = 0;
    g->m_testVoiceB = 0;
    g->m_01 = 0;
    g->m_busy = 0;
    g_valueDB->m_registry.RegisterFloat("Popup Message Volume", g_hudGroupGeneral, &g->m_popup, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Position Message Volume", g_hudGroupGeneral, &g->m_position, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Lap Message Volume", g_hudGroupGeneral, &g->m_lap, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Touch Message Volume", g_hudGroupGeneral, &g->m_touch, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slam Message Volume", g_hudGroupGeneral, &g->m_slam, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slammed Message Volume", g_hudGroupGeneral, &g->m_slammed, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Taken down Message Volume", g_hudGroupGeneral, &g->m_takenDown, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Taken out Message Volume", g_hudGroupGeneral, &g->m_takenOut, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Crash Escape Message Volume", g_hudGroupGeneral, &g->m_crashEscape, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Crash Bonus Message Volume", g_hudGroupGeneral, &g->m_crashBonus, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Lost Boost Segment Gain", g_hudGroupGeneral, &g_boostLossVolume, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Gained Boost Segment Gain", g_hudGroupGeneral, &g_boostGainVolume, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("3d Shunt Vol", g_hudGroupAggr, &g->m_shunt3D, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("3d Slam Vol", g_hudGroupAggr, &g->m_slam3D, g_hudCfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x00140110
// The in-game bank (m_channelA) and the front-end bank (m_channelB) are never loaded together:
// switching first releases the other one and fails, so the caller retries next frame.
// TODO(header): +0x01, +0x14, +0x54, +0x6A, +0x6B, +0x70 and +0x74 are fields inside CSfxPlayer's pads.
bool CSfxPlayer::LoadBanks(bool inGame)
{
    m_enabled = inGame;
    m_busy = 0;
    pad6A[0] = 0;
    m_countBusy = 0;
    pad6A[1] = 0;
    m_lastTick = 999;
    m_tickCount = 0;
    *(int *)pad14 = 0;
    *(int *)(pad6D + (0x74 - 0x6D)) = 2;
    pad01[0] = 0;
    m_testLevel = 0.0f;
    m_voice = 0;
    m_testVoiceA = 0;
    m_testVoiceB = 0;
    m_swooshAlt = true;
    if (inGame) {
        if (m_channelB) {
            g_soundMgr.m_banks.Unload((void *)m_channelB);
            m_channelB = 0;
            return false;
        }
        if (!m_channelA) {
            m_channelA = (int)g_soundMgr.m_banks.Load(GetGameBankName(), 1, 0x1000);
            if (!m_channelA)
                return false;
        }
    } else {
        if (m_channelA) {
            g_soundMgr.m_banks.Unload((void *)m_channelA);
            m_channelA = 0;
            return false;
        }
        if (!m_channelB) {
            m_channelB = (int)g_soundMgr.m_banks.Load(g_bankFrontEnd, 0, 0x2000);
            if (!m_channelB)
                return false;
        }
    }
    m_cooldown = 0;
    *(int *)(pad54) = 0;
    m_verticalStarted = false;
    m_started = false;
    m_backStarted = false;
    *(int *)(pad6D + (0x70 - 0x6D)) = -1;
    return true;
}

extern char g_mode_4D4C28[];            // 0x004D4C28 a game-mode rules object (CLink::mode)

// (mvploop61: a trap hit at every award cue; MVP-tested.) Harness-visible since esc59: it used to cost Play
// 0x141010 and StartTakeLoop 0x13F2C0 their match only because the driver's aligned caller held a CVec4 (EBX
// taken from 0x1C9E50 below Play, esc57); the game's caller 0x54700 realigns to 8, now CONV_ALIGN_NEED.
// FUNCTION: 0x001407b0
// The single PlayTakedownHit call is shared through a `hit:` label: d < 5 && d > level jumps to it
// with d, every other path sets d = level first (the game's `jg 97c; 97a: mov eax,edi`).
// The award/cue sound for a result kind (and, for kind 4, the takedown level from the award id).
// Kinds 9, 14 and 10-12 play one cue; kind 4 plays the takedown sting; then the award id picks the
// bonus cue chain (CASH/DING pairs by medal, speed-up, count cues). `this` in EAX, ret 0xC.
void CSfxPlayer::PlayAward(int kind, int award, int extra)
{
    switch (kind) {
    case 9:
        SfxPlayInline(m_channelA, 0x5370D087C0000000ui64, 1.0f, 1.0f, false, 0.0f);
        return;
    case 14:
        SfxPlayInline(m_channelA, 0xBEBB1CDB8DB40000ui64, 0.9f, 1.0f, false, 0.75f);
        return;
    case 4:
        if (award >= 0xAA && award <= 0xAE) {
            PlayTakedown(award - 0xAA);
            return;
        }
        if (award >= 0xAF && award <= 0xC2) {
            SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            g_engineDuckTime = g_worldTime + 0.5f;
            return;
        }
        {
            int level = 0;
            int d;
            if (award == 0x93)
                level = 0;
            else if (award == 0xA3 || award == 0x9F)
                level = 1;
            else if (award == 0xA4 || award == 0xA0)
                level = 2;
            else if (award == 0xA5 || award == 0xA1)
                level = 3;
            else if (award == 0xA6 || award == 0xA2)
                level = 4;
            if (g_session && g_game.Is370() && *(char **)((char *)g_session + 0x1B8) == g_mode_4D4C28) {
                int *other = *(int **)((char *)&g_raceState.racerPool[0] + 0x1150);
                d = *(int *)((char *)&g_raceState.racerPool[0] + 0x1138) - other[2];
                if (d > 0) {
                    if (d < 5) {
                        if (d > level)
                            goto hit;
                    } else {
                        if (d > 4) {
                            int l = d - 5;
                            PlayTakedown(l > 4 ? 4 : l);
                            return;
                        }
                        break;
                    }
                }
            }
            d = level;
        hit:
            PlayTakedownHit(d);
            return;
        }
    case 10:
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        break;
    case 11:
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 12:
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
        break;
    case 6:
        break;
    case 7:
        break;
    case 8:
        break;
    case 13:
        break;
    }
    switch (award) {
    case 0x38: case 0x3B: case 0x3E: case 0x41: case 0x46: case 0x4E: case 0x56: case 0x5E: case 0x77: case 0x7C:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.6f, 1.1224600076675415f, true, 0.25f);
        break;
    case 0x39: case 0x3C: case 0x3F: case 0x47: case 0x4F: case 0x57: case 0x5F: case 0x78: case 0x7D:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.7f, 1.189210057258606f, true, 0.25f);
        break;
    case 0x48: case 0x50: case 0x58: case 0x60: case 0x7E:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.8f, 1.2599200010299683f, true, 0.25f);
        break;
    case 0x83:
        PlaySpeedUp();
        return;
    case 0x88:
        SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
        g_engineDuckTime = g_worldTime + 0.5f;
        return;
    case 0xC5:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 0.9438700079917908f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0xC6:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0xC7:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0x71: case 0x72: case 0x73: case 0x74: case 0x75:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.3f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0xB9267F8F66000000ui64, 0.4f, 1.0f, true, 0.25f);
        if (extra >= 2)
            SfxPlayInline(m_channelA, 0xB9267F8F66000000ui64, 0.5f, 1.0f, true, 0.5f);
        if (extra == 3) {
            SfxPlayInline(m_channelA, 0xB9267F8F66000000ui64, 1.0f, 1.0f, true, 0.75f);
            return;
        }
        break;
    default:
        if (kind != 1 && kind != 2 && kind != 5 && kind != 6 && kind != 7 && kind != 8)
            break;
    case 0x37: case 0x3A: case 0x3D: case 0x40: case 0x45: case 0x4D: case 0x55: case 0x5D: case 0x76: case 0x7A: case 0x7B:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.5f, 1.0f, true, 0.25f);
        break;
    }
}

// FUNCTION: 0x00140d30
// The takedown hit, pitched up a semitone per level like PlayTakedown; the second hit is quieter.
// A level above 4 leaves the pitch unset (the original reads an uninitialised stack slot).
void CSfxPlayer::PlayTakedownHit(int level)
{
    float pitch;
    switch (level) {
    case 0:
        pitch = 1.0f;
        break;
    case 1:
        pitch = 1.12246f;
        break;
    case 2:
        pitch = 1.18921f;
        break;
    case 3:
        pitch = 1.25992f;
        break;
    case 4:
        pitch = 1.41421f;
        break;
    }
    SfxPlayInline(m_channelA, 0xBCB1BCEECD400000ui64, TakedownVolume(), pitch, false, 0.0f);          // TDOWN
    SfxPlayInline(m_channelA, 0xBCB1BCEECD400000ui64, TakedownVolume() * 0.5f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x00140fe0
void CSfxPlayer::PlayCount()
{
    if (!m_countBusy) {
        SfxPlayInline(0, 0x5B5CED8476000000ui64, 0.25f, 1.0f, false, 0.0f);   // COUNT
        m_countBusy = 2;
    }
}

// FUNCTION: 0x00141010
// Plays a sound by id from a bank (channel), or from any loaded bank when the channel is 0.
// `loop` picks the engine's player (0x1CD8D0) over the streamed one (0x1CD9F0); both mark the voice
// as a cue's (bit 4 of +0x37 / +0x31). `this` is unused (ret 0x18).
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CSoundParams params;
    if (channel)
        params.m_sound = FindBankSound((void *)channel, &id, 0);
    else
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = volume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitch;
        params.m_34 = fade;
        params.m_priority = 1;
        if (loop) {
            CVoice *voice = g_soundMgr.m_player.Play(&params);
            if (voice)
                voice->flags37 |= 0x10;
        } else {
            CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
            if (voice)
                voice->flags31 |= 0x10;
        }
    }
}

// FUNCTION: 0x00141150
// The takedown sting, pitched up a semitone per takedown level (2^(n/12)); 99 adds a third hit.
void CSfxPlayer::PlayTakedown(int level)
{
    float pitch = 1.0f;
    switch (level) {
    case 0:
        pitch = 1.0f;
        break;
    case 1:
        pitch = 1.12246f;
        break;
    case 2:
        pitch = 1.18921f;
        break;
    case 3:
        pitch = 1.25992f;
        break;
    case 4:
        pitch = 1.41421f;
        break;
    case 99:
        pitch = 1.0f;
        SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);   // TDOWNSP
        break;
    }
    SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x001412b0
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    if (ding) {
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        return;
    }
    g_engineDuckTime = g_worldTime + 0.25f;
    if (medal == 2)
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 0.94387f, false, 0.0f);   // MEDAL1
    else if (medal == 1)
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
    else if (medal == 0)
        SfxPlayInline(m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);     // MEDAL2
    else
        return;
    SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);         // SWOOSH
}

// FUNCTION: 0x00141370
void CSfxPlayer::PlayKbDelete()
{
    SfxPlayInline(m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);   // KBDEL
}

// FUNCTION: 0x001413a0
void CSfxPlayer::PlayKbMove()
{
    SfxPlayInline(m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);   // KBMOVE
}

// FUNCTION: 0x001413d0
void CSfxPlayer::PlayKbSelect()
{
    SfxPlayInline(m_channelB, 0x88077E0F66D38000ui64, 0.3f, 1.0f, false, 0.0f);   // KBSELECT
}

// FUNCTION: 0x00141400
void CSfxPlayer::Func_141400()
{
    if (!m_verticalStarted) {
        m_verticalStarted = true;
        if (m_enabled)
            SfxPlayInline(m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);    // VERTICAL
        else
            SfxPlayInline(m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141440
void CSfxPlayer::Func_141440()
{
    if (!m_started) {
        m_started = true;
        if (m_enabled)
            SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);    // SELECT
        else
            SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141480
void CSfxPlayer::Func_141480()
{
    if (!m_backStarted) {
        m_backStarted = true;
        if (m_enabled)
            SfxPlayInline(m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);    // BACK
        else
            SfxPlayInline(m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x001414c0
void CSfxPlayer::PlayGTurn()
{
    SfxPlayInline(m_channelB, 0x735FBF1658400000ui64, g_k387C04, 1.0f, false, 0.0f);   // GTURN
}

// FUNCTION: 0x001414f0
void CSfxPlayer::PlayRoadshow()
{
    SfxPlayInline(m_channelB, 0xB299CF5E2352B000ui64, 0.6f, 1.0f, false, 0.0f);   // ROADSHOW
}

// FUNCTION: 0x00141520
void CSfxPlayer::PlayGlobeHigh()
{
    SfxPlayInline(m_channelB, 0x722FC1FF9B963800ui64, 0.02f, 1.0f, false, 0.0f);   // GLOBEHIGH
}

// FUNCTION: 0x00141550
void CSfxPlayer::PlayResolve()
{
    SfxPlayInline(m_channelB, 0xB1364C0B2E8A8000ui64, 0.4f, 1.0f, false, 0.0f);   // RESOLVE
}

// FUNCTION: 0x00141580
void CSfxPlayer::PlayIconHilite()
{
    if (!m_busy) {
        m_busy = 5;
        SfxPlayInline(m_channelB, 0x7C84FEBD5F43FA40ui64, 0.4f, 1.0f, false, 0.0f);   // ICONHILITE
    }
}

// FUNCTION: 0x001415b0
void CSfxPlayer::PlayGSweep()
{
    SfxPlayInline(m_channelB, 0x733C0C755C900000ui64, 0.24f, 1.0f, false, 0.0f);   // GSWEEP
}

// FUNCTION: 0x001415e0
void CSfxPlayer::PlayGameMade()
{
    SfxPlayInline(m_channelB, 0x709430088FB41000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMEMADE
}

// FUNCTION: 0x00141610
void CSfxPlayer::PlayGameShut()
{
    SfxPlayInline(m_channelB, 0x709430F4887C8000ui64, 0.35f, 1.0f, false, 0.0f);   // GAMESHUT
}

// FUNCTION: 0x00141640
void CSfxPlayer::PlayJoinedGame()
{
    SfxPlayInline(m_channelB, 0x84108E6819EC2440ui64, 0.5f, 1.0f, false, 0.0f);   // JOINEDGAME
}

// FUNCTION: 0x00141670
void CSfxPlayer::PlayPlayerJoin()
{
    SfxPlayInline(m_channelB, 0xA6864CCE3352D480ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERJOIN
}

// FUNCTION: 0x001416a0
void CSfxPlayer::PlayPlayerLeft()
{
    SfxPlayInline(m_channelB, 0xA6864CCE3DFE6C00ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERLEFT
}

// FUNCTION: 0x001416d0
void CSfxPlayer::PlayGameStart()
{
    SfxPlayInline(m_channelB, 0x709430FF7FEBA000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMESTART
}

// FUNCTION: 0x00140610
// The cue of 0x140480 for the other cue sound: skipped while the cooldown (+0x50) runs or when neither
// car is a human player; the cue ducks the engine sounds and a human car's is played at half volume.
void CSfxPlayer::Func_140610(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    bool human = false;
    if (m_cooldown > 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) != 0 && *(int *)((char *)car->m_racer + 0x1920) != 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) == 0)
        human = true;
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &kCarPosCueB, 1);
    params.m_volume = *(float *)((char *)this + 0x5C);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    g_engineDuckTime = g_worldTime + g_k387C04;
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_priority = 2;
    params.m_pos.z = pos.z;
    if (human)
        params.m_volume = params.m_volume * 0.5f;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xBF;
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
    }
    m_cooldown = 30;
}


extern char g_mode_4D4C28[];            // 0x004D4C28 a game-mode rules object (CLink::mode)

// FUNCTION: 0x001401f0
// Per-frame tick of the cue player (this on the stack, ret 4): counts every cue's cooldown down, plays
// the delayed cue when +0x68 runs out, ages the sound-test voices (stopping them at zero) and announces
// players joining or leaving a lobby (session 0x4D4008 with the menu-flow event sink in its state).
void CSfxPlayer::Func_1401F0()
{
    g_rand4A1BE0.Int();
    if (g_session && *(char **)((char *)g_session + 0x1B8) == g_mode_4D4C28)
        PlayCountdownTick10(g_raceState.racerPool[0].progress.startTimer - g_raceState.racerPool[0].progress.time);
    int &cooldownA = m_cooldown;
    int &cooldownB = *(int *)pad54;         // +0x54
    if (cooldownA)
        cooldownA--;
    if (cooldownB)
        cooldownB--;
    if ((unsigned char)m_busy > 0)
        m_busy--;
    if (m_68) {
        m_68--;
        if (!m_68)
            SfxPlayInline(m_channelB, 0xA4F3B88DDAB40000ui64, 1.0f, 1.0f, false, 0.0f);
    }
    if (pad6A[0])
        pad6A[0]--;
    if (pad6A[1])
        pad6A[1]--;
    if (m_countBusy)
        m_countBusy--;
    int &timer14 = *(int *)pad14;
    if (timer14)
        timer14--;
    if (m_testLevel < 1.0f)
        m_testLevel += g_k3A69BC;
    if (m_testTimer) {
        m_testTimer--;
        CSound3DParams params;
        params.volume = m_testLevel;
        if (m_testVoiceA)
            ((CSound3D *)m_testVoiceA)->SetParams(&params);
        if (m_testVoiceB)
            ((CSound3D *)m_testVoiceB)->SetParams(&params);
        if (!m_testTimer) {
            if (m_testVoiceA) {
                m_testVoiceA->Stop();
                m_testVoiceA = 0;
            }
            if (m_testVoiceB) {
                m_testVoiceB->Stop();
                m_testVoiceB = 0;
            }
        }
    }
    m_verticalStarted = false;
    m_started = false;
    m_backStarted = false;
    if ((void *)g_session == (void *)&g_frontEnd && g_menuFlow.m_current) {
        struct Id { unsigned lo, hi; };
        const Id id = *(const Id *)((char *)g_menuFlow.m_current + 8);
        if (id.lo == 0xF8506AFE && id.hi == 0x94414018) {
            int &lastPlayers = *(int *)(pad6D + (0x70 - 0x6D));
            if (lastPlayers != g_netSession.m_numPlayers) {
                if (lastPlayers == -1) {
                    lastPlayers = g_netSession.m_numPlayers;
                    return;
                }
                if (g_netSession.m_numPlayers < lastPlayers) {
                    if (g_netSession.m_numPlayers == 0)
                        PlayGameShut();
                    else
                        PlayPlayerLeft();
                } else {
                    PlayPlayerJoin();
                }
                lastPlayers = g_netSession.m_numPlayers;
            }
        }
    }
}

// FUNCTION: 0x00140480
// A positional cue for two cars: skipped while the previous one runs (+0x54) or when neither car is a
// human player (racer kind 0); a human car's cue also ducks the engine sounds for a moment.
void CSfxPlayer::Func_140480(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    bool human = false;
    if (*(int *)((char *)this + 0x54) > 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) != 0 && *(int *)((char *)car->m_racer + 0x1920) != 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) == 0)
        human = true;
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &kCarPosCue, 1);
    params.m_volume = *(float *)((char *)this + 0x58);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_priority = 2;
    params.m_pos.z = pos.z;
    if (human)
        g_engineDuckTime = g_worldTime + g_k387C04;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xBF;
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
    }
    *(int *)((char *)this + 0x54) = 30;
}


// FUNCTION: 0x00141700
void CSfxPlayer::Func_141700(CCarEntity *other, CCarEntity *car)
{
    Func_140480(car->GetPosition(), other, car);
}

// FUNCTION: 0x00141750
void CSfxPlayer::PlayMulti()
{
    SfxPlayInline(m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);   // MULTI
}

// FUNCTION: 0x00141780
void CSfxPlayer::PlayNMulti()
{
    SfxPlayInline(m_channelA, 0x9B19A72E3AF40000ui64, 1.0f, 1.0f, false, 0.0f);   // NMULTI
}

// FUNCTION: 0x001417b0
void CSfxPlayer::PlaySteal()
{
    SfxPlayInline(m_channelA, 0xB929D77B9C000000ui64, 1.0f, 1.0f, false, 0.0f);   // STEAL
}

// FUNCTION: 0x001417e0
void CSfxPlayer::PlayCashBonus()
{
    if (!m_busy) {
        SfxPlayInline(m_channelA, 0x59515DBEAC000000ui64, 1.0f, 1.0f, false, 0.0f);   // CASH
        m_busy = 1;
    }
}

// FUNCTION: 0x00141810
void CSfxPlayer::PlayHBreak()
{
    if (!m_busy) {
        SfxPlayInline(m_channelA, 0x769034D7F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // HBREAK
        m_busy = 1;
    }
}

// FUNCTION: 0x00141840
void CSfxPlayer::PlayCBreak()
{
    SfxPlayInline(m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // CBREAK
}

// FUNCTION: 0x00141870
void CSfxPlayer::PlaySpeedUp()
{
    SfxPlayInline(m_channelA, 0xB894EB49168A0000ui64, 1.0f, 1.0f, false, 0.0f);   // SPEEDUP
}

// FUNCTION: 0x00140ef0
// The boost bar's loss cue (BOOSTLOSS from the in-game bank, at its own volume and the sound's own rate).
void CSfxPlayer::PlayBoostLoss()
{
    static const CgsID id = 0x5585572C7804B600ui64;     // BOOSTLOSS
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &id, 0);
    if (params.m_sound) {
        params.m_volume = g_boostLossVolume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        if (voice)
            voice->flags37 |= 0x10;
    }
}

// FUNCTION: 0x00140df0
// The boost bar's second cue (id 0x558557275C523400, name unknown), played twice at g_boostGainVolume.
void CSfxPlayer::PlayBoostGain()
{
    static const CgsID id = 0x558557275C523400ui64;
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &id, 0);
    if (params.m_sound) {
        params.m_volume = g_boostGainVolume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->flags37 |= 0x10;
            voice = g_soundMgr.m_player.Play(&params);
            if (voice)
                voice->flags37 |= 0x10;
        }
    }
}
