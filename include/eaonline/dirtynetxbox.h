// EA online SDK: DirtyNetXbox, socket address helpers (.text 0x2147A0-0x214CD0, config/tu_split_eaonline.csv ea3).
// Non-/GL C (tools/srcsets.py).
#ifndef EAONLINE_DIRTYNETXBOX_H
#define EAONLINE_DIRTYNETXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

struct SocketLookupT;
void SocketLookupFree(struct SocketLookupT *pLookup);              // 0x214820 (drops the XNet DNS handle, frees the block)
unsigned int SocketHtonl(unsigned int uAddr);                      // 0x214BF0 (byte swap, from the bytes up)
unsigned int SocketNtohl(unsigned int uAddr);                      // 0x214C20 (byte swap through a byte array)
const char *SocketInAddrGetText(unsigned int uAddr);               // 0x214C50 (dotted text in a static 20 byte buffer)
unsigned int SocketInTextGetAddr(const char *pText);               // 0x214C90

#ifdef __cplusplus
}
#endif

#endif
