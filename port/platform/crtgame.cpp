// PC port: compiler runtime helpers the matched source calls by names of ours (VC 7.1's CRT, linked into
// the XBE's .text; docs/research/pc-port.md "Port data").

class __single_inheritance Unk;

// PORT 0x00011000 ConstructArray
// VC's `vector constructor iterator' (??_H): calls the default constructor on each of `count` elements of `stride`
// bytes. The matched source calls it explicitly (src/net/netsession.cpp).
void __stdcall ConstructArray(Unk *base, int stride, int count, void (Unk::*callback)())
{
    char *p = (char *)base;
    for (int i = 0; i < count; i++, p += stride)
        (((Unk *)p)->*callback)();
}
