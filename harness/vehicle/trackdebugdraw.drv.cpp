// Harness driver for src/vehicle/trackdebugdraw.cpp. The only caller is the per-frame debug pass
// 0x13FB0 (esi = app + 0x710; `push esi; call 0x116E30`), linked real by trackdebugdraw.line3d.cpp.
#include "app/appstate.h"

extern "C" __declspec(dllexport) void HarnessEntry(CAppState *app)
{
    app->DrawDebug();
}
