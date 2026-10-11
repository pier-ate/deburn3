// Front-end screen C_vt_003ABED4 (g_screenMgr+0x18F0), the custom-soundtrack selection screen
// (config/tu_split.csv tu 227, 0x83500-0x84E1F, .CRT$XCU segment 212..218: headers H1 H2 H3 H5 H4
// H6). The row's boundaries are wrong in places: 0x84320 and 0x84330 are the middle of Slot0
// (0x84260..0x8456F, 784 bytes), whose tail has the sound cues. Slot0's vtable entry is 0x84260,
// Slot1's 0x848A0. Not yet decompiled: Activate (0x83500), the layout (0x837F0, 2663 bytes),
// Slot0 and 0x84570.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"
#include "audio/musicplayerdata.h"
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "input/options.h"            // g_sfxAltMixer
#include "cg1/wstring.h"
#include "core/maths.h"
#include "core/vec4.h"

extern const int g_soundtrackModeTextIds[2];     // 0x00391850 (.rdata, indexed by the soundtrack mode 0/1)
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen);
void __stdcall RestartSongPreview(C_vt_003ABED4 *screen, int song);
extern const int g_songChoiceTextIds[4];        // 0x00391840 (.rdata, text ids by song choice)
extern UTF16 g_lineBreak[2];                    // 0x003EAFE0 (.data, the line break)
int SongFlagsToChoice(unsigned flags);
void Func_837F0(C_vt_003ABED4 *screen);         // 0x837F0 (this=ESI; the layout, not yet decompiled)

// FUNCTION: 0x00083500 (NONMATCHING the inlined SetMode(3) (same allocation failure as Slot1 0x848A0) takes the registers: this goes to the stack ([ebp+8], the original keeps it in EBX and puts the constant 3 in ESI) and the frame is `and esp,-8` where the game has -16; without the SetMode call this arrives in EBX; tried: direct call from HarnessEntry, noinline caller helper, CVec4 locals in the FadeTo/layout stand-ins, SS_R7B stand-ins, mode local / if-else forms)
// Entering the soundtrack screen: sets up the caption, the hints and the fader, switches the music
// player to mode 3 and starts the preview of the current soundtrack.
bool C_vt_003ABED4::Activate()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    m_9B8 = (int)&g_musicPlayer;
    m_9BC = (int)((char *)&g_musicPlayer + 0x4E4);
    int mode;
    if (g_options.m_3A) {
        m_9C0 = 2;
        mode = 1;
    } else {
        m_9C0 = 1;
        mode = 0;
    }
    m_93C = *(int *)g_musicPlayer.m_534;
    m_938 = 0;
    if (g_sfxAltMixer) {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x184]);
        g_widgetMgr.m_w0D80.Func_D4700(g_soundtrackModeTextIds[mode], 0, 0xF);
    } else {
        g_widgetMgr.m_w0A98.SetText(0xE, (const unsigned short *)&g_musicPlayer.m_4ec[4]);
        g_widgetMgr.m_w0D80.Func_D4700(g_soundtrackModeTextIds[mode], 0, 3);
    }
    C_vt_003AB4F0 &fader = g_widgetMgr.m_w0000;
    int layer = fader.m_layer;
    fader.m_64 = g_feFlag_55927D;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 9;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feHeapLayers[layer + 2].mode = 0x10;
    g_feHeapLayers[layer + 1].mode = 8;
    fader.FadeTo(fader.m_64 ? 1.0f : 0.8f);
    fader.Update();
    g_widgetMgr.m_w0A7C.Refresh();
    g_musicPlayer.SetMode(3);
    SelectSoundtrack(((CMusicPreset *)m_9BC)->m_50, this);
    RestartSongPreview(this, m_938);
    Func_837F0(this);
    return true;
}

void ApplySongOptions();                                     // 0x84DD0
void __stdcall NextSoundtrack(C_vt_003ABED4 *screen);       // 0x84BA0
void __stdcall ApplySoundtrackFlags(C_vt_003ABED4 *screen); // 0x84CF0
void __stdcall Func_84570(C_vt_003ABED4 *screen);

// True when any connected pad has just pressed menu button `button` (the inlined pad loop).
// `any` is cleared by the caller before the pads are fetched (the game zeroes BL ahead of GetPads).
static __forceinline bool AnyPadJustPressed(int button)
{
    CPad *pads[kNumPads];
    bool any = false;
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p) {
            CPadDevice *d = p->device;
            bool v = false;
            if (d->connected)
                v = d->JustPressed(button);
            any |= v;
        }
    }
    return any;
}

