// HUD TU 106 (config/tu_split.csv, 0x57040-0x58AD0). Only small pieces are decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/inobject.h"
#include <stdio.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupTextBox
#include "core/conv.h"
#include <float.h>
#include "core/maths.h"                 // MinF
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "audio/musicplayerdata.h"      // g_language
#include "debug/entitymgr.h"            // g_frameTime
#include "game/raceobj.h"
#include "game/racers.h"
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "gamemodes/gamemode.h"
#include "net/netsession_min.h"
#include "score/combo.h"
#include "frontend/femode.h"            // g_fe_5A3759
#include "render/graphicsmgr.h"
#include <xmmintrin.h>
#include "hud/strikeout.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "cg1/twodtext.h"   // esc176: DrawRectsRef / Vec2 (StrikeScoreDraw's ring draws)
#include "cg1/fenode.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "hud/timerwidget.h"
#include "hud/awardswidget.h"

// The file's own constants, in the game's order (row 113 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krRankBarX           = 0.0f;
const float krRankTextInset      = 7.0f;
const float krRankBarSizeY       = 110.0f;
const float krRankBarOffsetX     = 36.0f;
const float krRankTextSizeX      = 80.0f;
const float krBarMessageHeight   = 28.0f;
const float krMessageFadeInTime  = 0.07f;
const float krMessageFlashTime   = 0.1f;
const float krMessageGrowLength  = 0.2f;
const float krMessageHoldTime    = 1.0f;
const float krMessageShrinkTime  = 0.3f;
const float krMessageFadeOutTime = 0.1f;
const float krMessageEndDelay    = 0.0f;
const float krGaugeSlideInTime   = 0.2f;
const float krGaugeSettleTime    = 0.1f;
const float krGaugeStayTime      = 4.5f;
const float krGaugeSlideOutTime  = 0.2f;
const float krGaugeEndDelay      = 0.0f;
const float krSlotStartDelay     = 0.0f;
const float krSlotFadeInTime     = 0.1f;
const float krSlotFadeOutTime    = 0.1f;
const float krSlotEndDelay       = 0.0f;
const float krRankBarSizeX       = 190.0f;
const float krGapMessageTime     = 5.0f;
const float krLongMessageTime    = 30.0f;
const float krBoostPromptTime    = 4.0f;
const float krLowBoostTime       = 4.0f;
const int kRankText[3] = { 0x889, 0x88A, 0x88B };
const int kRankGainText[3] = { 0x886, 0x887, 0x888 };
const float krGapBehindLimit     = -300.0f;
const float krGapAheadLimit      = 500.0f;
const float krNoGapMessage       = -5.0f;

const float krBarBoxRim = krRankTextInset * 3.0f;                       // 0x0054FBC4 21
const float krRankRowTop = krHudTextTop;                                // 0x0054FC38 36
const float krRankTextTime = krMessageShrinkTime;                       // 0x0054FBE4 0.3
const float krMessageOpenAt = krMessageFadeInTime;                      // 0x0054FBC0 0.07
const float krMessageFlashed = krMessageOpenAt + krMessageFlashTime;    // 0x0054FBC8 0.17
const float krMessageBig = krMessageFlashed + krMessageGrowLength;      // 0x0054FBF8 0.37
// The compiler counted 24 numbers more here and 12 more in front of krSlotInSeconds (the .bss order shows it): objects that left nothing in the
// image, written as zero vectors. How many there were, and their names, are guesses.
const CVec2 kMessagePosA(0.0f, 0.0f), kMessagePosB(0.0f, 0.0f), kMessagePosC(0.0f, 0.0f), kMessagePosD(0.0f, 0.0f), kMessagePosE(0.0f, 0.0f), kMessagePosF(0.0f, 0.0f);
const CVec2 kMessageSizeA(0.0f, 0.0f), kMessageSizeB(0.0f, 0.0f), kMessageSizeC(0.0f, 0.0f), kMessageSizeD(0.0f, 0.0f), kMessageSizeE(0.0f, 0.0f), kMessageSizeF(0.0f, 0.0f);
const float krMessageStayMoment = krMessageBig + krMessageHoldTime;     // 0x0054FBF0 1.37
const float krMessageShrinkEnd = krMessageStayMoment + krMessageShrinkTime; // 0x0054FC3C 1.67
const float krMessageDim = krMessageShrinkEnd + krMessageFadeOutTime;   // 0x0054FC24 1.77
const float krMessageFinish = krMessageDim;                             // 0x0054FBD4 1.77
const float krGaugeApproachTime = krGaugeSlideInTime;                   // 0x0054FC10 0.2
const float krGaugeSettledAtValue = krGaugeApproachTime + krGaugeSettleTime; // 0x0054FC20 0.3
const float krGaugeHold = krGaugeSettledAtValue + krGaugeStayTime;      // 0x0054FBD0 4.8
const float krGaugeOut = krGaugeHold + krGaugeSlideOutTime;             // 0x0054FBA0 5
const float krGaugeTotal = krGaugeOut;                                  // 0x0054FBEC 5
const float krGaugeEndLeft = krScreenWidth;                             // 0x0054FC34 640
const float krGaugeHalfX = krScreenWidth * 0.5f;                        // 0x0054FBD8 320
const float krGaugeEndWidth = krGaugeEndLeft - krGaugeHalfX;            // 0x0054FC50 320
const float krGaugeInPos = krGaugeHalfX + krFifty;                      // 0x0054FBB0 370
const float krGaugeBackX = krGaugeHalfX;                                // 0x0054FBCC 320
const float krGaugeOvershootWidth = krGaugeInPos - krGaugeBackX; // 0x0054FC28 50
const float krGaugeSwingX = krGaugeInPos;                               // 0x0054FBBC 370
const float krGaugeEntryPath = 0.0f - krGaugeSwingX;                    // 0x0054FC08 -370
const float krGaugeLabelRoom = 128.0f - (krBarBoxRim + 15.0f);          // 0x0054FBF4 92
const float krBarInnerTop = 94.0f - (krBarBoxRim + 15.0f);              // 0x0054FBDC 58
const float krRankDelay = krMessageFinish + 2.0f;                       // 0x0054FC44 3.77
const float krSlotSwapSeconds = krSlotFadeInTime;                       // 0x0054FC0C 0.1
const CVec2 kSlotPosA(0.0f, 0.0f), kSlotPosB(0.0f, 0.0f), kSlotPosC(0.0f, 0.0f), kSlotPosD(0.0f, 0.0f), kSlotPosE(0.0f, 0.0f), kSlotPosF(0.0f, 0.0f);
const float krSlotInSeconds = krSlotSwapSeconds + krRankDelay;          // 0x0054FC30 3.87 (q28x: the compiler loads the second term first, 0x267C00)
const float krRankEmptyAt = krSlotInSeconds + krSlotFadeOutTime;        // 0x0054FC04 3.97
const float krRankLastDone = krRankEmptyAt;                             // 0x0054FC14 3.97
const float krBarFitWidth = krScreenRight - 30.0f;                      // 0x0054FBB8 580

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants113(float r) { return r * krRankBarX + r * krRankBarSizeY + r * krRankBarOffsetX + r * krRankTextSizeX + r * krMessageEndDelay + r * krGaugeEndDelay + r * krSlotStartDelay + r * krSlotEndDelay + r * krGapMessageTime + r * krLongMessageTime + r * krGapBehindLimit + r * krNoGapMessage; }

