// Shared stand-ins for the wave-1 widget TUs.
#include "frontend/feheap.h"

CFeHeapLayer *g_feHeapLayers;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
int           g_sink;

// In the game 0x557A4C sits inside a larger front-end object whose address escapes, so code
// re-reads it after every store through a block pointer. Taking its address reproduces that.
void *volatile harness_escape_feHeapLayers = &g_feHeapLayers;
void *volatile harness_escape_feNextLayer = &g_feNextLayer;
void *volatile harness_escape_feWidgets = &g_feWidgets;
