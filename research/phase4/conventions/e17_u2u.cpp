// E17: Utf8ToUnicode (0x1B2C60; game dst=EAX src=EDX size=stack) under irrelevant perturbations.
typedef unsigned char UTF8; typedef unsigned short UTF16;
static const UTF8 kTrailingBytesForUTF8[256] = { 0 };
static const unsigned long kOffsetsFromUTF8[6] = { 0x00000000UL, 0x00003080UL, 0x000E2080UL, 0x03C82080UL, 0xFA082080UL, 0x82082080UL };
volatile int g_unrelated;
#if P == 1
__declspec(noinline) void Unrelated1(int a) { g_unrelated = a; }
#endif
#ifndef NAME
#define NAME Utf8ToUnicode
#endif
void NAME(UTF16 *dst, const char *src, int size)
{
    UTF8 first = (UTF8)*src;
    while (first != 0) {
        if (size <= 1)
            break;
        unsigned long ch = 0;
        int extraBytesToRead = kTrailingBytesForUTF8[first];
        switch (extraBytesToRead) {
        case 3: ch += (UTF8)*src++; ch <<= 6;
        case 2: ch += (UTF8)*src++; ch <<= 6;
        case 1: ch += (UTF8)*src++; ch <<= 6;
        case 0: ch += (UTF8)*src++;
        }
        *dst++ = (UTF16)(ch - kOffsetsFromUTF8[extraBytesToRead]);
        first = (UTF8)*src;
        size--;
    }
    *dst = 0;
}
#if P == 2
__declspec(noinline) void Unrelated2(int a) { g_unrelated = a * 3; }
#endif
int g_sink;
UTF16 g_buf[16][0x40]; const char *g_names[16];
extern "C" __declspec(dllexport) int HarnessEntry(const char *text)
{
    UTF16 buf[0x100];
#if P == 3
    NAME(buf, text, g_sink);
#elif P == 4
    for (int i = 0; i < 12; i++) NAME(g_buf[i], g_names[i], 0x40);
#elif P == 5
    NAME(g_buf[1], g_names[1], 0x40);
#else
    NAME(buf, text, 0x100);
#endif
#if P == 1
    Unrelated1(3);
#elif P == 2
    Unrelated2(3);
#endif
    g_sink += buf[0];
    return 0;
}