// ---- from strikeout.cpp (tools/filemerge.py --move) ----
// 0x1C1530 CGt2dFrame::AddChild inlined into the widget (as in hud_009.cpp's SetRoot).
static __forceinline CGt2dFrame *StrikeAddChild(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (!block)
        block = 0;                              // the game's `xor eax,eax; jmp`
    else {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    // esc613: parent, pos and size block-relative, then the advance (esc612 form), colour off the new n
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// An (id, pool) pair of the score widget (+0xC0 / +0xC4 and +0x138 / +0x13C).
struct CBarSlotRef
{
    int   id;
    short pool;
};

// FUNCTION: 0x00056db0 ?Prepare@CB3HUDScore@@QAE_NHHHH@Z (MATCH m9h 3 -> 0, 70 forms: the cleared pair set up before the root, and an
// equal-arm store of m_130 on `(short)(int)r == pool`. History: m6c 3 unchanged, 50 forms 3-54: `pool ? zero : 0` gives a fresh xor (5), but in EAX with the pool in AX. h17d 3 unchanged, 14 more forms of the cleared pair. h15d 3 unchanged, 24 forms (memset local elsewhere, SetRef / ClearRef helpers, whole-struct copy, store orders): the zero register stays EAX, the game's is EDX. h13d 18 -> 3: the root through a slot, the pool
// id read before the first pair, the second pair copied from a memset pair (the game's fresh `xor edx,edx`: only a
// memset local escapes the EBX zero). Left: that zero is in EAX, the game's in EDX. Tried h13d: ~100 forms (memset
// straight into the members 13-16 with a `lea`, value-initialised structs 13-17, every order of the tail stores >= 3).
// Older: esc626 36 -> 20: the tail int stores m_c0/m_c4/m_138/m_13c through slots (they had sunk below `pop edi`); left: the m_poolId load before the c0 store, the game's fresh `xor edx,edx` for m_138/m_13c; tried: `*p13c = *p138 = 0` with plain c0 (worse), an id local read first (22); f7b: m_c0/m_c4 and m_138/m_13c are two (int, short) pairs with the same shape and the game writes the second pair from one fresh zero (`xor edx,edx; mov [138],edx; mov [13c],dx`); every form folds the zero into EBX: a short / bool / int zero local, `*p13c = (short)(*p138 = 0)`, `*p13c = (short)*p138` (20), `Set(v, pool)` / `Clear(v)` helpers on pointers (36) or on a struct view (22), four AssignRef stores (20, same as the slots), without the slots 36; esc613 162 -> 36: StrikeAddChild in the
// esc612 form (`if (!block) block = 0;`, parent/pos/size block-relative with size through CVec2*, block++, colour)
// 148, `(mask & 1) == 1` (the game's dec/neg/sbb/inc) 132, m_progress = &m_racer->progress read back 71 (the
// player/mask home swap below went with it), m_total/m_slot[0]/m_slot[1] in the game's store order 69, the reset's
// size through CVec2* 48, GetLapCount() called into a local before the pointToPoint test 36. Left: m_root loaded
// early (before the 0x110 store; root local 36), the tail m_138/m_13c from a fresh `xor edx,edx` with the ebx zero
// stores sinking below `pop edi` (chained `m_138 = m_13c = 0` 35, int local 36); older: structure/stores match; ESI/EDI/EBX homes swapped: the game homes player=EBX (loaded first from [ebp+8]) and mask=EDI, ours player=EDI, mask=EBX, so ~137 lines differ by register; the 3rd-declared param always goes to the stack; tried: 4 declaration orders, p/m copy locals, racer local; the ps2 name is CB3HUDScore::Prepare(int player, EHUDAlign anchor, int flags, int mask))
bool CB3HUDScore::Prepare(int anchor, int flags, int player, int mask)
{
    CB3HUDComponent::Init(2, player, 4, 2, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    m_playerIdx = player;
    CRacer *racer = &g_raceState.racerPool[player];
    m_racer = racer;
    m_progress = &m_racer->progress;
    m_on = (mask & 0x10) != 0x10;
    m_13f = (mask & 1) == 1;
    m_140 = (mask & 2) == 2;
    m_141 = (mask & 4) == 4;
    m_142 = (mask & 8) == 8;
    m_bonus = false;
    if (g_game.current && g_game.current->owner == reinterpret_cast<CTask *>(&g_game.series) && g_game.series.event)
        m_bonus = IsBonusEvent(g_game.series.event->id);
    int laps = g_game.current->GetLapCount();   // esc613: the game calls it before the pointToPoint test
    if (g_raceState.pointToPoint || laps <= 1)
        m_140 = false;
    m_pos = -1.0f;
    m_d4 = 0;
    m_d8 = 0;
    m_108 = 0;
    m_10c = 0;
    m_114 = 0.0f;
    m_11c[0] = false;
    m_11c[1] = false;
    m_11c[2] = false;
    m_11c[3] = false;
    m_11c[4] = false;
    m_124 = 5.0f;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    m_total = 0;
    m_slot[0] = 0;
    m_slot[1] = 0;
    m_2c = 0;
    CBarSlotRef none;                   // h13d: the second pair is copied from a cleared one (a zero of its own)
    memset(&none, 0, sizeof(none));
    CHudSprite **root = &m_root;        // h13d: through a slot, so it is loaded after the zero stores (18 -> 10)
    CGt2dFrame *n = StrikeAddChild((CGt2dFrame *)*root);
    m_node = n;
    CGt2dFrame *r = m_node;
    r->pos.x = 0.0f;        // the game's own reset of the new node's rectangle
    r->pos.y = 0.0f;
    CVec2 *rs = &r->size;   // esc613: the esc612 size pointer (pos zeros first, as the game)
    rs->x = 1.0f;
    rs->y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    m_b4 = 0.0f;
    short *poolId = &m_poolId;
    short pool = *poolId;               // read before the first pair is written
    int *c0 = &m_c0;                    // esc626: slots on c0/c4/138/13c keep them above `pop edi` (36 -> 20)
    *c0 = 0;
    short *c4 = &m_c4;
    *c4 = pool;
    int *p138 = &m_138;
    short *p13c = &m_13c;
    *p138 = none.id;
    *p13c = none.pool;
    // Matching (m9h): both arms are the same and no instruction is left. The compare keeps `r` (EAX) and `pool` (CX) alive
    // up to here, so the zero of the second pair gets EDX.
    if ((short)(int)r == pool)
        m_130 = -5.0f;
    else
        m_130 = -5.0f;
    m_134 = 0;
    m_118 = g_k3A7950;
    return true;
}

// A short string buffer: the inline text and an optional heap pointer that replaces it.
struct SShortText
{
    UTF16  text[30];
    UTF16 *heap;
};

// ---- StepBarWidget 0x57040 helpers --------------------------------------------------------------------
// TODO(merge): CRaceProgress fields +0x68 +0x74 +0x80 +0x124 (combo) +0x2CC +0x2DC +0x2E0 +0x2E8[8] +0x500 +0x608
// +0x7D4[6] are not in include/game/racers.h yet; addressed by offset here.
template <class T> static __forceinline T &PField(const void *base, int off) { return *(T *)((char *)base + off); }

#define g_463C60 IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60 compared with progress+0x68 (0x24400)
#define g_multiRules0 IN_OBJECT(g_game, 0x2d9a0, CB3GameMode *)  // 0x004D4B40
#define g_multiRules2 IN_OBJECT(g_game, 0x2da88, CB3GameMode *)  // 0x004D4C28
#define g_teamRules1 IN_OBJECT(g_game, 0x2dd00, CB3GameMode *)  // 0x004D4EA0

// The text ids of the three rank messages (0x38983C: "you are ..." / 0x389848: "N places to ...").
// kRankText and kRankGainText stand with the file's constants at the top.

// Time of the split ring entry `i` (8 entries, valid within the current lap), -1 if outside it.
static __forceinline float RingAt(CRaceProgress *p, int i)
{
    if (i < 0)
        return -1.0f;
    int end = (PField<int>(p, 0x2E0) + 1) * p->lap + PField<int>(p, 0x2DC);
    if (end - i >= 8 || end <= i)
        return -1.0f;
    return PField<float>(p, 0x2E8 + (i % 8) * 4);
}

static __forceinline const UTF16 *BarText(int index) { return g_textBank->strings[index]; }

// The split count a racer has passed: (splits per lap) * lap + the split of this lap.
static __forceinline int BarSplit(CRaceProgress *p)
{
    int n = PField<int>(p, 0x2E0) + 1;
    n *= p->lap;
    return n + PField<int>(p, 0x2DC);
}

// True while a message that started at `start` is due: after the entry's last one and not yet too old.
static __forceinline bool BarWindow(CB3HUDScore *widget, CBarEntry *entry, float start)
{
    if (start > *(float *)((char *)entry + 0x88) && start + krGaugeTotal > widget->m_progress->time)
        return true;
    return false;
}

// A distance in miles, or in kilometres where the language uses them.
static __forceinline float BarUnits(float d)
{
    if (g_language == 0 || g_language == 1)
        d *= 0.0006213712f;
    else
        d *= 0.001f;
    return d;
}

// CRaceProgress::LapDistance (0x194380) expanded (i4p: the whole body, although its last line is dead at the caller).
static __forceinline float SplitPos(CRaceProgress *p)
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    float start = 0.0f;
    if (p->split)
        start = g_raceState.splits[p->split - 1].distance;
    float seg = g_raceState.splits[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(PField<int>(p, 0x350) + 1) + (p->splitFrac * seg + start);
}
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt);
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit);

// esc447: only CScoreCombo::Post (x2) and Max are called out of line here (plus LapDistance, never inline):
// inline_depth(0) around those three statements only; a function-wide depth(0) also left RingAt, BarText,
// PField, RaceLength and LapProgress as calls the game does not make.
// w48h (1029, no change): the zero's home is a ranking effect, not the flags' type. All ten flags as `int` also leave the zero in
// ESI (1136, dword stores of ESI); a chain `a = b = .. = false` (1029) folds to the same immediates. w16a's toy T05/T07
// (byte zero stores across calls) give `xor ebx,ebx` + `mov [..], bl`, so the game's zero web is byte-restricted at allocation
// time (EBX, though ESI/EDI are free over +1D..+D1) and ours is not: the byte stores here sit in one call-free block and are
// immediates before the allocator sees them. LapDistance / LapFraction still show UNRES-style DIFF(regs) (ours EDX / EAX, game
// ECX: see t10 / esc356 below, both measured no score change).
// w49x (1006, unchanged; re-tested on the faithful LapDistance/LapFraction stand-ins, both conv lines SAME now, 6/8 kept):
// the zero is still in ESI (EBX in the game), the skeleton diff is 141 of 958 as before. Tried and reverted: (1) the first
// racer loop through `CRacer *r` (`r->progress.numLaps`, `r->progress.LapDistance()`) = the game's `[eax+0x1394]` with
// `lea ecx,[eax+0x10d0]` after the numLaps load, 949 -> 959 insns, but the zero then moves to EDI: 1017; (2) the same for the
// two ring loops (`prog != &r->progress`): 1068; (3) RingAt's sum written `2DC + (2E0+1)*lap`: identical code (VC
// canonicalises the operand order). The game re-reads 2E0 and `lap` for the first RingAt (`inc; imul [esi+0x14]`) while
// keeping 2DC in ECX; ours CSEs the whole `end` into EBP. Zero web ranking: game = [0x73A188] ESI, [0x73A184] EDI, zero EBX,
// g_language EBP; ours = zero ESI, then EDI / EBX / EBP.
// FUNCTION: 0x00057040 ?StepBarWidget@@YGXPAVCB3HUDScore@@M@Z
// k3c 272 -> MATCH: the first loop computes RaceLength in each arm of the point-to-point test, as the kind 2 loop does. The compiler
// joins the two copies again, but their uses are counted twice, so the two race globals are coloured before the zero
// (ESI, EDI; the zero EBX) and the unit factor is applied in place (272 -> 2); `entry` declared before `fresh` (2 -> 0).
// History (what follows describes older drafts): i7p 304 -> 272, ~230 forms: from 0x571F0 to the end only jump
// distances differ now, everything left is in the first 0x190 bytes. (1) The zero: the game has i and the constant 0 in one register, EBX,
// so the flags are `mov [..],bl`; ours has them in ESI. A dword zero store inside the first loop (before or after its call) gives EBX and
// all eleven bl stores, two extra ones behind the loop give ECX / cl, so the game's source has more dword zero stores in reach; byte or
// float zeros, compares with 0, `(bool)i`, exposed flags, one `i` for all loops do not. (2) `movaps` copy of `left` before the unit factor.
// i4p 429 -> 304: LapDistance's whole body expanded in the kind 2 loop,
// one sound call per case 10-12, distance and units as inlines (~1,500 forms). h18d 564 -> 429: one loop variable for the whole function, the flags in the order the game clears
// them, the distance built in one variable, distMsg set before the text is formatted, the second test of diff (~430 forms). Left: the zero in ESI (game EBX, ESI saved after it),
// the kind 2 loop walks racers[] through the gap pointer in the game. h11d 1006 -> 564; an unused `int i = 0;` before the ring loops gives 524: not kept)
// h11d: BarWindow tests the CBarEntry (+0x88), the combo is re-read from widget->m_progress at each Post, the messages are one
// straight else-if chain with the lap message first, the per-racer tests each repeat `!finished`, g_frameTime escapes in the
// harness. Left: the zero register (game EBX, ours ESI) and what follows from it. REVIEW: the two identical FormatIntUnit arms
// stand for the game's dead `cmp eax,1` (singular and plural text ids are both 0x89F); bonusText is unset until bonusMsg.
// w46a (1029, no change; skeleton diff 127 of 958, so what is left is registers and slots): the game keeps ONE zero in
// EBX for dword AND byte stores (`xor ebx,ebx`; `mov [esp+0x38],bl` before the early return, ten flag byte stores `bl`),
// ours keeps it in ESI and writes every byte flag as `mov byte ptr [..], 0` (an ESI zero has no byte form: the web was
// not constrained to a byte register). Tried: `countdown = false` at its declaration (the game stores [esp+0x2b] at entry;
// 1066), the flags as `char` (1033), neither moved the zero to EBX. The game's first RingAt re-multiplies
// `(e0+1)*lap` after `idx` while keeping 0x2DC in ECX: EBX holds the zero, so idx is rematerialised (a consequence of
// the zero's home, not of the source).
// First transcription from the disassembly + Ghidra pseudo-C, one harness run (957 differing lines, frame 0x114
// vs the game's 0x11c; the game keeps `widget` on the stack, ours loads it into EBP). Guesses to check: the
// value passed to FormatInt for the ordinal message (0x575d5), the type-4 branch order, the
// text indexes (strings[] = byte offset / 4). Not tried: flag-variable merging, goto-based layouts.
// Per-frame state step of the bar widget (the message line under the race HUD): picks the message of the
// frame (gap to the next rival, split, ordinal lap, boost low, bonus, distance, countdown) and shows it.
void __stdcall StepBarWidget(CB3HUDScore *widget, float dt)
{
    UTF16 buf[64];                      // auStack_e4
    const UTF16 *unitText;              // uStack_f0
    int   type = 1;                     // iStack_110
    const UTF16 *shown = 0;
    CBarEntry *entry = (CBarEntry *)&widget->m_2c;
    bool  fresh = false;                // uStack_f4

    if (widget->m_progress->time < 0.01f)
        return;

    const UTF16 *bonusText;             // set together with bonusMsg
    // in the order the game clears them, which is the order of the message chain below
    bool  gapMsg = false;
    bool  splitMsg = false;
    bool  boostLow = false;
    bool  bonusMsg = false;
    bool  frontMsg = false;
    bool  rearMsg = false;
    bool  distMsg = false;
    bool  lastMsg = false;
    bool  allDone = false;
    bool  countdown = false;

    bool twoRacer = g_game.current && g_game.current->mode == &g_multiRules0 && g_raceState.numRacers == 2;
    bool  show = true;

    if (widget->m_130 == -5.0f) {
        float best = FLT_MAX;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *r = g_raceState.racers[i];
            if (!r->progress.finished) {
                CRaceProgress *rp = &r->progress;
                float left;
                if (g_raceState.pointToPoint) {
                    left = RaceLength(rp->numLaps);
                    left -= rp->LapDistance();
                    left -= rp->distanceOffset;
                } else {
                    left = RaceLength(rp->numLaps);
                    left -= rp->LapProgress();
                }
                left = BarUnits(left);
                if (left < best)
                    best = left;
            }
        }
        float v = (float)(int)best;
        widget->m_130 = v;
        widget->m_130 = MinF(v, 5.0f);
    }

    CRaceProgress *prog = widget->m_progress;
    if (prog->lap >= 0) {
        int idx = BarSplit(prog);
        if (widget->m_d8 < idx) {
            int   last = idx - 1;
            CRaceProgress *me = widget->m_progress;
            float mine = RingAt(me, last);
            if (prog->rank > 1) {
                float ahead = -1.0f;
                {
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *r = g_raceState.racers[i];
                        if (prog != &r->progress) {
                            float t = RingAt(&r->progress, last);
                            if (ahead < t)
                                ahead = t;
                        }
                    }
                    if (0.0f < ahead && ahead <= mine) {
                        float diff = mine - ahead;
                        if (diff >= 2.0f) {
                            int whole = (int)diff;
                            FormatInt(&whole, buf, BarText(0x87A));
                            gapMsg = true;
                            if (twoRacer && whole > 3) {
#pragma inline_depth(0)
                                ((CScoreCombo *)((char *)widget->m_progress + 0x124))->Post(0x8F, 0, -1, false);
#pragma inline_depth()
                            }
                        } else if (diff >= 1.0f) {
                            WStrNCpy(buf, BarText(0x87C), 0x40);
                            gapMsg = true;
                        }
                    }
                }
                widget->m_d8 = idx;
            } else {
                float behind = FLT_MAX;
                {
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *r = g_raceState.racers[i];
                        if (prog != &r->progress) {
                            float t = RingAt(&r->progress, last);
                            if (0.0f < t && t < behind)
                                behind = t;
                        }
                    }
                    if (behind < FLT_MAX) {
                        if (mine < behind) {
                            float diff = behind - mine;
                            if (diff >= 2.0f) {
                                int whole = (int)diff;
                                FormatInt(&whole, buf, BarText(0x879));
                                gapMsg = true;
                                if (twoRacer && whole <= 5 && 0.0f < widget->m_progress->LapFraction()) {
#pragma inline_depth(0)
                                    ((CScoreCombo *)((char *)widget->m_progress + 0x124))->Post(0x8D, 0, -1, false);
#pragma inline_depth()
                                }
                            } else {
                                if (diff >= 1.0f) {
                                    WStrNCpy(buf, BarText(0x87B), 0x40);
                                    gapMsg = true;
                                }
                                if (twoRacer) {
#pragma inline_depth(0)
                                    ((CScoreCombo *)((char *)widget->m_progress + 0x124))->Post(0x8D, 0, -1, false);
#pragma inline_depth()
                                }
                            }
                        }
                        widget->m_d8 = idx;
                    }
                }
            }
        }
    }

    // The rank-ordinal message (1st, 2nd, ... lap marks).
    prog = widget->m_progress;
    if (PField<int *>(prog, 0x80) != 0 && PField<int>(prog, 0x68) != widget->m_d4 &&
        PField<float>(prog, 0x500) + krBoostPromptTime < prog->time) {
        int cur = PField<int>(prog, 0x68);
        widget->m_d4 = cur;
        int k = PField<int>(prog, 0x74);
        if (k == 4)
            k = 0;
        else if (k == 2 || ++k == 4)
            goto afterRank;
        {
            if (cur == PField<int *>(prog, 0x80)[k] - 1)
                WStrNCpy(buf, BarText(kRankText[k]), 0x40);
            else
                FormatInt(&PField<int *>(prog, 0x80)[k], buf, BarText(kRankGainText[k]));
            type = 0xC;
            splitMsg = true;
        }
    }
