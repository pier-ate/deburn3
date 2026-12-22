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
#include "cg1/fenode.h"                 // FeTextCellSize, FeDrawIconTextAt
#include "frontend/fedraw.h"            // DrawFeIcon
#include "frontend/feicons.h"           // g_font
#include "frontend/fecommon.h"          // g_feCameraTarget
#include "core/maths.h"
#include "core/vec4.h"

extern const int g_soundtrackModeTextIds[2];     // 0x00391850 (.rdata, indexed by the soundtrack mode 0/1)
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen);
void __stdcall RestartSongPreview(C_vt_003ABED4 *screen, int song);
extern const int g_songChoiceTextIds[4];        // 0x00391840 (.rdata, text ids by song choice)
extern UTF16 g_lineBreak[2];                    // 0x003EAFE0 (.data, the line break)
int SongFlagsToChoice(unsigned flags);
void C_vt_003ABED4_Layout(C_vt_003ABED4 *screen);   // 0x837F0 (this=ESI; the layout)
void __stdcall Func_84570(C_vt_003ABED4 *screen);   // 0x84570 (defined below)

static __forceinline void ResetSoundtrackFader()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFlag_55927D;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 9;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feTexDict.m_layers[hi].mode = 0x10;
    g_feTexDict.m_layers[lo].mode = 8;
}

// FUNCTION: 0x00083500
// (history: was NONMATCHING; dds1: m_538 branch, ActivateCaller through a volatile pointer, front-end globals in the driver escape (ddc's context); only the store order differs: the game stores g_feCurrentScreen/flag/timer/phase before this->m_9B8/m_9BC, ours hoists the m_9B8/m_9BC stores above them (7 operand, 3 moved); ResetSoundtrackFader helper (CONV_ALIGN16_OBJ) + g_musicPlayer.m_538 branch ported from ddc took 132 -> 27; tried earlier: direct call from HarnessEntry, noinline caller helper, CVec4 locals in stand-ins, SS_R7B stand-ins; best score 27)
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
    if (g_musicPlayer.m_538) {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x184]);
        g_widgetMgr.m_w0D80.Func_D4700(PromptMask(g_soundtrackModeTextIds[mode], 0), 0xF);
    } else {
        g_widgetMgr.m_w0A98.SetText(0xE, (const unsigned short *)&g_musicPlayer.m_4ec[4]);
        g_widgetMgr.m_w0D80.Func_D4700(PromptMask(g_soundtrackModeTextIds[mode], 0), 3);
    }
    ResetSoundtrackFader();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    if (fader.m_64)
        fader.FadeTo(1.0f);
    else
        fader.FadeTo(0.8f);
    fader.Update();
    g_widgetMgr.m_w0A7C.Refresh();
    g_musicPlayer.SetMode(3);
    SelectSoundtrack(((CMusicPreset *)m_9BC)->m_50, this);
    RestartSongPreview(this, m_938);
    C_vt_003ABED4_Layout(this);
    return true;
}

// The soundtrack screen's layout (0x837F0). The screen's storage (0x04..0x938) is a set of three identical row
// groups, each a text label (0x40/0x90/0xE0), a row record (0x410/0x440/0x470, text buffer at
// 0x110/0x210/0x310), a bar (0x4C0/0x500/0x540), a second label (0x660/0x6B0/0x700) and a second bar
// (0x730/0x770/0x7B0); the 15 draw/layout cells at 0x878.. point at them and the table at 0x7F8 (three
// fixed and five scrolling columns at 0x818, the cells, their end at 0x92C) is handed to the text-box
// widget m_w49D0 (Func_ECB60) together with the 560x240 box, which is followed by 0x84570 (this=ESI).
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
    int    m_28, m_2c;
};
struct SSongTint { int r, g, b, a; };      // a colour moved as four dwords
struct SSongBar                         // 0x34
{
    CVec4     colour;                   // +0x00
    CVec2     size;                     // +0x10
    CVec2     scale;                    // +0x18
    SSongTint tint;                     // +0x20 (copied as four dwords in the game)
    CTexture *icon;                     // +0x30
};
struct SSongStyle                       // 0x18
{
    CVec2  shadow;                      // +0x00
    float  size;                        // +0x08
    float  gap;                         // +0x0C
    CFont *font;                        // +0x10
    short  m_14, m_16;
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
    int       m_1c;                     // +0x1C copy of screen +0x7F0
};
extern CFont *g_fontSmall;              // 0x004D6188
extern CTexture *g_feTexture4646C8;     // 0x004646C8
extern CVec4 g_feColour5577E0;          // 0x005577E0
extern CVec4 g_feColour5577F0;          // 0x005577F0
extern CVec4 g_feColourSelected;        // 0x00557890
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                      // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);               // 0x001C4030

