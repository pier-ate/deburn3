// PORT-ALIAS: src/frontend/flow/twoplayer.cpp calls g_game.series through include/frontend/flowviews.h's
// `CSeriesNextView` (Slot5, Restart), a second name for CSeries (include/track/series.h, bodies in
// src/track/gamedata.cpp: Slot5 0x2D510 next stage, Restart 0x2D4B0). Nothing defines the alias's members, so the
// end of a World Tour series event trapped. These forward to the real bodies (direct calls, as the game's are) until
// src/ merges the two names.
#include "frontend/flowviews.h"
#include "track/series.h"

static CSeries *Series(CSeriesNextView *v) { return reinterpret_cast<CSeries *>(v); }

void CSeriesNextView::Slot5() { Series(this)->CSeries::Slot5(); }
void CSeriesNextView::Restart(bool undo) { Series(this)->Restart(undo); }
