// EA online SDK: the name lookup (SocketLookup*: dirtynetxbox.cpp, .text 0x2147A0-0x214A30) and the socket address
// helpers (the rest: dirtynet.cpp, 0x214A30-0x214CD0; config/tu_split_eaonline.csv ea3, ea3b). Non-/GL C (tools/srcsets.py).
#ifndef EAONLINE_DIRTYNETXBOX_H
#define EAONLINE_DIRTYNETXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

struct SocketLookupT;
struct SockAddrT;
struct SocketLookupT *SocketLookupNew(const char *pText);          // 0x2147A0 (ea9a: 0xC4-byte lookup object; pText = the peer's "$<hex>")
int SocketTextToAddr(struct SockAddrT *pAddr, const char *pText);  // 0x214A30 (ea9a: "a.b.c.d"; -1 when malformed)
char *SocketAddrToText(struct SockAddrT *pAddr, char *pText, int iLen);   // 0x214AB0 (ea9a: returns pText)
void SocketLookupFree(struct SocketLookupT *pLookup);              // 0x214820 (drops the XNet DNS handle, frees the block)
unsigned int SocketHtonl(unsigned int uAddr);                      // 0x214BF0 (byte swap, from the bytes up)
unsigned int SocketNtohl(unsigned int uAddr);                      // 0x214C20 (byte swap through a byte array)
const char *SocketInAddrGetText(unsigned int uAddr);               // 0x214C50 (dotted text in a static 20 byte buffer)
unsigned int SocketInTextGetAddr(const char *pText);               // 0x214C90
void SocketLookupStart(struct SocketLookupT *pLookup, int iDoneArg, const char *pEntry);   // 0x214840 (ea13a)
int SocketLookupPoll(struct SocketLookupT *pLookup, unsigned int *pAddr, int *pDoneArg);    // 0x214910 (ea13a)

#ifdef __cplusplus
}
#endif

#endif
