// EA online SDK: TagField, the "NAME=value" record parser (.text 0x213000-0x2147A0, config/tu_split_eaonline.csv).
//
// Third-party C code compiled WITHOUT /GL (plain /O2 /Ob1 /G6: tools/srcsets.py, ltcg-matching.md "ea1: the EA
// online SDK is non-/GL code"). Written as C inside extern "C" so the project's tools, which take src/**/*.cpp,
// see it; nothing here uses C++.
#include "eaonline/tagfield.h"

extern "C" {

// upper-case fold for the field-name compare (.rdata 0x36FC50: identity except 'a'-'z')
static const unsigned char _TagField_aUpper[256] =
{
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
    0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
};

// flag letter -> bit (.rdata 0x36FE70): '@'..'Z' = 0..26, '0'..'3' = 27..30, lower case as upper, else -1
static const signed char _TagField_aFlagBit[256] =
{
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    27, 28, 29, 30, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, -1, -1, -1, -1, -1,
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};

// FUNCTION: 0x002134B0 _TagFieldFind NONMATCHING (ea1: score 2, the two movzx table indices of the fold compare
// sit in edx/ebx swapped; `aUpper[*pRec] != aUpper[*pTag]` (the game's operand order) gives score 4 with every
// role swapped, `*(const unsigned char *)` casts change nothing)
const char *TagFieldFind(const char *pRecord, const char *pName)
{
    const char *pData;
    const char *pRec;
    const char *pTag;
    const char *pLast;

    if ((pRecord == 0) || (*pRecord == '\0') || (pName == 0) || (*pName == '\0'))
    {
        return 0;
    }
    // the name's last character: names are compared backwards from the separator
    for (pLast = pName; *pLast != '\0'; ++pLast)
    {
    }
    --pLast;
    for (pData = pRecord; *pData != '\0'; ++pData)
    {
        if ((*pData != '=') && (*pData != ':'))
        {
            continue;
        }
        if (((unsigned char)pData[1] < ' ') && ((unsigned char)pData[-1] <= ' '))
        {
            break;
        }
        for (pRec = pData - 1, pTag = pLast; (pRec >= pRecord) && (pTag >= pName); --pRec, --pTag)
        {
            if (_TagField_aUpper[(unsigned char)*pTag] != _TagField_aUpper[(unsigned char)*pRec])
            {
                break;
            }
            if ((pTag == pName) && ((pRec == pRecord) || ((unsigned char)pRec[-1] <= ' ')))
            {
                return (pData[1] == ' ') ? pData + 2 : pData + 1;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00213580 _TagFieldDelete
int TagFieldDelete(char *pRecord, const char *pName)
{
    char *pData;
    char *pField;

    if ((pData = (char *)TagFieldFind(pRecord, pName)) == 0)
    {
        return -1;
    }
    // back up to the start of the field name
    for (pField = pData; (pField != pRecord) && ((unsigned char)pField[-1] > ' '); --pField)
    {
    }
    // skip the value and the separators after it
    while ((unsigned char)*pData >= ' ')
    {
        ++pData;
    }
    while (((unsigned char)*pData > 0) && ((unsigned char)*pData < ' '))
    {
        ++pData;
    }
    // close the gap
    while (*pData != '\0')
    {
        *pField++ = *pData++;
    }
    *pField = '\0';
    return 0;
}

// FUNCTION: 0x002135F0 _TagFieldCopyStr
int TagFieldCopyStr(char *pDst, int iLength, const char *pSrc)
{
    int iLeft = iLength;

    while ((iLeft > 1) && (*pSrc != '\0'))
    {
        *pDst++ = *pSrc++;
        --iLeft;
    }
    if (iLeft > 0)
    {
        *pDst = '\0';
    }
    return iLength - iLeft;
}

// the field name, then '=' (a null name clears the record: the game's behaviour)
#define TAGFIELD_NAME(pOut, pRecord, pName)         \
    if ((pName) == 0)                               \
    {                                               \
        *(pRecord) = '\0';                          \
    }                                               \
    else                                            \
    {                                               \
        int iName;                                  \
        for (iName = 0; (pName)[iName] != '\0'; ++iName) \
        {                                           \
            *(pOut)++ = (pName)[iName];             \
        }                                           \
        *(pOut)++ = '=';                            \
    }

// FUNCTION: 0x00213630 _TagFieldSetNumber (NONMATCHING register allocation: the game keeps the output pointer in ECX, the
// name pointer in EDX and the digit byte in CL; tried: pointer copy loop, index loop, array 0x118 / 0x120; best score 25)
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue)
{
    char aField[0x120];
    char *pOut = aField;
    char *pDigits;

    TAGFIELD_NAME(pOut, pRecord, pName)
    if (iValue < 0)
    {
        *pOut++ = '-';
        iValue = -iValue;
    }
    pDigits = pOut + 31;
    *pDigits = '\0';
    while (iValue > 0)
    {
        *--pDigits = (char)((iValue % 10) + '0');
        iValue /= 10;
    }
    if (*pDigits == '\0')
    {
        *--pDigits = '0';
    }
    while (*pDigits != '\0')
    {
        *pOut++ = *pDigits++;
    }
    *pOut = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x002136E0 _TagFieldSetFlags (NONMATCHING not scored: same name-copy register allocation as TagFieldSetNumber)
int TagFieldSetFlags(char *pRecord, int iLength, const char *pName, int iFlags)
{
    char aField[0x120];
    char *pOut = aField;
    const char *pLetter;

    TAGFIELD_NAME(pOut, pRecord, pName)
    // bit n of iFlags -> letter n of "@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123"
    for (pLetter = "@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123"; (iFlags != 0) && (*pLetter != '\0'); ++pLetter)
    {
        if (iFlags & 1)
        {
            *pOut++ = *pLetter;
        }
        iFlags >>= 1;
    }
    *pOut = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x00213DA0 _TagFieldGetNumber
int TagFieldGetNumber(const char *pData, int iDefval)
{
    int iSign;
    int iValue;

    if (pData == 0)
    {
        return iDefval;
    }
    iSign = 1;
    if (*pData == '+')
    {
        ++pData;
    }
    else if (*pData == '-')
    {
        ++pData;
        iSign = -1;
    }
    for (iValue = 0; (*pData >= '0') && (*pData <= '9'); ++pData)
    {
        iValue = (iValue * 10) + (*pData & 15);
    }
    return iValue * iSign;
}

// FUNCTION: 0x00213DF0 _TagFieldGetFlags
int TagFieldGetFlags(const char *pData, int iDefval)
{
    int iFlags;
    int iBit;

    if (pData == 0)
    {
        return iDefval;
    }
    for (iFlags = 0; (iBit = _TagField_aFlagBit[*pData]) >= 0; ++pData)
    {
        iFlags |= 1 << iBit;
    }
    return iFlags;
}

// FUNCTION: 0x00213E30 _TagFieldGetAddress
unsigned int TagFieldGetAddress(const char *pData, unsigned int uDefval)
{
    unsigned int uAddr;

    if (pData == 0)
    {
        return uDefval;
    }
    for (uAddr = 0; ; ++pData)
    {
        if ((*pData >= '0') && (*pData <= '9'))
        {
            // the low byte accumulates the current decimal part
            uAddr = (uAddr & 0xffffff00) | (((uAddr & 0xff) * 10) + (*pData & 15));
        }
        else if (*pData == '.')
        {
            uAddr <<= 8;
        }
        else
        {
            break;
        }
    }
    return uAddr;
}

// FUNCTION: 0x00213E80 _TagFieldGetToken
int TagFieldGetToken(const char *pData, int iDefval)
{
    int iToken;

    if ((pData == 0) || (*pData <= ' ') || (*pData >= 127))
    {
        return iDefval;
    }
    // up to four printable characters, packed big-endian into a space-filled word
    for (iToken = 0x20202020; iToken < 0x20ffffff; ++pData)
    {
        if ((*pData <= ' ') || (*pData >= 127))
        {
            break;
        }
        iToken = (iToken << 8) | *pData;
    }
    return iToken;
}

}
