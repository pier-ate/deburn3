// The soundtrack screen (CB3MyBurnoutSettingsEATraxPage, g_screenMgr+0x18F0): choose the game's songs or a custom soundtrack, listen to
// each song, and set for each whether it plays in the menus, in races, in both or never.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// The file's own constants, in the game's order: the tables and texts further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants229(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"
#include "audio/musicplayerdata.h"
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "input/options.h"            // g_musicUsesStreamObj
#include "cg1/wstring.h"
#include "cg1/fenode.h"                 // FeTextCellSize, FeGetIconSize
#include "frontend/fedraw.h"            // DrawFeIcon
#include "frontend/feicons.h"           // g_graphicsManager.m_font
#include "frontend/fecommon.h"          // g_frontEndShared.m_white
#include "core/maths.h"
#include "core/vec4.h"
#include "render/graphicsmgr.h"

extern const int g_soundtrackModeTextIds[2];     // 0x00391850 button prompts (not texts): songs in order / at random
void __stdcall SelectSoundtrack(int index, CB3MyBurnoutSettingsEATraxPage *screen);
void __stdcall RestartSongPreview(CB3MyBurnoutSettingsEATraxPage *screen, int song);
extern const int g_songChoiceTextIds[4];        // 0x00391840 (.rdata, text ids by song choice)
extern UTF16 g_lineBreak[2];                    // 0x003EAFE0 (.data, the line break)
int SongFlagsToChoice(unsigned flags);
void LayoutSongList(CB3MyBurnoutSettingsEATraxPage *screen);   // 0x837F0
void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen);   // 0x84570 (defined below)

static __forceinline void ResetSoundtrackFader()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = CB3BackgroundComponent::STYLE_DARK_MIDDLE;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
}
#include "frontend/fetextures.h"        // g_feSelectArrowTexture

// FUNCTION: 0x00083500
// Entering the soundtrack screen: sets up the caption, the hints and the fader, silences the menu music
// and starts the preview of the current soundtrack.
bool CB3MyBurnoutSettingsEATraxPage::Activate()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_player = &g_musicPlayer;
    m_preset = (CSoundtrackInfo *)&((CMusicPlayerImpl *)&g_musicPlayer)->m_soundtrack;
    int mode;
    if (g_options.playAtRandom) {
        m_playOrder = PLAYMODE_SHUFFLED;
        mode = 1;
    } else {
        m_playOrder = PLAYMODE_IN_ORDER;
        mode = 0;
    }
    m_soundtrack = *(int *)g_musicPlayer.m_soundtrackIndex;
    m_song = 0;
    if (g_musicPlayer.m_isBuiltIn) {
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_EA_TRAX]);
        g_widgetMgr.m_prompts.Prepare(PromptMask(g_soundtrackModeTextIds[mode], 0), PADARROW_ALL);
    } else {
        g_widgetMgr.m_heading.SetText(HEADING_MENU, (const unsigned short *)&g_musicPlayer.m_soundtrackData[4]);
        g_widgetMgr.m_prompts.Prepare(PromptMask(g_soundtrackModeTextIds[mode], 0), PADARROW_UP_DOWN);
    }
    ResetSoundtrackFader();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    if (fader.m_loadingShown)
        fader.FadeTo(1.0f);
    else
        fader.FadeTo(0.8f);
    fader.LayPattern();
    g_widgetMgr.m_promptBar.Refresh();
    g_musicPlayer.SetMode(MUSICMODE_SILENT);
    SelectSoundtrack(((CMusicPreset *)m_preset)->index, this);
    RestartSongPreview(this, m_song);
    LayoutSongList(this);
    return true;
}

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                      // 0x001C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);               // 0x001C4030

static __forceinline CVec4 SongZero()
{
    CVec4 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    zero.w = 0.0f;
    return zero;
}
void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen);      // 0x84570

