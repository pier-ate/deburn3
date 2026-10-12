// Harness driver for src/frontend/widgets/C_vt_003AB4C0.cpp.
#include "frontend/C_vt_003AB4C0.h"
#include "cg1/fenode.h"
#include "render/eatrax.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "core/vec4.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"
#include "frontend/fetext.h"
#include "frontend/C_vt_003AB5D8.h"

void C_vt_003AB4C0::Slot0(int arg) { g_feSink[6] = arg; }
C_vt_003AB4C0 g_w4C0;
CFeHelpText g_fe_46889C;
float g_fe_570848, g_fe_570868, g_fe_57087C, g_fe_570820;
unsigned short *g_feTextHeap;
CVec4 g_fe_5578B0;
CFont *g_font;
void *volatile g_escape4C0[] = { &g_feTextureId, &g_fe_46889C, &g_fe_570848, &g_fe_570868, &g_fe_57087C, &g_fe_5578B0, &g_font, &g_fe_570820, &g_feTextHeap };
// 0xC9B00 line layout: five stack arguments, EBP frame with an 8-aligned local, returns the rect count.
int FeHelpLayoutLine(CVec2 *scale, CVec2 *pos, const unsigned short **text, CFeSpriteDef *spr, CFeHelpCtx *ctx)
{
    ALIGN_NEED();
    CONV_STACK(scale); CONV_STACK(pos); CONV_STACK(text); CONV_STACK(spr); CONV_STACK(ctx);
    pos->x += scale->x + *(float *)text + spr->pos.x + ctx->width;
    g_feSink[3] = (int)spr;
    g_feClob();
    return g_feSink[4];
}
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
CVec2 g_2dCorners[508], g_2dUVs[508];
void Flush2D() { g_feClob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: corners=EAX, colour=ECX, origin/count/uvs on the stack.
static void *volatile g_esc2;
void Draw2DTexturedStrip(const CVec2 *corners, const CVec4 *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_esc2 = (void *)corners;
    g_esc2 = (void *)colour;
    g_feClob();
    g_esc2 = (void *)origin;
    g_esc2 = (void *)uvs;
    g_esc2 = (void *)count;
}

// 0xCA090 SetHelp: this=EAX, help=EBX (two longer-lived locals take ESI/EDI), width=XMM0, list and b on the stack.
static volatile int g_sk[16];
static volatile float g_sf[16];
void C_vt_003AB4C0::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, int b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_sf[11] = width;
    g_sk[2] = (int)this + m_layer;
    int x = g_sk[12] + 1;
    int y = g_sk[12] + 2;
    g_feClob();
    g_sk[13] = x + (int)list + b;
    g_sk[14] = y + (int)help->text;
    g_feClob();
    g_sk[15] = x + y + (int)help;
}

// Callees of 0xCA700.
float g_worldTime, g_audioTime, g_snd_40E12C;
CVec4 g_hudColourLo, g_hudColourHi;
CSfxPlayer g_sfx;
void *volatile g_escapeCA700[] = { &g_worldTime, &g_audioTime, &g_snd_40E12C, &g_hudColourLo, &g_hudColourHi, &g_sfx };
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
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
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
