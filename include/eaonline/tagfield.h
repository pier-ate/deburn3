// EA online SDK (DirtySock family): TagField, the "NAME=value" record parser every module uses to build and read
// protocol messages (lobby, buddy, rank). .text 0x213000-0x2147A0 (config/tu_split_eaonline.csv ea2).
//
// The SDK is C compiled without /GL (docs/research/ltcg-matching.md "ea1: the EA online SDK is non-/GL code"): every
// function is plain cdecl. The game declares a subset of these in include/cg1/{netconn,buddyclient,lobbyclient}.h
// under the same names; keep the two in step (merge item ea1-1 in docs/research/batches/ea1.md).
#ifndef EAONLINE_TAGFIELD_H
#define EAONLINE_TAGFIELD_H

#ifdef __cplusplus
extern "C" {
#endif

// copy at most iLength - 1 characters of pSrc and terminate; returns the number copied
int TagFieldCopyStr(char *pDst, int iLength, const char *pSrc);                 // 0x2135F0 (ea1: placeholder name)
// the value of field pName in pRecord (after its '=' or ':', one space skipped), or 0
const char *TagFieldFind(const char *pRecord, const char *pName);                  // 0x2134B0
// remove field pName (and its value) from pRecord; -1 if it is not there
int TagFieldDelete(char *pRecord, const char *pName);                              // 0x213580 (ea1)
int TagFieldSetRaw(char *pRecord, int iLength, const char *pField);                // 0x213280 (ea1: placeholder name)
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);  // 0x213630
int TagFieldSetFlags(char *pRecord, int iLength, const char *pName, int iFlags);   // 0x2136E0 (bits -> letters @A-Z0-3)

int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue);   // 0x213970 (%-escapes, quotes)
// copy the value pData into pBuf (at most iLength - 1 characters, % escapes decoded); pDefault when pData is 0
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault);    // 0x214040

// ea4a: "%d.%d.%d %d:%02d:%02d" UTC date fields (uTime 0 = now); -1 when the time cannot be broken down
int TagFieldSetDate(char *pRecord, int iLength, const char *pName, unsigned int uTime);     // 0x213C50
// "$hex" / decimal / "yyyy.mm.dd hh:mm:ss" -> seconds since 1970; uDefault (0 = now) when it does not parse
unsigned int TagFieldGetTime(const char *pStr, unsigned int uDefault);                     // 0x214520
int TagFieldGetDate(const char *pStr, int *pYear, int *pMonth, int *pDay, int *pHour, int *pMin, int *pSec,
    int iOffset);                                                                          // 0x214710

// readers: iDefval / uDefval when pData is 0
int TagFieldGetNumber(const char *pData, int iDefval);                             // 0x213DA0 (decimal, optional sign)
int TagFieldGetFlags(const char *pData, int iDefval);                              // 0x213DF0 (ea1: letters @A-Z0-3 -> bits 0-30)
unsigned int TagFieldGetAddress(const char *pData, unsigned int uDefval);         // 0x213E30 (ea1: dotted a.b.c.d)
int TagFieldGetToken(const char *pData, int iDefval);                              // 0x213E80 (ea1: up to 4 chars, space-padded)
// ea6c: not decompiled yet; signatures from their callers in lobbysession / lobbytracker (ea3b)
int TagFieldSetHex(char *pRecord, int iLength, const char *pName, const void *pData, int iDataLen);   // 0x213AB0
int TagFieldSetText(char *pRecord, int iLength, const char *pName, const char *pValue);             // 0x213D00
int TagFieldSetToken(char *pRecord, int iLength, const char *pName, int iToken);                    // 0x2138E0 (ea9a)
int TagFieldSetMulti(char *pRecord, int iLength, const char *pFields);                              // 0x213D40 (ea9a)
int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim); // 0x213EC0

// ea12b
int TagFieldSetAddress(char *pRecord, int iLength, const char *pName, unsigned int uAddr);              // 0x213770
int TagFieldSetCrypt(char *pRecord, int iLength, const char *pName, const char *pKey, const char *pValue); // 0x213B70
int TagFieldGetHex(const char *pData, void *pOut, int iBytes);                                 // 0x2141D0
int TagFieldGetStruct(const char *pData, void *pOut, int iSize, const char *pFormat);          // 0x2142B0 (ea15a)

#ifdef __cplusplus
}
#endif

#endif
