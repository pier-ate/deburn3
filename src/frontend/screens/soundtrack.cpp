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
#include "cg1/fenode.h"                 // FeTextCellSize, FeDrawIconTextAt
#include "frontend/fedraw.h"            // DrawFeIcon
#include "frontend/feicons.h"           // g_graphicsManager.m_font
#include "frontend/fecommon.h"          // g_feFade.m_white
#include "core/maths.h"
#include "core/vec4.h"
#include "render/graphicsmgr.h"

extern const int g_soundtrackModeTextIds[2];     // 0x00391850 (.rdata, indexed by the soundtrack mode 0/1)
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
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 9;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
}
#include "frontend/fetextures.h"        // g_feSelectArrowTexture

// FUNCTION: 0x00083500
// Entering the soundtrack screen: sets up the caption, the hints and the fader, switches the music
// player to mode 3 and starts the preview of the current soundtrack.
bool CB3MyBurnoutSettingsEATraxPage::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    m_player = (int)&g_musicPlayer;
    m_preset = (int)&((CMusicPlayerImpl *)&g_musicPlayer)->m_soundtrack;
    int mode;
    if (g_options.customSoundtrack) {
        m_playOrder = 2;
        mode = 1;
    } else {
        m_playOrder = 1;
        mode = 0;
    }
    m_soundtrack = *(int *)g_musicPlayer.m_soundtrackIndex;
    m_song = 0;
    if (g_musicPlayer.m_isBuiltIn) {
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x184]);
        g_widgetMgr.m_prompts.Prepare(PromptMask(g_soundtrackModeTextIds[mode], 0), 0xF);
    } else {
        g_widgetMgr.m_heading.SetText(0xE, (const unsigned short *)&g_musicPlayer.m_soundtrackData[4]);
        g_widgetMgr.m_prompts.Prepare(PromptMask(g_soundtrackModeTextIds[mode], 0), 3);
    }
    ResetSoundtrackFader();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    if (fader.m_loadingShown)
        fader.FadeTo(1.0f);
    else
        fader.FadeTo(0.8f);
    fader.LayPattern();
    g_widgetMgr.m_promptBar.Refresh();
    g_musicPlayer.SetMode(3);
    SelectSoundtrack(((CMusicPreset *)m_preset)->index, this);
    RestartSongPreview(this, m_song);
    LayoutSongList(this);
    return true;
}

// The soundtrack screen's layout (0x837F0). The screen's storage (0x04..0x938) is a set of three identical row
// groups, each a text label (0x40/0x90/0xE0), a row record (0x410/0x440/0x470, text buffer at
// 0x110/0x210/0x310), a bar (0x4C0/0x500/0x540), a second label (0x660/0x6B0/0x700) and a second bar
// (0x730/0x770/0x7B0); the 15 draw/layout cells at 0x878.. point at them and the table at 0x7F8 (three
// rows and five columns at 0x818, the cells, their end at 0x92C) is handed to the table
// widget m_table (PrepareRowBackgrounds) together with the 560x240 box; then 0x84570 fills in the texts.
struct SSongLabel                       // 0x30
{
    CVec4  colour;                      // +0x00
    CVec2  scale;                       // +0x10
    char   pad18[8];
    float  height;                      // +0x20
    CFont *font;                        // +0x24
    void  *parent;                      // +0x28
    int    mode;                        // +0x2C
};
struct SSongRow                         // 0x30
{
    CVec4  colour;                      // +0x00
    CVec2  anchor;                      // +0x10
    float  width;                       // +0x18
    float  pad1c;
    void  *text;                        // +0x20
    void  *style;                       // +0x24
    int    flags, drawKind;
};
struct SSongBar                         // 0x34
{
    CVec4     colour;                   // +0x00
    CVec2     size;                     // +0x10
    CVec2     scale;                    // +0x18
    CVec2     uv0, uv1;                 // +0x20 the arrow's corners in the icon sheet
    CTexture *icon;                     // +0x30
};
struct SSongStyle                       // 0x18
{
    CVec2  shadow;                      // +0x00
    float  size;                        // +0x08
    float  gap;                         // +0x0C
    CFont *font;                        // +0x10
    short  firstLine, lastLine;
};
struct SSongCol                         // 0xC
{
    float a, b;
    bool  c;
};
typedef void (*FeCellFn)();
struct SSongCell                        // 0xC
{
    FeCellFn draw;
    FeCellFn layout;
    void    *obj;
};
struct SSongTable                       // +0x7F8
{
    CVec2     origin;                   // +0x00
    int       fixedCols, scrollCols;    // +0x08
    SSongCol *cols;                     // +0x10
    SSongCol *scrollFirst;              // +0x14
    SSongCell *cells;                   // +0x18
    int       workText;                     // +0x1C copy of screen +0x7F0
};
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                      // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);               // 0x001C4030