// FUNCTION: 0x00084260
// Per-frame update of the soundtrack screen: accept/back leave it, up/down pick the song, left/right
// the song's setting, the shoulder buttons switch soundtrack or the mode.
void C_vt_003ABED4::Slot0()
{
    CONV_ALIGN_NEED();
    int style = 0xF;
    if (g_feScreenPhase != 5)
        return;
    if (g_race.input.MenuAccept(0)) {
        g_options.m_3A = (m_9C0 == 2);
        ApplySoundtrackFlags(this);
        *(int *)((char *)&g_musicPlayer + 0x568) = m_93C;   // 0x411B50
    } else if (g_race.input.MenuBack(0)) {
        ApplySongOptions();
    } else {
        if (AnyPadJustPressed(18)) {
            g_sfx.Func_141440();
            NextSoundtrack(this);
            return;
        }
        if (!((CSoundtrackInfo *)m_9BC)->m_54)
            style = 3;
        if (AnyPadJustPressed(19)) {
            if (m_9C0 == 1) {
                m_9C0 = 2;
                g_widgetMgr.m_w0D80.Func_D5DA0(0x3000010A, 0, style);
            } else {
                m_9C0 = 1;
                g_widgetMgr.m_w0D80.Func_D5DA0(0x2800010A, 0, style);
            }
        }
        if (g_race.input.MenuUp(0)) {
            if (m_938 > 0) {
                m_938--;
                RestartSongPreview(this, m_938);
                Func_84570(this);
            }
            return;
        }
        if (g_race.input.MenuDown(0)) {
            if ((unsigned)m_938 < ((CMusicPreset *)m_9BC)->count - 1) {
                m_938++;
                RestartSongPreview(this, m_938);
                Func_84570(this);
            }
            return;
        }
        if (!((CSoundtrackInfo *)m_9BC)->m_54)
            return;
        if (g_race.input.MenuLeft(0)) {
            int c = SongFlagsToChoice(m_95C);
            do {
                if (c == 0)
                    c = 4;
                c--;
            } while (!SetSongChoice(m_938, c));
        }
        if (g_race.input.MenuRight(0)) {
            int c = SongFlagsToChoice(m_95C);
            do {
                c++;
                if (c == 4)
                    c = 0;
            } while (!SetSongChoice(m_938, c));
        }
        Func_84570(this);
        return;
    }
    g_feScreenPhase = 3;
    g_fe_557A68 = 3;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    PlayFeStartSound();
}

// FUNCTION: 0x000848a0
// (matched in m18 by the general SetMode body in audio/musicplayer.h; the old 5-copy SetMode kept a zero in EDI)
// Leaving the screen: stop the soundtrack preview and restore the normal music mode.
void C_vt_003ABED4::Slot1()
{
    m_9B8 = 0;
    g_musicPlayer.SetMode(1);
}

enum { SONG_FLAG_MASK = 0xF, CHOICE_ALL = 0, CHOICE_MENUS = 1, CHOICE_RACE = 2, CHOICE_NONE = 3 };

// FUNCTION: 0x000849d0 SongFlagsToChoice
// Which of the four settings a song's flags (bits 1, 2, 4) correspond to.
int SongFlagsToChoice(unsigned flags)
{
    switch (flags & 7) {
    case 1:
        return CHOICE_MENUS;
    case 4:
        return CHOICE_RACE;
    case 7:
        return CHOICE_ALL;
    }
    return CHOICE_NONE;
}

// FUNCTION: 0x00084a00 SetSongChoice
// Applies a setting to a song: the flags go to the song's entry and to the selection. A song
// whose bit 3 is set can't be turned off.
bool C_vt_003ABED4::SetSongChoice(int song, int choice)
{
    unsigned char flags = (unsigned char)m_95C;
    CMusicPreset preset = g_musicPreset;
    flags &= 0xF8;
    switch (choice) {
    case 0:
        flags |= 7;
        break;
    case 1:
        flags |= 1;
        break;
    case 2:
        flags |= 4;
        break;
    case 3:
        if (flags & 8)
            return false;
        break;
    }
    unsigned *entryFlags = &preset.entries[song].flags;
    *entryFlags = (*entryFlags & ~SONG_FLAG_MASK) | flags;
    m_95C = flags;
    return true;
}

// FUNCTION: 0x00084dd0 ApplySongOptions  (NONMATCHING: the game keeps the count in ESI and loads the saved byte before the entry; tried: count local, byte local first)
// Copies the saved per-song flags (the first bytes of the options block) into the table.
void ApplySongOptions()
{
    CMusicPreset preset = g_musicPreset;
    const unsigned char *saved = (const unsigned char *)&g_options;
    for (unsigned i = 0; i < preset.count; i++)
        preset.entries[i].flags = (preset.entries[i].flags & ~SONG_FLAG_MASK) | saved[i];
}