// FUNCTION: 0x000837f0
// Lays the song list out as a table of three songs, the middle one selected, and lets the table widget show it.
// It must write every field through `v`, no pointers to rows or cells.
void LayoutSongList(CB3MyBurnoutSettingsEATraxPage *s)
{
    CB3MyBurnoutSettingsEATraxPage *v = s;
    v->m_song = 0;
    // The table's rows and columns.
    v->m_grid.rows = 3;
    v->m_grid.cols = 5;
    v->m_grid.rowMetrics = v->m_gridRows;
    v->m_grid.colMetrics = v->m_gridCols;
    v->m_grid.cells = v->m_gridCells[0];
    v->m_grid.textBuffer = v->m_workText;
    v->m_grid.maxSize = CVec2(-1.0f, -1.0f);
    v->m_gridCols[0].gap = 64.0f;
    v->m_gridCols[0].size = 2.0f;
    v->m_gridCols[0].flexible = false;
    v->m_gridCols[1].gap = 36.8f;
    v->m_gridCols[1].size = 288.0f;
    v->m_gridCols[1].flexible = false;
    v->m_gridCols[2].gap = 3.2f;
    v->m_gridCols[2].size = 16.0f;
    v->m_gridCols[2].flexible = false;
    v->m_gridCols[3].gap = 1.6f;
    v->m_gridCols[3].size = 112.0f;
    v->m_gridCols[3].flexible = false;
    v->m_gridCols[4].gap = 1.6f;
    v->m_gridCols[4].size = 16.0f;
    v->m_gridCols[4].flexible = false;
    for (int i = 0; i < 3; i++) {
        v->m_gridRows[i].gap = 8.0f;
        v->m_gridRows[i].size = 80.0f;
        v->m_gridRows[i].flexible = false;
    }
    v->m_textParams.offset = CVec2(2.0f, 2.0f);
    v->m_textParams.lineGap = -2.0f;
    v->m_textParams.size = 22.0f;
    v->m_textParams.font = g_graphicsManager.m_fontSmall;
    v->m_textParams.firstLine = -1;
    v->m_textParams.lastLine = -1;
    // Each row: the number, the text, an arrow, the choice and the other arrow. The loop must stay a loop.
    for (int row = 0; row < 3; row++) {
        CVec4 colour, bar;
        if (row == 1) {
            colour.v = g_frontEndShared.m_selected.v;
            bar.v = g_frontEndShared.m_white.v;
        } else {
            colour.v = g_frontEndShared.colour.v;
            bar = SongZero();
        }
        v->m_numberCells[row].pivot = CVec2(1.0f, 0.5f);
        v->m_numberCells[row].colour = colour;
        v->m_numberCells[row].text = s->m_rowNumber[row];
        v->m_numberCells[row].height = 40.0f;
        v->m_numberCells[row].font = g_graphicsManager.m_font;
        v->m_numberCells[row].style = 2;
        v->m_textCells[row].pivot = CVec2(0.0f, 0.5f);
        v->m_textCells[row].colour = colour;
        v->m_textCells[row].width = 336.0f;
        v->m_textCells[row].params = &v->m_textParams;
        v->m_textCells[row].text = v->m_rowText[row];
        v->m_textCells[row].drawKind = 1;
        v->m_textCells[row].flags = 1;
        v->m_leftArrows[row].colour = bar;
        v->m_leftArrows[row].size = CVec2(12.0f, 21.0f);
        v->m_leftArrows[row].pivot = CVec2(0.5f, 0.5f);
        v->m_leftArrows[row].uv0 = g_iconRects[19].uv0;
        v->m_leftArrows[row].uv1 = g_iconRects[19].uv1;
        v->m_leftArrows[row].texture = g_feSelectArrowTexture;
        v->m_choiceCells[row].pivot = CVec2(0.5f, 0.5f);
        v->m_choiceCells[row].colour = colour;
        v->m_choiceCells[row].text = v->m_rowChoice[row];
        v->m_choiceCells[row].height = 22.0f;
        v->m_choiceCells[row].font = g_graphicsManager.m_fontSmall;
        v->m_choiceCells[row].style = 3;
        v->m_rightArrows[row].colour = bar;
        v->m_rightArrows[row].size = CVec2(12.0f, 21.0f);
        v->m_rightArrows[row].pivot = CVec2(0.5f, 0.5f);
        v->m_rightArrows[row].uv0 = g_iconRects[20].uv0;
        v->m_rightArrows[row].uv1 = g_iconRects[20].uv1;
        v->m_rightArrows[row].texture = g_feSelectArrowTexture;
        v->m_gridCells[row][0].draw = (void *)DrawFeCellFitB;
        v->m_gridCells[row][0].measure = (void *)FeGetCellTextSize;
        v->m_gridCells[row][0].data = &v->m_numberCells[row];
        v->m_gridCells[row][1].draw = (void *)DrawFeCellTextFit;
        v->m_gridCells[row][1].measure = (void *)FeTextCellSize;
        v->m_gridCells[row][1].data = &v->m_textCells[row];
        v->m_gridCells[row][2].draw = (void *)DrawFeIcon;
        v->m_gridCells[row][2].measure = (void *)FeGetIconSize;
        v->m_gridCells[row][2].data = &v->m_leftArrows[row];
        v->m_gridCells[row][3].draw = (void *)DrawFeCellFitB;
        v->m_gridCells[row][3].measure = (void *)FeGetCellTextSize;
        v->m_gridCells[row][3].data = &v->m_choiceCells[row];
        v->m_gridCells[row][4].draw = (void *)DrawFeIcon;
        v->m_gridCells[row][4].measure = (void *)FeGetIconSize;
        v->m_gridCells[row][4].data = &v->m_rightArrows[row];
    }
    CVec2 box(560.0f, 240.0f);
    CVec2 origin(0.0f, 0.0f);
    CVec2 corner(40.0f, 128.0f);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&corner, &box, 0, &origin, true, &v->m_grid, (CFeSpriteDef **)v->m_rowSprites);
    FillSongRows(s);
}

