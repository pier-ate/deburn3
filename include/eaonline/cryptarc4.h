// EA online SDK: CryptArc4, an RC4 variant whose key schedule is mixed with a CRC-32 table
// (.text 0x222820-0x222E60, config/tu_split_eaonline.csv ea17). Non-/GL C (tools/srcsets.py). ea5b.
// The sort at 0x222AE0 in the same object is declared by its caller, lobbylist.cpp. CryptStrCmpI is eaonline_222e60.cpp's.
#ifndef EAONLINE_CRYPTARC4_H
#define EAONLINE_CRYPTARC4_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CryptArc4T
{
    unsigned char aState[256];      // +0x000 permutation
    unsigned char ucI;              // +0x100
    unsigned int uCrc;              // +0x104 CRC-32 style accumulator (the "j" index is its low byte)
} CryptArc4T;                       // 0x108 bytes

// iIter > 0 resets the state first and runs iIter * 256 rounds, iIter < 0 mixes the key into the existing state
// (-iIter * 256 rounds); iKeyLen < 0 = strlen. The first call also runs a self-test init on a private state.
void CryptArc4Init(CryptArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter);   // 0x222820
void CryptArc4Apply(CryptArc4T *pState, unsigned char *pData, int iLen);                     // 0x222920 (xor keystream)
int  CryptArc4Text(char *pOut, int iLen, const char *pSeed, const unsigned char *pKey, int iKeyLen, int iIter); // 0x2229C0 (returns 0)
int  CryptStrCmpI(const char *pA, const char *pB);                                           // 0x222E60

#ifdef __cplusplus
}
#endif

#endif