template <class T> static __forceinline T &SongFld(C_vt_003ABED4 *s, int off)
{
    return *(T *)((char *)s + off);
}

// The layout's view of the screen storage (offsets from the screen, vtable at 0): every store is
// [esi+off] in the game, so the groups, columns and cells are members here rather than derived pointers.
struct SSongLabelCell                   // 0x50: a cell object; its label record starts at +0x20
{
    char       hdr[0x20];
    SSongLabel lab;
};
struct SSongView
{
    void          *vt;                  // +0x000
    char           m_04[0x20 - 0x04];
    SSongLabelCell label[3];            // +0x020 (labels at 0x40/0x90/0xE0)
    unsigned short text[3][0x80];       // +0x110
    SSongRow       row[3];              // +0x410
    SSongStyle     style;               // +0x4A0
    char           m_4b8[8];
    SSongBar       bar[3];              // +0x4C0 (stride 0x40)
    char           parent2[3][0x40];    // +0x580
    SSongLabelCell label2[3];           // +0x640 (labels at 0x660/0x6B0/0x700)
    SSongBar       bar2[3];             // +0x730
    int            m_7f0, m_7f4;        // +0x7F0
    SSongTable     table;               // +0x7F8
    SSongCol       cols[8];             // +0x818
    SSongCell      cells[15];           // +0x878
    char           m_92c[0x938 - 0x92C];
    int            m_938;               // +0x938
};
typedef char CheckSongView[sizeof(SSongBar) == 0x40 && (int)&((SSongView *)0)->cells == 0x878 && (int)&((SSongView *)0)->m_938 == 0x938 ? 1 : -1];

// One row group of the soundtrack screen: label, row, bar, second label, second bar and its five cells.
static __forceinline void SongGroup(SSongView *v, C_vt_003ABED4 *s, int g, const CVec4 &colour, const CVec4 &bar)
{
    CVec2 labelScale(1.0f, 0.5f);
    v->label[g].lab.scale = labelScale;
    v->label[g].lab.colour = colour;
    v->label[g].lab.height = 40.0f;
    v->label[g].lab.parent = (char *)s + 4 + g * 6;
    v->label[g].lab.font = g_font;
    v->label[g].lab.mode = 2;
    CVec2 rowAnchor(0.0f, 0.5f);
    v->row[g].anchor = rowAnchor;
    v->row[g].colour = colour;
    v->row[g].width = 336.0f;
    v->row[g].text = v->text[g];
    v->row[g].m_2c = 1;
    v->row[g].m_28 = 1;
    v->row[g].style = &v->style;
    v->bar[g].colour = bar;
    CVec2 barSize(12.0f, 21.0f), barScale(1.0f, 1.0f);
    v->bar[g].size = barSize;
    v->bar[g].scale = barScale;
    const SSongTint *tint1 = (const SSongTint *)&g_feColour5577E0;     // dword by dword into [esi+off]
    v->bar[g].tint.r = tint1->r;
    v->bar[g].tint.g = tint1->g;
    v->bar[g].tint.b = tint1->b;
    v->bar[g].tint.a = tint1->a;
    v->bar[g].icon = g_feTexture4646C8;
    CVec2 label2Scale(1.0f, 1.0f);
    v->label2[g].lab.scale = label2Scale;
    v->label2[g].lab.colour = colour;
    v->label2[g].lab.height = 22.0f;
    v->label2[g].lab.parent = v->parent2[g];
    v->label2[g].lab.font = g_fontSmall;
    v->label2[g].lab.mode = 3;
    v->bar2[g].colour = bar;
    CVec2 bar2Size(12.0f, 21.0f), bar2Scale(1.0f, 1.0f);
    v->bar2[g].size = bar2Size;
    v->bar2[g].scale = bar2Scale;
    const SSongTint *tint2 = (const SSongTint *)&g_feColour5577F0;
    v->bar2[g].tint.r = tint2->r;
    v->bar2[g].tint.g = tint2->g;
    v->bar2[g].tint.b = tint2->b;
    v->bar2[g].tint.a = tint2->a;
    v->bar2[g].icon = g_feTexture4646C8;
    v->cells[g * 5].draw = (FeCellFn)DrawFeCellFitB;
    v->cells[g * 5].layout = (FeCellFn)FeDrawCellText;
    v->cells[g * 5].obj = &v->label[g];
    v->cells[g * 5 + 1].draw = (FeCellFn)DrawFeCellTextFit;
    v->cells[g * 5 + 1].layout = (FeCellFn)FeTextCellSize;
    v->cells[g * 5 + 1].obj = &v->row[g];
    v->cells[g * 5 + 2].draw = (FeCellFn)DrawFeIcon;
    v->cells[g * 5 + 2].layout = (FeCellFn)FeDrawIconTextAt;
    v->cells[g * 5 + 2].obj = &v->bar[g];
    v->cells[g * 5 + 3].draw = (FeCellFn)DrawFeCellFitB;
    v->cells[g * 5 + 3].layout = (FeCellFn)FeDrawCellText;
    v->cells[g * 5 + 3].obj = &v->label2[g];
    v->cells[g * 5 + 4].draw = (FeCellFn)DrawFeIcon;
    v->cells[g * 5 + 4].layout = (FeCellFn)FeDrawIconTextAt;
    v->cells[g * 5 + 4].obj = &v->bar2[g];
}

