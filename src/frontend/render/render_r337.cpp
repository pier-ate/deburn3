// render_r337: the game's source file of row 337 of config/xcu/header_profiles.csv. Nothing but its constants and their start-up functions (0x2B6220 on)
// is left of it in the game (q25x; the folder is that of its neighbours, the names of its own constants are ours).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krIconSheetWidth  = 32.0f;                   // 0x00399748 (q37x) the texture of the windows below; no reader is known
const float krIconSheetHeight = 32.0f;
inline float UnplacedConstants337(float r) { return r * krIconSheetWidth + r * krIconSheetHeight; }     // only keeps them in the file, like the headers' ones

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/startvalue.h"

extern const float kIconValues[5] = { 9.0f, 5.0f, 1.0f, 16.0f, 15.0f }; // 0x003997C8 the file's literal constants (q27x: five single ones; nothing reads them)

// Two texture windows of a 32x32 texture: the same box, one read upside down.
#include "render/texrect.h"
const CTexRect kIconWindow(0.03125f, 0.5f, 0.3125f, 0.65625f);              // 0x00572670
const CTexRect kIconWindowFlipped(0.03125f, 0.65625f, 0.3125f, 0.5f);       // 0x00572680

const float krIconCycleFrames = StartValue(10.0f);              // 0x0057265C
const float krIconCycleRate   = krIconCycleFrames / 15.0f;      // 0x00572648
#include "core/vec2.h"
CVec2 g_iconCycle(0.0f, krIconCycleRate);                       // 0x004A3620 (dp1: a pair; its y alone is computed at start-up (0x2B656C), so it lies among the zero vectors. Nothing reads it)

CVec2 g_unread4093F0(9.0f, 5.0f);                               // 0x004093F0 (q38x: nothing reads it)
