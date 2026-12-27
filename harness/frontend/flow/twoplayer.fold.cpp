// esc335: CEventRequest::Start 0x5E8C0 (this=EAX, calls out) was left to /FORCE:UNRESOLVED in the flow/twoplayer harness.
#include "game/eventrequest.h"

static void (*volatile g_f18fp)();
static volatile int g_f18sink;
void CEventRequest::Start() { g_f18sink = (int)this; g_f18fp(); }