// FUNCTION: 0x000837f0 (NONMATCHING w61a 518 kept: the seven CVec2 temporaries as `CVec2 &` parameters of SongGroup bound to function-scope locals, assigned at use: 518, frame 0x48 (scalarised after inlining); all seven with initialisers at the top of SongGroup: frame 0x58 = game but 743 (constants stored up front, not sunk); four at the top, three at use: 588; w53a 665 -> 518: the bar tints (SSongTint now four ints) are copied dword by dword from a pointer view of the colour into `v->bar[g].tint.r..a` (the game stores each as [esi+0x4e0..]; the struct copy `tint = *(const SSongTint *)&g` made VC form `lea edi,[esi+0x4e0]` and store through it: -147 points, insns 461 -> 455 of 454). No effect (665 unchanged): the three CVec2 call arguments of Func_ECB60 as a file-local forceinline wrapper taking `const CVec2 &` (frame stays 0x48), all six declaration orders of box/corner/origin, the seven per-group CVec2 temporaries as one function-level `SSongTemps` struct passed to SongGroup (same frame 0x48: VC still shares the slots). Left: the game defers the last group's cell stores (0x8f0..0x924) between the Func_ECB60 argument builds and starts with a different order of the first stores (0x848/0x84c between 0x810 and 0x814); frame 0x48 vs 0x58. Older: w36b 880 -> 665 (insns 466 -> 461, game 454, frame 0x28 -> 0x48, game 0x58): SongGroup without reference aliases (`SSongRow &r = v->row[g]` etc. made the compiler form lea ecx,[esi+0x410] base registers: every store is now `v->row[g].field`, [esi+off] as in the game: 880 -> 671), the seven per-group CVec2 temporaries as named locals at their use (667) and one `zero` CVec4 for groups 0 and 2 (665); left: the game's table.origin / style.shadow temps share slot 0x38 while ours use 0x10.., zero at 0x40 and sel at 0x50 in the game, constant-load scheduling at the top (game loads four xmm constants first), 426 moved rows; older: functionally complete first pass (all stores, the 15 cells and the Func_ECB60 call follow the disassembly) but the build differs from the game in store order and addressing: the game addresses every field as [esi+off] (members of the screen, no derived pointers) in the order style, group 0 (label, row, bar, label2, bar2, its cells), group 1, group 2; ours keeps cols/cells/style as base registers and hoists constants; frame 0x28 vs 0x58 (the game's CVec2 temporaries stay in the frame); tried: reference views over the screen storage, a single zero CVec4 vs one per group; esc476 955 -> 880: the SSongView member view (every store [esi+off], no cols/cells base registers), the three groups as a forceinline SongGroup (the game's per-group CVec2 slots 0x8..0x3c repeat in each group), the colours passed as `CVec4(g.v)` temporaries (the game holds g_feFade.colour in XMM5 across the stores), the selected bar colour from g_feWhite (0x557990, movaps), the bar tints copied as four dwords (SSongTint); with block-top named CVec2 locals the frame becomes the game's 0x58 and the count 454 = 454 but the score rises to 987 (slots constructed up front); a for loop over the groups stays a loop (1261); left: the CVec2 temp slots (ours share them, frame 0x28), the sel slot (game 0x50, ours 0x40) and the schedule)
void C_vt_003ABED4_Layout(C_vt_003ABED4 *s)
{
    SSongView *v = (SSongView *)s;
    v->table.cells = v->cells;
    v->table.m_1c = v->m_7f0;
    v->cols[4].a = 36.8f;
    v->cols[4].b = 288.0f;
    v->table.cols = v->cols;
    v->cols[3].a = 64.0f;
    v->table.scrollFirst = &v->cols[3];
    v->table.origin = CVec2(-1.0f, -1.0f);
    v->cols[5].a = 3.2f;
    v->cols[5].b = 16.0f;
    v->cols[6].a = 1.6f;
    v->cols[7].a = 1.6f;
    v->cols[7].b = 16.0f;
    v->m_938 = 0;
    v->table.fixedCols = 3;
    v->table.scrollCols = 5;
    v->cols[3].b = 2.0f;
    v->cols[3].c = false;
    v->cols[4].c = false;
    v->cols[5].c = false;
    v->cols[6].b = 112.0f;
    v->cols[6].c = false;
    v->cols[7].c = false;
    for (int i = 0; i < 3; i++) {
        v->cols[i].a = 8.0f;
        v->cols[i].b = 80.0f;
        v->cols[i].c = false;
    }
    v->style.size = 22.0f;
    v->style.shadow = CVec2(2.0f, 2.0f);
    v->style.gap = -2.0f;
    v->style.font = g_fontSmall;
    v->style.m_14 = -1;
    v->style.m_16 = -1;
    CVec4 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    zero.w = 0.0f;
    SongGroup(v, s, 0, CVec4(g_feFade.colour.v), zero);
    CVec4 sel(g_feWhite.v);
    SongGroup(v, s, 1, CVec4(g_feColourSelected.v), sel);
    SongGroup(v, s, 2, CVec4(g_feFade.colour.v), zero);

    CVec2 box(560.0f, 240.0f);
    CVec2 corner(40.0f, 128.0f);
    CVec2 origin(0.0f, 0.0f);
    g_widgetMgr.m_w49D0.Func_ECB60(&corner, &box, 0, &origin, true, &v->table, v->cells + 15);
    Func_84570(s);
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
void C_vt_003ABED4::Slot0()
{
    CONV_ALIGN_NEED();
    int style = 0xF;
    if (g_feScreenPhase != 5)
        return;
    if (g_game.input.MenuAccept(0)) {
        g_options.m_3A = (m_9C0 == 2);
        ApplySoundtrackFlags(this);
        *(int *)((char *)&g_musicPlayer + 0x568) = m_93C;   // 0x411B50
    } else if (g_game.input.MenuBack(0)) {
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
                g_widgetMgr.m_w0D80.Func_D5DA0(0x3000010A, style);
            } else {
                m_9C0 = 1;
                g_widgetMgr.m_w0D80.Func_D5DA0(0x2800010A, style);
            }
        }
        if (g_game.input.MenuUp(0)) {
            if (m_938 > 0) {
                m_938--;
                RestartSongPreview(this, m_938);
                Func_84570(this);
            }
            return;
        }
        if (g_game.input.MenuDown(0)) {
            if ((unsigned)m_938 < ((CMusicPreset *)m_9BC)->count - 1) {
                m_938++;
                RestartSongPreview(this, m_938);
                Func_84570(this);
            }
            return;
        }
        if (!((CSoundtrackInfo *)m_9BC)->m_54)
            return;
        if (g_game.input.MenuLeft(0)) {
            int c = SongFlagsToChoice(m_95C);
            do {
                if (c == 0)
                    c = 4;
                c--;
            } while (!SetSongChoice(m_938, c));
        }
        if (g_game.input.MenuRight(0)) {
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

// FUNCTION: 0x00084b10 (NONMATCHING h2l: 0 in a scratch copy once CSoundtrackInfo::Load 0x155CB0 is a CMusicPlayer member
// (index, out; its `this` unused) called on the player, with `m_9BC = m_9B8 + 0x4E4` re-read: the dead spill is that
// `this`. Needs the audio headers and TUs (merge item B of build/reports/h2l.txt). Before: esc317 class: dead spill the game keeps but never reads (skip);the game spills [m_9B8] to the argument slot [esp+0x10] right after Stop but still reloads m_9B8 for both later uses; ours reloads the spill for the m_9BC store; tried: player local used for the call, for the 0x4E4 store, declaration order; m35: both uses re-read screen->m_9B8 loses the spill entirely (ecx/edx swap), call via player + store re-read: spill used by the call instead. sv41_04: player before Stop 20, both via player 7, player declared before preset 10, single m_9BC store via cur local 4. sv65_06: `int &player = screen->m_9B8` reference for call+store 20. hk1_15: int temp for the store 20; early CMusicPlayerImpl local for Stop 20; no player local 20; player local inside the call branch 30; call via screen + store via player 4 (current); supervisor round: CMusicPlayer-typed player 4; int player for call+store 7; Func_1535C0 stand-in without its opaque g_plFp call 4 (no change); Load stand-in without g_plFp 38 (and it moves Slot0, reverted). The game's spill is dead; suspect: a use of the copy that the optimiser removed after allocation, or memory remat across Func_1535C0 by LTCG mod-ref; esc563: rocallee/xmmclobber show no callee difference, 600 s permuter --gen mix 4; f3c: the copy stored into a one-pointer struct local that is never read, or its address taken into an unused `CMusicPlayer **` (both uses re-reading m_9B8): the store is deleted, 20; best score 4)
// Selects soundtrack `index` (0 = the built-in one) into the screen's preset copy and starts it.
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen)
{
    ((CMusicPlayer *)screen->m_9B8)->Stop();
    CMusicPreset *preset = (CMusicPreset *)&screen->m_960;
    CMusicPlayer *player = (CMusicPlayer *)screen->m_9B8;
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

// esc600: IntToWStr written in an inline candidate. The aligned Func_84570 called it directly, which took its dst
// out of EAX for the whole program (sublink string_001 + this TU; the game keeps EAX). Same rule as worldtime's
// RaceMsgDigits (esc598); harness scores unchanged.
static __forceinline void SongNumberDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, 0);
}