template <class T> static __forceinline T &SongFld(CB3MyBurnoutSettingsEATraxPage *s, int off)
{
    return *(T *)((char *)s + off);
}

// The layout's view of the screen storage (offsets from the screen, vtable at 0). The layout must write every field
// through it, no pointers to rows or cells.
struct SSongLabelCell                   // 0x50: a cell object; its label record starts at +0x20
{
    char       hdr[0x20];
    SSongLabel lab;
};
struct SSongView
{
    void          *vt;                  // +0x000
    char           m_pad04[0x20 - 0x04];
    SSongLabelCell label[3];            // +0x020 (labels at 0x40/0x90/0xE0)
    unsigned short text[3][0x80];       // +0x110
    SSongRow       row[3];              // +0x410
    SSongStyle     style;               // +0x4A0
    char           m_pad4B8[8];
    SSongBar       bar[3];              // +0x4C0 (stride 0x40)
    char           parent2[3][0x40];    // +0x580
    SSongLabelCell label2[3];           // +0x640 (labels at 0x660/0x6B0/0x700)
    SSongBar       bar2[3];             // +0x730
    int            workText, m_pad7F4;        // +0x7F0
    SSongTable     table;               // +0x7F8
    SSongCol       cols[8];             // +0x818
    SSongCell      cells[3][5];         // +0x878 [row group][column]; must have two dimensions
    char           m_pad92C[0x938 - 0x92C];
    int            m_song;               // +0x938
};
typedef char CheckSongView[sizeof(SSongBar) == 0x40 && (int)&((SSongView *)0)->cells == 0x878 && (int)&((SSongView *)0)->m_song == 0x938 ? 1 : -1];

static __forceinline CVec4 SongZero()
{
    CVec4 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    zero.w = 0.0f;
    return zero;
}
void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen);

void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen);      // 0x84570

