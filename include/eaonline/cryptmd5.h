// EA online SDK: CryptMd5, MD5 (.text 0x224CA0-0x2256C0, config/tu_split_eaonline.csv ea19). Non-/GL C (tools/srcsets.py). ea5b.
// 0x224CA0 (the 64-byte block transform, 2210 bytes) is not done.
#ifndef EAONLINE_CRYPTMD5_H
#define EAONLINE_CRYPTMD5_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CryptMd5T
{
    unsigned int uCount;            // +0x00 bytes hashed so far (32 bit: the high length bytes are always 0)
    unsigned int aState[4];         // +0x04 A B C D
    unsigned char aBuf[64];         // +0x14 pending block
} CryptMd5T;                        // 0x54 bytes

void CryptMd5Transform(CryptMd5T *pCtx);                                    // 0x224CA0 (not done)
void CryptMd5Init(CryptMd5T *pCtx);                                         // 0x225550
void CryptMd5Update(CryptMd5T *pCtx, const unsigned char *pData, int iLen); // 0x225580 (iLen < 0 = strlen)
// iLen >= 33: 32 lower-case hex digits + NUL; otherwise the first iLen raw digest bytes
void CryptMd5Final(CryptMd5T *pCtx, char *pOut, int iLen);                  // 0x2255E0

#ifdef __cplusplus
}
#endif

#endif
