// EA online SDK: a case-blind name compare in an object of its own (.text 0x222E60-0x222EB0, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). (p4x) It is not CryptArc4's: its table 0x370A78 stands
// behind CryptArc4's string literals, and one object's tables stand in front of all its literals.
#include "eaonline/cryptarc4.h"

extern "C" {

// 0x370A78: case folding, 1 = skipped character (the same values as eaonline_221e80.cpp's 0x370558)
static const unsigned char g_aCharMapSigned[256] =
{
#include "eacharmap.inc"
};

// FUNCTION: 0x00222E60 _CryptStrCmpI (as EaStrCmpI 0x221FC0, signed characters and its own map)
int CryptStrCmpI(const char *pA, const char *pB)
{
    unsigned char a;
    unsigned char b;
    int iDiff;

    do
    {
        do
        {
            a = g_aCharMapSigned[*pA++];
        } while (a == 1);
        do
        {
            b = g_aCharMapSigned[*pB++];
        } while (b == 1);
        iDiff = a - b;
        if (iDiff != 0)
        {
            return iDiff;
        }
    } while (a != 0);
    return 0;
}

}
