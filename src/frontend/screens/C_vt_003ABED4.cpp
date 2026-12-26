// Front-end screen C_vt_003ABED4 (g_screenMgr+0x18F0), the custom-soundtrack selection screen
// (config/tu_split.csv tu 227, 0x83500-0x84E1F, .CRT$XCU segment 212..218: headers H1 H2 H3 H5 H4
// H6). The row's boundaries are wrong in places: 0x84320 and 0x84330 are the middle of Slot0
// (0x84260..0x8456F, 784 bytes), whose tail has the sound cues. Slot0's vtable entry is 0x84260,
// Slot1's 0x848A0. Not yet decompiled: Activate (0x83500), the layout (0x837F0, 2663 bytes),
// Slot0 and 0x84570.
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 229 of config/xcu/header_profiles.csv).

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
#include "input/options.h"            // g_sfxAltMixer
#include "cg1/wstring.h"
#include "cg1/fenode.h"                 // FeTextCellSize, FeDrawIconTextAt
#include "frontend/fedraw.h"            // DrawFeIcon
#include "frontend/feicons.h"           // g_graphicsManager.m_font
#include "frontend/fecommon.h"          // g_feFade.m_white
#include "core/maths.h"
#include "core/vec4.h"
#include "render/graphicsmgr.h"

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
    fader.m_64 = g_feFade.m_19fd;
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
// (history: was NONMATCHING; dds1: m_538 branch, ActivateCaller through a volatile pointer, front-end globals in the driver escape (ddc's context); only the store order differs: the game stores g_feFade.m_screen/flag/timer/phase before this->m_9B8/m_9BC, ours hoists the m_9B8/m_9BC stores above them (7 operand, 3 moved); ResetSoundtrackFader helper (CONV_ALIGN16_OBJ) + g_musicPlayer.m_538 branch ported from ddc took 132 -> 27; tried earlier: direct call from HarnessEntry, noinline caller helper, CVec4 locals in stand-ins, SS_R7B stand-ins; best score 27)
// Entering the soundtrack screen: sets up the caption, the hints and the fader, switches the music
// player to mode 3 and starts the preview of the current soundtrack.
bool C_vt_003ABED4::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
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
    SSongCell      cells[3][5];         // +0x878 per row group (m23w: two dimensions, 0x837F0 48 -> 0)
    char           m_92c[0x938 - 0x92C];
    int            m_938;               // +0x938
};
typedef char CheckSongView[sizeof(SSongBar) == 0x40 && (int)&((SSongView *)0)->cells == 0x878 && (int)&((SSongView *)0)->m_938 == 0x938 ? 1 : -1];

static __forceinline CVec4 SongZero()
{
    CVec4 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    zero.w = 0.0f;
    return zero;
}
void __stdcall Func_84570(C_vt_003ABED4 *screen);

void __stdcall Func_84570(C_vt_003ABED4 *screen);      // 0x84570 (ret 4; not yet decompiled)

