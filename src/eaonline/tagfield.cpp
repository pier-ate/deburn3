// EA online SDK: TagField, the "NAME=value" record parser (.text 0x213000-0x2147A0, config/tu_split_eaonline.csv).
//
// Third-party C code compiled WITHOUT /GL (plain /O2 /Ob1 /G6: tools/srcsets.py, ltcg-matching.md "ea1: the EA
// online SDK is non-/GL code"). Written as C inside extern "C" so the project's tools, which take src/**/*.cpp,
// see it; nothing here uses C++.
#include "eaonline/tagfield.h"
#include <stdio.h>
#include <string.h>

extern "C" {

// the SDK's own struct tm (field order of the CRT's, offsets 0x00-0x20)
typedef struct TagFieldTmT
{
    int iSec;       // 0x00
    int iMin;       // 0x04
    int iHour;      // 0x08
    int iMDay;      // 0x0C
    int iMon;       // 0x10 (0-11)
    int iYear;      // 0x14 (since 1900)
    int iWDay;      // 0x18 (never set)
    int iYDay;      // 0x1C
    int iIsDst;     // 0x20
} TagFieldTmT;

// 0x21C540: the current time (CRT time(0)), another module of the SDK
unsigned int NetTimeGetSeconds(void);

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

// month lengths (.rdata 0x36FF70): the leap-year row first, indexed by `iYearDays & 1` (366 -> 0, 365 -> 1)
static const int _TagField_aMonthDays[2][12] =
{
    { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 },
    { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 },
};

// hex digit value (.rdata 0x36FB50): '0'-'9', 'A'-'F', 'a'-'f'; every other byte 0
static const unsigned char _TagField_aHexVal[256] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0, 0,
    0, 10, 11, 12, 13, 14, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 10, 11, 12, 13, 14, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// FUNCTION: 0x00213000 _TagFieldParseDigits
// up to iMax decimal digits (256 when iMax <= 0) into *pValue; returns the first character not consumed.
// Static, not address-taken: register convention eax = pStr, esi = pValue, ecx = iMax (ea3e)
static const char *TagFieldParseDigits(const char *pStr, int *pValue, int iMax)
{
    if (iMax <= 0)
    {
        iMax = 256;
    }
    *pValue = 0;
    while ((*pStr >= '0') && (*pStr <= '9') && (iMax > 0))
    {
        *pValue = (*pValue * 10) + (*pStr & 15);
        ++pStr;
        --iMax;
    }
    return pStr;
}

// FUNCTION: 0x00213050 _TagFieldGmTime
// seconds since 1970-01-01 -> broken-down UTC time (a struct tm: the .rdata month table 0x36FF70, the EA SDK's own
// gmtime); returns pTm. Static: register convention eax = uTime, stack pTm
static TagFieldTmT *TagFieldGmTime(TagFieldTmT *pTm, unsigned int uTime) // (pTm, uTime): the time is computed before &tm is pushed (ea10e)
{
    int iDays = uTime / 86400;
    int iSecs = uTime % 86400;
    int iYear = 1970;
    int iYearDays;
    int iNewYear;
    const int *pMonth;

    pTm->iSec = iSecs % 60;
    iSecs /= 60;
    pTm->iMin = iSecs % 60;
    pTm->iHour = iSecs / 60;
    for (;;)
    {
        iYearDays = ((iYear & 3) == 0 && ((iYear % 100) != 0 || (iYear % 400) == 0)) ? 366 : 365;
        if (iDays < iYearDays)
        {
            break;
        }
        // jump straight to the estimated year, then correct the day count by the leap days passed
        iNewYear = iYear + (iDays / 366);
        if (iNewYear == iYear)
        {
            ++iNewYear;
        }
        iDays += ((iYear - iNewYear) * 365)
               + ((iYear - 1) / 400) - ((iNewYear - 1) / 400)
               - ((iYear - 1) / 100) + ((iNewYear - 1) / 100)
               + ((iYear - 1) / 4) - ((iNewYear - 1) / 4);
        iYear = iNewYear;
    }
    pTm->iYear = iYear - 1900;
    pTm->iYDay = iDays;
    pTm->iMon = 0;
    pMonth = _TagField_aMonthDays[iYearDays & 1];
    while (iDays >= *pMonth)
    {
        iDays -= *pMonth++;
        ++pTm->iMon;
    }
    pTm->iIsDst = 0;
    pTm->iMDay = iDays + 1;
    return pTm;
}

// FUNCTION: 0x002131A0 _TagFieldMkTime
// the inverse of TagFieldGmTime by bisection over the 32-bit range; 0 when pTm is not a representable time. Static
static unsigned int TagFieldMkTime(const TagFieldTmT *pTm)
{
    unsigned int uLo = 0;
    unsigned int uHi = 0xFFFFFFFF;
    unsigned int uMid;
    TagFieldTmT tm;
    int iDiff;

    do
    {
        uMid = ((uHi & uLo) & 1) + (uHi >> 1) + (uLo >> 1);
        TagFieldGmTime(&tm, uMid);
        if ((iDiff = tm.iYear - pTm->iYear) == 0
            && (iDiff = tm.iMon - pTm->iMon) == 0
            && (iDiff = tm.iMDay - pTm->iMDay) == 0
            && (iDiff = tm.iHour - pTm->iHour) == 0
            && (iDiff = tm.iMin - pTm->iMin) == 0
            && (iDiff = tm.iSec - pTm->iSec) == 0)
        {
            break;
        }
        if (iDiff > 0)
        {
            uHi = uMid - 1;
        }
        else
        {
            uLo = uMid + 1;
        }
    } while (uLo <= uHi);
    return (iDiff != 0) ? 0 : uMid;
}

// name character classes (.rdata 0x36FD50): upper-cased letters, digits and '_' as themselves, ':' and '=' = 1, else 0
static const unsigned char _TagField_aClass[256] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 1, 0, 0, 1, 0, 0,
    0, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
    80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 0, 0, 0, 0, 95,
    0, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
    80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

char g_cTagDelim = '\n';    // 0x3C5DA0: the character that ends a field in a record

// The index of a name character in the class table. The original indexes with the plain (signed) char, so a name byte
// of 0x80 or more reads in front of the table; only the matching compiler gets that form.
#if defined(_M_IX86) && _MSC_VER < 1400
#define TAGFIELD_NAME_CHAR(c) (c)
#else
#define TAGFIELD_NAME_CHAR(c) ((unsigned char)(c))
#endif

// FUNCTION: 0x00213280 _TagFieldSetRaw (NONMATCHING l2s, written afresh from the listing, 398 -> 214: p stays the field's
// place up to iDelta and is then the end scan (pDst EBX, iNew EBP as in the game); pTail / pDst set in every arm; the
// second delimiter append stored as p[0] / p[1], which keeps VC from merging it with the first.
// l4t, 214 -> 212: the name compare is ONE loop whose condition reads both classes: VC copies the condition in front of
// the loop after its common subexpressions are done, which gives the game's second read of the class of *p. Same with
// walked pointers (283, pField gets a register) or a comma operator (227).
// Left: the shared `pTail = pDst = p` block stands behind the first append in the game, behind the second in ours; the
// second append is `*p++` in the game and still not merged with the first, although both are the same instructions.
// Ours merges them whenever p has the same register in both (386), also with own set statements per arm in any order,
// a shared label in the first branch, a volatile store, an inlined append helper, a separate walker in the first
// branch (334 when it gets another register: then the layout is the game's). iNew / pDst sit in EBX / EBP, game EBP /
// EBX. ~160 forms in all; a volatile delimiter in the second append also stops the merge (280))
// set the field pField ("NAME=value", at most one line) in pRecord: replaces the field of that name, else appends
// it; a pField starting with '~' only appends the field separator. Returns the length written, or -1
int TagFieldSetRaw(char *pRecord, int iLength, const char *pField)
{
    char *p;            // walks the record; after the field is placed, to the record's end
    char *pDst;         // where the field goes
    char *pTail;        // the first byte behind the field that is replaced
    int iNew;
    int iDelta;
    int i;
    unsigned char cNew;
    unsigned char cOld;

    if (pRecord == 0)
    {
        return -1;
    }
    if ((pField == 0) || ((unsigned char)*pField <= ' '))
    {
        return -1;
    }
    p = pRecord;
    if (*pField == '~')
    {
        while (*p != '\0')
        {
            ++p;
        }
        if ((p != pRecord) && ((unsigned char)p[-1] >= ' ') && ((unsigned char)p[-1] != g_cTagDelim)
            && (p < pRecord + iLength - 1))
        {
            *p++ = g_cTagDelim;
            *p = '\0';
        }
        pTail = p;
        pDst = p;
    }
    else
    {
        while (*p != '\0')
        {
            if ((unsigned char)*p <= ' ')
            {
                ++p;
                continue;
            }
            if (_TagField_aClass[(unsigned char)*p] == 1)
            {
                pTail = p;
                pDst = p;
                goto Replace;
            }
            for (i = 0; ((cOld = _TagField_aClass[(unsigned char)p[i]]) ==
                         (cNew = _TagField_aClass[TAGFIELD_NAME_CHAR(pField[i])])) && (cOld >= 2); ++i)
            {
            }
            if (cNew + cOld == 2)
            {
                goto Found;
            }
            do
            {
                ++p;
            } while ((unsigned char)*p >= ' ');
        }
        if ((p != pRecord) && ((unsigned char)p[-1] >= ' ') && ((unsigned char)p[-1] != g_cTagDelim)
            && (p < pRecord + iLength - 1))
        {
            p[0] = g_cTagDelim;
            p[1] = '\0';
            ++p;
        }
        pTail = p;
        pDst = p;
        goto Replace;
    Found:
        pTail = p;
        pDst = p;
        while ((unsigned char)*pTail >= ' ')
        {
            ++pTail;
        }
        if ((unsigned char)*pTail > 0)
        {
            ++pTail;
        }
    }
Replace:
    for (iNew = 0; (unsigned char)pField[iNew] >= ' '; ++iNew)
    {
    }
    ++iNew;
    iDelta = iNew - (int)(pTail - p);
    for (p = pTail; *p != '\0'; ++p)
    {
    }
    ++p;
    if (iDelta > 0)
    {
        if (pRecord - p + iLength < iDelta)
        {
            return -1;
        }
    }
    if (iDelta == 0)
    {
        if (memcmp(pDst, pField, iNew) == 0)
        {
            return 0;
        }
    }
    if (iDelta > 0)
    {
        memmove(pTail + iDelta, pTail, p - pTail);
    }
    if (iDelta < 0)
    {
        memmove(pDst, pDst - iDelta, p - pDst + iDelta);
    }
    memcpy(pDst, pField, iNew);
    if ((pDst[iNew] == '\0') && (g_cTagDelim != '\n'))
    {
        pDst[iNew - 1] = '\0';
    }
    else
    {
        pDst[iNew - 1] = g_cTagDelim;
    }
    return iNew - 1;
}

// FUNCTION: 0x002134B0 _TagFieldFind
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
        // pTag is initialised and stepped first (ea16e: with pRec first the two movzx indices swap registers)
        for (pTag = pLast, pRec = pData - 1; (pRec >= pRecord) && (pTag >= pName); --pTag, --pRec)
        {
            if (_TagField_aUpper[(unsigned char)*pRec] != _TagField_aUpper[(unsigned char)*pTag])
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

// the same name copy as an inlined function returning the cursor (ea16e): its result is a new variable, so the
// copy loop keeps its own pointer register (ECX) and the caller's cursor starts as a copy of it (`mov esi, ecx`).
// SetNumber / SetFlags were stuck on that register choice with the macro (25 / 27 -> MATCH); SetToken, SetHex and
// SetCrypt match with the macro.
static __inline char *TagFieldPutName(char *pOut, char *pRecord, const char *pName)
{
    TAGFIELD_NAME(pOut, pRecord, pName)
    return pOut;
}

// FUNCTION: 0x00213630 _TagFieldSetNumber
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue)
{
    char aField[0x120];
    char *pOut;
    char *pDigits;

    pOut = TagFieldPutName(aField, pRecord, pName);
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

// FUNCTION: 0x002136E0 _TagFieldSetFlags
int TagFieldSetFlags(char *pRecord, int iLength, const char *pName, int iFlags)
{
    char aField[0x120];
    char *pOut;
    const char *pLetter;

    pOut = TagFieldPutName(aField, pRecord, pName);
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

// FUNCTION: 0x002138E0 _TagFieldSetToken
// the field pName as up to four characters of iToken (big-endian packed, spaces skipped as in GetToken)
int TagFieldSetToken(char *pRecord, int iLength, const char *pName, int iToken)
{
    char aField[0x120];
    char *pOut = aField;

    TAGFIELD_NAME(pOut, pRecord, pName)
    while (iToken != 0)
    {
        if (iToken > 0x20ffffff)
        {
            *pOut++ = (char)(iToken >> 24);
        }
        iToken <<= 8;
    }
    *pOut = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x00213D00 _TagFieldSetText
// copy the field pName of the record pSrcRecord (name, separator and value) into pRecord; 0 when it is not there
int TagFieldSetText(char *pRecord, int iLength, const char *pName, const char *pSrcRecord)
{
    const char *pData;
    const char *pField;

    pData = TagFieldFind(pSrcRecord, pName);
    if (pData == 0)
    {
        return 0;
    }
    for (pField = pData; (pField != pSrcRecord) && ((unsigned char)pField[-1] > ' '); --pField)
    {
    }
    return TagFieldSetRaw(pRecord, iLength, pField);
}

// FUNCTION: 0x00213D40 _TagFieldSetMulti
// add every "name=value" field of pFields to pRecord; returns how many were added
int TagFieldSetMulti(char *pRecord, int iLength, const char *pFields)
{
    // the cursor is a local copy of the parameter (ea16e, permuter param_to_local: stepping the parameter itself
    // gave a rotated loop test and iLength loaded inside the loop, score 19)
    const char *pField = pFields;
    int iCount = 0;

    while (*pField != '\0')
    {
        if ((unsigned char)*pField <= ' ')
        {
            ++pField;
        }
        else
        {
            if ((*pField == '=') || (*pField == ':'))
            {
                break;
            }
            if (TagFieldSetRaw(pRecord, iLength, pField) > 0)
            {
                ++iCount;
            }
            while ((unsigned char)*pField >= ' ')
            {
                ++pField;
            }
        }
    }
    return iCount;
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

// FUNCTION: 0x00213C50 _TagFieldSetDate
int TagFieldSetDate(char *pRecord, int iLength, const char *pName, unsigned int uTime)
{
    char aField[0x120];
    char *pOut;
    TagFieldTmT tm;
    TagFieldTmT *pTm;

    if (uTime == 0)
    {
        uTime = NetTimeGetSeconds();
    }
    if ((pTm = TagFieldGmTime(&tm, uTime)) == 0)
    {
        return -1;
    }
    pOut = TagFieldPutName(aField, pRecord, pName);
    sprintf(pOut, "%d.%d.%d %d:%02d:%02d", pTm->iYear + 1900, pTm->iMon + 1, pTm->iMDay, pTm->iHour, pTm->iMin,
        pTm->iSec);
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x00214520 _TagFieldGetTime (k1s 3 -> MATCH: no iYear local, `tm.iYear -= 1900` in place (a compound
// subtraction gives `sub eax, 1900`, `x - 1900` gives `add eax, -1900`). j1s 133 -> 3: memset of the tm fields,
// the second digit test on *pStr)
// "$hex", decimal seconds, or "yyyy.mm.dd hh:mm:ss" (any one-character separators) -> seconds since 1970;
// uDefault when it does not parse, the current time when that is 0 too
unsigned int TagFieldGetTime(const char *pStr, unsigned int uDefault)
{
    unsigned int uTime = 0;
    const char *p;
    int iNum;
    TagFieldTmT tm;
    char c;

    if (pStr == 0)
    {
        goto fail;
    }
    c = *pStr;
    if (c == '$')
    {
        ++pStr;
        if (*pStr < '0')
        {
            goto fail;
        }
        while (*pStr >= '0')
        {
            uTime = (uTime << 4) | _TagField_aHexVal[*pStr];
            ++pStr;
        }
    }
    else
    {
        if ((c < '0') || (c > '9'))
        {
            goto fail;
        }
        p = TagFieldParseDigits(pStr, &iNum, 0);
        if (*p <= ' ')
        {
            uTime = iNum;
        }
        else
        {
            if (*pStr > '9')    // matching: read again here, or VC drops the second test
            {
                goto fail;
            }
            memset(&tm, 0, sizeof(tm));
            tm.iIsDst = -1;
            p = TagFieldParseDigits(pStr, &tm.iYear, 4);
            if (((*p < '0') || (*p > '9')) && (*p != '\0'))
            {
                ++p;
            }
            p = TagFieldParseDigits(p, &tm.iMon, 2);
            if (((*p < '0') || (*p > '9')) && (*p != '\0'))
            {
                ++p;
            }
            p = TagFieldParseDigits(p, &tm.iMDay, 2);
            if (((*p < '0') || (*p > '9')) && (*p != '\0'))
            {
                ++p;
            }
            p = TagFieldParseDigits(p, &tm.iHour, 2);
            if (((*p < '0') || (*p > '9')) && (*p != '\0'))
            {
                ++p;
            }
            p = TagFieldParseDigits(p, &tm.iMin, 2);
            if (((*p < '0') || (*p > '9')) && (*p != '\0'))
            {
                ++p;
            }
            TagFieldParseDigits(p, &tm.iSec, 2);
            if ((tm.iYear < 1970) || (tm.iYear > 2107) || (tm.iMon < 1) || (tm.iMon > 12) || (tm.iMDay < 1)
                || (tm.iMDay > 31))
            {
                tm.iYear = 0;
            }
            if ((tm.iHour < 0) || (tm.iHour > 23) || (tm.iMin < 0) || (tm.iMin > 59) || (tm.iSec < 0)
                || (tm.iSec > 61) || (tm.iYear == 0))
            {
                goto fail;
            }
            tm.iMon -= 1;
            tm.iYear -= 1900;
            uTime = TagFieldMkTime(&tm);
        }
    }
    if (uTime != 0)
    {
        return uTime;
    }
fail:
    uTime = uDefault;
    if (uTime == 0)
    {
        uTime = NetTimeGetSeconds();
    }
    return uTime;
}

// FUNCTION: 0x00214710 _TagFieldGetDate
// the time in pStr (TagFieldGetTime) plus iOffset seconds as calendar fields; any out pointer may be 0; -1 on failure
int TagFieldGetDate(const char *pStr, int *pYear, int *pMonth, int *pDay, int *pHour, int *pMin, int *pSec,
    int iOffset)
{
    unsigned int uTime;
    TagFieldTmT tm;
    TagFieldTmT *pTm;

    uTime = TagFieldGetTime(pStr, 1);
    if (uTime <= 1)
    {
        return -1;
    }
    uTime += iOffset;
    pTm = TagFieldGmTime(&tm, uTime);
    if (pTm == 0)
    {
        return -1;
    }
    if (pYear != 0)
    {
        *pYear = pTm->iYear + 1900;
    }
    if (pMonth != 0)
    {
        *pMonth = pTm->iMon + 1;
    }
    if (pDay != 0)
    {
        *pDay = pTm->iMDay;
    }
    if (pHour != 0)
    {
        *pHour = pTm->iHour;
    }
    if (pMin != 0)
    {
        *pMin = pTm->iMin;
    }
    if (pSec != 0)
    {
        *pSec = pTm->iSec;
    }
    return 0;
}

// ---- ea12b: hex / escaped / address writers and the getters ------------------------------------------------------

// 0x36F850: the hex digit characters of a byte, high nibble (lower case); 0x36F950: low nibble
#define TF_ROW16(c) c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c
#define TF_DIGITS16 '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
static const char _TagField_aHexHi[256] =
{
    TF_ROW16('0'), TF_ROW16('1'), TF_ROW16('2'), TF_ROW16('3'), TF_ROW16('4'), TF_ROW16('5'), TF_ROW16('6'),
    TF_ROW16('7'), TF_ROW16('8'), TF_ROW16('9'), TF_ROW16('a'), TF_ROW16('b'), TF_ROW16('c'), TF_ROW16('d'),
    TF_ROW16('e'), TF_ROW16('f'),
};
static const char _TagField_aHexLo[256] =
{
    TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16,
    TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16, TF_DIGITS16,
};

// 0x36FA50: the hex digit value shifted into the high nibble ('0'-'9', 'A'-'F', 'a'-'f'); every other byte 0
#define TF_ZERO16 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
static const unsigned char _TagField_aHexHiVal[256] =
{
    TF_ZERO16, TF_ZERO16, TF_ZERO16,
    0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0, 0, 0, 0, 0, 0,
    0x00, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    TF_ZERO16,
    0x00, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// the quote character a value starts with into *pQuote ('"' is skipped, else 0); returns the advanced pointer: the
// SDK's inlined getter (ea22e: as an out-parameter getter TagFieldGetString's count loop keeps iCount in EAX,
// 123 -> 88, GetListItem 154 -> 150; a char-returning `char QuoteChar(const char **)` or local-variable forms 118-167)
static __inline const char *_TagField_QuoteSkip(const char *pValue, char *pQuote)
{
    if (*pValue == '"')
    {
        *pQuote = *pValue;
        ++pValue;
    }
    else
    {
        *pQuote = 0;
    }
    return pValue;
}

// FUNCTION: 0x00213230 _TagFieldDecode7
// decode the 7-bit packed bytes ('^' values, characters >= 0x80, 7 bits each) into pDst, at most iCount
// bytes; returns the number written. Static: register convention eax = pSrc, ebx = pDst, stack iCount
static int TagFieldDecode7(unsigned char *pDst, int iCount, const unsigned char *pSrc)
{
    // the read cursor is a local copy of pSrc (ea16e: stepping pSrc itself scored 58 in all six parameter orders)
    const unsigned char *pIn = pSrc;
    unsigned char *pOut = pDst;
    unsigned int uAcc = 0;
    int iBits = 0;

    while ((*pIn >= 0x80) && (iCount > 0))
    {
        uAcc |= (unsigned int)(*pIn & 0x7F) << iBits;
        iBits += 7;
        ++pIn;
        if (iBits >= 8)
        {
            *pOut++ = (unsigned char)uAcc;
            uAcc >>= 8;
            iBits -= 8;
            --iCount;
        }
    }
    return (int)(pOut - pDst);
}

// FUNCTION: 0x00213770 _TagFieldSetAddress (MATCH l4t 21 -> 0: the last byte is read, through volatile, before the third byte's last digit is stored; that keeps the digit in AL, so the byte goes to DL as in the game. k3s 73 -> 21: chained shifts TOGETHER WITH a digit variable of its own per byte (either alone: 84 / 118), *pOut++ for every character)
// the field pName as the dotted decimal form of uAddr (most significant byte first)
int TagFieldSetAddress(char *pRecord, int iLength, const char *pName, unsigned int uAddr)
{
    char aField[0x120];
    char *pOut;
    unsigned char uB0;
    unsigned char uB1;
    unsigned char uB2;
    unsigned char uB3;
    unsigned char uLast;

    pOut = TagFieldPutName(aField, pRecord, pName);
    uB0 = (unsigned char)uAddr;
    uAddr >>= 8;
    uB1 = (unsigned char)uAddr;
    uAddr >>= 8;
    uB2 = (unsigned char)uAddr;
    uAddr >>= 8;
    uB3 = (unsigned char)uAddr;
    // `early` runs before the byte's last digit is stored
#define TF_BYTE(b, early)                               \
    {                                                 \
        unsigned char uDig = (b);                       \
        if (uDig > 9)                                   \
        {                                               \
            if (uDig > 99)                              \
            {                                           \
                *pOut++ = (char)(uDig / 100 + '0');     \
                uDig = (unsigned char)(uDig % 100);     \
            }                                           \
            *pOut++ = (char)(uDig / 10 + '0');          \
            uDig = (unsigned char)(uDig % 10);          \
        }                                               \
        early;                                          \
        *pOut++ = (char)(uDig + '0');                   \
    }
    TF_BYTE(uB3, (void)0)
    *pOut++ = '.';
    TF_BYTE(uB2, (void)0)
    *pOut++ = '.';
    TF_BYTE(uB1, uLast = *(volatile unsigned char *)&uB0)   // matching: the last byte is read ahead of that store (21 without volatile)
    *pOut++ = '.';
    TF_BYTE(uLast, (void)0)
#undef TF_BYTE
    *pOut = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x00213970 _TagFieldSetString
// the field pName = pValue with the characters the record syntax reserves written as %xx; a value with a space is
// quoted; a null pValue deletes the field. -1 when the text does not fit
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue)
{
    char aField[0x1200];
    char *pOut;
    const char *pChar = pValue;     // set before the null test (the game's `mov ebp, edi` at entry)
    const char *pEnd;
    int iRoom;

    if (pValue == 0)
    {
        TagFieldDelete(pRecord, pName);
        return 0;
    }
    pOut = TagFieldPutName(aField, pRecord, pName);
    iRoom = (int)(aField + sizeof(aField) - pOut);
    for (pEnd = pValue; (*pEnd != '\0') && (*pEnd != ' '); ++pEnd)
    {
    }
    if (*pEnd == ' ')
    {
        *pOut++ = '"';
        --iRoom;
    }
    while (*pChar != '\0')
    {
        unsigned char c;

        if (iRoom <= 0)
        {
            break;      // one `return -1` after the loop (the game's `mov eax, -1` tail)
        }
        c = (unsigned char)*pChar;
        if ((c < 0x20) || (c == 0x7F) || (c == '=') || (c == '"') || (c == ':') || (c == '%') || (c == '^'))
        {
            if (iRoom >= 3)
            {
                *pOut++ = '%';
                *pOut++ = _TagField_aHexHi[c];
                *pOut++ = _TagField_aHexLo[c];
            }
            iRoom -= 3;
        }
        else
        {
            *pOut++ = (char)c;
            --iRoom;
        }
        ++pChar;
    }
    if (iRoom <= 0)
    {
        return -1;
    }
    if (*pEnd == ' ')
    {
        *pOut++ = '"';
    }
    *pOut = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x00213AB0 _TagFieldSetHex
// the field pName = "$" + the iDataLen bytes of pData as lower case hex; -1 when they do not fit
int TagFieldSetHex(char *pRecord, int iLength, const char *pName, const void *pData, int iDataLen)
{
    char aField[0x2100];
    char *pOut = aField;
    const unsigned char *pByte = (const unsigned char *)pData;

    TAGFIELD_NAME(pOut, pRecord, pName)
    *pOut++ = '$';
    if ((unsigned int)(iDataLen * 2 + 1) > (unsigned int)(aField + sizeof(aField) - pOut))
    {
        return -1;
    }
    for (; iDataLen > 0; --iDataLen)
    {
        *pOut++ = _TagField_aHexHi[*pByte];
        *pOut++ = _TagField_aHexLo[*pByte];
        ++pByte;
    }
    *pOut = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// FUNCTION: 0x00213B70 _TagFieldSetCrypt
// the field pName = "$" + pValue enciphered with the repeating key pKey ("GS" when none) as lower case hex: each
// byte is rotated left by 3 after xor with the previous cipher byte, then xor with the key
int TagFieldSetCrypt(char *pRecord, int iLength, const char *pName, const char *pKey, const char *pValue)
{
    char aField[0x2100];
    char *pOut;
    const char *pChar = pValue;
    const char *pKeyText = pKey;
    const char *pKeyChar;
    char *pHex;
    unsigned char uPrev;

    if ((pKey == 0) || (*pKey == '\0'))
    {
        pKeyText = "GS";
    }
    pOut = aField;
    TAGFIELD_NAME(pOut, pRecord, pName)
    *pOut = '$';
    pHex = pOut + 1;
    pKeyChar = pKeyText;
    uPrev = 0;
    if (*pChar != '\0')
    {
        do
        {
            unsigned char uMix = (unsigned char)(*pChar ^ uPrev);

            uMix = (unsigned char)((uMix << 3) | (uMix >> 5));
            uPrev = (unsigned char)(uMix ^ *pKeyChar);
            ++pKeyChar;
            if (*pKeyChar == '\0')
            {
                pKeyChar = pKeyText;
            }
            *pHex++ = _TagField_aHexHi[uPrev];
            *pHex++ = _TagField_aHexLo[uPrev];
            ++pChar;
        } while (*pChar != '\0');
    }
    *pHex = '\0';
    return TagFieldSetRaw(pRecord, iLength, aField);
}

// the decoded length of the list item at pItem
static __forceinline int TagFieldItemLen(const char *pItem, char cQuote, int iDelim)
{
    int iCount = 0;

    while (*pItem != cQuote)
    {
        if ((unsigned char)*pItem < 0x20)
        {
            break;
        }
        if ((unsigned char)*pItem == iDelim)
        {
            break;
        }
        if ((*pItem == '%') && ((unsigned char)pItem[1] >= 0x20) && ((unsigned char)pItem[2] >= 0x20))
        {
            pItem += 2;
        }
        ++iCount;
        ++pItem;
    }
    return iCount;
}

// FUNCTION: 0x00213EC0 _TagFieldGetListItem (k1s 3 -> MATCH, j1s 150 -> 3: the length loop in an inlined helper, the copy
// loop with its own cursor and one if / else-if chain; the item walk is ONE endless loop that steps, `continue`s, and
// counts at its end: two nested loops rotate the inner one)
// item iIndex of the pData list (separated by iDelim, optionally quoted) into pBuf (at most iLength - 1 characters,
// %xx decoded); pDefault when there is no such item. pBuf 0: the length only. -1 when there is nothing to return
int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim)
{
    const char *pItem = pData;
    const char *pIn;        // the copy loop's own cursor
    char cQuote;
    char c;
    int iCount;

    if (pItem != 0)
    {
        pItem = _TagField_QuoteSkip(pItem, &cQuote);
        if (iIndex > 0)
        {
            for (;;)
            {
                c = *pItem;
                if (c != cQuote && (unsigned char)c >= 0x20 && (unsigned char)c != iDelim)
                {
                    ++pItem;
                    continue;
                }
                if (c != iDelim)
                {
                    pItem = 0;
                    break;
                }
                ++pItem;
                if (--iIndex <= 0)
                {
                    break;
                }
            }
        }
    }
    if (pItem == 0)
    {
        if (pDefault == 0)
        {
            return -1;
        }
        if (pBuf == 0)
        {
            return (int)strlen(pDefault);
        }
        for (iCount = 1; (iCount < iLength) && (*pDefault != '\0'); ++iCount)
        {
            *pBuf++ = *pDefault++;
        }
        *pBuf = '\0';
        return iCount - 1;
    }
    if (pBuf == 0)
    {
        return TagFieldItemLen(pItem, cQuote, iDelim);
    }
    if (iLength < 1)
    {
        return -1;
    }
    pIn = pItem;
    for (iCount = 1; iCount < iLength; ++iCount)
    {
        c = *pIn;
        if (c == cQuote)
        {
            break;
        }
        if ((unsigned char)c < 0x20)
        {
            break;
        }
        if ((unsigned char)c == iDelim)
        {
            break;
        }
        if (c == '%' && pIn[1] == c)
        {
            *pBuf++ = c;
            pIn += 2;
        }
        else if (c == '%' && (unsigned char)pIn[1] >= 0x20 && (unsigned char)pIn[2] >= 0x20)
        {
            *pBuf++ = (char)(_TagField_aHexVal[(unsigned char)pIn[2]] | _TagField_aHexHiVal[(unsigned char)pIn[1]]);
            pIn += 3;
        }
        else
        {
            *pBuf++ = c;
            ++pIn;
        }
    }
    *pBuf = '\0';
    return iCount - 1;
}

// FUNCTION: 0x00214040 _TagFieldGetString (k1s 9 -> MATCH: TagFieldDecode7's source is its LAST parameter.
// j1s 88 -> 9: the copy loop with its own cursor and one if / else-if chain instead of nested ifs)
// the value pData into pBuf (at most iLength - 1 characters, %xx decoded; "^" values are 7-bit packed bytes);
// pDefault when pData is 0. pBuf 0: the length only. -1 when there is nothing to return
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault)
{
    const char *pItem = pData;
    const char *pIn;        // the copy loop's own cursor
    char cQuote;
    int iCount;

    if (pItem == 0)
    {
        if (pDefault == 0)
        {
            return -1;
        }
        if (pBuf == 0)
        {
            return (int)strlen(pDefault);
        }
        for (iCount = 1; (iCount < iLength) && (*pDefault != '\0'); ++iCount)
        {
            *pBuf++ = *pDefault++;
        }
        *pBuf = '\0';
        return iCount - 1;
    }
    if (*pItem == '^')
    {
        if (pBuf == 0)
        {
            const char *pEnd = pItem + 1;

            while ((unsigned char)*pEnd >= 0x80)
            {
                ++pEnd;
            }
            return (int)(pEnd - pItem - 1) * 7 / 8;
        }
        if (iLength < 1)
        {
            return -1;
        }
        iCount = TagFieldDecode7((unsigned char *)pBuf, iLength - 1, (const unsigned char *)pItem + 1);
        pBuf[iCount] = '\0';
        return iCount;
    }
    pItem = _TagField_QuoteSkip(pItem, &cQuote);
    if (pBuf == 0)
    {
        iCount = 0;
        while (*pItem != cQuote)
        {
            if ((unsigned char)*pItem < 0x20)
            {
                break;
            }
            if ((*pItem == '%') && ((unsigned char)pItem[1] >= 0x20) && ((unsigned char)pItem[2] >= 0x20))
            {
                pItem += 2;
            }
            ++iCount;
            ++pItem;
        }
        return iCount;
    }
    if (iLength < 1)
    {
        return -1;
    }
    pIn = pItem;
    for (iCount = 1; iCount < iLength; ++iCount)
    {
        char c = *pIn;

        if (c == cQuote)
        {
            break;
        }
        if ((unsigned char)c < 0x20)
        {
            break;
        }
        if (c == '%' && pIn[1] == c)
        {
            *pBuf++ = c;
            pIn += 2;
        }
        else if (c == '%' && (unsigned char)pIn[1] >= 0x20 && (unsigned char)pIn[2] >= 0x20)
        {
            *pBuf++ = (char)(_TagField_aHexVal[(unsigned char)pIn[2]] | _TagField_aHexHiVal[(unsigned char)pIn[1]]);
            pIn += 3;
        }
        else
        {
            *pBuf++ = c;
            ++pIn;
        }
    }
    *pBuf = '\0';
    return iCount - 1;
}

// FUNCTION: 0x002141D0 _TagFieldGetHex (k1s 42 -> MATCH: TagFieldDecode7's source is its last parameter, and both decoders set
// iCount for one return. Earlier notes: ea16e 57 -> 42: stepping pData itself fixed the ECX/DL registers; left: block layout (the game's count loop exits to the shared `pop edi; ret` of the -1 path, no loop padding before it; the decode loop's `jmp` + pad and `push ebx` before the `$` test); tried: kind local, nested vs early returns, pointer cast, a 300-s permuter run (41, cast / cmp rewrites only); best score 42)
// the bytes of a "$hex" or "^" (7-bit packed) value into pOut, at most iBytes; the count. pOut 0: the byte count only.
// -1 when pData is neither
int TagFieldGetHex(const char *pData, void *pBytes, int iBytes)
{
    unsigned char *pOut = (unsigned char *)pBytes;
    int iCount;

    // pData itself is stepped (ea16e: a `const unsigned char *` copy of it moved the registers, 57 -> 29)
    if (pData != 0)
    {
        if ((*pData == '$') || (*pData == '^'))
        {
            if (pOut == 0)
            {
                iCount = 0;
                if (*pData == '$')
                {
                    ++pData;
                    while (((unsigned char)pData[0] >= '0') && ((unsigned char)pData[1] >= '0'))
                    {
                        ++iCount;
                        pData += 2;
                    }
                    return iCount;
                }
                {
                    const char *pEnd = pData + 1;

                    while ((unsigned char)*pEnd >= 0x80)
                    {
                        ++pEnd;
                    }
                    return (int)(pEnd - pData - 1) * 7 / 8;
                }
            }
            if (iBytes < 1)
            {
                return -1;
            }
            iCount = 0;
            if (*pData == '$')
            {
                ++pData;
                while ((iCount < iBytes) && ((unsigned char)pData[0] >= '0') && ((unsigned char)pData[1] >= '0'))
                {
                    pOut[iCount++] = (unsigned char)(_TagField_aHexVal[(unsigned char)pData[1]]
                                                     | _TagField_aHexHiVal[(unsigned char)pData[0]]);
                    pData += 2;
                }
            }
            else
            {
                iCount = TagFieldDecode7(pOut, iBytes, (const unsigned char *)pData + 1);
            }
            return iCount;
        }
    }
    return -1;
}

extern const char g_lobbyRequestData[];    // 0x3830E0 (the empty default text)

// FUNCTION: 0x002142B0 _TagFieldGetStruct (k1s 370 -> MATCH, rewritten from the disassembly: the start is pOut itself, plain loops, the zero padding a byte loop)
// Unpack the comma separated text pData into the struct pOut (iSize bytes; iSize < 0 = 64 KB, pOut 0 = a scratch
// buffer) following pFormat: per item an optional repeat count and one of a (skip count bytes), b / w / l (hex
// byte / word / dword, '-' = negative) or s (count characters, % escapes decoded, zero padded); a leading
// "#name=" is skipped and a trailing '*' repeats the last item. Returns the number of bytes written
int TagFieldGetStruct(const char *pData, void *pOut, int iSize, const char *pFormat)
{
    char aScratch[0x400];
    char *pCur;
    char *pEnd;
    int iCount;
    int iDigits;
    int iVal;
    int iLen;
    char cSign;

    pCur = (char *)pOut;
    if (iSize < 0)
    {
        pEnd = pCur + 0xFFFF;
    }
    else
    {
        pEnd = pCur + iSize;
    }
    if (pData == 0)
    {
        pData = g_lobbyRequestData;
    }
    if (pCur == 0)
    {
        pCur = (char *)(pOut = aScratch);
    }
    while (*pFormat != '\0')
    {
        if (*pFormat == '#')
        {
            ++pFormat;
            while ((*pFormat != '\0') && (*pFormat++ != '='))
            {
            }
        }
        for (iCount = 0; (*pFormat >= '0') && (*pFormat <= '9'); ++pFormat)
        {
            iCount = iCount * 10 + (*pFormat & 0xF);
        }
        iDigits = 0;
        if (*pFormat == 'a')
        {
            pCur += (iCount != 0) ? iCount : 1;
        }
        if (*pFormat == 'b')
        {
            iDigits = 2;
        }
        if (*pFormat == 'w')
        {
            iDigits = 4;
        }
        if (*pFormat == 'l')
        {
            iDigits = 8;
        }
        if (iDigits > 0)
        {
            cSign = *pData;
            if (cSign == '-')
            {
                ++pData;
            }
            for (iVal = 0; (iDigits > 0) && (*pData >= '0'); --iDigits)
            {
                iVal = (iVal << 4) | _TagField_aHexVal[(int)*pData++];
            }
            if ((iDigits > 0) && (*pData == ','))
            {
                ++pData;
            }
            if (cSign == '-')
            {
                iVal = -iVal;
            }
            if (*pFormat == 'b')
            {
                *pCur++ = (char)iVal;
            }
            if (*pFormat == 'w')
            {
                *(short *)pCur = (short)iVal;
                pCur += 2;
            }
            if (*pFormat == 'l')
            {
                *(int *)pCur = iVal;
                pCur += 4;
            }
        }
        if ((*pFormat == 's') && (iCount > 0))
        {
            for (iLen = 0; ((*pData >= '0') || (*pData == '%')) && (iLen + 1 < iCount); ++iLen)
            {
                if (*pData == '%')
                {
                    pCur[iLen] = (char)(_TagField_aHexHiVal[(int)pData[1]] | _TagField_aHexVal[(int)pData[2]]);
                    pData += 3;
                }
                else
                {
                    pCur[iLen] = *pData++;
                }
            }
            while (iLen < iCount)
            {
                pCur[iLen++] = '\0';
            }
            pCur += iLen;
            if (*pData == ',')
            {
                ++pData;
            }
        }
        if (pCur >= pEnd)
        {
            break;
        }
        ++pFormat;
        if (*pFormat == '*')
        {
            --pFormat;
        }
    }
    return (int)(pCur - (char *)pOut);
}

}
