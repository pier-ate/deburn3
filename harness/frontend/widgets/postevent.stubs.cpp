#include "common/pin.h"
#include "common/leafclob.h"
// Stand-ins for the callees of src/frontend/widgets/postevent.cpp.
#define FE_ALLOC
#define FE_FONTTEXT
#define FE_FONTTEXT_XMM3
// esc277: the game's SetupFontText body (render2d/sprites, decompdecomp) matched 0xE4270 FeRowSetCaption (6 -> 0:
// its zero/0.5 constant loads follow the callee's body; the hand-written body alone, with or without
// XmmBusy4, kept 6).
#define FE_FONTTEXT_GAMEBODY
#define FE_TITLETEXT_GAMEBODY
#include "common/xmmparam.h"
#include "frontend/widgets/widget_standins.h"
#include "audio/sfxplayer.h"
#include "frontend/fetext.h"
#include "common/align.h"
#include "common/xmmparam.h"

static volatile int g_stubShift, g_stubShiftBy;
static volatile float g_stubF[2];
static void (*volatile g_stubClob)();
static volatile int g_stubSink[16];
static CVec4 *volatile g_stubAligned16;

// FormatMoney / FormatTime: the matched flow/formattext TU as the real callees, with the drivers'
// stand-ins for what it calls (harness/frontend/flow/formattext.drv.cpp).
int           g_language;
UTF16         g_thousandSep = ',';
UTF16         g_minusSign = '-';
UTF16 g_plusSign = '+';
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h; formattext.cpp reads it)
#include "../../../src/frontend/flow/formattext.cpp"
#include "../flow/formattext.string.cpp"
#undef IntToWStr
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits/separator on the stack (caller pops). Shaped like
// playerstats.callees.cpp's: value pinned to ECX as a shift count, dst stored first. The leaf of
// common/inttowstr_leaf.h came out with value pushed here, the digit-loop copy and the real body with dst pushed.
#include "common/inttowstr_comdat.h"



// 0xE5B90 FeResultRowText: now the real draft body in src/frontend/widgets/postevent.cpp (p563).

// 0xE4E10 FeRecordRowText: now the real draft body in src/frontend/widgets/postevent.cpp (p559).



static volatile float g_stubFa, g_stubFb;
static void (__fastcall *volatile g_stubFast)(int, int);

// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { ASM_OPAQUE();   /* esc35: original is opaque (calls asm, tools/standinaudit.py) */ g_stubSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// 0x142200 CSfxPlayer::PlayIntro: this on the stack, ret 4; calls out.
void CSfxPlayer::PlayIntro()
{
    CONV_STACK_THIS();
    g_stubClob();
}

// 0x1421A0 CSfxPlayer::PlayPointsCount: this=ESI; plays a cue once (the real body is in src/audio/pointsounds.cpp).
void CSfxPlayer::PlayPointsCount()
{
    if (!m_busy) {
        g_stubClob();
        m_busy = 2;
    }
}

// 0x5DFD0 MeasurePromptText and PromptDrawPlain: the real bodies (postevent.prompt.cpp, h8w).

#ifdef FE_TITLETEXT_GAMEBODY
// esc282: the game's body is shared in widget_standins.h; the copy below is disabled.
#if 0
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    const wchar_t *end = src;
    while (*end) {
        if (*end == '\\') {
            WStrNCpy(dst, src, size);
            return;
        }
        end++;
    }
    const wchar_t *last = src;
    if (lastWord) {
        last = end;
        while (last > src) {
            last--;
            if (*last == ' ') {
                last++;
                break;
            }
        }
    }
    bool wordStart = true;
    wchar_t *out = dst;
    wchar_t font = L'4';
    do {
        bool space = *src == ' ';
        if (!space) {
            wchar_t f;
            if (wordStart || (*src >= '0' && *src <= '9') || *src == '!' || *src == '?') {
                f = src < last ? L'2' : L'4';
                wordStart = false;
            } else {
                f = src < last ? L'1' : L'3';
            }
            if (f != font) {
                if (out - dst >= size - 1)
                    break;
                *out++ = '\\';
                *out++ = f;
                font = f;
            }
            if (*src == '-')
                space = true;
        }
        if (space)
            wordStart = true;
        if (out - dst >= size - 1)
            break;
        *out++ = *src++;
    } while (src < end);
    *out = 0;
}
#endif
#else
// 0x5A920 FormatTitleText: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;
    __asm { xor ecx, ecx } __asm { xor edx, edx }   // a leaf: leaves XMM alone like the real one; esc189: but clobbers ECX/EDX
}
#endif

// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_stubSink[15] = *value + 1;
    g_stubClob();
    g_stubSink[11] = (int)dst + (int)fmt;
}

// 0x1C68C0 CFeSpritePool::Free out of line: mem=EAX, layer=ECX, this on the stack, ret 4; the FeFree body.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_stubSink[0] = (int)bank;
    g_stubClob();
    g_stubSink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xE7EA0 SlideRowsIn is now defined in src (matched there).
// 0x141F90 CSfxPlayer::PlayTallySwoosh: this=ESI, floats on the stack, ret 8.
void CSfxPlayer::PlayTallySwoosh(float volume, float pitch)
{
    CONV_STACK(volume); CONV_STACK(pitch);
    g_stubClob();
    g_stubSink[11] = (int)this;
    g_stubSink[12] = (int)this + (int)volume;
    g_stubSink[13] = (int)pitch;
}
// 0x141400 CSfxPlayer::PlayVertical: this=EAX, leaf-ish.
void CSfxPlayer::PlayVertical()
{
    g_stubSink[14] = (int)this;
    g_stubClob();
}

// 0xE84E0 UpdateStandings is now defined in src (p486_fe).
// 0x141FF0 CSfxPlayer::PlayTallyCount: this=ESI, tests a flag byte at +0x69, plays a cue (calls out), sets it.
void CSfxPlayer::PlayTallyCount()
{
    char *flag = (char *)this + 0x69;
    if (*flag == 0) {
        g_stubSink[10] = 1;                 // b2x: distinct from PlayPointsCount, else the linker folds the two (0xE86F2 / 0xE878D showed the other name)
        g_stubClob();
        *flag = 2;
    }
}

// 0xE8BC0: the real body is src now (esc75).

// 0xE6F60: the real body now (src, p564).


// 0x1C1740 CGt2dFrame::FreeChildren (this=ECX, caller-pop; calls out): called out of line from Release (0xE99A0).
#include "cg1/fenode.h"
void CGt2dFrame::FreeChildren() { g_stubSink[7] = (int)this; g_stubClob(); }
typedef void (CGt2dFrame::*PFN_FreeKids500)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids500);

// esc330: 0xE4E10's three lookups had no definition, so /FORCE:UNRESOLVED sent all three to one address
// (tools/foldaudit.py FOLD/CALL/unres). The game's are cdecl leaves (id on the stack; a table scan), so are these.
static CgsID g_stubTracks[100], g_stubCars[100];
static int g_stubPlayers[8];
static int g_stubNumPlayers;
int FindTrackIndex(CgsID id)            // 0x158640
{
    for (int i = 0; i < 100; i++)
        if (g_stubTracks[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindTrackIndex);
int FindCrashEventIndex(CgsID id)          // 0x157720
{
    for (int i = 0; i < 100; i++)
        if (g_stubCars[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindCrashEventIndex);
bool NetAllPlayersFinished()            // 0xFEEE0
{
    for (int i = 0; i < g_stubNumPlayers; i++)
        if (g_stubPlayers[i] == 0)
            return false;
    return true;
}