// FUNCTION: 0x00084a80
// Restarts the soundtrack preview on `song` and queues the resume of the stream.
void __stdcall RestartSongPreview(C_vt_003ABED4 *screen, int song)
{
    CONV_STACK(song);
    CONV_STACK(screen);
    ((CMusicPlayer *)screen->m_9B8)->Stop();
    ((CMusicPlayerImpl *)screen->m_9B8)->Func_1537C0(song);
    ((CSoundtrackInfo *)screen->m_9BC)->GetSong(song, (CMusicEntry *)&screen->m_944[4], 0, 0);
    CMusicPlayer *player = (CMusicPlayer *)screen->m_9B8;
    if (player->m_554 != -1) {
        player->m_566 = true;
        player->m_564_0 = true;
        if (player->m_538) {
            if (*(int *)((char *)player + 0x544) == 6)
                player->Func_153230();
        } else {
            ((CMusicPlayerImpl *)player)->m_stream.Resume();
        }
    }
}

// FUNCTION: 0x00084b10 (NONMATCHING: the game spills [m_9B8] to the argument slot [esp+0x10] right after Stop but still reloads m_9B8 for both later uses; ours reloads the spill for the m_9BC store; tried: player local used for the call, for the 0x4E4 store, declaration order; m35: both uses re-read screen->m_9B8 loses the spill entirely (ecx/edx swap), call via player + store re-read: spill used by the call instead. The game's spill is dead)
// Selects soundtrack `index` (0 = the built-in one) into the screen's preset copy and starts it.
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen)
{
    ((CMusicPlayer *)screen->m_9B8)->Stop();
    CMusicPreset *preset = (CMusicPreset *)&screen->m_960;
    CMusicPlayerImpl *player = (CMusicPlayerImpl *)screen->m_9B8;
    if (index < 1) {
        *preset = g_musicPreset;
    } else {
        ((CSoundtrackInfo *)preset)->Load(index - 1);
        preset->m_50 = index;
    }
    if (*(int *)&screen->m_960[4]) {
        ((CMusicPlayerImpl *)screen->m_9B8)->Func_1535C0(preset, 0, screen->m_9C0);
        screen->m_9BC = (int)((char *)player + 0x4E4);
    } else {
        screen->m_9BC = (int)preset;
    }
}

void __stdcall Func_84570(C_vt_003ABED4 *screen);      // 0x84570 (ret 4; not yet decompiled)

// The game expands SongFlagsToChoice (0x849D0) into 0x84570.
static __forceinline int SongChoiceInline(unsigned flags)
{
    switch (flags & 7) {
    case 1:
        return 1;
    case 4:
        return 2;
    case 7:
        return 0;
    }
    return 3;
}

// The line break is appended with the header-inline string helpers (the game expands it at both sites).
static __forceinline void AppendLineBreak(UTF16 *s)
{
    while (*s != 0)
        s++;
    WStrCpy(s, g_lineBreak);
}

// FUNCTION: 0x00084570 (NONMATCHING structure and frame (and esp,-16; sub esp,0x64) match; ours homes song/line1 in EDI/EBX where the game has EBX/EDI, IntToWStr stand-in takes value in EDX, and the game strcat/WStrCpy of the separator is expanded with a different shape; tried: WStrCat calls, WStrLen idx form, forceinline pointer-walk helper, inline WStrCat stand-in (becomes cdecl), row load order, unsigned char flags)
// Refreshes the three visible rows of the soundtrack list (the selected song m_938 and its
// neighbours): the row number, the "album/title/artist" lines, the second line with the song's
// menu/race setting, and the row colour fading out with the distance from the selected row.
__declspec(noinline) void __stdcall Func_84570(C_vt_003ABED4 *screen)
{
    char *base = (char *)screen;
    for (int i = 0; i < 3; i++) {
        UTF16 *number = (UTF16 *)(base + 0x04 + 6 * i);
        UTF16 *line1 = (UTF16 *)(base + 0x110 + 0x100 * i);
        UTF16 *line2 = (UTF16 *)(base + 0x580 + 0x40 * i);
        int song = screen->m_938 + i - 1;
        CSoundtrackInfo *info;
        if (song < 0 || (unsigned)song >= (info = (CSoundtrackInfo *)screen->m_9BC)->m_songCount) {
            *number = 0;
            void *row = *(void **)(base + 0x92C + 4 * i);
            *line1 = 0;
            *line2 = 0;
            if (row) {
                CVec4 clear;
                clear.x = 0.0f;
                clear.y = 0.0f;
                clear.z = 0.0f;
                clear.w = 0.0f;
                *(CVec4 *)((char *)row + 0x10) = clear;
            }
            continue;
        }
        IntToWStr(number, song + 1, 0, 0);
        CMusicEntry entry;
        if (((CSoundtrackInfo *)screen->m_9BC)->m_54) {
            ((CSoundtrackInfo *)screen->m_9BC)->GetSong(song, &entry, 0, 0);
            WStrCpy(line1, g_textBank->strings[entry.albumId]);
            AppendLineBreak(line1);
            WStrCat(line1, g_textBank->strings[entry.titleId]);
            AppendLineBreak(line1);
            WStrCat(line1, g_textBank->strings[entry.artistId]);
            WStrCpy(line2, g_textBank->strings[g_songChoiceTextIds[SongChoiceInline(*(unsigned char *)&entry.flags)]]);
        } else {
            WStrCpy(line1, g_lineBreak);
            ((CSoundtrackInfo *)screen->m_9BC)->GetSong(song, &entry, line1 + 1, 0x20);
            *line2 = 0;
        }
        CVec4 color;
        float a = kVec4One - AbsInt(i - 1) * 0.4f;
        color.x = kVec4One;
        color.y = kVec4One;
        color.z = kVec4One;
        color.w = a;
        void *row = *(void **)(base + 0x92C + 4 * i);
        if (row)
            *(CVec4 *)((char *)row + 0x10) = color;
    }
}

