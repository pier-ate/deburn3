// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB4C0.cpp.
#include "core/inobject.h"
#include "frontend/C_vt_003AB4C0.h"
#include "cg1/fenode.h"
#include "render/eatrax.h"
// esc678: FE_W3B_SET without its CFeTexDict::Alloc / Free stand-ins (the real render2d_006.cpp bodies come from
// C_vt_003AB4C0.r2d6.cpp): only the FeFreeRootSprite stand-in and the globals.
#define FE_FREEROOT_FUNC
#include "frontend/widgets/widget_standins.h"
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
CFeTexDict    g_feTexDict;
void *volatile g_feEscape[] = { &g_feTexDict.m_layers, &g_feNextLayer, &g_feWidgets };
#include "common/xmmparam.h"
#include "common/align.h"
#include "core/vec4.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"
#include "frontend/fetext.h"
#include "frontend/C_vt_003AB5D8.h"
#include "hud/hudplayer_min.h"          // CHud (hudwidget.h's CFont clashes with eatrax.h's)

#include "core/rdataconst.h"
extern const float g_k3A7950 = 20.0f;
extern const float g_k3A2928 = 100.0f;
extern const float g_k3A55F8 = 0.75f;
extern const float g_k3A7F34 = 10.0f;
CB3HelpBarComponent g_w4C0;
int g_feScreenPhase;
float g_fe_557A60;  extern float g_fe_570814;
#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
float g_fe_570848, g_fe_570868, g_fe_57087C;  extern float g_fe_570820;
unsigned short *g_feTextHeap;
CVec4 g_fe_5578B0;
CFont *g_font;
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// h6w: &g_752D80 (tools/escadd.py: 0xCA8F0 57 -> 30, its score in the whole-program link).
void *volatile g_escape4C0[] = { &g_feTexDict.m_textureId, &g_fe_46889C, /* not g_fe_570868: esc245, 0xC9870 */ &g_fe_5578B0, &g_font, &g_feTextHeap, &g_752D80, &g_fe_557A60 /* m45x: 0xCA8F0 */ };
// 0xC9B00 line layout: now the real draft body in src/frontend/widgets/C_vt_003AB4C0.cpp (p559).
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: corners=EAX, colour=ECX, origin/count/uvs on the stack.
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
static void *volatile g_esc2;
int g_stripColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).

// 0xCA090 SetHelp is real source in src (esc76; called by SetHelpOne 0xC9F10, this=EAX, help=EBX).
static volatile int g_sk[16];
static volatile float g_sf[16];

// Callees of 0xCA700.
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C
CB3HUDManager g_hudManager;
void *volatile g_escapeCA700[] = { &g_worldTime, &g_audioTime, &g_engineDuckTime, &g_hudManager, &g_sfx };   // g_hudManager: its colourLo/colourHi
// 0x63F50 FormatMoney: out=EAX, value=EDX.
void __fastcall FmSink(int a, int b) { g_feSink[11] = a + b; }
PIN_FUNC(FmSink);
static UTF16 *volatile g_fmOut;
void FormatMoney(UTF16 *out, int value)
{
    FmSink(0, value);                   // value in EDX (its first use)
    g_fmOut = out;
    g_feClob();
}
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_feSink[12] = channel;
    g_feClob();
    g_feSink[13] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth)
{
    ALIGN_NEED();
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_feSink[14] = (int)text;
    g_feSink[15] = (int)pivot;
    g_feClob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}
__declspec(noinline) void MoneyCaller(int v, bool last) { g_w4C0.Func_CA700(v, last); }

// 0xC9F50 has `and esp,-8` in the game (its callers don't align for it): reach it from a function that
// only a data pointer references, so the address of the helper is taken in non-aligned code.
static __declspec(noinline) void NoAlignCaller() { ALIGN_UNTRUSTED_CALL(g_w4C0.Func_C9F50()); }
static void (*volatile g_noAlign)() = &NoAlignCaller;

static const unsigned short *volatile g_ca3a0Text;
static __declspec(noinline) void CallCA3A0() { g_w4C0.Func_CA3A0(g_ca3a0Text, g_ca3a0Text + 1); }   // 0x72BA3: this=EBX
static void (*volatile g_callCA3A0)() = &CallCA3A0;

static CFeSpriteDef g_helpSpr;
static __declspec(noinline) void CallDrawHelp() { DrawHelpBox(&g_helpSpr, &g_fe_46889C); }

extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *text, bool a, bool b, float w)
{
    ALIGN_PROVIDER();
    g_w4C0.SetHelpOne(text, b ? 1 : 0, w);
    g_w4C0.UpdateBounds();
    g_w4C0.Func_CA200(text);
    g_noAlign();
    g_callCA3A0();
    g_w4C0.SetText(text, a, b, w);
    CallDrawHelp();
    MoneyCaller((int)w, a);
}

// 0x1C0FE0 MeasureFontAdvance: the real body (font=EDI, text=EDX, result XMM0).
float MeasureFontAdvance(const CFont *font, const unsigned short *text)
{
    float w = font->Find(*text)->advance;
    for (text++; *text; text++)
        w = font->Find(*text)->advance + w;
    return font->texSize.x * w;
}
