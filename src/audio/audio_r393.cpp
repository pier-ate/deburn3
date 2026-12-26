// audio_r393. Part of C_vt_003AD188.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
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

// The file's own constants, in the game's order (row 393 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTakeDuckLevel   = 0.08f;
const float krTakeLoopSeconds = 3.0f;

// (q18x) The length of the take loop's fade is a plain variable, so the point where it starts is worked out at start-up.
float g_audio3EC22C = 2.0f;                                             // 0x003EC22C
extern const float krTakeFade = krTakeLoopSeconds - g_audio3EC22C;      // 0x005A8558 1

// (q18x) [track * 15 + group] for the twelve tracks. The last two tracks' rows, from 0x004198B8, take a volume from a variable: they are filled at
// start-up (0x2BC0F0; zeros in the image but for the first level).
extern float g_duckedGroupVolumeA, g_duckedGroupVolumeB;
SStreamGroupDef g_streamGroupDefs[180] = {               // 0x004191B0
    { 1.0f, 0.4f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.25f, 0 }, { 1.0f, 0.5f, 0 },
    { 1.0f, 0.45f, 0 }, { 1.0f, 0.1f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.2f, 0 }, { 1.0f, 0.6f, 0 }, { 1.0f, 0.35f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 0.9f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 2.0f, 1 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.45f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 1 }, { 1.0f, 3.0f, 1 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.1f, 1 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.45f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.4f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 0.95f, 0 }, { 1.0f, 0.9f, 1 }, { 1.0f, 0.45f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 0.7f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.45f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 0.6f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.6f, 0 }, { 1.0f, 0.15f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 0.25f, 0 }, { 1.0f, 2.0f, 1 }, { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 1 }, { 1.0f, 0.25f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.8f, 0 }, { 1.0f, 1.0f, 1 },
    { 1.0f, 0.3f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeB, 0 }, { 1.0f, 1.0f, 1 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 1 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
};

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

// (p9x) The file's initialised globals 0x3EC22C-0x3EC26C in the game's order: the compiler lays them out as defined.
// The in-game sound banks, one per kind of event (0x003EC230-0x003EC23C).
const char *g_bankSingle   = "sound\\single.awd";     // 0x003EC230
const char *g_bankRoadRage = "sound\\roadrage.awd";   // 0x003EC234
const char *g_bankCrash    = "sound\\crash.awd";      // 0x003EC238
const char *g_bankElim     = "sound\\elim.awd";       // 0x003EC23C
float g_streamNearDist = 10.0f;                       // 0x003EC240
float g_duckedGroupVolumeA = 0.4f;                    // 0x003EC244 (q18x: read only by g_streamGroupDefs' start-up function; the names are guesses)
float g_duckedGroupVolumeB = 0.4f;                    // 0x003EC248
int g_audio3EC24C = -1;                               // 0x003EC24C
int g_reverbRoom = -5000;                             // 0x003EC250: the room level the reverb is easing towards
extern int g_reverbRoomApplied;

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
    *(float *)&m_3d30 = krTakeLoopSeconds;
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
            if (*timer >= krTakeFade) {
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
        if (*timer >= krTakeFade)
            v = 1.0f - (*timer - krTakeFade) / g_audio3EC22C;
        else
            v = *timer / krTakeFade;
        float smooth = 0.0f;
        if (!(0.0f > v)) {
            if (v >= 1.0f)
                smooth = 1.0f;
            else
                smooth = (3.0f - v * 2.0f) * v * v;
        }
        g_audio3EBFD0 = LerpF(1.0f, krTakeDuckLevel, smooth);
        *timer = *timer - (float)g_audio4D53AC * g_timeStep;
    }
    if (m_3d34 && ((CSoundHandle *)m_3d34)->IsActive() && *timer <= 0.0f) {
        ((CSoundHandle *)m_3d34)->Stop();
        m_3d34 = 0;
    }
}

#define g_audioVolumeA IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5 (percent)
#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18 (+0x18 of the entity manager; 1 = running)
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
#include "core/startvalue.h"
int g_audio3EC970 = -1;                                  // 0x003EC970