afterRank:

    if (!g_game.current || g_game.current != (CLink *)&g_game.crashSetup2P ||
        g_game.current->mode == &g_teamRules1) {
        bool low = widget->m_progress->boost < 0.1f;
        if (low != widget->m_11c[3]) {
            if (low)
                boostLow = true;
            else
                widget->m_11c[3] = false;
        }
    }

    if (g_game.current->mode == &g_teamRules1 && PField<int>(widget->m_progress, 0x68) == g_463C60 - 1) {
        if (widget->m_114 == 0.0f)
            widget->m_114 = krLowBoostTime;
        else {
            widget->m_114 -= g_frameTime;
            if (widget->m_114 <= 0.0f) {
                splitMsg = true;
                WStrNCpy(buf, BarText(0x309), 0x40);
                widget->m_114 = -1.0f;
            }
        }
    }

    if (widget->m_bonus && !widget->m_11c[4]) {
        if (widget->m_progress->boostBar.m_fill >= widget->m_progress->boostBar.m_minFill && !widget->m_progress->boostBar.m_boosting) {
            widget->m_124 -= g_frameTime;
            if (widget->m_124 <= 0.0f) {
                bonusText = BarText(0x89);
                widget->m_124 = krPromptMargin;
                bonusMsg = true;
                widget->m_11c[4] = true;
            }
        } else
            widget->m_124 = 5.0f;
    }

    if (g_game.current->mode->V37() == 2) {
        CRaceProgress *local = &g_raceState.racerPool[0].progress;
        bool front = true;
        bool rear = true;
        int n = 0;
        if (!local->finished) {
            front = false;
            rear = false;
        }
        for (int i = 0; i < g_raceState.numRacers; i++) {
            // matching: both arrays reached from one element pointer, which the compiler turns into the game's walked pointer
            CRacer *const *racer = &g_raceState.racers[i];
            const float *gap = (const float *)((char *)racer + (0x18F0 - 0x24));     // each racer's distance to the local player
            CRacer *r = *racer;
            if (!r->progress.finished && krGapBehindLimit < *gap)       // (q38x) 0x00389854 by name: final-link.md "q37x"
                front = false;
            if (!r->progress.finished && *gap < krGapAheadLimit)
                rear = false;
            {
                if (!r->progress.finished && !r->progress.retired && (r->progress.kind != 2 || !((CNetPlayer *)r->progress.ai)->m_dropped)) {
                    CRaceProgress *rp = &r->progress;
                    float d;
                    if (g_raceState.pointToPoint) {
                        d = RaceLength(rp->numLaps);
                        d -= SplitPos(rp);
                        d -= rp->distanceOffset;
                    } else {
                        d = RaceLength(rp->numLaps);
                        d -= rp->LapProgress();
                    }
                    if (g_language == 0 || g_language == 1) {
                        d *= 0.0006213712f;
                        unitText = BarText(0x7DA);
                    } else {
                        d *= 0.001f;
                        unitText = BarText(0x7D9);
                    }
                    if (0.0f < widget->m_130 && d < widget->m_130) {
                        int shownDist = (int)widget->m_130;
                        distMsg = true;
                        if (shownDist == 1)     // singular and plural share one text in the game (its dead `cmp eax,1`)
                            FormatIntUnit(&shownDist, buf, BarText(0x89F), &unitText);
                        else
                            FormatIntUnit(&shownDist, buf, BarText(0x89F), &unitText);
                        widget->m_130 -= 1.0f;
                    }
                }
            }
            if (!r->progress.finished && !r->progress.retired &&
                (r->progress.kind != 2 || !((CNetPlayer *)r->progress.ai)->m_dropped) &&
                PField<int>(&r->progress, 0x608) == 0)
                n++;
        }
        if (front)
            frontMsg = true;
        if (rear)
            rearMsg = true;
        if (widget->m_134 != 1 && n == 1)
            lastMsg = true;
        widget->m_134 = n;
    }

    if (g_fe_5A3759) {
        allDone = true;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i] && !g_netSession.m_players[i]->m_dropped) {
                allDone = false;
                break;
            }
        }
        if (PField<bool>(g_game.current->mode, 0x5C)) {    // TODO(merge): CB3GameMode+0x5C (m_5c of the group-C modes)
            countdown = true;
            widget->m_118 -= dt;
        } else {
            countdown = false;          // the game's `xor bl,bl` at 0x57AC9
            widget->m_118 = 20.0f;
        }
    }
    int lapsLeft = g_game.current->GetLapCount();

    if (allDone) {
        shown = BarText(0xC44);
        type = 0x18;
        fresh = true;
        show = false;
    } else if (countdown) {
        SShortText arg;
        char num[32];
#pragma inline_depth(0)
        int secs = Max((int)(widget->m_118 + 0.9f), 0);
#pragma inline_depth()
        const UTF16 *fmt = BarText(0xC42);
        arg.heap = 0;
        sprintf(num, "%d", secs);
        Utf8ToUnicode(num, arg.text, 30);
        WStrFormat(buf, fmt, arg.heap ? arg.heap : arg.text, 0, 0, 0);
        shown = buf;
        type = 0x18;
        fresh = true;
        show = false;
    } else if (boostLow && BarWindow(widget, entry, widget->m_progress->time)) {
        widget->m_11c[3] = true;
        shown = BarText(0x88C);
        type = 9;
        g_sfx.Play(g_sfx.m_channelA, 0xB894EB49168A0000ULL, 1.0f, 1.0f, false, 0.0f);
    } else if (widget->m_140 && widget->m_progress->lap + 1 == lapsLeft &&
               BarWindow(widget, entry, PField<float>(widget->m_progress, 0x2CC))) {
        shown = BarText(0x7F1);
        show = true;
    } else if (widget->m_141 && gapMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = buf;
        show = true;
    } else if (splitMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = buf;
    } else if (bonusMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        show = false;
        shown = bonusText;
    } else if (frontMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = BarText(0x89D);
    } else if (rearMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = BarText(0x89E);
    } else if (distMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = buf;
    } else if (lastMsg && BarWindow(widget, entry, widget->m_progress->time)) {
        shown = BarText(0x8A0);
    }

    ShowBarEntry(shown, entry, widget, type, dt, fresh);
    if (!shown || !show)
        return;

    switch (type) {
    case 9:
        g_sfx.Play(g_sfx.m_channelA, 0x5370D087C0000000ULL, 1.0f, 1.0f, false, 0.0f);
        return;
    case 14:
        g_sfx.Play(g_sfx.m_channelA, 0xBEBB1CDB8DB40000ULL, 0.9f, 1.0f, false, 0.75f);
        return;
    case 4: {
        int diff = 0;
        if (g_game.current && g_game.current->owner == (CTask *)&g_game.series && g_game.current->mode == &g_multiRules2)
            diff = PField<int>(&g_raceState.racerPool[0].progress, 0x68) -
                   PField<int *>(&g_raceState.racerPool[0].progress, 0x80)[2];
        if (diff > 0) {
            if (diff < 5) {
                g_sfx.PlayTakedownHit(diff);
                return;
            }
            if (diff > 4) {             // always true: the game tests it again (0x57E9C)
                int level = diff - 5;
                if (level > 4)
                    level = 4;
                g_sfx.PlayTakedown(level);
                return;
            }
            break;
        }
        g_sfx.PlayTakedownHit(0);
        return;
    }
    case 10:                            // i4p: one copy per case gives the game's jump table without a byte index table
        g_sfx.Play(g_sfx.m_channelA, 0x6048D35D03000000ULL, 1.0f, 1.0f, false, 0.0f);
        break;
    case 11:
        g_sfx.Play(g_sfx.m_channelA, 0x6048D35D03000000ULL, 1.0f, 1.0f, false, 0.0f);
        break;
    case 12:
        g_sfx.Play(g_sfx.m_channelA, 0x6048D35D03000000ULL, 1.0f, 1.0f, false, 0.0f);
        break;
    }
    if (type == 1 || type == 2 || type == 5 || type == 6 || type == 7 || type == 8) {
        g_sfx.Play(g_sfx.m_channelA, 0xB9A33E7654300000ULL, 0.75f, 1.0f, true, 0.0f);
        g_sfx.Play(g_sfx.m_channelA, 0x6048D35D03000000ULL, 0.5f, 1.0f, true, 0.25f);
    }
}