void RestoreSongOptions();                                     // 0x84DD0
void __stdcall NextSoundtrack(CB3MyBurnoutSettingsEATraxPage *screen);       // 0x84BA0
void __stdcall SaveSongOptions(CB3MyBurnoutSettingsEATraxPage *screen); // 0x84CF0

// True when one of player 1's pads (all that no other player has, until the player has one) has just pressed `button` (kPadX ..).
static __forceinline bool AnyPadJustPressed(int button)
{
    CPad *pads[kNumPads];
    bool any = false;
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad) {
            CPadDevice *device = pad->device;
            bool pressed = false;
            if (device->connected)
                pressed = device->JustPressed(button);
            any |= pressed;
        }
    }
    return any;
}

// FUNCTION: 0x00084260
// Per-frame update of the soundtrack screen: accept keeps the settings, back undoes them (both leave), up/down pick the
// song, left/right the song's setting, X goes to the next soundtrack, Y switches between playing in order and at random.
void CB3MyBurnoutSettingsEATraxPage::Update()
{
    CONV_ALIGN_NEED();
    int arrows = PADARROW_ALL;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuAccept(0)) {
        g_options.playAtRandom = (m_playOrder == PLAYMODE_SHUFFLED);
        SaveSongOptions(this);
        ((CMusicPlayerImpl *)&g_musicPlayer)->m_soundtrackIndex = m_soundtrack;   // 0x411B50
    } else if (g_game.input.MenuBack(0)) {
        RestoreSongOptions();
    } else {
        if (AnyPadJustPressed(kPadX)) {
            g_sfx.PlaySelect();
            NextSoundtrack(this);
            return;
        }
        if (!m_preset->m_isBuiltIn)
            arrows = PADARROW_UP_DOWN;
        if (AnyPadJustPressed(kPadY)) {
            if (m_playOrder == PLAYMODE_IN_ORDER) {
                m_playOrder = PLAYMODE_SHUFFLED;
                g_widgetMgr.m_prompts.SetPrompts(HINT_NEXT_SOUNDTRACK | HINT_PLAYS_RANDOMLY | HINT_CHANGE | HINT_CONFIRM | HINT_CANCEL, arrows);
            } else {
                m_playOrder = PLAYMODE_IN_ORDER;
                g_widgetMgr.m_prompts.SetPrompts(HINT_NEXT_SOUNDTRACK | HINT_PLAYS_IN_ORDER | HINT_CHANGE | HINT_CONFIRM | HINT_CANCEL, arrows);
            }
        }
        // Another song: it begins to play.
        if (g_game.input.MenuUp(0)) {
            if (m_song > 0) {
                m_song--;
                RestartSongPreview(this, m_song);
                FillSongRows(this);
            }
            return;
        }
        if (g_game.input.MenuDown(0)) {
            if ((unsigned)m_song < m_preset->m_songCount - 1) {
                m_song++;
                RestartSongPreview(this, m_song);
                FillSongRows(this);
            }
            return;
        }
        if (!m_preset->m_isBuiltIn)
            return;
        // Where the song may play; not for a custom soundtrack.
        if (g_game.input.MenuLeft(0)) {
            int choice = SongFlagsToChoice(m_entry.flags);
            do {
                if (choice == 0)
                    choice = 4;
                choice--;
            } while (!SetSongChoice(m_song, choice));
        }
        if (g_game.input.MenuRight(0)) {
            int choice = SongFlagsToChoice(m_entry.flags);
            do {
                choice++;
                if (choice == 4)
                    choice = 0;
            } while (!SetSongChoice(m_song, choice));
        }
        FillSongRows(this);
        return;
    }
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

