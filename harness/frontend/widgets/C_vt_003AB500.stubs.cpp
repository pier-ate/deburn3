// Stand-ins for the callees of src/frontend/widgets/C_vt_003AB500.cpp.
#define FE_ALLOC
#define FE_FONTTEXT
#include "frontend/widgets/widget_standins.h"
#include "audio/sfxplayer.h"
#include "frontend/fetext.h"
#include "common/align.h"
#include "common/xmmparam.h"

static void (*volatile g_stubClob)();
static volatile int g_stubSink[16];
static CVec4 *volatile g_stubAligned16;

// FormatMoney / FormatTime: the matched flow_001 TU as the real callees, with the drivers'
// stand-ins for what it calls (harness/frontend/flow/flow_001.drv.cpp).
int           g_language;
UTF16         g_thousandSep = ',';
UTF16         g_minusSign = '-';
#include "../../../src/frontend/flow/flow_001.cpp"
#include "../flow/flow_001.string.cpp"
#undef IntToWStr
// 0x1B2EF0 IntToWStr stand-in: dst=EAX (copied to EBX), value=ECX, minDigits/separator on the
// stack, cdecl. A leaf like the original (callers rely on it not touching memory but dst), so
// LTCG may keep globals such as g_minusSign in registers across it.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    UTF16 digits[16];
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length++] = (UTF16)(value - rest * 10 + '0');
        value = rest;
    } while (value != 0 && length < 12);
    for (int i = length; i < minDigits; i++)
        *dst++ = '0';
    while (length > 0)
        *dst++ = digits[--length] + separator;
    *dst = 0;
    return dst;
}


// 0xE4A30: this=ESI; calls out and uses this twice afterwards.
void C_vt_003AB500::Func_E4A30()
{
    g_stubClob();
    m_134 = 1;
    m_138 = 2;
}

// 0xE68F0: this=ESI, n=EDI, two floats on the stack, ret 8; calls out.
void C_vt_003AB500::Func_E68F0(int n, float b, float a)
{
    CONV_STACK(b);
    CONV_STACK(a);
    g_stubClob();
    m_134 = n;
    m_138 = n + 1;
    g_stubClob();
    m_13c = m_138;
    m_130 = n;
}

// 0xE5270: this=EAX; calls out.
void C_vt_003AB500::Func_E5270()
{
    g_stubSink[2] = (int)this;
    g_stubClob();
}

// 0xE4BD0: end=EAX, begin=EDX, x=XMM0, spacing=XMM1, this and z on the stack, ret 8.
static volatile int g_stubShift, g_stubShiftBy;
static volatile float g_stubF[2];
void C_vt_003AB500::Func_E4BD0(int end, int begin, float x, float spacing, float z)
{
    CONV_STACK_THIS();
    CONV_STACK(z);
    ALIGN_NEED();
    g_stubShift <<= g_stubShiftBy;
    g_stubF[0] = x;
    g_stubF[1] = spacing;
    float t = x - (float)(end - begin - 1) * spacing * 0.5f;
    if (end != begin) {
        g_stubSink[3] = (int)t;
        g_stubClob();
    }
    g_stubSink[3] = (int)z;
}

// 0xE8A70: this=EBX, value and flag on the stack, ret 8; aligned (16) frame, uses ESI and EDI.
void CFeRowItem::Func_E8A70(float value, int flag)
{
    CONV_STACK(value);
    CONV_STACK(flag);
    g_stubSink[4] = (int)this;
    CVec4 v4; v4.x = 1.0f; v4.w = 2.0f;
    g_stubAligned16 = &v4;
    __asm { xor esi, esi }
    __asm { xor edi, edi }
    g_stubClob();
    g_stubSink[5] = (int)value + flag;
    g_stubClob();
    g_stubSink[6] = (int)this;
}

static volatile float g_stubFa, g_stubFb;
static void (__fastcall *volatile g_stubFast)(int, int);

// 0xE3F20: this=EDI, index=EDX, a and b on the stack, ret 8.
void C_vt_003AB500::SetRowType(int index, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    FE_ALIGNED_FRAME();
    CFeSpriteDef *s = m_12c;
    g_stubFast(0, index);
    m_134 = a;
    s->size.x = 1.0f;
    g_stubClob();
    m_138 = b;
    s->size.y = 2.0f;
    s->pos.x = 3.0f;
    s->pos.y = s->size.x;
}