void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);   // 0x0005A920 (hud_016)
extern UTF16 g_barTitleBuf[];           // 0x00463A50 shared scratch for the formatted prompt title

// CFeTexDict::Alloc 0x1C6850 a second time, with the layer as the first parameter (m9h). ShowBarEntry loads and pushes the
// parent before it sets up the layer, most other callers the other way round, and one declaration can't give both. The two
// bodies compile to the same code, so the linker's /OPT:ICF folds them into the one function at 0x1C6850.
struct CTexDictNodes : CFeTexDict
{
    CFeSpriteDef *AllocNode(int layer, int parent);
};

// Moves the first block of the list's heap free list to the front of its used list; 0 if the heap is empty.
static inline CFeBlock *MoveBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}

CFeSpriteDef *CTexDictNodes::AllocNode(int layer, int parent)
{
    CONV_STACK(parent);
    CFeBlock *block = MoveBlock(&m_layers[layer].blocks);
    char *spr = (char *)(block + 1);
    *(int *)(spr + 0x38) = parent;
    return (CFeSpriteDef *)spr;
}

// The text-box set-up block of case 24, built once (guard bit 0 of the dword at 0x754C60).
struct SBarBoxParams
{
    float  x, y;                        // +0x00 offset 1.5, 1.5
    float  size, scale;                 // +0x08 30, -5
    CFont *font;                        // +0x10 g_graphicsManager.m_font
    short  a, b;                        // +0x14 0, -1
    // w49n: built field by field at run time (the game writes the floats from its pool, then g_graphicsManager.m_font and the shorts)
    __forceinline SBarBoxParams() : x(1.5f), y(1.5f), size(30.0f), scale(-5.0f), font(g_graphicsManager.m_font), a(0), b(-1) {}
};
void PlaceBarGauge(CBarGauge *g, CB3HUDScore *w);

