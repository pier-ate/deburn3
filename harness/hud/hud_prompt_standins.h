// 0x5AA60 CHudSprite::SetPromptText stand-in (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
// Include after hud_standins.h. Recipe (build/agent_w4s_hud-misc-render/conv/t1.cpp): `this` gets EDI
// when another, later-declared parameter outranks it for ESI: font is used first (so it arrives in
// EAX, text in ECX) and five times after the opaque call, and the loop reuses ESI, so font is copied
// there and `this` stays in EDI.
static void (*volatile g_promptClobber)();
static volatile int g_promptSink;
static volatile float g_promptSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(height);
    CONV_STACK(d);
    CONV_STACK(maxWidth);
    g_promptSink = (int)font->baseline;
    g_promptSink += *text;
    g_promptClobber();
    g_promptSinkF = font->baseline;
    g_promptSinkF = font->baseline + 1.0f;
    g_promptSinkF = font->baseline + 2.0f;
    g_promptSinkF = font->baseline + 3.0f;
    g_promptSinkF = font->baseline + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_promptSink; i++)
        g_promptClobber();
}