enum { SONG_FLAG_MASK = 0xF, CHOICE_ALL = 0, CHOICE_RACE = 1, CHOICE_MENUS = 2, CHOICE_NONE = 3 };

// SongFlagsToChoice (0x849D0), inlined in 0x84570.
static __forceinline int SongChoiceInline(unsigned flags)
{
    switch (flags & (SONGFOR_RACE | SONGFOR_CRASH | SONGFOR_MENUS)) {
    case SONGFOR_RACE:
        return CHOICE_RACE;
    case SONGFOR_MENUS:
        return CHOICE_MENUS;
    case SONGFOR_RACE | SONGFOR_CRASH | SONGFOR_MENUS:
        return CHOICE_ALL;
    }
    return CHOICE_NONE;
}

// FillSongRows must call IntToWStr through this helper: called directly, IntToWStr takes its parameters in other
// registers.
static __forceinline void SongNumberDigits(UTF16 *out, unsigned number)
{
    IntToWStr(out, number, 0, 0);
}

// Appends src to s. The line break must be passed in as a parameter.
static __forceinline void WStrCatInline(UTF16 *s, const UTF16 *src)
{
    while (*s != 0)
        s++;
    *s = *src;
    while (*src != 0)
        *++s = *++src;
}

static __forceinline void AppendLineBreak(UTF16 *s)
{
    WStrCatInline(s, g_lineBreak);
}

// Empties row i's three texts. ONLY-MATCHING: it must work the addresses out again, not take the caller's pointers.
static __forceinline void ClearSongRow(CB3MyBurnoutSettingsEATraxPage *screen, int i)
{
    screen->m_rowNumber[i][0] = 0;
    screen->m_rowText[i][0] = 0;
    screen->m_rowChoice[i][0] = 0;
}

// FUNCTION: 0x00084570
// Refreshes the three visible rows of the soundtrack list (the selected song m_song and its
// neighbours): the song's number, the lines with artist, title and album, the song's menu/race setting, and the row's
// background, fainter for the neighbours. A custom soundtrack has only titles.
__declspec(noinline) void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen)
{
    for (int i = 0; i < 3; i++) {
        UTF16 *number = screen->m_rowNumber[i];
        UTF16 *text = screen->m_rowText[i];
        UTF16 *choice = screen->m_rowChoice[i];
        int song = screen->m_song + i - 1;
        CSoundtrackInfo *info;
        // Above the first and below the last song the row is empty.
        if (song < 0 || (unsigned)song >= (info = screen->m_preset)->m_songCount) {
            ClearSongRow(screen, i);
            CFeSprite *row = screen->m_rowSprites[i];
            if (row) {
                CVec4 clear;
                clear.x = 0.0f;
                clear.y = 0.0f;
                clear.z = 0.0f;
                clear.w = 0.0f;
                row->colour = clear;
            }
            continue;
        }
        SongNumberDigits(number, song + 1);
        CMusicEntry entry;
        if (screen->m_preset->m_isBuiltIn) {
            screen->m_preset->GetSong(song, &entry, 0, 0);
            WStrCpy(text, g_textBank->strings[entry.artistNameId]);
            AppendLineBreak(text);
            WStrCat(text, g_textBank->strings[entry.titleId]);
            AppendLineBreak(text);
            WStrCat(text, g_textBank->strings[entry.albumNameId]);
            WStrCpy(choice, g_textBank->strings[g_songChoiceTextIds[SongChoiceInline(*(unsigned char *)&entry.flags)]]);
        } else {
            WStrCpy(text, g_lineBreak);
            screen->m_preset->GetSong(song, &entry, text + 1, 0x20);
            *choice = 0;
        }
        CVec4 color;
        color.x = kVec4One;
        color.y = kVec4One;
        color.z = kVec4One;
        color.w = kVec4One - AbsInt(i - 1) * 0.4f;
        CFeSprite *row = screen->m_rowSprites[i];
        if (row)
            row->colour = color;
    }
}

