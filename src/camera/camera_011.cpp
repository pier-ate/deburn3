// Engine-sound parameter rate limiting and a relocated data block (provisional;
// config/tu_split.csv tu 440, 0x1595A0-0x159750).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/defs.h"
#include "audio/engineaudio.h"
#include "camera/relocdata.h"

// FUNCTION: 0x001595a0
// prev in EDX, cur in ECX, limits in EAX. A header inline (include/audio/engineaudio.h), out of line in
// every caller: a COMDAT, so the callers assume it clobbers EAX/ECX/EDX (esc227/esc229: 0x14A0D0).
HEADER_INLINE(void LimitParamChange(const CEngineAudioParams *prev, CEngineAudioParams *cur, const CParamRange *limits))

// FUNCTION: 0x001596b0
void CRelocGroup::Relocate(char *base)
{
    items = (CRelocItem *)(base + (int)items);
    for (int i = 0; i < numItems; i++) {
        CRelocItem *item = &items[i];
        item->leaves = (CRelocLeaf *)(base + (int)item->leaves);
        for (int j = 0; j < item->numLeaves; j++) {
            CRelocLeaf &leaf = item->leaves[j];
            leaf.data += (int)base;
        }
    }
}

// FUNCTION: 0x00159710
void CRelocSet::Relocate(char *base)
{
    groups = (CRelocGroup *)(base + (int)groups);
    for (int i = 0; i < numGroups; i++)
        groups[i].Relocate(base);
    extra += (int)base;
}
