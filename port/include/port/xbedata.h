// PC port: initial values of game globals, taken at start-up from the user's own default.xbe
// (docs/research/pc-port.md "Port data"). The definitions themselves are generated into build/port/data/ by
// tools/portdata.py (never committed: the values are game data).
#pragma once

#include <stddef.h>

// One generated entry per defined global with a known Xbox address in .data / .rdata. Entries live in the
// `.b3pd$m` section, between markers in `.b3pd$a` and `.b3pd$z` (the linker sorts sections by the `$` suffix).
struct PortDataEntry {
    void *dst;            // our definition
    unsigned va;          // its Xbox address
    unsigned size;        // sizeof our definition
};

// Port-side code (port/rw, ..) can have its own definitions filled from the XBE the same way:
//   static RwGlobals s_rwGlobals;  PORT_XBE_DATA(s_rwGlobals, 0x007593E0)
// (one use per variable, at file scope, after the definition)
#define PORT_XBE_DATA_CAT2(a, b) a##b
#define PORT_XBE_DATA_CAT(a, b) PORT_XBE_DATA_CAT2(a, b)
#if defined(__EMSCRIPTEN__)
// the web build (docs/research/pc-port-web.md): a named data section; wasm-ld provides __start_b3pd / __stop_b3pd
#define PORT_XBE_DATA(var, va)                                                                          \
    extern const PortDataEntry PORT_XBE_DATA_CAT(pdx_##var##_, __LINE__);                               \
    __attribute__((used, retain, section("b3pd"))) const PortDataEntry                                   \
        PORT_XBE_DATA_CAT(pdx_##var##_, __LINE__) = {(void *)&(var), (va), sizeof(var)}
#else
#pragma section(".b3pd$m", read)
#define PORT_XBE_DATA(var, va)                                                                          \
    extern const PortDataEntry PORT_XBE_DATA_CAT(pdx_##var##_, __LINE__);                               \
    __declspec(allocate(".b3pd$m")) const PortDataEntry PORT_XBE_DATA_CAT(pdx_##var##_, __LINE__) = {   \
        (void *)&(var), (va), sizeof(var)}
#endif

// Translate an Xbox virtual address to the port's memory: a defined global's own storage when the address falls
// inside one, else the loaded XBE image (string literals, tables nobody declared). 0 for code addresses and
// addresses outside the image.
void *PortXbeAddress(unsigned va);

// Statistics of the start-up fill, for the port's log.
struct PortDataStats {
    unsigned entries, filled, relocsData, relocsImage, relocsCode, relocsOther;
    unsigned codeKind[7];   // code pointers redirected, by tools/portcode.py kind (1 src .. 5 trap other, 6 a leaf
                            // copied from the XBE: B3_LEAFCOPY=1 diagnostics only)
    unsigned codeXcu, codeLeft;
    unsigned codeNotPtr;    // config/portcode_notptr.csv sites left as they are (ctype tables, DSP / shader words)
};
const PortDataStats &PortDataGetStats();

// The loaded image (also used by asset code that reads XBE tables).
const unsigned char *PortXbeImage(unsigned *base, unsigned *size);

// Undo the start-up code-pointer fix-ups inside [p, p + bytes): config/port_pointers.csv also lists dwords of shader
// microcode and pixel-shader definitions whose values happen to equal a function's address (the water's vertex
// program 0x3EA338 holds 0x002C8000 at +0x38), and start-up rewrote those as pointers. port/xd3d calls this on the
// blobs D3DDevice_CreateVertexShader / CreatePixelShader receive. Returns the number of dwords restored.
unsigned PortXbeRestoreWords(const void *p, unsigned bytes);