// The line break is appended with the header-inline string helpers (the game expands it at both sites).
// f6c: the copy is a two-parameter inline string append with g_lineBreak passed in (the game sets the source
// up before the destination copy: `mov ecx,0x3EAFE0; mov eax,edi`); a `src` local in the helper gave the
// opposite order (16 -> 4).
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

// FUNCTION: 0x00084570 (NONMATCHING tried: WStrCat calls, WStrLen idx form, forceinline pointer-walk helper, inline WStrCat stand-in (becomes cdecl), row load order, unsigned char flags; esc411: AppendLineBreak copies with `*s = *src; while (*src) *++s = *++src;` from a src pointer declared before the end scan (the game's `mov ecx,0x3EAFE0` before the scan and two walking pointers; WStrCpy gave the dst-src offset form: 166 -> 104; src declared after the scan 66), g_textBank escaped in the driver (the game re-reads it after every inline copy: 104 -> 49), colour.w computed after the x/y/z stores (49 -> 17); left: IntToWStr stand-in value=EDX (game ECX; shift-count and divide bodies move value to the stack), `mov ecx,0x3EAFE0`/`mov eax,edi` order, and a row/line2 EDX/ECX swap in the empty-row arm; f6c 17 -> 4: the IntToWStr stand-in in the shape of C_vt_003AB500.stubs.cpp's has value=ECX (16), and the line break goes through WStrCatInline(s, src) with g_lineBreak passed in, which sets the source up before the destination copy (4); left: in the empty-row arm the game reloads the row slot pointer into EDX and line2 into ECX, ours the other way round (4 rows, all !r); ~45 forms did not move it: row read first/last/between, slot pointer locals (arm, loop top), chained assignments, line1/line2 order (17), shared row variable, no info local, signed compare (7), `if (!row) continue`, inverted condition, direct expressions instead of the locals (14-31), walking pointers in the for header (20-82); best score 4)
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
        SongNumberDigits(number, song + 1);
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
        color.x = kVec4One;
        color.y = kVec4One;
        color.z = kVec4One;
        color.w = kVec4One - AbsInt(i - 1) * 0.4f;
        void *row = *(void **)(base + 0x92C + 4 * i);
        if (row)
            *(CVec4 *)((char *)row + 0x10) = color;
    }
}

