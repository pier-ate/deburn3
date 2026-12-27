// online_r273: the game's source file of row 273 of config/xcu/header_profiles.csv. Nothing but its constants and their start-up functions (0x29E740 on)
// is left of it in the game (q25x; the folder is that of its neighbours, the names of its own constants are ours).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/startvalue.h"
#include "core/vec2.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file (q37x).
inline float UnplacedConstants273(float r) { return r * krListWidth + r * krPopupWidth; }

const float krPanelSpan = StartValue(384.0f);                           // 0x0056F6C4
const CVec2 kUpperPanelCentre(krMenuTotalWidth * 0.5f, 168.0f);         // 0x00405F70
const CVec2 kLowerPanelCentre(krMenuTotalWidth * 0.5f, 368.0f);         // 0x00405F90