// FUNCTION: 0x00057FA0 ?ShowBarEntry@@YGXPBGPAUCBarEntry@@PAVCB3HUDScore@@HM_N@Z (MATCH m9h 150 -> 0: AllocNode(layer, parent), a second body of
// CFeTexDict::Alloc with the other parameter order (above); /OPT:ICF folds the two. History: i5p 159 -> 150: temporaries for the prompts' pos / pivot, the second length tests its first
// character before the loop, the colours constructed. h14d 152 -> 159 = the whole-program link's score: the driver now links the real SetPromptText (hud_012.prompt.cpp; the stand-in never read pos / pivot / colour). ~2,400 forms: 125 at best with the game's `ret 0x10`; the 72-75 forms are false, they push `text` (ret 0x14) or give frame 0x38 for the game's 0x48. h7d 161 -> 152: the run-out test is `slide < 0`
// with the free first. No gain: temporaries for pos / pivot, a sprite local, box constructor forms (~230 variants), the real
// SetPromptText (159) or SetupTextBox body. h5h: no gain. The 161 is flattered: SetPromptText's
// stand-in in hud_012.show.cpp never uses pos / pivot / colour, so LTCG drops them and the case 9-12 pushes with them;
// using them scores 173. SetText / SetPromptText orders: 158 at best. Older: w49n 245 -> 168: SBarBoxParams has a (__forceinline) constructor so the box is built at run time under the guard bit like the game (was an aggregate with the floats in static data), the SetupTextBox stand-in clobbers XMM0-5 only (xmm7 zero survives, as the game), the buf length loop walks a pointer (`while (*c) { c++; n++; }`, the game's second strlen; the first stays indexed), pos/pivot are written inside each case-24 arm, case 1 copies LerpCall's result through a temp (`colour = LerpCall(..)`, frame 0x48); left: the s_box ctor's schedule (guard or/store, font load order), case 1's colour copies come after the pushes in ours, the else arm's pos/pivot stores sit after all pushes in ours, EAX/EDX vs ECX/EDX homes; older note, esc550: the function-wide inline_depth(0) removed (LerpCall is noinline already, no wrapper needed) and `colour2 = g_hudManager.colourHi`: identical code, 274; structure, calls, switch targets and the stack/EAX arguments agree; differs in register homes (game: entry=EBX direct and never saved, text copied EAX->ESI, sprite cached in ESI per case, xmm7 kept as zero; ours: text=EBX, entry=ESI, zero in xmm0) and frame 0x48 vs 0x38; tried: member vs __stdcall free function, parameter order (e,text)/(text,e), per-case sprite locals, 0.0f <= slide vs slide >= 0; esc437 339 -> 293: inline_depth(0) had kept the SBarBoxParams ctor and CVec4::operator= as calls: aggregate-initialised static s_box, one sprite pointer for the 8 stores, `colour2.v = ...v`; esc439 293 -> 274: the SetText DIFF(regs+ret) was the __forceinline CHudSprite::SetText view kept out of line by inline_depth(0) (a this=ECX ret 0x24 wrapper), now ((CFeSprite *)..)->SetText; tried: case 1 `colour.v = LerpCall(..).v` (the game copies the result from [eax] into its own slot: frame 0x48 = the game's, but 278), also with colour2 declared first (278); left: conv DIFF(regs) e=ESI vs EBX; f13c (read only, 245 today, conv lines all SAME): leads from the diff: (a) the game is 15 instructions longer: in the text-box case it WRITES the box parameters at 0x754C48..0x754C60 at run time (`movss [0x754c48],xmm0; [0x754c4c]; 0.x -> [0x754c50]; [0x754c54]; mov [0x754c60],ecx`), so s_box is not an aggregate-initialised static there but a global filled by assignments; (b) it keeps a zero in XMM7 from 0x58029 across FormatTitleText 0x5A920 / SetPromptText 0x5AA60 / SetupTextBox 0x1C2790 and re-zeroes it only after SetText 0xF68E0, so those stand-ins must leave XMM6/XMM7 alone (tools/xmmclobber.py: SetupTextBox stand-in MORE = clobbers ALL, the game's writes XMM0-5 only); (c) case 1 copies LerpCall's result from [eax] into its own slot before colour2)
// Sets up or refreshes one text bar: formats the string into the entry, allocates its text sprite
// from the owner's player view, lays the text out by `type` and then (once the sprite exists)
// places the gauge, restarting the slide time when `fresh` and otherwise running it down; when it
// has run out the sprite is freed.
void __stdcall ShowBarEntry(const UTF16 *text, CBarEntry *e, CB3HUDScore *owner, int type, float dt, bool fresh)
{
    if (text) {
        CFeTexDict *dict = (CFeTexDict *)&owner->m_owner->players[owner->m_player].view;
        UTF16 *buf = (UTF16 *)((char *)e + 8);
        *(float *)((char *)e + 0x88) = *(float *)((char *)owner->m_progress + 0xC) + krGaugeTotal;
        WStrNCpy(buf, text, 0x40);
        e->slide = krGaugeTotal;
        if (!e->m_00)
            e->m_00 = (int)((CTexDictNodes *)dict)->AllocNode(e->layer, (int)e->sprite);
        {
            CHudSprite *sp = (CHudSprite *)e->sprite;   // esc437: loaded once, 8 stores through it (game)
            sp->pos.x = 0.0f;
            sp->pos.y = 0.0f;
            sp->size.x = 1.0f;
            sp->size.y = 1.0f;
            sp->colour.x = 1.0f;
            sp->colour.y = 1.0f;
            sp->colour.z = 1.0f;
            sp->colour.w = 1.0f;
        }
        switch (type) {
        case 1: {
            CVec4 colour(LerpCall(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f).v);   // w49n: temp + copy, as the game (frame 0x48)
            CVec4 colour2(g_hudManager.colourHi.v);
            CVec2 pos, pivot;
            pivot.x = 0.5f;
            pivot.y = 0.0f;
            pos.x = 0.0f;
            pos.y = 0.0f;
            // esc439: CFeSprite::SetText directly; under inline_depth(0) the __forceinline CHudSprite::SetText
            // view stays an out-of-line wrapper (this=ECX, ret 0x24: the conv DIFF esc437 saw)
            ((CFeSprite *)e->m_00)->SetText(&pos, &pivot, &colour, &colour2, krBarMessageHeight, 1.25f, buf, 0x11, krBarFitWidth);
            break;
        }
        case 9: {
            CHudSprite *spr = (CHudSprite *)e->m_00;
            FormatTitleText(g_barTitleBuf, buf, 0x50, false);
            spr->SetPromptText(g_graphicsManager.m_font, &CVec2(0.0f, 0.0f), &CVec2(0.5f, 0.0f), &g_hudManager.barColour, 4, 2, 0, 32.0f, g_barTitleBuf, 0, krBarFitWidth);   // esc208: push 0x42000000 (was 128.0f)
            break;
        }
        case 10:
        case 11:
        case 12: {
            CHudSprite *spr = (CHudSprite *)e->m_00;
            FormatTitleText(g_barTitleBuf, buf, 0x50, false);
            spr->SetPromptText(g_graphicsManager.m_font, &CVec2(0.0f, 0.0f), &CVec2(0.5f, 0.0f), &g_hudManager.barColour, 1, 2, 0, 32.0f, g_barTitleBuf, 0, krBarFitWidth);   // esc208: push 0x42000000 (was 128.0f)
            break;
        }
        case 24: {
            const UTF16 *a = text;
            int lenText = 0;
            while (a[lenText])
                lenText++;
            int lenBuf = 0;
            if (*buf) {
                const UTF16 *c = buf;
                do {
                    c++;
                    lenBuf++;
                } while (*c);
            }
            if (lenText > lenBuf) {
                // w49n: the box parameters are a function-local static with a constructor, built on first use
                // (the guard bit at 0x754C60); the game writes pos/pivot after it, per arm
                static SBarBoxParams s_box;
                CVec2 pos, pivot;
                pivot.Set(0.5f, 0.0f);
                pos.Set(0.0f, 0.0f);
                ((CFeSpriteDef *)e->m_00)->SetupTextBox(560.0f, &pos, &pivot, (const struct CFeFade *)&g_hudManager.colourHi, text,
                                                     &s_box, 3, 2);
            } else {
                CVec2 pos, pivot;
                pivot.y = 0.0f;
                pivot.x = 0.5f;
                pos.Set(0.0f, 0.0f);
                ((CFeSprite *)e->m_00)->SetText(&pos, &pivot, &g_hudManager.colourHi, &g_hudManager.colourHi, 30.0f, 1.25f, buf, 9, krBarFitWidth);
            }
            break;
        }
        }
        e->m_90 = *(int *)e->m_00;
    }
    if (e->m_00) {
        if (fresh) {
            e->slide = krGaugeSettledAtValue;
            PlaceBarGauge(e, owner);
        } else {
            e->slide = e->slide - dt;
            if (e->slide < 0.0f) {
                CFeTexDict *dict = (CFeTexDict *)&owner->m_owner->players[owner->m_player].view;
                dict->Free(e->layer, (void *)e->m_00);
                e->m_00 = 0;
            } else {
                PlaceBarGauge(e, owner);
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00058380 ?Update@CB3HUDScore@@UAEXM@Z
// (formerly not matching: formerly not matching: the game builds an ebp frame with `and esp,-8` (an alignment mode inherited from its callees) and pushes edi then esi; ours has no frame; tried aligned CVec2/CVec4 locals in the 0x57040 and 0x585B0 stand-ins and in the driver entry)
void CB3HUDScore::Update(float dt)
{
    StepBarWidget(this, dt);
    Refresh(dt);
}

// FUNCTION: 0x000583b0
void PlaceBarGauge(CBarGauge *g, CB3HUDScore *w)
{
    float x;
    if (g->slide < krGaugeApproachTime) {
        float d = (krGaugeApproachTime - g->slide) * 5.0f;
        x = d * krGaugeEntryPath + krGaugeSwingX;
    } else if (g->slide < krGaugeSettledAtValue) {
        float d = (krGaugeSettledAtValue - g->slide) * g_k3A7F34;
        x = d * krGaugeOvershootWidth + krGaugeBackX;
    } else if (g->slide < krGaugeHold)
        x = krGaugeHalfX;
    else if (g->slide < krGaugeOut)
        x = (1.0f - (krGaugeTotal - g->slide) * 5.0f) * krGaugeEndWidth + krGaugeHalfX;
    CVec2 pos;
    pos.x = x - krScreenWidth * 0.5f;
    pos.y = w->m_on ? 55.0f : 0.0f;
    g->sprite->pos = pos;
    CVec2 size;
    size.x = 1.0f;
    size.y = 1.0f;
    g->sprite->size = size;
}

// FUNCTION: 0x000584f0
void __fastcall SetBarSlot(int idx, int value, CB3HUDScore *w)
{
    CONV_STACK(w);
    if (w->m_on && w->m_slot[idx] != value) {
        if (w->m_pos < 0.0f)
            w->m_pos = krRankLastDone;
        else if (w->m_pos < krSlotSwapSeconds) {
            float t = (krSlotSwapSeconds - w->m_pos) * g_k3A7F34;
            w->m_pos = t * g_k3A69C4 + krSlotInSeconds;
        } else if (w->m_pos < krSlotInSeconds)
            w->m_pos = krSlotInSeconds;
        w->m_slot[idx] = value;
        int total = 0;
        w->m_total = 0;
        for (int i = 0; i < 2; i++) {
            total += w->m_slot[i];
            w->m_total = total;
        }
    }
}
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt);

// FUNCTION: 0x000585b0 ?Refresh@CB3HUDScore@@QAEXM@Z
// f16b 38 -> MATCH: the counter's first block uses three named locals. `int shown = m_108;` read BEFORE the m_10c
// statement (the game loads m_total into EDX and m_108 into ECX before the subtract: 38 -> 19), `int target =
// m_10c;` read after the m_108 store and before Min (the game reloads it after the store: 4) and `int step =
// (m_10c - shown) / 20;` as its own statement (the quotient's sign fix lands in EAX, not ECX: MATCH).
// Notes from the rounds before (f12b 108 -> 38: the bar's u (inv * 38)
// and v (inv * 19) are named products that are then scaled by the size ratio, u first (the game keeps 27/190 in
// XMM2 and multiplies last; `inv * 19.0f * aspect` let VC fold inv * aspect first); the bar's anchor is a named
// CVec2 declared before inv; the text buffer is named as m_padE8 at both uses, no `text` local (the game copies
// EDI to EAX for FormatInt's cursor). Left: only the first block (m_total into EDX before the subtract, m_10c
// reloaded after the m_108 store for Min). esc521 185 -> 157: each SetText's pivot/pos
// and each colour CVec4 in its own { } block (frame 0x4c -> the game's 0x2c, esc507), size declared before inv
// and the bar's u/v scaled by size.y / size.x, g_textBank escaped in the driver (esc506: the game loads it after
// the pushes; also 0x57040 1582 -> 1568); left: m_total loaded into EDX before the subtract, m_10c reloaded after
// the m_108 store for Min, the first SetText's push/store order, the u/v ratio held in XMM2 (ours folds it into
// the products), FormatInt's `add eax,2`; tried: `m_108 += Max(..)` (same), an `aspect` local (same).
// esc429 252 -> 185: hud_012.standins.cpp's SetText now has the game's convention (this + 7 on the stack, text=EAX, pivot=ECX, ret 0x20; was this=EBX, ret 0x1c: conv DIFF -> SAME), no other change; the frame grew to 0x4c (both SetText calls' pivot/pos get own slots, the game's share [esp+0x28..0x44]); function-scope pivot/pos assigned per call scored 285 (reverted). Older note: frame 0x2c and the bar's pivot/off/size slots now match the game (esc51: the bar is placed with the inline CHudSprite::Place, whose by-reference arguments keep their own slots; was 0x1c); left: m_total is loaded into EDX before the subtract, the Max/Min calls take different registers, and the bar's inverse-width maths is scheduled differently; tried: view per call vs hoisted, shared pivot/pos locals, total local)
void CB3HUDScore::Refresh(float dt)
{
    int shown = m_108;
    m_10c = *(int *)((char *)m_progress + 0x4C) - m_total;
    int step = (m_10c - shown) / 20;
    m_108 += Max(step, 1);
    int target = m_10c;
    m_108 = Min(m_108, target);
    float p = m_pos - dt;
    m_pos = p;
    if (p < 0.0f) {
        if (m_20) {
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_20);
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_24);
            m_20 = 0;
            m_24 = 0;
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_28);
            m_28 = 0;
        }
        return;
    }
    float a;
    if (krSlotSwapSeconds > p)
        a = 1.0f - (krSlotSwapSeconds - p) * g_k3A7F34;
    else if (krSlotInSeconds > p)
        a = 1.0f;
    else
        a = (krRankEmptyAt - p) * g_k3A7F34;
    if (!m_20) {
        CHudView *view = &m_owner->players[m_player].view;
        m_20 = (int)view->AllocSprite(m_poolId + 1, m_root);
        m_24 = (int)view->AllocSprite(m_poolId + 1, m_root);
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(krRankTextInset, krRankRowTop - 22.0f);
            ((CHudSprite *)m_20)->SetText(&pos, &pivot, &g_hudManager.white, &g_hudManager.white, krHudPanelGap, 1.0f, g_textBank->strings[0x7DB], 9, FLT_MAX);
        }
        CHudSprite *bar = view->AllocSprite(m_poolId + 1, m_root);
        CVec2 size(krRankBarSizeX, krSafeMarginHeight);     // (q37x) 0x003897A8 by name: final-link.md "q37x"
        CVec2 anchor(0.0f, krSafeBorderX - 22.0f);
        float inv = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
        m_28 = (int)bar;
        float aspect = size.y / size.x;
        float texU = inv * 38.0f;
        float texV = inv * 19.0f;
        bar->u = texU * aspect;
        bar->v = texV * aspect;
        bar->Place(anchor, CVec2(0.5f, 0.5f), size, g_hudManager.barColour, DrawSplitBar);
    }
    {
        CVec4 c = g_hudManager.white;
        c.w = a;
        ((CHudSprite *)m_20)->colour = c;
    }
    FormatInt((wchar_t *)m_padE8, m_108);
    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(14.0f, krRankRowTop - 22.0f);
        ((CHudSprite *)m_24)->SetText(&pos, &pivot, &g_hudManager.barColour, &g_hudManager.colourLo, 30.0f, 1.0f, (wchar_t *)m_padE8, 0x41, FLT_MAX);
    }
    {
        CVec4 c2;
        c2.x = 1.0f;
        c2.y = 1.0f;
        c2.z = 1.0f;
        c2.w = a;
        ((CHudSprite *)m_24)->colour = c2;
    }
}
// ---- end of it ----

// The TU's own animation constants (the 31 TU-local .CRT$XCU initialisers 0x267660+, after the H1-H5 blocks), as
// non-const statics so the code loads them like the game. Names are the last digits of the .bss address 0x54fXXX.

// FUNCTION: 0x000589e0 ?FormatInt@@YAXPBHPAGPBG@Z
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    SShortText arg;
    char       num[32];
    arg.heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(num, arg.text, 30);
    WStrFormat(dst, fmt, arg.heap ? arg.heap : arg.text, 0, 0, 0);
}

// FUNCTION: 0x00058a40 ?FormatIntUnit@@YAXPBHPAGPBGPAPBG@Z
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    SShortText t[2];                    // the number, then the unit
    char       num[32];
    t[0].heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(num, t[0].text, 30);
    t[1].text[0] = 0;
    t[1].heap = (UTF16 *)*unit;
    WStrFormat(dst, fmt, t[0].heap ? t[0].heap : t[0].text, t[1].heap ? t[1].heap : t[1].text, 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
UTF16 g_barTitleBuf[80];                                 // 0x00463A50
// ==== end of data ====