// FUNCTION: 0x00084ba0 (NONMATCHING h2l: 0 in a scratch copy with the same change as 0x84B10 (merge item B of
// build/reports/h2l.txt). Tried without it: inline preset helpers and locals (25), the prompt text read directly (31),
// the style cleared from the top (33). Before: frame and structure now match; ours CSEs &g_widgetMgr.m_w0A98 into ESI for Release + the first SetText where the game reloads the constant, plus scratch-register swaps for the Load arg, the m_938 reload, the textbank load and the vtable loads; tried sv61_02: index=0 before the preset copy 35->29, no info local, local caption pointer in one arm (both neutral); esc154: the Release stand-in had this=ESI (a virtual override never address-taken in the harness; the game's is a vtable slot, this=ECX): the widgets stand-in file now builds an instance to emit the vtable, so &m_w0A98 is reloaded for SetText as in the game (29 -> 25); left: scratch rotation only (Load arg ECX vs EAX, m_938 EDX vs ECX, textbank chain EAX/ECX/EDX vs EDX/EAX/ECX, vtable loads); best score 25)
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
            index = 0;
            preset = g_musicPreset;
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
        int style;
        if (((CSoundtrackInfo *)screen->m_9BC)->m_54) {
            g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x184]);
            style = 0xF;
        } else {
            g_widgetMgr.m_w0A98.SetText(0xE, ((CSoundtrackInfo *)screen->m_9BC)->m_name);
            style = 3;
        }
        CFeWidget *prompt = &g_widgetMgr.m_w0D80;
        if (screen->m_9C0 == 1) {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x2800010A, style);
        } else {
            if (prompt->m_active)
                prompt->Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x3000010A, style);
        }
    }
    Func_84570(screen);
}