// FUNCTION: 0x000837f0
// Lays the song list out: three visible songs, the middle one selected (see the note above SSongLabel).
void LayoutSongList(CB3MyBurnoutSettingsEATraxPage *s)
{
    SSongView *v = (SSongView *)s;
    v->m_song = 0;
    v->table.fixedCols = 3;
    v->table.scrollCols = 5;
    v->table.cols = v->cols;
    v->table.scrollFirst = &v->cols[3];
    v->table.cells = v->cells[0];
    v->table.workText = v->workText;
    v->table.origin = CVec2(-1.0f, -1.0f);
    v->cols[3].a = 64.0f;
    v->cols[3].b = 2.0f;
    v->cols[3].c = false;
    v->cols[4].a = 36.8f;
    v->cols[4].b = 288.0f;
    v->cols[4].c = false;
    v->cols[5].a = 3.2f;
    v->cols[5].b = 16.0f;
    v->cols[5].c = false;
    v->cols[6].a = 1.6f;
    v->cols[6].b = 112.0f;
    v->cols[6].c = false;
    v->cols[7].a = 1.6f;
    v->cols[7].b = 16.0f;
    v->cols[7].c = false;
    for (int i = 0; i < 3; i++) {
        v->cols[i].a = 8.0f;
        v->cols[i].b = 80.0f;
        v->cols[i].c = false;
    }
    v->style.shadow = CVec2(2.0f, 2.0f);
    v->style.gap = -2.0f;
    v->style.size = 22.0f;
    v->style.font = g_graphicsManager.m_fontSmall;
    v->style.firstLine = -1;
    v->style.lastLine = -1;
    // The three row groups: label, row, bar, second label, second bar and the group's five cells.
    // The second group is the selected one. The loop must stay a loop.
    for (int g = 0; g < 3; g++) {
        CVec4 colour, bar;
        if (g == 1) {
            colour.v = g_feFade.m_selected.v;
            bar.v = g_feFade.m_white.v;
        } else {
            colour.v = g_feFade.colour.v;
            bar = SongZero();
        }
        v->label[g].lab.scale = CVec2(1.0f, 0.5f);
        v->label[g].lab.colour = colour;
        v->label[g].lab.parent = s->m_rowNumber[g];
        v->label[g].lab.height = 40.0f;
        v->label[g].lab.font = g_graphicsManager.m_font;
        v->label[g].lab.mode = 2;
        v->row[g].anchor = CVec2(0.0f, 0.5f);
        v->row[g].colour = colour;
        v->row[g].width = 336.0f;
        v->row[g].style = &v->style;
        v->row[g].text = v->text[g];
        v->row[g].drawKind = 1;
        v->row[g].flags = 1;
        v->bar[g].colour = bar;
        v->bar[g].size = CVec2(12.0f, 21.0f);
        v->bar[g].scale = CVec2(0.5f, 0.5f);
        v->bar[g].uv0 = g_iconRects[19].uv0;
        v->bar[g].uv1 = g_iconRects[19].uv1;
        v->bar[g].icon = g_feSelectArrowTexture;
        v->label2[g].lab.scale = CVec2(0.5f, 0.5f);
        v->label2[g].lab.colour = colour;
        v->label2[g].lab.parent = v->parent2[g];
        v->label2[g].lab.height = 22.0f;
        v->label2[g].lab.font = g_graphicsManager.m_fontSmall;
        v->label2[g].lab.mode = 3;
        v->bar2[g].colour = bar;
        v->bar2[g].size = CVec2(12.0f, 21.0f);
        v->bar2[g].scale = CVec2(0.5f, 0.5f);
        v->bar2[g].uv0 = g_iconRects[20].uv0;
        v->bar2[g].uv1 = g_iconRects[20].uv1;
        v->bar2[g].icon = g_feSelectArrowTexture;
        v->cells[g][0].draw = (FeCellFn)DrawFeCellFitB;
        v->cells[g][0].layout = (FeCellFn)FeDrawCellText;
        v->cells[g][0].obj = &v->label[g];
        v->cells[g][1].draw = (FeCellFn)DrawFeCellTextFit;
        v->cells[g][1].layout = (FeCellFn)FeTextCellSize;
        v->cells[g][1].obj = &v->row[g];
        v->cells[g][2].draw = (FeCellFn)DrawFeIcon;
        v->cells[g][2].layout = (FeCellFn)FeDrawIconTextAt;
        v->cells[g][2].obj = &v->bar[g];
        v->cells[g][3].draw = (FeCellFn)DrawFeCellFitB;
        v->cells[g][3].layout = (FeCellFn)FeDrawCellText;
        v->cells[g][3].obj = &v->label2[g];
        v->cells[g][4].draw = (FeCellFn)DrawFeIcon;
        v->cells[g][4].layout = (FeCellFn)FeDrawIconTextAt;
        v->cells[g][4].obj = &v->bar2[g];
    }
    CVec2 box(560.0f, 240.0f);
    CVec2 origin(0.0f, 0.0f);
    CVec2 corner(40.0f, 128.0f);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&corner, &box, 0, &origin, true, &v->table, v->cells[3]);
    FillSongRows(s);
}

void ApplySongOptions();                                     // 0x84DD0
void __stdcall NextSoundtrack(CB3MyBurnoutSettingsEATraxPage *screen);       // 0x84BA0
void __stdcall ApplySoundtrackFlags(CB3MyBurnoutSettingsEATraxPage *screen); // 0x84CF0

