// EA online SDK: CryptArc4, an RC4 variant whose key schedule is mixed with a CRC-32 table
// (.text 0x222820-0x222EB0, config/tu_split_eaonline.csv ea17). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py). 0x222AE0 (886 bytes) is not done.
#include "eaonline/cryptarc4.h"

extern "C" {

extern const unsigned int g_auArc4Crc[256];                 // 0x370658 (CRC-32 table)
extern const unsigned char g_aCharMapSigned[256];           // 0x370A78 (case folding, 1 = skipped character)

CryptArc4T g_Arc4Test;      // 0x41D000 (state of the self-test / the shared text generator)
int g_iArc4Init;            // 0x41D108

#define ARC4_CRC(uCrc, uByte) (((uCrc) >> 8) ^ g_auArc4Crc[((uCrc) & 0xFF) ^ (uByte)])

// FUNCTION: 0x00222820 _CryptArc4Init
void CryptArc4Init(CryptArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter)
{
    unsigned int uCrc;
    unsigned char uByte;
    int iRounds;
    int k;
    int i;

    if (g_iArc4Init == 0)
    {
        g_iArc4Init = 1;
        CryptArc4Init(&g_Arc4Test, (const unsigned char *)"hello world", -1, 10);
    }
    if (iIter < 0)
    {
        iIter = -iIter;
    }
    else
    {
        for (i = 0; i < 256; i++)
        {
            pState->aState[i] = (unsigned char)i;
        }
        pState->ucI = 0;
        pState->uCrc = 0;
    }
    if (iKeyLen < 0)
    {
        iKeyLen = 0;
        while (pKey[iKeyLen] != 0)
        {
            iKeyLen++;
        }
    }
    if (iKeyLen > 0)
    {
        iRounds = iIter << 8;
        uCrc = 0;
        for (k = 0; k < iRounds; k++)
        {
            uCrc = ARC4_CRC(uCrc, pKey[k % iKeyLen]);
            uByte = pState->aState[k & 0xFF];
            uCrc = ARC4_CRC(uCrc, uByte);
            pState->aState[k & 0xFF] = pState->aState[uCrc & 0xFF];
            pState->aState[uCrc & 0xFF] = (unsigned char)uByte;
        }
    }
}

// FUNCTION: 0x00222920 _CryptArc4Apply
void CryptArc4Apply(CryptArc4T *pState, unsigned char *pData, int iLen)
{
    unsigned char ucI;
    unsigned int uCrc;
    unsigned char uA;
    unsigned char uB;
    unsigned char *pA;

    ucI = pState->ucI;
    uCrc = pState->uCrc;
    while (iLen > 0)
    {
        uCrc = ARC4_CRC(uCrc, (unsigned int)pState->aState[ucI]);
        ucI++;
        pA = &pState->aState[ucI];
        uA = *pA;
        uB = pState->aState[uCrc & 0xFF];
        *pA = (unsigned char)uB;
        pState->aState[uCrc & 0xFF] = (unsigned char)uA;
        *pData ^= pState->aState[(uA - uB) & 0xFF];
        pData++;
        iLen--;
    }
    pState->uCrc = uCrc;
    pState->ucI = ucI;
}

// FUNCTION: 0x002229C0 _CryptArc4Text (NONMATCHING block layout and three stack bytes: the game has separate byte locals for the first keystream byte (+0xE), the second (+0xF) and the character (+0x12, stored but kept in BL), places the seed-text branch right after the keystream branch; tried: the single-buffer form; suspect: three locals plus a different loop shape; best score 71) (iLen - 1 printable characters, a seed text shifts the keystream, then a NUL)
void CryptArc4Text(char *pOut, int iLen, const char *pSeed, const unsigned char *pKey, int iKeyLen, int iIter)
{
    CryptArc4T local;
    unsigned char ucKey;
    unsigned char ucChar;

    ucKey = 0;
    CryptArc4Init(&local, pKey, iKeyLen, iIter);
    CryptArc4Init(&g_Arc4Test, pKey, iKeyLen, -iIter);
    CryptArc4Init(&g_Arc4Test, (const unsigned char *)"ru paranoid?", -1, -1);
    while (iLen > 1)
    {
        if (pSeed == 0)
        {
            CryptArc4Apply(&g_Arc4Test, &ucKey, 1);
            ucChar = (unsigned char)((ucKey & 0x3F) + 0x20);
        }
        else
        {
            ucChar = *pSeed++;
            if (ucChar == 0)
            {
                pSeed = 0;
            }
        }
        if (ucChar < 0x20 || ucChar >= 0x7F)
        {
            ucChar = 0x7F;
        }
        CryptArc4Apply(&local, &ucKey, 1);
        *pOut++ = (char)(((ucKey % 0x60) + ucChar + 0x40) % 0x60 + 0x20);
        iLen--;
    }
    if (iLen > 0)
    {
        *pOut = 0;
    }
}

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