// FUNCTION: 0x00084ba0 (NONMATCHING the body's instructions follow the original but ours gets an `and esp,-8` frame (sub esp,0x5c, screen in [ebp+8]) and a rotated loop entry (jmp to the loop test) where the game has a plain 0x58-byte frame and a top-tested do-while; the frame disappears without the do-while back edge; tried: do/while, for(;;)+break, named preset.count, stand-in CVec4 for 0x84570, ALIGN_UNTRUSTED_CALL in the driver)
// Steps to the next soundtrack that has songs (wrapping to the built-in one), selects it, restarts
// the preview and refreshes the soundtrack name in the caption widget.
void __stdcall NextSoundtrack(C_vt_003ABED4 *screen)
{
    int index = screen->m_93C;
    CMusicPreset preset;
    do {
        int count = *(int *)((char *)screen->m_9B8 + 0x558);
        index++;
        if (index >= count) {
            preset = g_musicPreset;
            index = 0;
        } else if (index < 1) {
            preset = g_musicPreset;
        } else {
            ((CSoundtrackInfo *)&preset)->Load(index - 1);
        }
    } while (*(int *)((char *)&preset + 4) == 0);
    if (index != screen->m_93C) {
        screen->m_93C = index;
        *(int *)((char *)screen + 0x938) = 0;
        SelectSoundtrack(index, screen);
        RestartSongPreview(screen, *(int *)((char *)screen + 0x938));
        g_widgetMgr.m_w0A98.Release();
        CSoundtrackInfo *info = (CSoundtrackInfo *)screen->m_9BC;
        int style;
        if (info->m_54) {
            g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x184]);
            style = 0xF;
        } else {
            g_widgetMgr.m_w0A98.SetText(0xE, info->m_name);
            style = 3;
        }
        CFeWidget *prompt = &g_widgetMgr.m_w0D80;
        if (screen->m_9C0 == 1) {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x2800010A, 0, style);
        } else {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x3000010A, 0, style);
        }
    }
    Func_84570(screen);
}

// FUNCTION: 0x00084cf0 (NONMATCHING only the tail: the game keeps the screen in ECX and builds the 1/2 mode in EAX (xor eax,eax; setne al), ours swaps ECX/EAX; tried: local player, ternary, bool local, song local first)
// Fills the song flag bytes of g_options from the chosen soundtrack (the game's table copy, or the
// custom soundtrack's per-song info from the dashboard), then restarts the player in the mode the
// saved option selects. Screen on the stack (ret 4).
void __stdcall ApplySoundtrackFlags(C_vt_003ABED4 *screen)
{
    CMusicPreset preset = g_musicPreset;
    unsigned char *saved = (unsigned char *)&g_options;
    CMusicEntry e;
    for (unsigned i = 0; i < preset.count; i++) {
        if (*(unsigned char *)&preset.m_54) {
            e = preset.entries[i];
        } else {
            XGetSoundtrackSongInfo(preset.m_00, i, (PDWORD)&e.m_00, (PDWORD)&e.m_04, 0, 0);
            e.titleId = 0xF90;
            e.artistId = 0xF90;
            e.albumId = 0xF90;
        }
        saved[i] = (unsigned char)e.flags;
    }
    ((CMusicPlayerImpl *)screen->m_9B8)->m_548 = (saved[0x3A] != 0) + 1;
    ((CMusicPlayerImpl *)screen->m_9B8)->Func_1539B0(*(int *)((char *)screen + 0x938));
}
