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

// Translate an Xbox virtual address to the port's memory: a defined global's own storage when the address falls
// inside one, else the loaded XBE image (string literals, tables nobody declared). 0 for code addresses and
// addresses outside the image.
void *PortXbeAddress(unsigned va);

// Statistics of the start-up fill, for the port's log.
struct PortDataStats {
    unsigned entries, filled, relocsData, relocsImage, relocsCode, relocsOther;
};
const PortDataStats &PortDataGetStats();

// The loaded image (also used by asset code that reads XBE tables).
const unsigned char *PortXbeImage(unsigned *base, unsigned *size);
