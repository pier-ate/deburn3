// Handing out the voices for streamed files (CFeVoicePool, which is CSoundMgr's CVoicePool).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "core/consts/unitscale.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <new>
#include <xtl.h>
#include "app/feloadtask.h"
#include "cg1/audiostream.h"
#include "cg1/cgsid.h"
#include "cg1/memstream.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "rw/rwcore.h"
#include "cg1/spheretree.h"
#include "audio/engineemitter.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krStreamStart  = 0.0f;                                      // no reader found for these six; the names are guesses
const float krStreamVolume = 1.0f;
const float krStreamPitch  = 1.0f;
const float krStreamLeft   = 1.0f;
const float krStreamRight  = 1.0f;
const float krStreamRate   = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants584(float r) { return r * krStreamStart + r * krStreamVolume + r * krStreamPitch + r * krStreamLeft + r * krStreamRight + r * krStreamRate; }

// The two members of a CStreamVoice (audio/trackaudio.h) that are set here: its piece of audio memory.
struct SVoiceRaw { char pad00[0x134]; int memoryAddress; int memorySize; };

// Takes a free voice: the node goes to the front of the list of those in use. The voice stands behind the node.
static __forceinline SPoolNode *PopFreeNode(CVoicePool *p)
{
    SPoolNode *node = p->m_pool->m_free;
    if (!node)
        return 0;
    p->m_pool->m_free = node->m_next;
    if (node->m_next)
        node->m_next->m_prev = 0;
    SPoolNode *head = p->m_active;
    if (!head) {
        node->m_next = 0;
    } else {
        node->m_next = head;
        head->m_prev = node;
    }
    p->m_active = node;
    return node;
}

// Takes a voice from the pool with one slot of audio memory (address 0 if none is free), or (`all`) with the memory of all slots
// for this one voice. It does not look whether there was a free voice.
// FUNCTION: 0x001cbf30 ?Acquire@CFeVoicePool@@QAEPAUCStreamVoice@@_N@Z
CStreamVoice *CFeVoicePool::Acquire(bool all)
{
    CVoicePool *p = this;
    SPoolNode *node = PopFreeNode(p);
    SVoiceRaw *v = (SVoiceRaw *)&node[1];
    int size, address;
    if (all) {
        for (int taken = 0; taken < p->m_count; taken++) {
            for (int j = 0; j < p->m_count; j++) {
                if (!p->m_slots[j].m_used) {
                    p->m_slots[j].m_used = true;
                    break;
                }
            }
        }
        size = p->m_slotSize * p->m_count;
        address = p->m_base;
        p->m_soleVoice = (int)v;
    } else {
        size = p->m_slotSize;
        for (int j = 0; j < p->m_count; j++) {
            if (!p->m_slots[j].m_used) {
                p->m_slots[j].m_used = true;
                address = p->m_slots[j].m_offset;
                goto done;              // leaves the loop past the line that says there was none
            }
        }
        address = 0;
      done:;
    }
    v->memorySize = size;
    v->memoryAddress = address;
    return (CStreamVoice *)v;
}
