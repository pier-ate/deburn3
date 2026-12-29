// EA online SDK: a compare of names that ignores case. C code, compiled without /GL (see tagfield.cpp).
// It must be a file of its own, apart from cryptarc4.cpp: its table 0x370A78 stands behind that file's strings, and a
// file's tables stand in front of all its strings.
#include "eaonline/cryptarc4.h"

extern "C" {

// 0x370A78: case folding, 1 = skipped character: space and below, 0x7F and above (the same values as hashtable.cpp's 0x370558)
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
