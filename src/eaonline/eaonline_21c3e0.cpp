// EA online SDK: small helpers at 0x21C3E0-0x21C5C0 (config/tu_split_eaonline.csv ea12; two of them are LobbyList's).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/eaonline_21c3e0.h"
#include "eaonline/lobbylist.h"
#include "eaonline/cryptmd5.h"
#include <time.h>

extern "C" {

long CrtTime(long *pTime); // 0x245D18

// FUNCTION: 0x0021C3E0 _LobbyListSetUser
void LobbyListSetUser(LobbyListT *pList, void *pUser)
{
    pList->pUser = pUser;
}

// FUNCTION: 0x0021C3F0 _LobbyListGetUser
void *LobbyListGetUser(LobbyListT *pList)
{
    return pList->pUser;
}

// the memory window NetMd5Digest hashes ranges of (.data 0x3C5E18 / 0x3C5E1C)
unsigned int g_uNetMd5Lo = 0x100000;
unsigned int g_uNetMd5Hi = 0x2000000;

// FUNCTION: 0x0021C400 _HexParse
// the hex number at pText into *pValue (any digits, 0-9 a-f A-F; no overflow check); returns the first other character
static const char *HexParse(const char *pText, unsigned int *pValue)
{
    unsigned int uValue = 0;

    for (;;)
    {
        char c = *pText;

        if ((c >= '0') && (c <= '9'))
        {
        }
        else if ((c >= 'a') && (c <= 'f'))
        {
            if (c > '9')
            {
                c += 9;
            }
        }
        else if ((c >= 'A') && (c <= 'F'))
        {
            if (c > '9')
            {
                c += 9;
            }
        }
        else
        {
            break;
        }
        uValue = (uValue << 4) | (c & 0xF);
        ++pText;
    }
    *pValue = uValue;
    return pText;
}

// FUNCTION: 0x0021C440 _NetMd5Digest (NONMATCHING 9; ea22e: an empty range ends the loop (`break`, the game's `je` past the loop test: 11 -> 9); the copy of pText after the first Update, a for loop, a static __inline HexParse copy for the start value (165) and a 300-s permuter run (9) did not move the registers; the game keeps the text pointer in ESI and its copy in EBP (ours the reverse: EBP is the parameter, ESI the copy); everything else agrees; tried: loop variable = the parameter with a saved copy (29), first Update through the copy, pNext/pCur splits; ea16e: the first Update and the null test through either name, the copy made at the declaration / before Init (all 11) or between Init and Update (25); best score 11)
// MD5 of pText (iLen bytes, < 0 = strlen), of every memory range its "start:end," hex pairs name inside the window
// [g_uNetMd5Lo, g_uNetMd5Hi), and of pText again; the digest goes to pOut (CryptMd5Final)
void NetMd5Digest(const char *pText, int iLen, char *pOut, int iOutLen)
{
    CryptMd5T md5;
    const char *pNext = pText;
    const char *pCur;
    unsigned int uStart;
    unsigned int uEnd;

    CryptMd5Init(&md5);
    CryptMd5Update(&md5, (const unsigned char *)pText, iLen);
    if (pText != 0)
    {
        do
        {
            pCur = pNext;
            uStart = 0;
            for (;;)
            {
                char c = *pCur;

                if ((c >= '0') && (c <= '9'))
                {
                }
                else if ((c >= 'a') && (c <= 'f'))
                {
                    if (c > '9')
                    {
                        c += 9;
                    }
                }
                else if ((c >= 'A') && (c <= 'F'))
                {
                    if (c > '9')
                    {
                        c += 9;
                    }
                }
                else
                {
                    break;
                }
                uStart = (uStart << 4) | (c & 0xF);
                ++pCur;
            }
            if (*pCur != ':')
            {
                pNext = 0;
            }
            else
            {
                pCur = HexParse(pCur + 1, &uEnd);
                if (*pCur == ',')
                {
                    ++pCur;
                }
                pNext = pCur;
            }
            // an empty range ends the list (the game's `je` goes straight past the loop test)
            if (uStart == 0)
            {
                break;
            }
            if (uEnd == 0)
            {
                break;
            }
            if ((uStart >= g_uNetMd5Lo) && (uEnd < g_uNetMd5Hi) && (uStart < uEnd))
            {
                CryptMd5Update(&md5, (const unsigned char *)uStart, (int)(uEnd - uStart));
            }
        } while (pNext != 0);
    }
    CryptMd5Update(&md5, (const unsigned char *)pText, iLen);
    CryptMd5Final(&md5, pOut, iOutLen);
}

// FUNCTION: 0x0021C540 _NetTimeGetSeconds
long NetTimeGetSeconds(void)
{
    return CrtTime(0);
}

static int s_iNetTimeZone = -1;     // 0x3C5E20: local minus UTC seconds-of-month, filled on the first call

// seconds into the month (mday * 86400 + time of day) of a broken-down time
#define NET_TM_SECONDS(pTm) ((((pTm)->tm_mday * 24 + (pTm)->tm_hour) * 60 + (pTm)->tm_min) * 60 + (pTm)->tm_sec)

// FUNCTION: 0x0021C550 _NetTime
// the local time zone offset in seconds (cached after the first call)
unsigned int NetTime(void)
{
    time_t tNow;
    struct tm *pTm;
    int iUtc;

    if (s_iNetTimeZone == -1)
    {
        tNow = CrtTime(0);
        pTm = gmtime(&tNow);
        iUtc = NET_TM_SECONDS(pTm);
        pTm = localtime(&tNow);
        s_iNetTimeZone = NET_TM_SECONDS(pTm) - iUtc;
    }
    return s_iNetTimeZone;
}

}