// FUNCTION: 0x000848a0
// Leaving the screen: lets go of the player and sets the music mode of the menus again.
void CB3MyBurnoutSettingsEATraxPage::Release()
{
    m_player = 0;
    g_musicPlayer.SetMode(MUSICMODE_MENU);
}

// FUNCTION: 0x000849d0 SongFlagsToChoice
// Which of the four settings a song's flags (SONGFOR_) correspond to: ALL, RACE ONLY, MENU ONLY or OFF.
int SongFlagsToChoice(unsigned flags)
{
    switch (flags & (SONGFOR_RACE | SONGFOR_CRASH | SONGFOR_MENUS)) {
    case SONGFOR_RACE:
        return CHOICE_RACE;
    case SONGFOR_MENUS:
        return CHOICE_MENUS;
    case SONGFOR_RACE | SONGFOR_CRASH | SONGFOR_MENUS:
        return CHOICE_ALL;
    }
    return CHOICE_NONE;
}

// FUNCTION: 0x00084a00 SetSongChoice
// Applies a setting to a song: the flags go to the song's entry and to the selection. A song that has never played
// (SONG_UNPLAYED) can't be turned off; the caller then steps on to the next setting.
bool CB3MyBurnoutSettingsEATraxPage::SetSongChoice(int song, int choice)
{
    unsigned char flags = (unsigned char)m_entry.flags;
    CMusicPreset preset = g_musicPreset;
    flags &= 0xF8;
    switch (choice) {
    case CHOICE_ALL:
        flags |= SONGFOR_RACE | SONGFOR_CRASH | SONGFOR_MENUS;
        break;
    case CHOICE_RACE:
        flags |= SONGFOR_RACE;
        break;
    case CHOICE_MENUS:
        flags |= SONGFOR_MENUS;
        break;
    case CHOICE_NONE:
        if (flags & SONG_UNPLAYED)
            return false;
        break;
    }
    unsigned *entryFlags = &preset.entries[song].flags;
    *entryFlags = (*entryFlags & ~SONG_FLAG_MASK) | flags;
    m_entry.flags = flags;
    return true;
}

// FUNCTION: 0x00084a80
// Restarts the soundtrack preview on `song` and queues the resume of the stream.
void __stdcall RestartSongPreview(CB3MyBurnoutSettingsEATraxPage *screen, int song)
{
    CONV_STACK(song);
    CONV_STACK(screen);
    screen->m_player->Stop();
    ((CMusicPlayerImpl *)screen->m_player)->OpenSong(song);
    screen->m_preset->GetSong(song, &screen->m_entry, 0, 0);
    CMusicPlayer *player = screen->m_player;
    if (player->m_song != -1) {
        player->m_needsNewSong = true;
        player->m_mayPlay = true;
        if (player->m_isBuiltIn) {
            if (((CMusicPlayerImpl *)player)->m_streamState == TRAXSTREAM_STOPPED)
                player->PrepareSong();
        } else {
            ((CMusicPlayerImpl *)player)->m_stream.Resume();
        }
    }
}

// FUNCTION: 0x00084b10
// Selects soundtrack `index` (0 = the built-in one) into the screen's preset copy and starts it.
// The player must be read into a local before the branch, and m_player again for the last store.
void __stdcall SelectSoundtrack(int index, CB3MyBurnoutSettingsEATraxPage *screen)
{
    screen->m_player->Stop();
    CMusicPreset *preset = &screen->m_soundtrackCopy;
    CMusicPlayer *player = screen->m_player;
    if (index < 1) {
        *preset = g_musicPreset;
    } else {
        player->LoadSoundtrack(index - 1, preset);
        preset->index = index;
    }
    if (screen->m_soundtrackCopy.count) {
        ((CMusicPlayerImpl *)screen->m_player)->SetSoundtrack(preset, 0, screen->m_playOrder);
        screen->m_preset = (CSoundtrackInfo *)&((CMusicPlayerImpl *)screen->m_player)->m_soundtrack;
    } else {
        screen->m_preset = (CSoundtrackInfo *)preset;
    }
}