// FUNCTION: 0x000837f0
// m23w 48 -> MATCH: the cells are a two-dimensional array, cells[group][column], not cells[group * 5 + column].
// Older notes: (m18w 48 unchanged, 14 builds: cell / obj / label addresses in locals 48, a slot reference 98, obj first in the cells 83-105, its store last 177, a cell pointer 419. m9w 48 unchanged, 9 forms: any volatile store or equal arms in the group loop stops its unrolling (1136). m5c 48 unchanged, 7 forms: the first cell's obj set earlier 73-103, the last cell's obj first 50. i9s 82 -> 48: table members, then its origin, then the columns in plain member order: the head
// is right. Left: `lea ebx,[label 0]` + its store four rows early, 1.0f and 560.0f loaded earlier, the last icon store later. i5s 389 -> 82, frame 0x58 and 454 insns as the game: the three groups are a `for` loop that the compiler unrolls (each temporary's lifetime then spans all three copies, so the seven CVec2 keep separate slots), with every CVec2 assigned straight into its member. Left: the order of the first table / column stores, of the first group's cell stores and of a few constant loads (about 2,500 climbed store orders). Older notes on the three-call form: h14d (389 unchanged): ten forms of SongGroup's seven CVec2 (assigned from a temporary, set through a reference / pointer / by-value helper, declared together and assigned later, in a block, const references) give the same code; one inlined set-up per record 862; the groups written out 530; `CVec2 q[7]` 373 but frame 0x68; ~300 store orders and CVec4 argument forms 384 at best. h11d 515 -> 389 (behaviour fix: both bars' and the second label's scale is (0.5, 0.5), not (1, 1): XMM0 = [0x3B1684] at 0x83ABC..0x83BA2; the "tints" 0x5577E0 / 0x5577F0 are g_iconRects[19] / [20]). Left: the game keeps the group's seven CVec2 slots apart (frame 0x58); a `CVec2 q[7]` assigned per component does that (-16) and all seven as arguments give the 0x58 frame with the stores up front. Older: w61a 518 kept: the seven CVec2 temporaries as `CVec2 &` parameters of SongGroup bound to function-scope locals, assigned at use: 518, frame 0x48 (scalarised after inlining); all seven with initialisers at the top of SongGroup: frame 0x58 = game but 743 (constants stored up front, not sunk); four at the top, three at use: 588; w53a 665 -> 518: the bar tints (SSongTint now four ints) are copied dword by dword from a pointer view of the colour into `v->bar[g].tint.r..a` (the game stores each as [esi+0x4e0..]; the struct copy `tint = *(const SSongTint *)&g` made VC form `lea edi,[esi+0x4e0]` and store through it: -147 points, insns 461 -> 455 of 454). No effect (665 unchanged): the three CVec2 call arguments of Func_ECB60 as a file-local forceinline wrapper taking `const CVec2 &` (frame stays 0x48), all six declaration orders of box/corner/origin, the seven per-group CVec2 temporaries as one function-level `SSongTemps` struct passed to SongGroup (same frame 0x48: VC still shares the slots). Left: the game defers the last group's cell stores (0x8f0..0x924) between the Func_ECB60 argument builds and starts with a different order of the first stores (0x848/0x84c between 0x810 and 0x814); frame 0x48 vs 0x58. Older: w36b 880 -> 665 (insns 466 -> 461, game 454, frame 0x28 -> 0x48, game 0x58): SongGroup without reference aliases (`SSongRow &r = v->row[g]` etc. made the compiler form lea ecx,[esi+0x410] base registers: every store is now `v->row[g].field`, [esi+off] as in the game: 880 -> 671), the seven per-group CVec2 temporaries as named locals at their use (667) and one `zero` CVec4 for groups 0 and 2 (665); left: the game's table.origin / style.shadow temps share slot 0x38 while ours use 0x10.., zero at 0x40 and sel at 0x50 in the game, constant-load scheduling at the top (game loads four xmm constants first), 426 moved rows; older: functionally complete first pass (all stores, the 15 cells and the Func_ECB60 call follow the disassembly) but the build differs from the game in store order and addressing: the game addresses every field as [esi+off] (members of the screen, no derived pointers) in the order style, group 0 (label, row, bar, label2, bar2, its cells), group 1, group 2; ours keeps cols/cells/style as base registers and hoists constants; frame 0x28 vs 0x58 (the game's CVec2 temporaries stay in the frame); tried: reference views over the screen storage, a single zero CVec4 vs one per group; esc476 955 -> 880: the SSongView member view (every store [esi+off], no cols/cells base registers), the three groups as a forceinline SongGroup (the game's per-group CVec2 slots 0x8..0x3c repeat in each group), the colours passed as `CVec4(g.v)` temporaries (the game holds g_feFade.colour in XMM5 across the stores), the selected bar colour from g_feFade.m_white (0x557990, movaps), the bar tints copied as four dwords (SSongTint); with block-top named CVec2 locals the frame becomes the game's 0x58 and the count 454 = 454 but the score rises to 987 (slots constructed up front); a for loop over the groups stays a loop (1261); left: the CVec2 temp slots (ours share them, frame 0x28), the sel slot (game 0x50, ours 0x40) and the schedule)
void C_vt_003ABED4_Layout(C_vt_003ABED4 *s)
{
    SSongView *v = (SSongView *)s;
    v->m_938 = 0;
    v->table.fixedCols = 3;
    v->table.scrollCols = 5;
    v->table.cols = v->cols;
    v->table.scrollFirst = &v->cols[3];
    v->table.cells = v->cells[0];
    v->table.m_1c = v->m_7f0;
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
    v->style.m_14 = -1;
    v->style.m_16 = -1;
    // The three row groups: label, row, bar, second label, second bar and the group's five cells. The compiler unrolls
    // the loop; the second group is the selected one.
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
        v->label[g].lab.parent = (char *)s + 4 + g * 6;
        v->label[g].lab.height = 40.0f;
        v->label[g].lab.font = g_graphicsManager.m_font;
        v->label[g].lab.mode = 2;
        v->row[g].anchor = CVec2(0.0f, 0.5f);
        v->row[g].colour = colour;
        v->row[g].width = 336.0f;
        v->row[g].style = &v->style;
        v->row[g].text = v->text[g];
        v->row[g].m_2c = 1;
        v->row[g].m_28 = 1;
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
        // m23w: [group][column], not [group * 5 + column]: that alone decides the order of these stores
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
    g_widgetMgr.m_w49D0.Func_ECB60(&corner, &box, 0, &origin, true, &v->table, v->cells[3]);
    Func_84570(s);
}