// True when any connected pad has just pressed menu button `button`.
static __forceinline bool AnyPadJustPressed(int button)
{
    CPad *pads[kNumPads];
    bool any = false;
    g_game.input.GetPads(pads, 0);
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
void CB3MyBurnoutSettingsEATraxPage::Update()
{
    CONV_ALIGN_NEED();
    int style = 0xF;
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuAccept(0)) {
        g_options.customSoundtrack = (m_playOrder == 2);
        ApplySoundtrackFlags(this);
        ((CMusicPlayerImpl *)&g_musicPlayer)->m_soundtrackIndex = m_soundtrack;   // 0x411B50
    } else if (g_game.input.MenuBack(0)) {
        ApplySongOptions();
    } else {
        if (AnyPadJustPressed(18)) {
            g_sfx.PlaySelect();
            NextSoundtrack(this);
            return;
        }
        if (!((CSoundtrackInfo *)m_preset)->m_isBuiltIn)
            style = 3;
        if (AnyPadJustPressed(19)) {
            if (m_playOrder == 1) {
                m_playOrder = 2;
                g_widgetMgr.m_prompts.SetPrompts(0x3000010A, style);
            } else {
                m_playOrder = 1;
                g_widgetMgr.m_prompts.SetPrompts(0x2800010A, style);
            }
        }
        if (g_game.input.MenuUp(0)) {
            if (m_song > 0) {
                m_song--;
                RestartSongPreview(this, m_song);
                FillSongRows(this);
            }
            return;
        }
        if (g_game.input.MenuDown(0)) {
            if ((unsigned)m_song < ((CMusicPreset *)m_preset)->count - 1) {
                m_song++;
                RestartSongPreview(this, m_song);
                FillSongRows(this);
            }
            return;
        }
        if (!((CSoundtrackInfo *)m_preset)->m_isBuiltIn)
            return;
        if (g_game.input.MenuLeft(0)) {
            int c = SongFlagsToChoice(m_songFlags);
            do {
                if (c == 0)
                    c = 4;
                c--;
            } while (!SetSongChoice(m_song, c));
        }
        if (g_game.input.MenuRight(0)) {
            int c = SongFlagsToChoice(m_songFlags);
            do {
                c++;
                if (c == 4)
                    c = 0;
            } while (!SetSongChoice(m_song, c));
        }
        FillSongRows(this);
        return;
    }
    g_feFade.m_phase = 3;
    g_feFade.m_result = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

// SongFlagsToChoice (0x849D0), inlined in 0x84570.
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

// FillSongRows must call IntToWStr through this helper: called directly, IntToWStr takes its parameters in other
// registers.
static __forceinline void SongNumberDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, 0);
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
// neighbours): the row number, the "album/title/artist" lines, the second line with the song's
// menu/race setting, and the row colour fading out with the distance from the selected row.
__declspec(noinline) void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen)
{
    for (int i = 0; i < 3; i++) {
        UTF16 *number = screen->m_rowNumber[i];
        UTF16 *line1 = screen->m_rowText[i];
        UTF16 *line2 = screen->m_rowChoice[i];
        int song = screen->m_song + i - 1;
        CSoundtrackInfo *info;
        if (song < 0 || (unsigned)song >= (info = (CSoundtrackInfo *)screen->m_preset)->m_songCount) {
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
        if (((CSoundtrackInfo *)screen->m_preset)->m_isBuiltIn) {
            ((CSoundtrackInfo *)screen->m_preset)->GetSong(song, &entry, 0, 0);
            WStrCpy(line1, g_textBank->strings[entry.artistNameId]);
            AppendLineBreak(line1);
            WStrCat(line1, g_textBank->strings[entry.titleId]);
            AppendLineBreak(line1);
            WStrCat(line1, g_textBank->strings[entry.albumNameId]);
            WStrCpy(line2, g_textBank->strings[g_songChoiceTextIds[SongChoiceInline(*(unsigned char *)&entry.flags)]]);
        } else {
            WStrCpy(line1, g_lineBreak);
            ((CSoundtrackInfo *)screen->m_preset)->GetSong(song, &entry, line1 + 1, 0x20);
            *line2 = 0;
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
// Leaving the screen: stop the soundtrack preview and restore the normal music mode.
void CB3MyBurnoutSettingsEATraxPage::Release()
{
    m_player = 0;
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
bool CB3MyBurnoutSettingsEATraxPage::SetSongChoice(int song, int choice)
{
    unsigned char flags = (unsigned char)m_songFlags;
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
    m_songFlags = flags;
    return true;
}

// FUNCTION: 0x00084a80
// Restarts the soundtrack preview on `song` and queues the resume of the stream.
void __stdcall RestartSongPreview(CB3MyBurnoutSettingsEATraxPage *screen, int song)
{
    CONV_STACK(song);
    CONV_STACK(screen);
    ((CMusicPlayer *)screen->m_player)->Stop();
    ((CMusicPlayerImpl *)screen->m_player)->OpenSong(song);
    ((CSoundtrackInfo *)screen->m_preset)->GetSong(song, (CMusicEntry *)&screen->m_944[4], 0, 0);
    CMusicPlayer *player = (CMusicPlayer *)screen->m_player;
    if (player->m_song != -1) {
        player->m_isIdle = true;
        player->m_564_0 = true;
        if (player->m_isBuiltIn) {
            if (((CMusicPlayerImpl *)player)->m_streamState == 6)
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
    ((CMusicPlayer *)screen->m_player)->Stop();
    CMusicPreset *preset = (CMusicPreset *)&screen->m_soundtrackCopy;
    CMusicPlayer *player = (CMusicPlayer *)screen->m_player;
    if (index < 1) {
        *preset = g_musicPreset;
    } else {
        player->LoadSoundtrack(index - 1, preset);
        preset->index = index;
    }
    if (((CMusicPreset *)&screen->m_soundtrackCopy)->count) {
        ((CMusicPlayerImpl *)screen->m_player)->SetSoundtrack(preset, 0, screen->m_playOrder);
        screen->m_preset = (int)&((CMusicPlayerImpl *)screen->m_player)->m_soundtrack;
    } else {
        screen->m_preset = (int)preset;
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
            ((CMusicPlayer *)screen->m_player)->LoadSoundtrack(index - 1, &preset);
        }
    } while (preset.count == 0);
    if (index != screen->m_soundtrack) {
        screen->m_soundtrack = index;
        screen->m_song = 0;
        SelectSoundtrack(index, screen);
        RestartSongPreview(screen, screen->m_song);
        g_widgetMgr.m_heading.Release();
        int style;
        if (((CSoundtrackInfo *)screen->m_preset)->m_isBuiltIn) {
            g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x184]);
            style = 0xF;
        } else {
            g_widgetMgr.m_heading.SetText(0xE, ((CSoundtrackInfo *)screen->m_preset)->m_name);
            style = 3;
        }
        CFeWidget *prompt = &g_widgetMgr.m_prompts;
        if (screen->m_playOrder == 1) {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_prompts.Prepare(0x2800010A, style);
        } else {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_prompts.Prepare(0x3000010A, style);
        }
    }
    FillSongRows(screen);
}

// FUNCTION: 0x00084cf0
// Fills the song flag bytes of g_options from the chosen soundtrack (the game's table copy, or the
// custom soundtrack's per-song info from the dashboard), then restarts the player in the mode the
// saved option selects.
void __stdcall ApplySoundtrackFlags(CB3MyBurnoutSettingsEATraxPage *screen)
{
    CMusicPreset preset = g_musicPreset;
    unsigned char *saved = (unsigned char *)&g_options;
    CMusicEntry e;
    for (unsigned i = 0; i < preset.count; i++) {
        if (*(unsigned char *)&preset.isBuiltIn) {
            e = preset.entries[i];
        } else {
            XGetSoundtrackSongInfo(preset.id, i, (PDWORD)&e.songId, (PDWORD)&e.length, 0, 0);
            e.titleId = 0xF90;
            e.albumNameId = 0xF90;
            e.artistNameId = 0xF90;
        }
        saved[i] = (unsigned char)e.flags;
    }
    int mode;               // must be set in both arms
    if (saved[0x3A])
        mode = 2;
    else
        mode = 1;
    ((CMusicPlayerImpl *)screen->m_player)->m_playMode = mode;
    ((CMusicPlayerImpl *)screen->m_player)->SetNextSong(screen->m_song);
}

// FUNCTION: 0x00084dd0 ApplySongOptions
// Copies the saved per-song flags (the first bytes of the options block) into the table.
void ApplySongOptions()
{
    CMusicPreset preset = g_musicPreset;
    unsigned char b;
    for (unsigned i = 0; i < preset.count; i++) {
        b = ((const unsigned char *)&g_options)[i];
        preset.entries[i].flags &= ~SONG_FLAG_MASK;
        preset.entries[i].flags |= b;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_songChoiceTextIds[4] = { 449, 450, 451, 452 }; // 0x00391840
extern const int g_soundtrackModeTextIds[2] = { 671088906, 805306634 }; // 0x00391850
UTF16 g_lineBreak[2] = { 0xa, 0 };                       // 0x003EAFE0
// ==== end of data ====
