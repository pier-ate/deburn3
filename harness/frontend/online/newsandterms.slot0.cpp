// Stand-ins for CB3OnlineNewsMenuPage::Update (0xA6820): the input queries, the sound cues, the text-box
// and prompt widgets, the lobby's web text and the string helpers it calls.
#include "frontend/online/newsandterms.h"
#include "frontend/online/terms.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "rankings.input.cpp"           // CInput::MenuAccept/Back/Up/Down/Pressed10 (0x17790-0x17990)

static void (*volatile g_s0Clob)();
static volatile int g_s0Sink[16];
static volatile float g_s0F[2];
static void *volatile g_s0Esc[4];
void *(*g_onlineAlloc)(int size, int flags);
// esc329: re-escaped g_termsBuffer (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_s0Pin[] = { &g_onlineAlloc, &g_termsBuffer };

// 0x141440 / 0x141480 CSfxPlayer cues: this=EAX, call out.
void CSfxPlayer::PlaySelect() { g_s0Sink[0] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayBack() { g_s0Sink[1] = (int)this; g_s0Clob(); }

// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[2] = (int)bank;
    g_s0Clob();
    g_s0Sink[3] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xD0610 PlaceCursor (this=EAX), 0xD03D0 Release (this=ECX), 0xD0560 ScrollUp (this=ECX),
// 0xD0440 ScrollDown (this=EAX).
void CB3PageTextComponent::PlaceCursor() { ALIGN_NEED(); g_s0Sink[4] = (int)this; g_s0Clob(); }
void CB3PageTextComponent::Release() { g_s0Sink[5] <<= (int)this; g_s0Clob(); }
bool CB3PageTextComponent::ScrollUp() { ALIGN_NEED(); g_s0Sink[6] <<= (int)this; g_s0Clob(); return g_s0Sink[7] != 0; }
bool CB3PageTextComponent::ScrollDown() { ALIGN_NEED(); g_s0Sink[8] = (int)this; g_s0Clob(); return g_s0Sink[9] != 0; }

// 0xD06D0 CB3PageTextComponent::NumTextLines (this=EAX), 0xD06B0 RemoveBar (this=ESI, kept).
int CB3PageTextComponent::NumTextLines() { return (int)ceil(m_text->size.y * (1.0f / 27.0f)); }
void CB3PageTextComponent::RemoveBar() { g_s0Sink[10] = ((volatile int *)this)[3]; g_s0Clob(); g_s0Sink[11] = ((volatile int *)this)[4]; }

// 0xF1160 CB3VSelectComponent::RefreshItem: this and index on the stack, selected=CL, width=XMM5, ret 8.
void CB3VSelectComponent::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    CONV_STACK(index);
    ALIGN_NEED();
    g_s0F[0] = width;
    g_s0Sink[12] = 1 << selected;
    XmmBusy5();
    g_s0F[1] = width;
    g_s0Clob();
    g_s0Sink[14] = index + (int)this;
}

// 0xD5DA0 CB3PromptsComponent::SetPrompts (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::SetPrompts(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_s0Sink[15] = a + b + c;
    g_s0Clob();
    g_s0Sink[15] += ((volatile int *)this)[1];
    g_s0Sink[14] += ((volatile int *)this)[2];
}

// 0x90BC0 StartEaTosDownload: no arguments, calls out; 8-aligned frame.
void StartEaTosDownload() { ALIGN_NEED(); g_s0Clob(); }

// 0x1BD6F0 CLobbyClient::ReceiveWebText / 0x1BD830 FreeWebText: this=ESI (kept), call out.
int CLobbyClient::ReceiveWebText()
{
    char *p = (char *)this;
    g_s0Clob();
    g_s0Sink[0] = p[8];
    g_s0Sink[1] = p[9];
    return g_s0Sink[2];
}
void CLobbyClient::FreeWebText()
{
    // esc363: this used before and after the call (used once after it, it went to the stack, ret 4)
    char *p = (char *)this;
    g_s0Sink[5] = p[9];
    g_s0Clob();
    g_s0Sink[3] = p[8];
}

// 0x104800 SkipBlockHeader: text=EAX, returns a pointer.
char *SkipBlockHeader(char *text)
{
    g_s0Sink[4] = (int)text;
    g_s0Clob();
    return (char *)g_s0Esc[0];
}

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall S0Utf8Sink(int a, const char *src) { g_s0Sink[5] += *src + a; }
PIN_FUNC(S0Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_s0Esc[1] = dst;
    S0Utf8Sink(1, src);
    g_s0Clob();
    g_s0Sink[5] += size;
}
