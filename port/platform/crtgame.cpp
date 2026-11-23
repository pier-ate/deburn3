// PC port: compiler runtime helpers the matched source calls by their XBE address names (VC 7.1's CRT, linked into
// the XBE's .text; docs/research/pc-port.md "Port data").

class __single_inheritance Unk;

// PORT 0x00011000 func_00011000
// VC's `vector constructor iterator' (??_H): calls the default constructor on each of `count` elements of `stride`
// bytes. The matched source calls it explicitly (src/net/netsession.cpp, src/render/render_006.cpp).
void __stdcall func_00011000(Unk *base, int stride, int count, void (Unk::*callback)())
{
    char *p = (char *)base;
    for (int i = 0; i < count; i++, p += stride)
        (((Unk *)p)->*callback)();
}