// FUNCTION: 0x00084cf0 (NONMATCHING only the tail: the game keeps the screen in ECX and builds the 1/2 mode in EAX (xor eax,eax; setne al), ours swaps ECX/EAX; tried: local player, ternary, bool local, song local first, g_options.m_3A direct, if-assigned mode (worse 19), inline set+select helper; sv81_05 also: g_options.m_3A+1, 1+x, mode local at top, unsigned mode, reused loop counter, song local, player reloaded via local, bool local (12), if-mode (9), Func_1539B0 stand-in reading m_548 (all 8 or worse); suspect: allocation order screen vs mode, maybe the Func_1539B0 stand-in shape; esc278 also: as a member C_vt_003ABED4::ApplySoundtrackFlags() (this on the stack, same ret 4 and same 8: the thiscall ECX preference does not apply), this->m_9B8/m_938 direct, a mode local, (int)(bool) + 1 (21); esc324: the driver's direct call removed (game 1 call site, ours 2) = same 8; class: regalloc tie; esc563: 500 s permuter --gen mix 8; f3c (all 8 unless noted): the flags byte and the mode in one reused unsigned/int local, an `unsigned char b` declared outside the loop as in ApplySongOptions (also reused for the option byte), i declared outside the loop, player local for the store only, static inline ShuffleMode(saved) / SetPlayMode(player, byte) / RestartIn(screen, mode), the tail as an inline member of a screen subclass (Restart(mode), Player()/Song() getters) or of a player subclass (SetMode, SetShuffle); 18: a bool helper or parameter, `1 + (x != 0)` through an enum, a `CMusicPlayerImpl **` for both reads; 34: e declared in the loop; best score 8)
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