// FUNCTION: 0x00084ba0
// Steps to the next soundtrack that has songs (wrapping to the built-in one), selects it, restarts
// the preview and refreshes the soundtrack name in the caption widget.
void __stdcall NextSoundtrack(CB3MyBurnoutSettingsEATraxPage *screen)
{
    int index = screen->m_soundtrack;
    CMusicPreset preset;
    do {
        int count = ((CMusicPlayerImpl *)screen->m_player)->m_numSoundtracks;
        index++;
        if (index >= count) {
            index = 0;
            preset = g_musicPreset;
        } else if (index < 1) {
            preset = g_musicPreset;
        } else {
            screen->m_player->LoadSoundtrack(index - 1, &preset);
        }
    } while (preset.count == 0);
    if (index != screen->m_soundtrack) {
        screen->m_soundtrack = index;
        screen->m_song = 0;
        SelectSoundtrack(index, screen);
        RestartSongPreview(screen, screen->m_song);
        g_widgetMgr.m_heading.Release();
        // The name of the soundtrack and the prompts.
        int arrows;
        if (screen->m_preset->m_isBuiltIn) {
            g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_EA_TRAX]);
            arrows = PADARROW_ALL;
        } else {
            g_widgetMgr.m_heading.SetText(HEADING_MENU, screen->m_preset->m_name);
            arrows = PADARROW_UP_DOWN;
        }
        CFeWidget *prompt = &g_widgetMgr.m_prompts;
        if (screen->m_playOrder == PLAYMODE_IN_ORDER) {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_prompts.Prepare(HINT_NEXT_SOUNDTRACK | HINT_PLAYS_IN_ORDER | HINT_CHANGE | HINT_CONFIRM | HINT_CANCEL, arrows);
        } else {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_prompts.Prepare(HINT_NEXT_SOUNDTRACK | HINT_PLAYS_RANDOMLY | HINT_CHANGE | HINT_CONFIRM | HINT_CANCEL, arrows);
        }
    }
    FillSongRows(screen);
}

// FUNCTION: 0x00084cf0
// Accept: saves the settings of the game's own songs in g_options (its first bytes, one per song), then lets the player go
// on in order or at random (g_options.playAtRandom, +0x3A).
void __stdcall SaveSongOptions(CB3MyBurnoutSettingsEATraxPage *screen)
{
    CMusicPreset preset = g_musicPreset;
    unsigned char *saved = (unsigned char *)&g_options;
    CMusicEntry entry;
    for (unsigned i = 0; i < preset.count; i++) {
        if (*(unsigned char *)&preset.isBuiltIn) {
            entry = preset.entries[i];
        } else {
            XGetSoundtrackSongInfo(preset.id, i, (PDWORD)&entry.songId, (PDWORD)&entry.length, 0, 0);
            entry.titleId = TEXT_NONE;
            entry.albumNameId = TEXT_NONE;
            entry.artistNameId = TEXT_NONE;
        }
        saved[i] = (unsigned char)entry.flags;
    }
    int mode;               // must be set in both arms
    if (saved[0x3A])
        mode = PLAYMODE_SHUFFLED;
    else
        mode = PLAYMODE_IN_ORDER;
    ((CMusicPlayerImpl *)screen->m_player)->m_playMode = mode;
    ((CMusicPlayerImpl *)screen->m_player)->SetNextSong(screen->m_song);
}

// FUNCTION: 0x00084dd0 RestoreSongOptions
// Back: copies the saved per-song flags (the first bytes of the options block) into the table again.
void RestoreSongOptions()
{
    CMusicPreset preset = g_musicPreset;
    unsigned char saved;
    for (unsigned i = 0; i < preset.count; i++) {
        saved = ((const unsigned char *)&g_options)[i];
        preset.entries[i].flags &= ~SONG_FLAG_MASK;
        preset.entries[i].flags |= saved;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_songChoiceTextIds[4] = { TEXT_SONG_ALL, TEXT_SONG_RACE_ONLY, TEXT_SONG_MENU_ONLY, TEXT_SONG_OFF }; // 0x00391840
extern const int g_soundtrackModeTextIds[2] = { 671088906, 805306634 }; // 0x00391850
UTF16 g_lineBreak[2] = { 0xa, 0 };                       // 0x003EAFE0
// ==== end of data ====