// 0xE53E0: this=EAX, slot=ESI, row/racer on the stack, ret 8; calls out.
void C_vt_003AB500::Func_E53E0(int row, int racer, int slot)
{
    CONV_STACK(row);
    CONV_STACK(racer);
    g_stubSink[8] = (int)this;
    g_stubClob();
    g_stubClob();
    g_stubSink[9] = slot;
    g_stubClob();
    g_stubSink[7] = slot;
}

// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_stubSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// 0x142200 CSfxPlayer::PlayIntro: this on the stack, ret 4; calls out.
void CSfxPlayer::PlayIntro()
{
    CONV_STACK_THIS();
    g_stubClob();
}

// 0xE7A70: this=EAX, t=XMM0, index on the stack, ret 4; calls out.
void C_vt_003AB500::Func_E7A70(float t, int index)
{
    CONV_STACK(index);
    ALIGN_NEED();
    g_stubF[0] = t;
    g_stubSink[8] = (int)this;
    g_stubClob();
    g_stubSink[9] = index;
}

// 0xE44D0: this=ECX, index=EAX, two stack arguments, ret 8; an 8-aligned frame.
void C_vt_003AB500::Func_E44D0(int index, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_stubSink[10] = index;
    g_stubSink[11] = (int)this;
    g_stubClob();
    g_stubSink[12] = a + b;
}

// 0x5A920 FormatTitleText: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;   // a leaf: leaves the XMM registers alone like the real one
}

// 0xE6320: this=EAX, index=EDX, three on the stack, ret 0xC; a realign16 frame.
void C_vt_003AB500::Func_E6320(int index, int textA, int textB, int count)
{
    CONV_STACK(textA);
    CONV_STACK(textB);
    CONV_STACK(count);
    CVec4 v;
    ALIGN_NEED();
    g_stubSink[15] = (int)this;
    g_stubFast(g_stubShiftBy, index);   // index is the pinned fastcall sink's 2nd argument: EDX
    g_stubAligned16 = &v;
    g_stubClob();
    g_stubSink[11] = textA + textB + count;
}

// 0x1C68C0 CFeTexDict::Free out of line: mem=EAX, layer=ECX, this on the stack, ret 4; the FeFree body.
void CFeTexDict::Free(void *mem, int layer)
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
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_stubSink[0] = channel;
    g_stubClob();
    g_stubSink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xE7EA0: this=EDI, arg on the stack, ret 4; an 8-aligned frame (ebp8).
void C_vt_003AB500::Func_E7EA0(int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    int k = g_stubSink[8];
    g_stubSink[0] = arg;
    g_stubClob();
    g_stubSink[1] = (int)this;
    g_stubSink[9] = k;
    g_stubClob();
    g_stubSink[2] = (int)this + k;
    g_stubSink[10] = k;
}

// 0xE84E0: this=EDI (ecx used inside), arg on the stack, ret 4; changes EDI.
void C_vt_003AB500::Func_E84E0(int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    int k = g_stubSink[11];
    g_stubSink[3] = arg;
    g_stubClob();
    g_stubSink[4] = (int)this;
    g_stubSink[12] = k;
    g_stubClob();
    g_stubSink[5] = (int)this + k;
    g_stubSink[13] = k;
}

// 0xE8BC0: this=EAX, arg on the stack, ret 4; realigns to 16.
void C_vt_003AB500::Func_E8BC0(int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    CVec4 v4; v4.x = 1.0f; v4.w = 2.0f;
    g_stubAligned16 = &v4;
    g_stubSink[6] = (int)this;
    g_stubClob();
    g_stubSink[7] = arg;
}

// 0xE6F60: this=ECX, mode=EAX; calls out.
void C_vt_003AB500::Func_E6F60(int mode)
{
    g_stubSink[0] = mode;
    g_stubSink[1] = (int)this;
    g_stubClob();
}

// 0xE7640: this=ESI, mode=ECX (shift count); calls out and uses this afterwards.
void C_vt_003AB500::Func_E7640(int mode)
{
    g_stubShift <<= mode;
    g_stubClob();
    m_134 = 3;
    m_138 = 4;
}