void ApplySongOptions();                                     // 0x84DD0
void __stdcall NextSoundtrack(C_vt_003ABED4 *screen);       // 0x84BA0
void __stdcall ApplySoundtrackFlags(C_vt_003ABED4 *screen); // 0x84CF0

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
    if (g_feFade.m_phase != 5)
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
    g_feFade.m_phase = 3;
    g_feFade.m_result = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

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

// Empties row i's three texts. matching (k3s, 4 -> 0): the helper works the addresses out again from (base, i); with the
// caller's number / line1 / line2 pointers passed in it is 14, written in place 4 (row slot and line2 in ECX / EDX swapped).
static __forceinline void ClearSongRow(char *base, int i)
{
    *(UTF16 *)(base + 0x04 + 6 * i) = 0;
    *(UTF16 *)(base + 0x110 + 0x100 * i) = 0;
    *(UTF16 *)(base + 0x580 + 0x40 * i) = 0;
}

// FUNCTION: 0x00084570
// (esc411: AppendLineBreak copies with `*s = *src; while (*src) *++s = *++src;`; g_textBank escaped in the driver; colour.w
// computed after the x / y / z stores. f6c: the line break goes through WStrCatInline(s, src).)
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
            ClearSongRow(base, i);
            void *row = *(void **)(base + 0x92C + 4 * i);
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

// FUNCTION: 0x00084b10
// h2l/h4h: the dead spill of the player is the unused `this` of CMusicPlayer::LoadSoundtrack; the player is read into a
// local before the call and m_9B8 is read again for the last store.
// Selects soundtrack `index` (0 = the built-in one) into the screen's preset copy and starts it.
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen)
{
    ((CMusicPlayer *)screen->m_9B8)->Stop();
    CMusicPreset *preset = (CMusicPreset *)&screen->m_960;
    CMusicPlayer *player = (CMusicPlayer *)screen->m_9B8;
    if (index < 1) {
        *preset = g_musicPreset;
    } else {
        player->LoadSoundtrack(index - 1, preset);
        preset->m_50 = index;
    }
    if (*(int *)&screen->m_960[4]) {
        ((CMusicPlayerImpl *)screen->m_9B8)->Func_1535C0(preset, 0, screen->m_9C0);
        screen->m_9BC = screen->m_9B8 + 0x4E4;
    } else {
        screen->m_9BC = (int)preset;
    }
}

// FUNCTION: 0x00084ba0
// esc154: the widgets stand-in file builds an instance to emit the vtable, so Release has this=ECX as in the game.
// h2l/h4h: the scratch-register rotation came from CMusicPlayer::LoadSoundtrack's unused `this` (see 0x84B10).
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
            ((CMusicPlayer *)screen->m_9B8)->LoadSoundtrack(index - 1, &preset);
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

// FUNCTION: 0x00084cf0 (i4s 8 -> MATCH: the mode is an int set in both arms of an if. History: only the tail: the game keeps the screen in ECX and builds the 1/2 mode in EAX (xor eax,eax; setne al), ours swaps ECX/EAX; tried: local player, ternary, bool local, song local first, g_options.m_3A direct, if-assigned mode (worse 19), inline set+select helper; sv81_05 also: g_options.m_3A+1, 1+x, mode local at top, unsigned mode, reused loop counter, song local, player reloaded via local, bool local (12), if-mode (9), Func_1539B0 stand-in reading m_548 (all 8 or worse); suspect: allocation order screen vs mode, maybe the Func_1539B0 stand-in shape; esc278 also: as a member C_vt_003ABED4::ApplySoundtrackFlags() (this on the stack, same ret 4 and same 8: the thiscall ECX preference does not apply), this->m_9B8/m_938 direct, a mode local, (int)(bool) + 1 (21); esc324: the driver's direct call removed (game 1 call site, ours 2) = same 8; class: regalloc tie; esc563: 500 s permuter --gen mix 8; f3c (all 8 unless noted): the flags byte and the mode in one reused unsigned/int local, an `unsigned char b` declared outside the loop as in ApplySongOptions (also reused for the option byte), i declared outside the loop, player local for the store only, static inline ShuffleMode(saved) / SetPlayMode(player, byte) / RestartIn(screen, mode), the tail as an inline member of a screen subclass (Restart(mode), Player()/Song() getters) or of a player subclass (SetMode, SetShuffle); 18: a bool helper or parameter, `1 + (x != 0)` through an enum, a `CMusicPlayerImpl **` for both reads; 34: e declared in the loop; best score 8)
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
    int mode;               // written in both arms (i4s): the sum lands in EAX, the screen in ECX
    if (saved[0x3A])
        mode = 2;
    else
        mode = 1;
    ((CMusicPlayerImpl *)screen->m_9B8)->m_548 = mode;
    ((CMusicPlayerImpl *)screen->m_9B8)->Func_1539B0(*(int *)((char *)screen + 0x938));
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
